#pragma once
#include "math/constants.hpp"

struct Interval {
    float min = +infinity;
    float max = -infinity;

    constexpr Interval() = default;
    constexpr Interval(float min_, float max_) : min(min_), max(max_) {}

    constexpr float size() const { return max - min; }
    constexpr bool contains(float x) const { return min <= x && x <= max; }
    constexpr bool surrounds(float x) const { return min < x && x < max; }

    constexpr float clamp(float x) const {
        if (x < min) return min;
        if (x > max) return max;
        return x;
    }

    static const Interval empty;
    static const Interval universe;
};

inline constexpr Interval Interval::empty    = Interval(+infinity, -infinity);
inline constexpr Interval Interval::universe = Interval(-infinity, +infinity);