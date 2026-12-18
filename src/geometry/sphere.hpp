#pragma once
#include <cmath>
#include "geometry/hittable.hpp"

class Sphere : public Hittable {
public:
    Sphere(const Point3& center, float radius, const Material* mat)
        : center_(center), radius_(std::fmax(0.0f, radius)), mat_(mat) {
        Vec3 rvec(radius_, radius_, radius_);
        bbox_ = AABB(center_ - rvec, center_ + rvec);
    }

    //solves ray-sphere intersection via half-b quadratic, tests nearer root first then farther root
    bool hit(const Ray& r, Interval ray_t, HitRecord& rec) const override {
        Vec3 oc = center_ - r.origin;
        float a = r.dir.length_squared();
        float h = dot(r.dir, oc);
        float c = oc.length_squared() - radius_ * radius_;

        float discriminant = h * h - a * c;
        if (discriminant < 0.0f) return false;

        float sqrtd = std::sqrt(discriminant);
        float root = (h - sqrtd) / a;
        if (!ray_t.surrounds(root)) {
            root = (h + sqrtd) / a;
            if (!ray_t.surrounds(root)) return false;
        }

        rec.t = root;
        rec.p = r.at(rec.t);
        Vec3 outward_normal = (rec.p - center_) / radius_;
        rec.set_face_normal(r, outward_normal);
        rec.mat = mat_;
        return true;
    }

    AABB bounding_box() const override { return bbox_; }

private:
    Point3 center_;
    float radius_;
    const Material* mat_;
    AABB bbox_;
};