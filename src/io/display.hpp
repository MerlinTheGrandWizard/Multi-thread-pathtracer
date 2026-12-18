#pragma once
#include <SDL3/SDL.h>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

class Display {
public:
    Display(const std::string& title, int width, int height)
        : width_(width), height_(height) {
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            throw std::runtime_error(SDL_GetError());
        }
        window_ = SDL_CreateWindow(title.c_str(), width_, height_, SDL_WINDOW_RESIZABLE);
        if (!window_) throw std::runtime_error(SDL_GetError());

        renderer_ = SDL_CreateRenderer(window_, nullptr);
        if (!renderer_) throw std::runtime_error(SDL_GetError());

        texture_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888,
                                     SDL_TEXTUREACCESS_STREAMING, width_, height_);
        if (!texture_) throw std::runtime_error(SDL_GetError());
    }

    ~Display() {
        if (texture_)  SDL_DestroyTexture(texture_);
        if (renderer_) SDL_DestroyRenderer(renderer_);
        if (window_)   SDL_DestroyWindow(window_);
        SDL_Quit();
    }

    //uploads uint32 pixel data through texture then every 60Hz updates image
    void show_static(const std::vector<uint32_t>& argb) {
        SDL_UpdateTexture(texture_, nullptr, argb.data(), width_ * static_cast<int>(sizeof(uint32_t)));

        bool running = true;
        while (running) {
            SDL_Event e;
            while (SDL_PollEvent(&e)) {
                if (e.type == SDL_EVENT_QUIT) {
                    running = false;
                }
            }
            SDL_RenderClear(renderer_);
            SDL_RenderTexture(renderer_, texture_, nullptr, nullptr);
            SDL_RenderPresent(renderer_);
            SDL_Delay(16); //60Hz
        }
    }

private:
    int width_, height_;
    SDL_Window*   window_   = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture*  texture_  = nullptr;
};