#pragma once
#include <algorithm>
#include <utility>
#include "math/interval.hpp"
#include "math/ray.hpp"
#include "math/vec3.hpp"

//axis-aligned bounding box holds a 3D cuboid that if 
// the ray hit causes the boxes within to be checked
struct AABB {
    Point3 min = Point3(+infinity, +infinity, +infinity);
    Point3 max = Point3(-infinity, -infinity, -infinity);

    constexpr AABB() = default;
    constexpr AABB(const Point3& a, const Point3& b) : min(a), max(b) {}

    static AABB surrounding(const AABB& a, const AABB& b) {
        return AABB(
            Point3(std::min(a.min.x, b.min.x), std::min(a.min.y, b.min.y), std::min(a.min.z, b.min.z)),
            Point3(std::max(a.max.x, b.max.x), std::max(a.max.y, b.max.y), std::max(a.max.z, b.max.z))
        );
    }

    //returns centre of cuboid
    Point3 centroid() const { return 0.5f * (min + max); }

    //returns index of the axis
    int longest_axis() const {
        Vec3 ext = max - min;
        if (ext.x > ext.y && ext.x > ext.z) return 0;
        return (ext.y > ext.z) ? 1 : 2;
    }

    //pre-computed ray inverses were stored for faster use here
    bool hit(const Ray& r, Interval ray_t) const {
        for (int axis = 0; axis < 3; ++axis) {
            float t0 = (min[axis] - r.origin[axis]) * r.inv_dir[axis]; 
            float t1 = (max[axis] - r.origin[axis]) * r.inv_dir[axis];
            if (t0 > t1) std::swap(t0, t1);

            if (t0 > ray_t.min) ray_t.min = t0;
            if (t1 < ray_t.max) ray_t.max = t1;
            if (ray_t.max <= ray_t.min) return false;
        }
        return true;
    }
};