#pragma once
#include <algorithm>
#include <cmath>
#include "geometry/hittable.hpp"
#include "math/ray.hpp"
#include "math/rng.hpp"
#include "math/vec3.hpp"

class Material {
public:
    virtual ~Material() = default;
    //takes in ray, surface hit data, local rng and RGB value retained.
    // then depending on the material the resulting scattered ray is calculated.
    virtual bool scatter(const Ray& r_in, const HitRecord& rec,
                         Colour& attenuation, Ray& scattered, Random& rng) const = 0;
};

//Matte diffuse, takes colour of Lambertian's albedo then returns ray of random dir
class Lambertian : public Material {
public:
    explicit Lambertian(const Colour& albedo) : albedo_(albedo) {}

    bool scatter(const Ray&, const HitRecord& rec,
                 Colour& attenuation, Ray& scattered, Random& rng) const override {
        Vec3 scatter_dir = rec.normal + rng.UnitVector();
        if (scatter_dir.near_zero()) scatter_dir = rec.normal;
        scattered = Ray(rec.p, scatter_dir);
        attenuation = albedo_;
        return true;
    }

private:
    Colour albedo_;
};

//Specular conductor, reflects ray then offsets by fuzz  
class Metal : public Material {
public:
    Metal(const Colour& albedo, float fuzz)
        : albedo_(albedo), fuzz_(std::clamp(fuzz, 0.0f, 1.0f)) {}

    bool scatter(const Ray& r_in, const HitRecord& rec,
                 Colour& attenuation, Ray& scattered, Random& rng) const override {
        Vec3 reflected = reflect(unit_vector(r_in.dir), rec.normal);
        reflected = unit_vector(reflected) + fuzz_ * rng.UnitVector();
        scattered = Ray(rec.p, reflected);
        attenuation = albedo_;
        return dot(scattered.dir, rec.normal) > 0.0f;
    }

private:
    Colour albedo_;
    float fuzz_;
};

//Glass like mat, refracts or reflacts based on index and incoming angle
class Dielectric : public Material {
public:
    explicit Dielectric(float ior) : ior_(ior) {}

    bool scatter(const Ray& r_in, const HitRecord& rec,
                 Colour& attenuation, Ray& scattered, Random& rng) const override {
        attenuation = Colour(1.0f, 1.0f, 1.0f);
        float ri = rec.front_face ? (1.0f / ior_) : ior_;

        Vec3 unit_dir = unit_vector(r_in.dir);
        float cos_theta = std::fmin(dot(-unit_dir, rec.normal), 1.0f);
        float sin_theta = std::sqrt(std::fmax(0.0f, 1.0f - cos_theta * cos_theta));

        bool cannot_refract = (ri * sin_theta) > 1.0f;
        Vec3 direction;
        if (cannot_refract || reflectance(cos_theta, ri) > rng.GetFP32()) {
            direction = reflect(unit_dir, rec.normal);
        } else {
            direction = refract(unit_dir, rec.normal, ri);
        }

        scattered = Ray(rec.p, direction);
        return true;
    }

private:
    float ior_;

    static float reflectance(float cosine, float ri) {
        float r0 = (1.0f - ri) / (1.0f + ri);
        r0 = r0 * r0;
        return r0 + (1.0f - r0) * std::pow(1.0f - cosine, 5.0f);
    }
};