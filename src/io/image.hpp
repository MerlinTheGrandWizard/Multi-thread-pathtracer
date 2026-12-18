#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>
#include "math/vec3.hpp"

//Linear-space RGB float framebuffer. Converts to gamma-2.0 sRGB and flips Y (+Y up -> top-down)
// when packing ARGB8888 for SDL3 or exporting ASCII PPM.
class ImageBuffer {
public:
    ImageBuffer(int w, int h) : width_(w), height_(h), pixels_(w * h) {}

    void set_pixel(int x, int y, const Colour& c) { pixels_[y * width_ + x] = c; }
    const Colour& get_pixel(int x, int y) const { return pixels_[y * width_ + x]; }

    int width() const { return width_; }
    int height() const { return height_; }
    const std::vector<Colour>& data() const { return pixels_; }

    //packs gamma-corrected pixels into top-down ARGB8888 for SDL3
    std::vector<uint32_t> to_argb8888() const {
        std::vector<uint32_t> out(width_ * height_);
        for (int y = 0; y < height_; ++y) {
            int src_y = height_ - 1 - y; // Flip Y so +Y is up
            for (int x = 0; x < width_; ++x) {
                const Colour& c = pixels_[src_y * width_ + x];
                uint32_t r = static_cast<uint32_t>(255.999f * std::sqrt(std::clamp(c.x, 0.0f, 1.0f)));
                uint32_t g = static_cast<uint32_t>(255.999f * std::sqrt(std::clamp(c.y, 0.0f, 1.0f)));
                uint32_t b = static_cast<uint32_t>(255.999f * std::sqrt(std::clamp(c.z, 0.0f, 1.0f)));
                out[y * width_ + x] = (0xFFu << 24) | (r << 16) | (g << 8) | b;
            }
        }
        return out;
    }

    bool write_ppm(const std::string& filename) const {
        std::ofstream out(filename);
        if (!out) return false;

        out << "P3\n" << width_ << ' ' << height_ << "\n255\n";
        for (int y = height_ - 1; y >= 0; --y) {
            for (int x = 0; x < width_; ++x) {
                const Colour& c = pixels_[y * width_ + x];
                int r = static_cast<int>(255.999f * std::sqrt(std::clamp(c.x, 0.0f, 1.0f)));
                int g = static_cast<int>(255.999f * std::sqrt(std::clamp(c.y, 0.0f, 1.0f)));
                int b = static_cast<int>(255.999f * std::sqrt(std::clamp(c.z, 0.0f, 1.0f)));
                out << r << ' ' << g << ' ' << b << '\n';
            }
        }
        return true;
    }

private:
    int width_, height_;
    std::vector<Colour> pixels_;
};