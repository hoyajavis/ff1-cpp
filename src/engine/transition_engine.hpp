#ifndef TRANSITION_ENGINE_HPP
#define TRANSITION_ENGINE_HPP

#include "ui/pixel_surface.hpp"
#include <cstdint>

namespace ff1 {

enum class TransitionType {
    NONE,
    BATTLE_WIPE,
    MAP_FADE_OUT,
    MAP_FADE_IN
};

class TransitionEngine {
public:
    TransitionEngine() = default;
    ~TransitionEngine() = default;

    void start_battle_wipe(int total_frames = 24);
    void start_map_fade_out(int total_frames = 12);
    void start_map_fade_in(int total_frames = 12);
    void cancel();

    void update();

    bool is_active() const { return type_ != TransitionType::NONE; }
    TransitionType get_type() const { return type_; }
    int get_frame() const { return progress_frame_; }
    int get_total_frames() const { return total_frames_; }
    float get_progress_ratio() const;

    void render(uint32_t* buffer, int width, int height);
    void render(PixelSurface surface);

private:
    TransitionType type_ = TransitionType::NONE;
    int progress_frame_ = 0;
    int total_frames_ = 0;
};

} // namespace ff1

#endif // TRANSITION_ENGINE_HPP
