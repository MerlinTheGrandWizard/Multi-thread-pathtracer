#pragma once
#include <algorithm>
#include <cmath>
#include "math/ray.hpp"
#include "math/rng.hpp"

class Camera {
public:
    float aspect_ratio       = 16.0f / 9.0f;
    int   image_width        = 640;
    int   samples_per_pixel  = 64;
    int   max_depth          = 10;

    float  vfov              = 45.0f;
    Point3 lookfrom          = Point3(0.0f, 0.0f, 2.0f);
    Point3 lookat            = Point3(0.0f, 0.0f, 0.0f);
    Vec3   vup               = Vec3(0.0f, 1.0f, 0.0f);

    float defocus_angle      = 0.0f;   // 0 = pinhole, >0 = thin-lens DoF
    float focus_dist         = 2.0f;

    void initialize() {
        image_height_ = std::max(1, static_cast<int>(image_width / aspect_ratio));

        sqrt_spp_ = std::max(1, static_cast<int>(std::sqrt(samples_per_pixel)));
        pixel_samples_scale_ = 1.0f / static_cast<float>(sqrt_spp_ * sqrt_spp_);
        recip_sqrt_spp_ = 1.0f / static_cast<float>(sqrt_spp_);

        center_ = lookfrom;

        float theta = degrees_to_radians(vfov);
        float h = std::tan(theta * 0.5f);
        float viewport_height = 2.0f * h * focus_dist;
        float viewport_width  = viewport_height * (static_cast<float>(image_width) / image_height_);

        //builds a othrogonal basis with -w as look vec
        w_ = unit_vector(lookfrom - lookat);
        u_ = unit_vector(cross(vup, w_));
        v_ = cross(w_, u_);

        Vec3 viewport_u = viewport_width * u_;
        Vec3 viewport_v = viewport_height * -v_; //top-down image coordinates

        pixel_delta_u_ = viewport_u / static_cast<float>(image_width);
        pixel_delta_v_ = viewport_v / static_cast<float>(image_height_);

        Point3 viewport_upper_left = center_ - (focus_dist * w_) - viewport_u * 0.5f - viewport_v * 0.5f;
        pixel00_loc_ = viewport_upper_left + 0.5f * (pixel_delta_u_ + pixel_delta_v_); //top left pixel

        float defocus_radius = focus_dist * std::tan(degrees_to_radians(defocus_angle * 0.5f));
        defocus_disk_u_ = u_ * defocus_radius;
        defocus_disk_v_ = v_ * defocus_radius;
    }

    //within subcell of s_i, s_j gets sample rays 
    Ray get_ray(int i, int j, int s_i, int s_j, Random& rng) const {
        float px = ((s_i + rng.GetFP32()) * recip_sqrt_spp_) - 0.5f;
        float py = ((s_j + rng.GetFP32()) * recip_sqrt_spp_) - 0.5f;

        Point3 pixel_sample = pixel00_loc_
                            + ((i + px) * pixel_delta_u_)
                            + ((j + py) * pixel_delta_v_);

        Point3 ray_origin = (defocus_angle <= 0.0f) ? center_ : defocus_disk_sample(rng);
        return Ray(ray_origin, pixel_sample - ray_origin);
    }

    int   image_height()        const { return image_height_; }
    int   sqrt_spp()            const { return sqrt_spp_; }
    float pixel_samples_scale() const { return pixel_samples_scale_; }

private:
    int    image_height_ = 1;
    int    sqrt_spp_ = 1;
    float  pixel_samples_scale_ = 1.0f;
    float  recip_sqrt_spp_ = 1.0f;

    Point3 center_;
    Point3 pixel00_loc_;
    Vec3   pixel_delta_u_, pixel_delta_v_;
    Vec3   u_, v_, w_;
    Vec3   defocus_disk_u_, defocus_disk_v_;

    Point3 defocus_disk_sample(Random& rng) const {
        Vec3 p = rng.InUnitDisk();
        return center_ + (p.x * defocus_disk_u_) + (p.y * defocus_disk_v_);
    }
};