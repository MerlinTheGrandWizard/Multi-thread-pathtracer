#pragma once
#include <memory>
#include <vector>
#include "geometry/hittable.hpp"
#include "geometry/material.hpp"
#include "geometry/sphere.hpp"
#include "math/rng.hpp"

class HittableList : public Hittable {
public:
    void add(std::unique_ptr<Hittable> obj) {
        bbox_ = objects_.empty() ? 
            obj->bounding_box() : 
            AABB::surrounding(bbox_, obj->bounding_box());
        objects_.push_back(std::move(obj));
    }

    //goes over objects trying to find closest ray_t.max
    bool hit(const Ray& r, Interval ray_t, HitRecord& rec) const override {
        HitRecord temp_rec;
        bool hit_anything = false;
        float closest = ray_t.max;

        for (const auto& obj : objects_) {
            if (obj->hit(r, Interval(ray_t.min, closest), temp_rec)) {
                hit_anything = true;
                closest = temp_rec.t;
                rec = temp_rec;
            }
        }
        return hit_anything;
    }

    AABB bounding_box() const override { return bbox_; }
    const std::vector<std::unique_ptr<Hittable>>& objects() const { return objects_; }
    size_t size() const { return objects_.size(); }

private:
    std::vector<std::unique_ptr<Hittable>> objects_;
    AABB bbox_;
};

//owns both materials and geometry for deterministic scene construction
struct Scene {
    std::vector<std::unique_ptr<Material>> materials;
    HittableList world;

    template <typename T, typename... Args>
    const Material* add_material(Args&&... args) {
        materials.push_back(std::make_unique<T>(std::forward<Args>(args)...));
        return materials.back().get();
    }

    static Scene build_random(int num_primitives = 500, uint64_t seed = 42) {
        Scene s;
        Random rng(seed);

        const Material* ground = s.add_material<Lambertian>(Colour(0.5f, 0.5f, 0.5f));
        s.world.add(std::make_unique<Sphere>(Point3(0.0f, -1000.0f, 0.0f), 1000.0f, ground));

        const Material* glass = s.add_material<Dielectric>(1.5f);
        s.world.add(std::make_unique<Sphere>(Point3(0.0f, 1.0f, 0.0f), 1.0f, glass));

        const Material* matte = s.add_material<Lambertian>(Colour(0.4f, 0.2f, 0.1f));
        s.world.add(std::make_unique<Sphere>(Point3(-4.0f, 1.0f, 0.0f), 1.0f, matte));

        const Material* metal = s.add_material<Metal>(Colour(0.7f, 0.6f, 0.5f), 0.0f);
        s.world.add(std::make_unique<Sphere>(Point3(4.0f, 1.0f, 0.0f), 1.0f, metal));

        int remaining = std::max(0, num_primitives - 4);
        int side = static_cast<int>(std::ceil(std::sqrt(static_cast<float>(remaining))));
        int half = side / 2;

        for (int a = -half; a < -half + side && static_cast<int>(s.world.size()) < num_primitives; ++a) {
            for (int b = -half; b < -half + side && static_cast<int>(s.world.size()) < num_primitives; ++b) {
                Point3 center(a + 0.9f * rng.GetFP32(), 0.2f, b + 0.9f * rng.GetFP32());
                if ((center - Point3(4.0f, 0.2f, 0.0f)).length() <= 0.9f) continue;

                float choose = rng.GetFP32();
                const Material* mat = nullptr;
                if (choose < 0.7f) {
                    Colour albedo(rng.GetFP32() * rng.GetFP32(),
                                 rng.GetFP32() * rng.GetFP32(),
                                 rng.GetFP32() * rng.GetFP32());
                    mat = s.add_material<Lambertian>(albedo);
                } else if (choose < 0.9f) {
                    Colour albedo(rng.GetRange(0.5f, 1.0f),
                                 rng.GetRange(0.5f, 1.0f),
                                 rng.GetRange(0.5f, 1.0f));
                    mat = s.add_material<Metal>(albedo, rng.GetRange(0.0f, 0.5f));
                } else {
                    mat = glass;
                }
                s.world.add(std::make_unique<Sphere>(center, 0.2f, mat));
            }
        }
        return s;
    }
};