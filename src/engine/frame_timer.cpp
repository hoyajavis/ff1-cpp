#include "frame_timer.hpp"
#include <thread>
#include <algorithm>

namespace ff1 {

FrameTimer::FrameTimer(double target_fps) {
    set_target_fps(target_fps);
    frame_start_time_ = std::chrono::steady_clock::now();
    last_fps_update_time_ = frame_start_time_;
}

void FrameTimer::set_target_fps(double fps) {
    if (fps <= 0.0) fps = 60.0;
    double micros = 1000000.0 / fps;
    target_frame_duration_ = std::chrono::microseconds(static_cast<int64_t>(micros));
}

void FrameTimer::begin_frame() {
    auto now = std::chrono::steady_clock::now();
    std::chrono::duration<float> elapsed = now - frame_start_time_;
    delta_time_ = std::min(elapsed.count(), 0.1f); // Clamp to prevent physics explosions
    frame_start_time_ = now;
    ++frame_count_;
    ++fps_frames_;

    // Update FPS counter once per second
    std::chrono::duration<float> fps_elapsed = now - last_fps_update_time_;
    if (fps_elapsed.count() >= 1.0f) {
        current_fps_ = static_cast<float>(fps_frames_) / fps_elapsed.count();
        fps_frames_ = 0;
        last_fps_update_time_ = now;
    }
}

void FrameTimer::sleep_until_next_frame() {
    int64_t scaled_micros = static_cast<int64_t>(static_cast<float>(target_frame_duration_.count()) / speed_multiplier_);
    auto scaled_duration = std::chrono::microseconds(scaled_micros);
    auto frame_end = frame_start_time_ + scaled_duration;
    auto now = std::chrono::steady_clock::now();

    if (now < frame_end) {
        auto remaining = std::chrono::duration_cast<std::chrono::microseconds>(frame_end - now);
        // Sleep for bulk of remaining time if > 2ms to avoid oversleeping
        if (remaining.count() > 2000) {
            std::this_thread::sleep_for(remaining - std::chrono::microseconds(1000));
        }
        // Busy wait for the final microsecond-accurate edge
        while (std::chrono::steady_clock::now() < frame_end) {
            std::this_thread::yield();
        }
    }
}

} // namespace ff1
