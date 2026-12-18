#pragma once
#include "geometry/aabb.hpp"
#include "math/ray.hpp"
#include "math/interval.hpp"
#include "math/vec3.hpp"

class Material;

struct HitRecord {
    Point3 p;
    Vec3 normal;
    const Material* mat = nullptr;
    float t = 0.0f;
    bool front_face = true;

    //normal ray opposes the incoming ray
    void set_face_normal(const Ray& r, const Vec3& outward_normal) {
        front_face = dot(r.dir, outward_normal) < 0.0f;
        normal = front_face ? outward_normal : -outward_normal;
    }
};

//class which allows different ways of tranversing objs(eg, hittableList, BVH)
class Hittable {
public:
    virtual ~Hittable() = default;
    virtual bool hit(const Ray& r, Interval ray_t, HitRecord& rec) const = 0;
    virtual AABB bounding_box() const = 0;
};