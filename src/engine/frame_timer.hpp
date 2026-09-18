#ifndef FRAME_TIMER_HPP
#define FRAME_TIMER_HPP

#include <chrono>
#include <cstdint>

namespace ff1 {

class FrameTimer {
public:
    // Default to authentic NES 60.0988 Hz (~16639.29 microseconds per frame)
    explicit FrameTimer(double target_fps = 60.0988);

    // Call at the start of each frame
    void begin_frame();

    // Call at the end of each frame to maintain steady frame rate
    void sleep_until_next_frame();

    // Elapsed delta time in seconds for the last frame (clamped to max 0.1s)
    float get_delta_time() const { return delta_time_; }

    // Total frames elapsed since timer start
    uint64_t get_frame_count() const { return frame_count_; }

    // Current measured FPS
    float get_fps() const { return current_fps_; }

    // Target FPS setter
    void set_target_fps(double fps);

    // Fast-Forward speed multiplier (e.g. 2.0x, 4.0x)
    void set_speed_multiplier(float multiplier) { speed_multiplier_ = (multiplier > 0.0f) ? multiplier : 1.0f; }
    float get_speed_multiplier() const { return speed_multiplier_; }

private:
    std::chrono::steady_clock::time_point frame_start_time_;
    std::chrono::steady_clock::time_point last_fps_update_time_;
    std::chrono::microseconds target_frame_duration_{16639};
    float speed_multiplier_ = 1.0f;

    float delta_time_ = 0.0166f;
    uint64_t frame_count_ = 0;
    uint32_t fps_frames_ = 0;
    float current_fps_ = 60.0f;
};

} // namespace ff1

#endif // FRAME_TIMER_HPP
