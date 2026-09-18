#include "transition_engine.hpp"
#include "ui_renderer.hpp"
#include <algorithm>
#include <cmath>

namespace ff1 {

void TransitionEngine::start_battle_wipe(int total_frames) {
    type_ = TransitionType::BATTLE_WIPE;
    progress_frame_ = 0;
    total_frames_ = std::max(1, total_frames);
}

void TransitionEngine::start_map_fade_out(int total_frames) {
    type_ = TransitionType::MAP_FADE_OUT;
    progress_frame_ = 0;
    total_frames_ = std::max(1, total_frames);
}

void TransitionEngine::start_map_fade_in(int total_frames) {
    type_ = TransitionType::MAP_FADE_IN;
    progress_frame_ = 0;
    total_frames_ = std::max(1, total_frames);
}

void TransitionEngine::cancel() {
    type_ = TransitionType::NONE;
    progress_frame_ = 0;
    total_frames_ = 0;
}

void TransitionEngine::update() {
    if (type_ == TransitionType::NONE) return;

    progress_frame_++;
    if (progress_frame_ >= total_frames_) {
        // Complete transition
        type_ = TransitionType::NONE;
        progress_frame_ = 0;
        total_frames_ = 0;
    }
}

float TransitionEngine::get_progress_ratio() const {
    if (total_frames_ <= 0) return 1.0f;
    return std::clamp(static_cast<float>(progress_frame_) / static_cast<float>(total_frames_), 0.0f, 1.0f);
}

void TransitionEngine::render(uint32_t* buffer, int width, int height) {
    if (!buffer || width <= 0 || height <= 0) return;
    PixelSurface surface(buffer, static_cast<size_t>(width * height), width, height, width, 0, 0);
    render(surface);
}

void TransitionEngine::render(PixelSurface surface) {
    if (type_ == TransitionType::NONE) return;

    int w = surface.width;
    int h = surface.height;
    float ratio = get_progress_ratio();

    if (type_ == TransitionType::BATTLE_WIPE) {
        int wipe_rows = static_cast<int>((h / 2.0f) * ratio);
        // Top curtain wipe
        if (wipe_rows > 0) {
            UIRenderer::draw_rect(surface, 0, 0, w, wipe_rows, 0xFF000000);
        }
        // Bottom curtain wipe
        if (wipe_rows > 0) {
            int bottom_y = h - wipe_rows;
            UIRenderer::draw_rect(surface, 0, bottom_y, w, wipe_rows, 0xFF000000);
        }
    } else if (type_ == TransitionType::MAP_FADE_OUT || type_ == TransitionType::MAP_FADE_IN) {
        int step = (type_ == TransitionType::MAP_FADE_OUT) 
            ? std::min(3, static_cast<int>(ratio * 4.0f))
            : std::max(0, 3 - static_cast<int>(ratio * 4.0f));

        float scale = 1.0f;
        if (step == 1) scale = 0.66f;
        else if (step == 2) scale = 0.33f;
        else if (step == 3) scale = 0.0f;

        if (scale < 0.99f) {
            if (scale <= 0.01f) {
                UIRenderer::draw_rect(surface, 0, 0, w, h, 0xFF000000);
            } else {
                for (int y = 0; y < h; ++y) {
                    for (int x = 0; x < w; ++x) {
                        uint32_t col = surface.get_pixel(x, y);
                        uint8_t a = (col >> 24) & 0xFF;
                        uint8_t r = static_cast<uint8_t>(((col >> 16) & 0xFF) * scale);
                        uint8_t g = static_cast<uint8_t>(((col >> 8) & 0xFF) * scale);
                        uint8_t b = static_cast<uint8_t>((col & 0xFF) * scale);
                        surface.set_pixel(x, y, (a << 24) | (r << 16) | (g << 8) | b);
                    }
                }
            }
        }
    }
}

} // namespace ff1
