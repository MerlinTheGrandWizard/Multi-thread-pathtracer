# RaytracerEngine

A multi-threaded, physically-based CPU path tracer and flat-array BVH engine written in C++20.
Includes an SDL3 display frontend, headless unit/parity verification, and a Linear-vs-BVH benchmarking suite.

## Overview & Pipeline Phases

The engine separates math, geometry/materials, spatial acceleration, and parallel execution into decoupled headers. Each render executes in four distinct phases:

1. **Scene & Material Construction (`src/geometry/scene.hpp`, `material.hpp`)**
   Builds a deterministic scene of primitives owned by `Scene` (`Lambertian` matte diffuse, `Metal` with fuzz roughness, and `Dielectric` glass using Snell's law + Schlick Fresnel).

2. **BVH Acceleration Build (`src/geometry/bvh.hpp`, `aabb.hpp`)**
   Compiles the linear `HittableList` into a contiguous `std::vector<BVHNode>` via longest-axis centroid median splits (`std::nth_element`), eliminating pointer chasing and heap fragmentation.

3. **Parallel Tile Path Integration (`src/render/renderer.hpp`, `camera.hpp`)**
   Splits the image into `16×16` tiles claimed dynamically by `std::thread` workers via a `std::memory_order_relaxed` atomic counter. Each pixel seeds a stack-local `xoshiro256++` PRNG (`Random::HashPixel`), fires stratified `sqrt_spp × sqrt_spp` thin-lens camera rays, and traces iterative bounces through the BVH using a 64-entry stack and precomputed `ray.inv_dir` slab tests.

4. **Tone Mapping & Output (`src/io/image.hpp`, `display.hpp`)**
   Applies gamma-2.0 correction and clamping to the linear RGB `ImageBuffer`, exporting either a top-down `ARGB8888` texture to an SDL3 window or a headless `P3` PPM image.

## Performance & Verification

### Benchmark (Linear vs. BVH)

Benchmarked on a 500-primitive random scene (`320×180`, 16 threads, `-O3 -march=native`):

```text
> make bench

=== Linear vs BVH Benchmark (500 prims, 320x180, 16 threads) ===
Seed: 0x000000000000002A | BVH build: 0.17 ms (255 nodes)

  SPP  | Linear (ms) | BVH (ms)    | Reduction | Lin MRays/s | BVH MRays/s
  -----+-------------+-------------+-----------+-------------+------------
  16   |      571.36 |       74.52 |     87.0% |        4.78 |       36.62
  64   |     5261.63 |      519.84 |     90.1% |        2.07 |       20.99
  256  |    23321.05 |     1339.65 |     94.3% |        1.87 |       32.58

  Peak RSS: 5304 KB
```

* **87.0% – 94.3% render-time reduction** (up to 17.4× speedup) over linear traversal on 500 primitives.
* **0.17 ms** BVH build time for 255 flat nodes; **~5.2 MB** peak RSS memory.

### Unit & Determinism Verification

Verified on 26 unit tests plus Linear-vs-BVH and multi-threaded bit-exact parity (`173×97`, 150 primitives, 16 SPP):

```text
> make check

Unit tests: 26 passed, 0 failed

=== Integration: Linear vs BVH & Thread Parity ===

  Seed: 0x000000000000002A  (override with PT_SEED=<hex>)

  mode       | status   | time      | rays       | parity vs Linear 1T
  -----------+----------+-----------+------------+--------------------
  Linear 1T  | REF      |  252.10ms | 706626     | baseline
  BVH 1T     | PASS     |  112.35ms | 706626     | BIT-EXACT
  BVH 2T     | PASS     |   57.77ms | 706626     | BIT-EXACT
  BVH 4T     | PASS     |   29.36ms | 706626     | BIT-EXACT
  BVH 16T    | PASS     |   14.28ms | 706626     | BIT-EXACT

  Summary
  ┌──────────────────────────────┬────────┐
  │ BVH & thread parity checks   │   4/4  │
  └──────────────────────────────┴────────┘
```

## Build & Commands

Requires `g++` (C++20), `pkg-config`, and `SDL3` (only required for `build/pathtracer`; `tests/` are completely headless).

```bash
# Build the main SDL3 application
make

# Render the 500-primitive scene and view it in the SDL3 window
./build/pathtracer

# Build and run unit tests + Linear-vs-BVH & multi-thread parity checks
make check

# Build and run the Linear vs. BVH performance benchmark
make bench

# Clean compiled binaries and object files
make clean

# Full clean (removes build/, backup files, and generated .ppm images)
make distclean
```

Run tests or benchmarks directly with custom seeds or parameters:

```bash
PT_SEED=0xABCD ./build/test_basic -v          # verbose test run with custom seed
PT_SEED=0xABCD ./build/test_benchmark 1000    # benchmark with 1000 primitives
```

## Project Structure

```text
├── Makefile                # Top-level build (SDL3 app + test/bench delegation)
├── src/
│   ├── main.cpp            # Scene setup, BVH build, render, SDL3 presentation
│   ├── math/               # constants, interval, vec3, ray, xoshiro256++ rng
│   ├── geometry/           # aabb, hittable, sphere, material, scene, bvh
│   ├── render/             # thin-lens camera, lock-free tile renderer
│   └── io/                 # linear RGB ImageBuffer (PPM/ARGB8888), SDL3 Display
└── tests/
    ├── Makefile            # Headless test & benchmark build
    ├── test_basic.cpp      # Unit tests + Linear vs. BVH & multi-thread parity
    └── test_benchmark.cpp  # Linear vs. BVH timing, MRays/s, and Peak RSS
```

## How to Modify & Extend

* **Camera & Render Quality (`src/main.cpp`):** Adjust `cam.image_width`, `cam.samples_per_pixel`, `cam.max_depth`, `cam.vfov`, `cam.defocus_angle`, and `cam.focus_dist` before calling `cam.initialize()`.
* **Add a New Primitive (`src/geometry/`):** Inherit from `Hittable`, implement `hit(const Ray&, Interval, HitRecord&)` and `bounding_box()`, and add instances to `Scene::world`—the BVH will index them automatically.
* **Add a New Material (`src/geometry/material.hpp`):** Inherit from `Material` and implement `scatter()` (e.g., emissive lights or anisotropic metals), then register it with `scene.add_material<YourMat>(...)`.