#include <chrono>
#include <iostream>
#include "geometry/bvh.hpp"
#include "geometry/scene.hpp"
#include "io/display.hpp"
#include "io/image.hpp"
#include "render/camera.hpp"
#include "render/renderer.hpp"

class EmptyWorld : public Hittable {
public:
    bool hit(const Ray&, Interval, HitRecord&) const override { return false; }
};

int main() {
    Scene scene = Scene::build_random(500, 42);
    BVH bvh(scene.world);

    Camera cam;
    cam.aspect_ratio      = 16.0f / 9.0f;
    cam.image_width       = 640;
    cam.samples_per_pixel = 64;
    cam.max_depth         = 10;
    cam.vfov              = 45.0f;
    cam.lookfrom          = Point3(0.0f, 0.0f, 2.0f);
    cam.lookat            = Point3(0.0f, 0.0f, 0.0f);
    cam.defocus_angle     = 0.6f;
    cam.focus_dist        = 2.0f;
    cam.initialize();

    ImageBuffer img(cam.image_width, cam.image_height());
    Renderer renderer;

    auto t0 = std::chrono::steady_clock::now();
    RenderStats stats = renderer.render(cam, bvh, img, /*seed=*/42);
    auto t1 = std::chrono::steady_clock::now();

    double secs = std::chrono::duration<double>(t1 - t0).count();
    std::cout << "Rendered " << cam.image_width << "x" << cam.image_height()
              << " (" << scene.world.size() << " prims, " << bvh.node_count() << " BVH nodes, "
              << stats.total_rays << " rays) in " << secs << "s.\n";

    Display display("CPU Path Tracer", cam.image_width, cam.image_height());
    display.show_static(img.to_argb8888());
    return 0;
}