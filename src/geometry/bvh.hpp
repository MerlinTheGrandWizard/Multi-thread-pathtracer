#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>
#include "geometry/hittable.hpp"
#include "geometry/scene.hpp"

//flat array BVHNode 
// if count > 0 => leaf over primitives prims_[left_child .. left_child + count).
//    count == 0 => internal node with children nodes_[left_child] and nodes_[right_child].
struct BVHNode {
    AABB box;
    uint32_t left_child  = 0; // Leaf: first primitive index | Internal: left child index
    uint32_t right_child = 0; // Internal: right child index
    uint32_t count       = 0; // > 0 means leaf, otherwise internal node
};

class BVH : public Hittable {
public:
    static constexpr uint32_t max_leaf_size = 4;

    explicit BVH(const HittableList& list) {
        prims_.reserve(list.size());
        for (const auto& obj : list.objects()) {
            prims_.push_back(obj.get());
        }
        if (!prims_.empty()) {
            nodes_.reserve(2 * prims_.size());
            build_node(0, static_cast<uint32_t>(prims_.size()));
        }
    }
    
    //iterative stack travesal, returns bool if object is hit
    bool hit(const Ray& r, Interval ray_t, HitRecord& rec) const override {
        if (nodes_.empty()) return false;

        uint32_t stack[64];
        int sp = 0;
        stack[sp++] = 0;

        bool hit_anything = false;
        float closest = ray_t.max;

        while (sp > 0) {
            const BVHNode& node = nodes_[stack[--sp]];
            if (!node.box.hit(r, Interval(ray_t.min, closest))) continue;

            if (node.count > 0) {
                for (uint32_t i = 0; i < node.count; ++i) {
                    HitRecord temp;
                    if (prims_[node.left_child + i]->hit(r, Interval(ray_t.min, closest), temp)) {
                        hit_anything = true;
                        closest = temp.t;
                        rec = temp;
                    }
                }
            } else {
                stack[sp++] = node.right_child;
                stack[sp++] = node.left_child;
            }
        }
        return hit_anything;
    }

    AABB bounding_box() const override {
        return nodes_.empty() ? AABB() : nodes_[0].box;
    }

    size_t node_count() const { return nodes_.size(); }

private:
    std::vector<const Hittable*> prims_;
    std::vector<BVHNode> nodes_;

    uint32_t build_node(uint32_t start, uint32_t end) {
        uint32_t node_idx = static_cast<uint32_t>(nodes_.size());
        nodes_.emplace_back();

        //computes the aabb of box enclousing all primitives and aabb of the 
        // centre points of each primitive
        AABB bounds = prims_[start]->bounding_box();
        AABB centroid_bounds(bounds.centroid(), bounds.centroid());
        for (uint32_t i = start + 1; i < end; ++i) {
            AABB b = prims_[i]->bounding_box();
            bounds = AABB::surrounding(bounds, b);
            Point3 c = b.centroid();
            centroid_bounds = AABB::surrounding(centroid_bounds, AABB(c, c));
        }

        //Leaf case: writes values into _nodes with no splitting
        uint32_t count = end - start;
        if (count <= max_leaf_size) {
            nodes_[node_idx].box = bounds;
            nodes_[node_idx].left_child = start;
            nodes_[node_idx].count = count;
            return node_idx;
        }

        //Internal case: splits along longest axis
        int axis = centroid_bounds.longest_axis();
        uint32_t mid = start + count / 2;
        std::nth_element(prims_.begin() + start, prims_.begin() + mid, prims_.begin() + end,
            [axis](const Hittable* a, const Hittable* b) {
                return a->bounding_box().centroid()[axis] < b->bounding_box().centroid()[axis];
            }); // this does a partial reording on median centroid axis, this optimises BVH buidl time

        //recurses and builds children
        uint32_t left  = build_node(start, mid);
        uint32_t right = build_node(mid, end);

        nodes_[node_idx].box = bounds;
        nodes_[node_idx].left_child = left;
        nodes_[node_idx].right_child = right;
        nodes_[node_idx].count = 0;
        return node_idx;
    }
};