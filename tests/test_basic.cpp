/*
 * test_basic.cpp -- Path Tracer test suite (unit + BVH/threading integration)
 *
 * Usage:
 *   ./test_basic            (default seed 42)
 *   ./test_basic -v         (verbose output)
 *   PT_SEED=0xABCD ./test_basic
 */

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

#include "geometry/aabb.hpp"
#include "geometry/bvh.hpp"
#include "geometry/scene.hpp"
#include "geometry/sphere.hpp"
#include "io/image.hpp"
#include "math/constants.hpp"
#include "math/interval.hpp"
#include "math/ray.hpp"
#include "math/rng.hpp"
#include "math/vec3.hpp"
#include "render/camera.hpp"
#include "render/renderer.hpp"

#define C_RED    "\033[31m"
#define C_GREEN  "\033[32m"
#define C_YELLOW "\033[33m"
#define C_BOLD   "\033[1m"
#define C_RESET  "\033[0m"

static int g_pass = 0, g_fail = 0;

#define EXPECT(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; \
           std::printf("  " C_RED "FAIL" C_RESET " %s\n", msg); } \
} while (0)

#define EXPECT_NEAR(a, b, eps, msg) do { \
    double _a = (double)(a), _b = (double)(b); \
    if (std::fabs(_a - _b) <= (eps)) { g_pass++; } \
    else { g_fail++; \
           std::printf("  " C_RED "FAIL" C_RESET " %s  (got %.6f, expected %.6f)\n", \
                       msg, _a, _b); } \
} while (0)

#define EXPECT_EQ(a, b, msg) do { \
    long long _a = (long long)(a), _b = (long long)(b); \
    if (_a == _b) { g_pass++; } \
    else { g_fail++; \
           std::printf("  " C_RED "FAIL" C_RESET " %s  (got %lld, expected %lld)\n", \
                       msg, _a, _b); } \
} while (0)

/* =========================================================================
 * Unit Tests
 * ========================================================================= */

static void ut_math() {
    std::printf(C_BOLD "--- math (vec3, interval, ray) ---" C_RESET "\n");

    Vec3 a(1.0f, 2.0f, 3.0f), b(4.0f, -5.0f, 6.0f);
    EXPECT_NEAR(dot(a, b), 12.0f, 1e-5f, "dot(a, b) == 12");

    Vec3 c = cross(Vec3(1, 0, 0), Vec3(0, 1, 0));
    EXPECT_NEAR(c.x, 0.0f, 1e-5f, "cross(X, Y).x == 0");
    EXPECT_NEAR(c.y, 0.0f, 1e-5f, "cross(X, Y).y == 0");
    EXPECT_NEAR(c.z, 1.0f, 1e-5f, "cross(X, Y).z == 1");

    Vec3 r = reflect(Vec3(1.0f, -1.0f, 0.0f), Vec3(0.0f, 1.0f, 0.0f));
    EXPECT_NEAR(r.x, 1.0f, 1e-5f, "reflect x");
    EXPECT_NEAR(r.y, 1.0f, 1e-5f, "reflect y");

    Interval iv(0.0f, 1.0f);
    EXPECT(iv.contains(0.0f) && iv.contains(1.0f), "Interval::contains endpoints");
    EXPECT(!iv.surrounds(0.0f) && iv.surrounds(0.5f), "Interval::surrounds interior");
    EXPECT_NEAR(iv.clamp(1.5f), 1.0f, 1e-5f, "Interval::clamp high");

    Ray ray(Point3(1, 2, 3), Vec3(2, 0, 0));
    EXPECT_NEAR(ray.at(2.5f).x, 6.0f, 1e-5f, "Ray::at(2.5).x == 6");
    EXPECT_NEAR(ray.inv_dir.x, 0.5f, 1e-5f, "Ray::inv_dir.x == 0.5");
}

static void ut_rng() {
    std::printf(C_BOLD "--- rng (xoshiro256++ determinism) ---" C_RESET "\n");

    Random r1(Random::HashPixel(42, 17, 29));
    Random r2(Random::HashPixel(42, 17, 29));
    bool same = true;
    for (int i = 0; i < 200; ++i) {
        if (r1.Get64() != r2.Get64()) { same = false; break; }
    }
    EXPECT(same, "HashPixel produces identical 64-bit sequence");

    Random r3(Random::HashPixel(42, 18, 29));
    EXPECT(r1.Get64() != r3.Get64(), "Adjacent pixels have distinct streams");

    bool in_range = true, in_disk = true;
    for (int i = 0; i < 1000; ++i) {
        float f = r1.GetFP32();
        if (f < 0.0f || f >= 1.0f) in_range = false;
        if (r1.InUnitDisk().length_squared() >= 1.0f) in_disk = false;
    }
    EXPECT(in_range, "GetFP32() strictly in [0, 1)");
    EXPECT(in_disk,  "InUnitDisk() strictly inside unit radius");
}

static void ut_aabb_and_sphere() {
    std::printf(C_BOLD "--- geometry (AABB & Sphere) ---" C_RESET "\n");

    AABB box(Point3(-1, -1, -1), Point3(1, 1, 1));
    Ray hit_ray(Point3(0, 0, 5), Vec3(0, 0, -1));
    Ray miss_ray(Point3(2, 2, 5), Vec3(0, 0, -1));
    EXPECT(box.hit(hit_ray, Interval(epsilon, infinity)), "AABB direct hit");
    EXPECT(!box.hit(miss_ray, Interval(epsilon, infinity)), "AABB miss");

    Sphere s(Point3(0, 0, 0), 1.0f, nullptr);
    HitRecord rec;
    EXPECT(s.hit(hit_ray, Interval(epsilon, infinity), rec), "Sphere hit");
    EXPECT_NEAR(rec.t, 4.0f, 1e-4f, "Sphere hit distance t == 4.0");
    EXPECT(rec.front_face, "Sphere hit is front_face");
    EXPECT(!s.hit(miss_ray, Interval(epsilon, infinity), rec), "Sphere miss");
}

static void ut_camera_and_io() {
    std::printf(C_BOLD "--- camera & image I/O ---" C_RESET "\n");

    Camera cam;
    cam.aspect_ratio      = 16.0f / 9.0f;
    cam.image_width       = 160;
    cam.samples_per_pixel = 16;
    cam.initialize();

    EXPECT_EQ(cam.image_height(), 90, "160px @ 16:9 -> height 90");
    EXPECT_EQ(cam.sqrt_spp(), 4, "16 spp -> sqrt_spp 4");

    ImageBuffer img(4, 4);
    img.set_pixel(0, 0, Colour(1.0f, 0.0f, 0.0f));
    EXPECT(img.write_ppm("test_out.ppm"), "ImageBuffer::write_ppm succeeds");

    std::ifstream in("test_out.ppm");
    std::string hdr;
    int w = 0, h = 0, maxv = 0;
    in >> hdr >> w >> h >> maxv;
    EXPECT(hdr == "P3" && w == 4 && h == 4 && maxv == 255, "PPM header valid (P3 4 4 255)");
    EXPECT_EQ(img.to_argb8888().size(), 16, "to_argb8888() size == w*h");
}

/* =========================================================================
 * Integration Tests: Linear vs. BVH Parity & Multi-Thread Determinism
 * ========================================================================= */

static bool images_bit_identical(const ImageBuffer& a, const ImageBuffer& b) {
    if (a.width() != b.width() || a.height() != b.height()) return false;
    const auto& da = a.data();
    const auto& db = b.data();
    for (size_t i = 0; i < da.size(); ++i) {
        if (da[i].x != db[i].x || da[i].y != db[i].y || da[i].z != db[i].z)
            return false;
    }
    return true;
}

static void integration_tests(bool verbose, uint64_t seed) {
    std::printf("\n" C_BOLD "=== Integration: Linear vs BVH & Thread Parity ===" C_RESET "\n\n");
    std::printf("  Seed: 0x%016llX  (override with PT_SEED=<hex>)\n\n",
                static_cast<unsigned long long>(seed));

    Scene scene = Scene::build_random(150, seed);
    BVH bvh(scene.world);

    // Odd dimensions (173x97) exercise partial 16x16 edge tiles
    Camera cam;
    cam.aspect_ratio      = 173.0f / 97.0f;
    cam.image_width       = 173;
    cam.samples_per_pixel = 16;
    cam.max_depth         = 8;
    cam.vfov              = 20.0f;
    cam.lookfrom          = Point3(13.0f, 2.0f, 3.0f);
    cam.lookat            = Point3(0.0f, 0.0f, 0.0f);
    cam.defocus_angle     = 0.6f;
    cam.focus_dist        = 10.0f;
    cam.initialize();

    Renderer renderer;

    // 1. Linear 1-thread ground truth
    ImageBuffer ref_lin(cam.image_width, cam.image_height());
    auto l0 = std::chrono::steady_clock::now();
    RenderStats st_lin = renderer.render(cam, scene.world, ref_lin, seed, 1);
    auto l1 = std::chrono::steady_clock::now();
    double lin_ms = std::chrono::duration<double, std::milli>(l1 - l0).count();

    // 2. BVH across thread counts vs Linear ground truth
    unsigned int max_hw = std::max(1u, std::thread::hardware_concurrency());
    std::vector<unsigned int> thread_counts = {1, 2, 4, max_hw};

    std::printf("  %-10s | %-8s | %-9s | %-10s | %s\n",
                "mode", "status", "time", "rays", "parity vs Linear 1T");
    std::printf("  -----------+----------+-----------+------------+--------------------\n");
    std::printf("  %-10s | " C_YELLOW "REF     " C_RESET " | %7.2fms | %-10llu | baseline\n",
                "Linear 1T", lin_ms, static_cast<unsigned long long>(st_lin.total_rays));

    int passed_runs = 0;
    for (unsigned int nt : thread_counts) {
        ImageBuffer img(cam.image_width, cam.image_height());
        auto s0 = std::chrono::steady_clock::now();
        RenderStats st = renderer.render(cam, bvh, img, seed, nt);
        auto s1 = std::chrono::steady_clock::now();
        double ms = std::chrono::duration<double, std::milli>(s1 - s0).count();

        bool rays_ok   = (st.total_rays == st_lin.total_rays);
        bool parity_ok = images_bit_identical(ref_lin, img);
        bool ok        = rays_ok && parity_ok;
        if (ok) passed_runs++; else g_fail++;

        char label[16];
        std::snprintf(label, sizeof(label), "BVH %uT", nt);
        std::printf("  %-10s | %s | %7.2fms | %-10llu | %s\n",
                    label,
                    ok ? C_GREEN "PASS    " C_RESET : C_RED "FAIL    " C_RESET,
                    ms,
                    static_cast<unsigned long long>(st.total_rays),
                    parity_ok ? C_GREEN "BIT-EXACT" C_RESET : C_RED "MISMATCH" C_RESET);

        if (verbose) {
            std::printf("             speedup vs Linear 1T: %.2fx\n",
                        lin_ms / std::max(ms, 0.001));
        }
    }

    std::printf("\n" C_BOLD "  Summary" C_RESET "\n");
    std::printf("  ┌──────────────────────────────┬────────┐\n");
    std::printf("  │ BVH & thread parity checks   │ %3d/%-2zu │\n",
                passed_runs, thread_counts.size());
    std::printf("  └──────────────────────────────┴────────┘\n");
}

int main(int argc, char** argv) {
    bool verbose = (argc > 1 && std::strcmp(argv[1], "-v") == 0);
    std::setbuf(stdout, nullptr);

    uint64_t seed = 42;
    if (const char* env_s = std::getenv("PT_SEED")) {
        seed = std::strtoull(env_s, nullptr, 0);
    }

    std::printf(C_BOLD "=== Path Tracer Test Suite ===" C_RESET "\n\n");
    std::printf(C_BOLD "=== Unit Tests ===" C_RESET "\n\n");

    ut_math();             std::printf("\n");
    ut_rng();              std::printf("\n");
    ut_aabb_and_sphere();  std::printf("\n");
    ut_camera_and_io();

    std::printf("\n" C_BOLD "Unit tests: %d passed, %d failed" C_RESET "\n", g_pass, g_fail);

    integration_tests(verbose, seed);

    std::printf("\n" C_BOLD "=== Done ===" C_RESET "\n");
    return (g_fail > 0) ? 1 : 0;
}