#pragma once
#include <stdint.h>
#include "math/vec3.hpp"

static inline uint64_t rotl(const uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

class Random {
    uint64_t state[4];

public:
    Random() { Seed(); }
    Random(const uint64_t seed) { Seed(seed); }

    void Seed(uint64_t seed = 0);

    bool GetBit(); // gets a true/false
    float GetFP32(); // gets a floating point in [0,1)
    double GetFP64(); // gets a double in [0,1)
    uint32_t Get32(); // gets a random 32-bit number
    uint64_t Get64(); // gets a random 64-bit number

    float GetRange(float min, float max) { return min + (max - min) * GetFP32(); }

    static uint64_t HashPixel(uint64_t base_seed, int x, int y) {
        uint64_t h = base_seed ^ (static_cast<uint64_t>(x) * 0x9e3779b97f4a7c15ULL);
        h ^= (static_cast<uint64_t>(y) * 0xbf58476d1ce4e5b9ULL);
        h = (h ^ (h >> 30)) * 0xbf58476d1ce4e5b9ULL;
        h = (h ^ (h >> 27)) * 0x94d049bb133111ebULL;
        return h ^ (h >> 31);
    }

    Vec3 InUnitDisk() {
        while (true) {
            Vec3 p(GetFP32() * 2.0f - 1.0f, GetFP32() * 2.0f - 1.0f, 0.0f);
            if (p.length_squared() < 1.0f) return p;
        }
    }

    Vec3 UnitVector() {
        float z = GetFP32() * 2.0f - 1.0f;
        float phi = two_pi * GetFP32();
        float r = std::sqrt(std::fmax(0.0f, 1.0f - z * z));
        return Vec3(r * std::cos(phi), r * std::sin(phi), z);
    }

    // Cosine-weighted hemisphere sample in local space (+Z = normal)
    Vec3 CosineHemisphere() {
        float u1 = GetFP32();
        float u2 = GetFP32();
        float r = std::sqrt(u1);
        float phi = two_pi * u2;
        return Vec3(r * std::cos(phi), r * std::sin(phi), std::sqrt(std::fmax(0.0f, 1.0f - u1)));
    }
};  

inline void Random::Seed(uint64_t seed) {
    // SplitMix64: https://prng.di.unimi.it/splitmix64.c
    for (uint64_t& s : state) {
        uint64_t z = (seed += 0x9e3779b97f4a7c15ULL);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        s = z ^ (z >> 31);
    }
}

inline uint64_t Random::Get64() {
    // xoshiro256++: https://prng.di.unimi.it/xoshiro256plusplus.c
    const uint64_t result = rotl(state[0] + state[3], 23) + state[0];
    const uint64_t t = state[1] << 17;

    state[2] ^= state[0];
    state[3] ^= state[1];
    state[1] ^= state[2];
    state[0] ^= state[3];

    state[2] ^= t;
    state[3] = rotl(state[3], 45);
    return result;
}

inline bool Random::GetBit() {
    const auto a = Get64();
    const auto b = Get64();
    return a > b;
}

inline float Random::GetFP32() {
    union { uint32_t i; float f; } u{};
    u.i = (Get32() >> 9) | 0x3F800000;
    return u.f - 1.0f;
}

inline double Random::GetFP64() {
    union { uint32_t i; double d; } u{};
    u.i = (Get64() >> 12) | 0x3FF0000000000000;
    return u.d - 1.0;
}

inline uint32_t Random::Get32() {
    return static_cast<uint32_t>(Get64());
}