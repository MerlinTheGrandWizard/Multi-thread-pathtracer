#pragma once
#include "math/vec3.hpp"

struct Ray {
    Point3 origin;
    Vec3 dir;
    Vec3 inv_dir;

    Ray() = default;
    Ray(const Point3& o, const Vec3& d)
        : origin(o), dir(d), inv_dir(1.0f / d.x, 1.0f / d.y, 1.0f / d.z) {}

    Point3 at(float t) const { return origin + t * dir; }
};