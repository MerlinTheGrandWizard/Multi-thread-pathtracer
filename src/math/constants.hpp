#pragma once
#include <limits>


inline constexpr float infinity = std::numeric_limits<float>::infinity();
inline constexpr float pi       = 3.14159265358f;
inline constexpr float two_pi   = 6.28318530717f;
inline constexpr float inv_pi   = 0.31830988618f;
inline constexpr float epsilon  = 1e-4f;

inline constexpr float degrees_to_radians(float degrees){
    return degrees * pi / 180.0f;
}