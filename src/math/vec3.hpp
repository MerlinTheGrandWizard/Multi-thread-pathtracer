#pragma once
#include <cmath>
#include "math/constants.hpp"

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f; 
    float z = 0.0f;

    constexpr Vec3() = default;
    constexpr Vec3(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}

    constexpr float operator[](int i) const { return i == 0 ? x : (i == 1 ? y : z); }
    constexpr float& operator[](int i) { return i == 0 ? x : (i == 1 ? y : z); }

    constexpr Vec3 operator-() const { return {-x, -y, -z}; }
    constexpr Vec3& operator+=(const Vec3& v){
        x += v.x;
        y += v.y;
        z += v.z;
        return *this; 
    }

    constexpr Vec3& operator*=(float t){
        x *= t;
        y *= t;
        z *= t;
        return *this;
    }
    constexpr Vec3& operator/=(float t) { return *this *= (1.0f / t); }

    float length_squared() const { return x * x + y * y + z * z; }
    float length() const { return std::sqrt(length_squared()); }

    bool near_zero() const {
        return (std::fabs(x) < epsilon) &&
               (std::fabs(y) < epsilon) &&
               (std::fabs(z) < epsilon);
    }
};

using Point3 = Vec3;
using Colour = Vec3;

inline constexpr Vec3 operator+(const Vec3& u, const Vec3& v){
    return {
        u.x + v.x,
        u.y + v.y,
        u.z + v.z};
}

inline constexpr Vec3 operator-(const Vec3& u, const Vec3& v){
    return {
        u.x - v.x,
        u.y - v.y,
        u.z - v.z};
}

inline constexpr Vec3 operator*(const Vec3& u, const Vec3& v){
    return {
        u.x * v.x,
        u.y * v.y,
        u.z * v.z};
}

inline constexpr Vec3 operator*(float t, const Vec3& v){
    return {
        t * v.x,
        t * v.y,
        t * v.z};
}
inline constexpr Vec3 operator*(const Vec3& v, float t){ return t * v; }
inline constexpr Vec3 operator/(const Vec3& v, float t){ return (1.0f / t) * v; }

inline constexpr float dot(const Vec3& u, const Vec3& v){
    return u.x * v.x + u.y * v.y + u.z * v.z;
}

inline constexpr Vec3 cross(const Vec3& u, const Vec3& v){
    return {
        u.y * v.z - u.z * v.y,
        u.z * v.x - u.x * v.z,
        u.x * v.y - u.y * v.x
    };
}

inline Vec3 unit_vector(const Vec3& v) { return v / v.length(); }

//mirror reflection around unit normal n
inline constexpr Vec3 reflect(const Vec3& v, const Vec3& n){
    return v - 2.0f * dot(v, n) * n;
}

//Snell's law refraction for unit incoming vector uv and unit normal n
inline Vec3 refract(const Vec3& uv, const Vec3& n, float etai_over_etat){
    float cos_theta = std::fmin(dot(-uv, n), 1.0f);
    Vec3 r_perp = etai_over_etat * (uv + cos_theta * n);
    Vec3 r_parallel = -std::sqrt(std::fabs(1.0f - r_perp.length_squared())) * n;
    return r_perp + r_parallel;
}