#include "system.hpp"
#include "input_manager.hpp"
#include <iostream>

namespace ff1 {

System::System(int width, int height, int scale)
    : width_(width), height_(height), scale_(scale) {}

System::~System() {
    shutdown();
}

bool System::init(const char* title) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) < 0) {
        std::cerr << "SDL_Init error: " << SDL_GetError() << std::endl;
        return false;
    }
    sdl_initialized_ = true;

    int win_w = width_ * scale_;
    int win_h = height_ * scale_;

    SDL_Window* raw_window = SDL_CreateWindow(
        title,
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        win_w,
        win_h,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
    );

    if (!raw_window) {
        std::cerr << "SDL_CreateWindow error: " << SDL_GetError() << std::endl;
        return false;
    }
    window_.reset(raw_window);

    SDL_Renderer* raw_renderer = SDL_CreateRenderer(window_.get(), -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!raw_renderer) {
        raw_renderer = SDL_CreateRenderer(window_.get(), -1, SDL_RENDERER_SOFTWARE);
    }
    if (!raw_renderer) {
        std::cerr << "SDL_CreateRenderer error: " << SDL_GetError() << std::endl;
        return false;
    }
    renderer_.reset(raw_renderer);

    SDL_Texture* raw_texture = SDL_CreateTexture(
        renderer_.get(),
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        width_,
        height_
    );
    if (!raw_texture) {
        std::cerr << "SDL_CreateTexture error: " << SDL_GetError() << std::endl;
        return false;
    }
    texture_.reset(raw_texture);

    return true;
}

void System::shutdown() {
    texture_.reset();
    renderer_.reset();
    window_.reset();
    if (sdl_initialized_) {
        SDL_Quit();
        sdl_initialized_ = false;
    }
}

void System::apply_crt_post_process(const uint32_t* src, uint32_t* dst, int w, int h) {
    if (!src || !dst || w <= 0 || h <= 0) return;
    CRTParams params = CRTPipeline::get_preset_params(CRTPreset::AUTHENTIC_CRT);
    CRTPipeline::process_frame(src, dst, w, h, CRTPreset::AUTHENTIC_CRT, params);
}

void System::update_texture(
    const uint32_t* pixel_buffer,
    CRTPreset crt_preset,
    const CRTParams& params
) {
    if (!texture_ || !pixel_buffer) return;

    if (crt_preset != CRTPreset::CRISP_PIXELS_OFF) {
        if (post_buffer_.size() != static_cast<size_t>(width_ * height_)) {
            post_buffer_.resize(static_cast<size_t>(width_ * height_));
        }
        CRTPipeline::process_frame(pixel_buffer, post_buffer_.data(), width_, height_, crt_preset, params);
        SDL_UpdateTexture(texture_.get(), nullptr, post_buffer_.data(), width_ * sizeof(uint32_t));
    } else {
        SDL_UpdateTexture(texture_.get(), nullptr, pixel_buffer, width_ * sizeof(uint32_t));
    }
}

void System::update_texture(const uint32_t* pixel_buffer, bool enable_crt_shader) {
    CRTPreset preset = enable_crt_shader ? CRTPreset::AUTHENTIC_CRT : CRTPreset::CRISP_PIXELS_OFF;
    CRTParams params = CRTPipeline::get_preset_params(preset);
    update_texture(pixel_buffer, preset, params);
}

void System::render_present() {
    if (renderer_ && texture_) {
        SDL_RenderClear(renderer_.get());
        SDL_RenderCopy(renderer_.get(), texture_.get(), nullptr, nullptr);
        SDL_RenderPresent(renderer_.get());
    }
}

bool System::poll_events(InputManager* input) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            running_ = false;
        }
        if (input) {
            input->handle_event(event);
        }
    }
    return running_;
}

bool System::is_key_pressed(SDL_Scancode code) const {
    const uint8_t* state = SDL_GetKeyboardState(nullptr);
    return state[code] != 0;
}

} // namespace ff1
