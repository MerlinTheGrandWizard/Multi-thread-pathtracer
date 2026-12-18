#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <sys/resource.h>
#include <thread>
#include <vector>

#include "geometry/bvh.hpp"
#include "geometry/scene.hpp"
#include "io/image.hpp"
#include "render/camera.hpp"
#include "render/renderer.hpp"

#define C_GREEN "\033[32m"
#define C_BOLD  "\033[1m"
#define C_RESET "\033[0m"

static long get_peak_rss_kb() {
    rusage usage{};
    getrusage(RUSAGE_SELF, &usage);
    return usage.ru_maxrss;
}

int main(int argc, char** argv) {
    int n_prims = (argc > 1 && std::atoi(argv[1]) > 0) ? std::atoi(argv[1]) : 500;
    uint64_t seed = 42;
    if (const char* env_s = std::getenv("PT_SEED")) {
        seed = std::strtoull(env_s, nullptr, 0);
    }

    const int width = 320;
    const unsigned int threads = std::max(1u, std::thread::hardware_concurrency());
    const std::vector<int> spp_tiers = {16, 64, 256};

    Scene scene = Scene::build_random(n_prims, seed);
    auto b0 = std::chrono::steady_clock::now();
    BVH bvh(scene.world);
    auto b1 = std::chrono::steady_clock::now();
    double build_ms = std::chrono::duration<double, std::milli>(b1 - b0).count();

    std::printf(C_BOLD "=== Linear vs BVH Benchmark (%d prims, %dx180, %u threads) ===" C_RESET "\n",
                static_cast<int>(scene.world.size()), width, threads);
    std::printf("Seed: 0x%016llX | BVH build: %.2f ms (%zu nodes)\n\n",
                static_cast<unsigned long long>(seed), build_ms, bvh.node_count());

    std::printf("  %-4s | %-11s | %-11s | %-9s | %-11s | %-11s\n",
                "SPP", "Linear (ms)", "BVH (ms)", "Reduction", "Lin MRays/s", "BVH MRays/s");
    std::printf("  -----+-------------+-------------+-----------+-------------+------------\n");

    Renderer renderer;
    for (int spp : spp_tiers) {
        Camera cam;
        cam.aspect_ratio      = 16.0f / 9.0f;
        cam.image_width       = width;
        cam.samples_per_pixel = spp;
        cam.max_depth         = 10;
        cam.vfov              = 20.0f;
        cam.lookfrom          = Point3(13.0f, 2.0f, 3.0f);
        cam.lookat            = Point3(0.0f, 0.0f, 0.0f);
        cam.defocus_angle     = 0.6f;
        cam.focus_dist        = 10.0f;
        cam.initialize();

        ImageBuffer img_lin(cam.image_width, cam.image_height());
        ImageBuffer img_bvh(cam.image_width, cam.image_height());

        auto t0 = std::chrono::steady_clock::now();
        RenderStats st_lin = renderer.render(cam, scene.world, img_lin, seed, threads);
        auto t1 = std::chrono::steady_clock::now();
        double ms_lin = std::chrono::duration<double, std::milli>(t1 - t0).count();

        auto t2 = std::chrono::steady_clock::now();
        RenderStats st_bvh = renderer.render(cam, bvh, img_bvh, seed, threads);
        auto t3 = std::chrono::steady_clock::now();
        double ms_bvh = std::chrono::duration<double, std::milli>(t3 - t2).count();

        double reduction = (1.0 - ms_bvh / ms_lin) * 100.0;
        double mr_lin = (static_cast<double>(st_lin.total_rays) / 1e6) / (ms_lin / 1000.0);
        double mr_bvh = (static_cast<double>(st_bvh.total_rays) / 1e6) / (ms_bvh / 1000.0);

        std::printf("  %-4d | %11.2f | %11.2f | " C_GREEN "%8.1f%%" C_RESET " | %11.2f | %11.2f\n",
                    spp, ms_lin, ms_bvh, reduction, mr_lin, mr_bvh);
    }

    std::printf("\n  Peak RSS: %ld KB\n", get_peak_rss_kb());
    return 0;
}