#ifndef SYSTEM_HPP
#define SYSTEM_HPP

#include <SDL.h>
#include <cstdint>
#include <memory>
#include <vector>
#include "crt_pipeline.hpp"

namespace ff1 {

class InputManager;

struct SDLWindowDeleter {
    void operator()(SDL_Window* w) const {
        if (w) SDL_DestroyWindow(w);
    }
};

struct SDLRendererDeleter {
    void operator()(SDL_Renderer* r) const {
        if (r) SDL_DestroyRenderer(r);
    }
};

struct SDLTextureDeleter {
    void operator()(SDL_Texture* t) const {
        if (t) SDL_DestroyTexture(t);
    }
};

class System {
public:
    explicit System(int width = 480, int height = 270, int scale = 3);
    ~System();

    // Non-copyable, non-movable resource owner
    System(const System&) = delete;
    System& operator=(const System&) = delete;
    System(System&&) = delete;
    System& operator=(System&&) = delete;

    bool init(const char* title = "Final Fantasy I (NES Port in C++)");
    void shutdown();

    void update_texture(
        const uint32_t* pixel_buffer,
        CRTPreset crt_preset,
        const CRTParams& params
    );
    void update_texture(const uint32_t* pixel_buffer, bool enable_crt_shader = false);
    void render_present();

    static void apply_crt_post_process(const uint32_t* src, uint32_t* dst, int width, int height);

    bool poll_events(InputManager* input = nullptr);
    bool is_key_pressed(SDL_Scancode code) const;

    int get_width() const { return width_; }
    int get_height() const { return height_; }
    int get_scale() const { return scale_; }

private:
    int width_ = 480;
    int height_ = 270;
    int scale_ = 3;
    std::vector<uint32_t> post_buffer_;
    std::unique_ptr<SDL_Window, SDLWindowDeleter> window_;
    std::unique_ptr<SDL_Renderer, SDLRendererDeleter> renderer_;
    std::unique_ptr<SDL_Texture, SDLTextureDeleter> texture_;
    bool sdl_initialized_ = false;
    bool running_ = true;
};

} // namespace ff1

#endif // SYSTEM_HPP
