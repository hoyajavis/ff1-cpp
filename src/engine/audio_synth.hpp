#ifndef AUDIO_SYNTH_HPP
#define AUDIO_SYNTH_HPP

#include <vector>
#include <array>
#include <cstdint>
#include <mutex>
#include <atomic>
#include "audio_engine.hpp"

namespace ff1 {

struct PulseChannel {
    bool enabled = false;
    uint8_t duty = 1; // 0=12.5%, 1=25%, 2=50%, 3=75%
    float frequency = 440.0f;
    float volume = 0.0f;
    float phase = 0.0f;
    uint32_t phase_accum = 0;
    uint32_t phase_step = 0;
    bool gate = false;
};

struct TriangleChannel {
    bool enabled = false;
    float frequency = 220.0f;
    float volume = 0.0f;
    float phase = 0.0f;
    uint32_t phase_accum = 0;
    uint32_t phase_step = 0;
    bool gate = false;
};

struct NoiseChannel {
    bool enabled = false;
    float volume = 0.0f;
    uint16_t lfsr = 0x0001;
    float frequency = 1000.0f;
    float phase = 0.0f;
    uint32_t phase_accum = 0;
    uint32_t phase_step = 0;
    float decay = 0.01f;
    bool periodic_mode = false; // Mode 1 ($400E bit 7): 93-step short sequence
};

struct MusicChannelState {
    size_t pc = 0;
    int octave = 2;
    int tempo_table = 0; // 0..5 (from F9..FE)
    int length_counter = 0;
    uint8_t current_note = 0xFF;
    bool is_rest = false;
    bool active = false;
    int loop_counter = 0;
    size_t loop_dest = 0;
    uint8_t env_pattern = 0;
    uint8_t env_rate = 0x80;
    uint8_t env_pos = 0;
    uint8_t env_fraction = 0;
    float output_vol = 0.0f;
};

enum class VehicleAmbientType : uint8_t {
    NONE = 0,
    SHIP_WAVES = 1,
    AIRSHIP_PROPELLER = 2
};

struct SFXNoiseStep {
    uint8_t noise_period_idx = 0; // 0..15 ($400E lookup)
    uint8_t volume_raw = 0;       // 0..15 ($400C lookup)
    uint8_t frame_count = 0;      // duration of this step in frames
    bool periodic_mode = false;   // bit 7 ($400E) periodic mode flag
};

class AudioSynth {
public:
    AudioSynth();
    ~AudioSynth() = default;

    void set_score_data(const std::vector<uint8_t>& score_data);
    void play_track(uint8_t track_id);
    void stop_track();
    bool is_track_playing() const {
        return track_playing_.load(std::memory_order_relaxed);
    }
    void trigger_sfx(SoundEffect sfx, float pan = 0.0f);
    void set_vehicle_ambient(VehicleAmbientType type) {
        vehicle_ambient_.store(type, std::memory_order_relaxed);
    }
    VehicleAmbientType get_vehicle_ambient() const {
        return vehicle_ambient_.load(std::memory_order_relaxed);
    }

    void set_channel_stealing(bool enable) {
        authentic_channel_stealing_.store(enable, std::memory_order_relaxed);
    }
    bool is_channel_stealing_enabled() const {
        return authentic_channel_stealing_.load(std::memory_order_relaxed);
    }

    void start_bgm_fade_out(int frames);
    void start_bgm_fade_in(int frames);
    bool is_bgm_fading() const;
    float get_bgm_fade_multiplier() const;

    void generate_samples(
        int16_t* buffer,
        int num_frames,
        float master_vol,
        float bgm_vol,
        float sfx_vol,
        AudioMode mode
    );

    // Real-Time Oscilloscope / Audio Telemetry (256 rolling samples)
    void get_oscilloscope_samples(float* out_buffer, size_t count) const;

private:
    static constexpr int SAMPLE_RATE = 44100;
    static constexpr float CPU_CLOCK = 1789773.0f;
    static constexpr int SAMPLES_PER_FRAME = 735; // 44100 / 60 Hz NTSC

    mutable std::recursive_mutex mutex_;
    std::vector<uint8_t> score_data_;
    uint8_t current_track_id_ = 0;
    std::atomic<bool> track_playing_{false};
    std::atomic<bool> authentic_channel_stealing_{false};
    std::atomic<VehicleAmbientType> vehicle_ambient_{VehicleAmbientType::NONE};
    int vehicle_ambient_frame_ = 0;

    // Dynamic BGM Fading (US-8.x)
    float bgm_fade_multiplier_ = 1.0f;
    float bgm_fade_step_ = 0.0f;
    int bgm_fade_frames_remaining_ = 0;
    bool bgm_fading_out_ = false;

    // Music score timing & channels
    int tick_counter_ = 0;
    std::array<MusicChannelState, 3> music_chans_; // 0=SQ1, 1=SQ2, 2=TRI

    // APU Hardware Channels
    PulseChannel sq1_;
    PulseChannel sq2_;
    TriangleChannel tri_;
    NoiseChannel noise_;

    // NES 2A03 APU Hardware Sweep Unit & SFX State
    struct APUSweepUnit {
        bool enabled = false;
        uint8_t period = 0;       // Divider period (0..7 -> period+1 frames/clocks)
        bool negate = false;      // false = sweep up (decrease timer), true = sweep down (increase timer)
        uint8_t shift = 0;        // Shift amount (0..7)
        uint8_t divider = 0;      // Current divider counter
        bool reload = false;      // Reload flag
        bool mute = false;        // Mute flag when timer < 8 or target > 0x7FF
        uint8_t channel_idx = 1;  // 0 = Pulse 1 (1's complement), 1 = Pulse 2 (2's complement)
    };

    struct SFXState {
        SoundEffect effect = SoundEffect::CURSOR_MOVE;
        bool active = false;
        int frame_counter = 0;
        int duration_frames = 0;

        // NES 2A03 APU Hardware Registers
        uint8_t r4004 = 0;        // Duty (bits 7..6), Const Vol (bit 4), Volume (bits 3..0)
        uint8_t r4005 = 0;        // Sweep: E PPP N SSS
        uint16_t timer_period = 0;// 11-bit timer period ($4006 low 8 bits, $4007 high 3 bits)
        APUSweepUnit sweep;

        // Noise Channel Registers & Multi-Stage Sequence
        uint8_t r400C = 0;        // Noise Vol/Decay
        uint8_t r400E = 0;        // Noise Frequency index (0..15)
        float noise_vol = 0.0f;
        float noise_decay = 0.0f;

        static constexpr size_t MAX_NOISE_STEPS = 8;
        std::array<SFXNoiseStep, MAX_NOISE_STEPS> noise_steps{};
        size_t noise_step_count = 0;
        size_t current_step_idx = 0;
        int step_frame_counter = 0;

        // Enhanced VRC6 Sub-Tone & Panning
        float saw_freq = 0.0f;
        float saw_vol = 0.0f;
        float saw_decay = 0.0f;
        float saw_phase = 0.0f;
        uint32_t saw_phase_accum = 0;
        uint32_t saw_phase_step = 0;
        float pan = 0.0f;
    };

    SFXState sfx_state_;
    PulseChannel sfx_pulse_;
    NoiseChannel sfx_noise_;
    float sfx_lpf_l_ = 0.0f;
    float sfx_lpf_r_ = 0.0f;

    // NES 3-Stage Master Analog Output Filter Chain
    // Stage 1: High-Pass (~90 Hz) DC Blocker
    float hpf1_x_prev_l_ = 0.0f;
    float hpf1_x_prev_r_ = 0.0f;
    float hpf1_y_prev_l_ = 0.0f;
    float hpf1_y_prev_r_ = 0.0f;

    // Stage 2: High-Pass (~440 Hz) Subsonic Bass Cleanup
    float hpf2_x_prev_l_ = 0.0f;
    float hpf2_x_prev_r_ = 0.0f;
    float hpf2_y_prev_l_ = 0.0f;
    float hpf2_y_prev_r_ = 0.0f;

    // Stage 3: Low-Pass (~14 kHz) Anti-Aliasing Reconstruction
    float lpf_y_prev_l_ = 0.0f;
    float lpf_y_prev_r_ = 0.0f;

    // Real-Time Oscilloscope Telemetry Ring Buffer
    static constexpr size_t OSCILLOSCOPE_BUFFER_SIZE = 256;
    mutable std::array<float, OSCILLOSCOPE_BUFFER_SIZE> osc_buffer_{};
    mutable size_t osc_head_ = 0;

    void update_music_frame();
    void update_sfx_frame(AudioMode mode);
    void process_score_channel(int chan_idx);
    float get_channel_freq(uint8_t note, int octave, bool is_triangle);
    void apply_apu_sweep_clock();
    static float timer_to_frequency(uint16_t timer_period);
    static uint32_t frequency_to_phase_step(float frequency);
};

} // namespace ff1

#endif // AUDIO_SYNTH_HPP
