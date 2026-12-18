#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <thread>
#include <vector>
#include "geometry/hittable.hpp"
#include "geometry/material.hpp"
#include "io/image.hpp"
#include "math/constants.hpp"
#include "math/interval.hpp"
#include "math/rng.hpp"
#include "render/camera.hpp"

struct RenderStats {
    uint64_t total_rays = 0;
};

class Renderer {
public:
    static constexpr int tile_size = 16;

    //renders image simultanously over 16x16 tiles, since world and scene are read only
    // not concurrent issues can be found. rng hash is calculated per tile so image is 
    // consistent over various thread counts. 
    //render chooses between BVH and Linear object search through Hittable world
    RenderStats render(const Camera& cam, const Hittable& world,
                       ImageBuffer& img, uint64_t seed = 42,
                       unsigned int num_threads = 0) const {
        if (num_threads == 0) {
            num_threads = std::max(1u, std::thread::hardware_concurrency());
        }

        //splits image into 16x16 tiles which are have own thread
        const int width  = cam.image_width;
        const int height = cam.image_height();
        const int tiles_x = (width  + tile_size - 1) / tile_size;
        const int tiles_y = (height + tile_size - 1) / tile_size;
        const size_t total_tiles = static_cast<size_t>(tiles_x * tiles_y);

        std::atomic<size_t> next_tile{0};
        std::atomic<uint64_t> global_rays{0};

        auto worker = [&]() {
            uint64_t local_rays = 0;
            const int sqrt_spp = cam.sqrt_spp();
            const float scale  = cam.pixel_samples_scale();

            while (true) {
                size_t tile_idx = next_tile.fetch_add(1, std::memory_order_relaxed);
                if (tile_idx >= total_tiles) break;

                int tx = static_cast<int>(tile_idx % tiles_x) * tile_size;
                int ty = static_cast<int>(tile_idx / tiles_x) * tile_size;
                int x_end = std::min(tx + tile_size, width);
                int y_end = std::min(ty + tile_size, height);

                for (int j = ty; j < y_end; ++j) {
                    for (int i = tx; i < x_end; ++i) {
                        Random rng(Random::HashPixel(seed, i, j));//hash for a specific tile
                        Colour acc(0.0f, 0.0f, 0.0f);

                        for (int s_j = 0; s_j < sqrt_spp; ++s_j) {
                            for (int s_i = 0; s_i < sqrt_spp; ++s_i) {
                                Ray r = cam.get_ray(i, j, s_i, s_j, rng);
                                acc += ray_colour(r, cam.max_depth, world, rng, local_rays);
                            }
                        }
                        img.set_pixel(i, height - 1 - j, acc * scale);
                    }
                }
            }
            global_rays.fetch_add(local_rays, std::memory_order_relaxed);
        };

        std::vector<std::thread> threads;
        threads.reserve(num_threads);
        for (unsigned int t = 0; t < num_threads; ++t) {
            threads.emplace_back(worker);
        }

        for (auto& t : threads) {
            t.join();
        }

        return RenderStats{global_rays.load(std::memory_order_relaxed)};
    }

private:
    Colour ray_colour(Ray r, int max_depth, const Hittable& world,
                    Random& rng, uint64_t& ray_count) const {
        Colour throughput(1.0f, 1.0f, 1.0f);//initial energy

        for (int depth = 0; depth < max_depth; ++depth) {
            ++ray_count;
            HitRecord rec;
            if (world.hit(r, Interval(epsilon, infinity), rec)) {
                Ray scattered;
                Colour attenuation;
                if (rec.mat && rec.mat->scatter(r, rec, attenuation, scattered, rng)) {
                    throughput = throughput * attenuation;//on hit the energy retained depends on mat
                    r = scattered;
                } else {
                    return Colour(0.0f, 0.0f, 0.0f);//is material absorbs ray then give black
                }
            } else {
                //on miss generates sky box
                Vec3 unit_dir = unit_vector(r.dir);
                float a = 0.5f * (unit_dir.y + 1.0f);
                Colour sky = (1.0f - a) * Colour(1.0f, 1.0f, 1.0f) + a * Colour(0.5f, 0.7f, 1.0f);
                return throughput * sky;
            }
        }
        return Colour(0.0f, 0.0f, 0.0f);//too many bounces so no light is returned
    }
};