#include "audio_synth.hpp"
#include <cmath>
#include <algorithm>
#include <iostream>

namespace ff1 {

namespace {

// Authentic NES Final Fantasy 1 APU Note Period Table (4 Octaves x 12 Notes)
// From Bank 0D [$B2F9]
constexpr uint16_t LUT_NOTE_FREQS[4][12] = {
    // C      C#     D      D#     E      F      F#     G      G#     A      A#     B
    {0x0357, 0x0327, 0x02FA, 0x02CF, 0x02A7, 0x0281, 0x025D, 0x023B, 0x021B, 0x01FC, 0x01E0, 0x01C5}, // Octave 0
    {0x01AB, 0x0193, 0x017D, 0x0167, 0x0153, 0x0140, 0x012E, 0x011D, 0x010D, 0x00FE, 0x00F0, 0x00E2}, // Octave 1
    {0x00D6, 0x00CA, 0x00BE, 0x00B4, 0x00AA, 0x00A0, 0x0097, 0x008F, 0x0087, 0x007F, 0x0078, 0x0071}, // Octave 2
    {0x006B, 0x0065, 0x005F, 0x005A, 0x0055, 0x0050, 0x004C, 0x0047, 0x0043, 0x0040, 0x003C, 0x0039}  // Octave 3
};

// Authentic Note/Rest Durations in 60 Hz Frames for Tempos $F9..$FE
// From Bank 0D [$B359]
constexpr uint8_t LUT_NOTE_LENGTHS[6][16] = {
    // Tempo 0 ($F9)
    {0xC0, 0x60, 0x30, 0x18, 0x0C, 0x90, 0x48, 0x24, 0xC0, 0x60, 0x30, 0x18, 0x0C, 0x90, 0x48, 0x24},
    // Tempo 1 ($FA)
    {0x78, 0x3C, 0x1E, 0x0F, 0x07, 0x5A, 0x28, 0x14, 0x78, 0x3C, 0x1E, 0x0F, 0x07, 0x5A, 0x28, 0x14},
    // Tempo 2 ($FB)
    {0x90, 0x60, 0x48, 0x30, 0x24, 0x18, 0x12, 0x0C, 0x09, 0x06, 0x03, 0x03, 0x04, 0x10, 0x08, 0x08},
    // Tempo 3 ($FC)
    {0x78, 0x50, 0x3C, 0x28, 0x1E, 0x14, 0x0F, 0x0A, 0x07, 0x05, 0x03, 0x02, 0x0E, 0x0D, 0x07, 0x06},
    // Tempo 4 ($FD)
    {0x6C, 0x48, 0x36, 0x24, 0x1B, 0x12, 0x0E, 0x09, 0x07, 0x04, 0x03, 0x03, 0x0E, 0x60, 0x40, 0x30},
    // Tempo 5 ($FE)
    {0x60, 0x40, 0x30, 0x20, 0x18, 0x10, 0x0C, 0x08, 0x06, 0x04, 0x02, 0x02, 0x0B, 0x0A, 0x06, 0x05}
};

// Envelope Speeds (Fixed Point 3-bit fraction)
// From Bank 0D [$B3B9]
constexpr uint8_t LUT_ENV_SPEEDS[16] = {
    0x80, 0x60, 0x40, 0x30, 0x20, 0x18, 0x10, 0x0C, 0x08, 0x06, 0x04, 0x03, 0x02, 0x01, 0x00, 0x00
};

// 16 Envelope Patterns (32 steps each, volume 0..15)
// From Bank 0D [$B3C9]
constexpr uint8_t LUT_ENV_PATTERNS[16][32] = {
    // $E0: gradual decay from F
    {0x0F,0x0F,0x0E,0x0E,0x0D,0x0D,0x0C,0x0C,0x0B,0x0B,0x0A,0x0A,0x09,0x09,0x08,0x08,
     0x07,0x07,0x06,0x06,0x05,0x05,0x04,0x04,0x03,0x03,0x02,0x02,0x01,0x01,0x00,0x00},
    // $E1: gradual decay from C
    {0x0C,0x0C,0x0C,0x0B,0x0B,0x0B,0x0A,0x0A,0x0A,0x09,0x09,0x09,0x08,0x08,0x08,0x07,
     0x07,0x06,0x06,0x06,0x05,0x05,0x04,0x04,0x03,0x03,0x02,0x02,0x01,0x01,0x00,0x00},
    // $E2: gradual decay from 8
    {0x08,0x08,0x08,0x08,0x07,0x07,0x07,0x07,0x06,0x06,0x06,0x06,0x05,0x05,0x05,0x05,
     0x04,0x04,0x04,0x04,0x03,0x03,0x03,0x03,0x02,0x02,0x02,0x02,0x01,0x01,0x00,0x00},
    // $E3: gradual decay from 4
    {0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x03,
     0x03,0x03,0x03,0x03,0x03,0x03,0x03,0x02,0x02,0x02,0x02,0x02,0x02,0x00,0x00,0x00},
    // $E4: fade F->8->F
    {0x0F,0x0F,0x0E,0x0E,0x0D,0x0D,0x0C,0x0C,0x0B,0x0B,0x0A,0x0A,0x09,0x09,0x08,0x08,
     0x08,0x08,0x09,0x09,0x0A,0x0A,0x0B,0x0B,0x0C,0x0C,0x0D,0x0D,0x0E,0x0E,0x0F,0x0F},
    // $E5: fade C->4->B
    {0x0C,0x0C,0x0B,0x0B,0x0A,0x0A,0x09,0x09,0x08,0x08,0x07,0x07,0x06,0x06,0x05,0x05,
     0x04,0x04,0x05,0x05,0x06,0x06,0x07,0x07,0x08,0x08,0x09,0x09,0x0A,0x0A,0x0B,0x0B},
    // $E6: fade 8->1->8
    {0x08,0x08,0x07,0x07,0x06,0x06,0x05,0x05,0x04,0x04,0x03,0x03,0x02,0x02,0x01,0x01,
     0x01,0x01,0x02,0x02,0x03,0x03,0x04,0x04,0x05,0x05,0x06,0x06,0x07,0x07,0x08,0x08},
    // $E7: hold, then decay from F
    {0x0F,0x0F,0x0F,0x0F,0x0F,0x0F,0x0F,0x0F,0x0E,0x0E,0x0C,0x0C,0x0B,0x0B,0x0A,0x0A,
     0x09,0x09,0x08,0x08,0x07,0x07,0x06,0x06,0x05,0x05,0x04,0x04,0x04,0x03,0x03,0x03},
    // $E8: hold, then decay from C
    {0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0C,0x0B,0x0B,0x0A,0x0A,0x09,0x09,0x08,0x08,
     0x06,0x06,0x05,0x05,0x04,0x04,0x04,0x03,0x03,0x03,0x02,0x02,0x02,0x02,0x02,0x02},
    // $E9: hold, then decay from 4
    {0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x03,0x03,0x03,0x03,0x03,0x03,0x03,
     0x03,0x03,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x01,0x01,0x01,0x01,0x01,0x01},
    // $EA: fade 8->F->8
    {0x08,0x08,0x09,0x09,0x0A,0x0A,0x0B,0x0B,0x0C,0x0C,0x0D,0x0D,0x0E,0x0E,0x0F,0x0F,
     0x0F,0x0F,0x0E,0x0E,0x0D,0x0D,0x0C,0x0C,0x0B,0x0B,0x0A,0x0A,0x09,0x09,0x08,0x08},
    // $EB: fade 4->C->4
    {0x04,0x04,0x05,0x05,0x06,0x06,0x07,0x07,0x08,0x08,0x09,0x09,0x0A,0x0A,0x0B,0x0B,
     0x0C,0x0B,0x0A,0x0A,0x09,0x09,0x08,0x08,0x07,0x07,0x06,0x06,0x05,0x05,0x04,0x04},
    // $EC: decay from F with tremolo
    {0x0F,0x0E,0x0D,0x0C,0x0B,0x0A,0x09,0x08,0x09,0x0A,0x0B,0x0C,0x0B,0x0A,0x09,0x08,
     0x07,0x06,0x05,0x04,0x05,0x06,0x07,0x08,0x07,0x06,0x05,0x04,0x03,0x02,0x01,0x00},
    // $ED: decay from C with tremolo
    {0x0C,0x0C,0x0B,0x0B,0x0A,0x0A,0x09,0x08,0x09,0x0A,0x0B,0x0C,0x0B,0x0A,0x09,0x08,
     0x07,0x06,0x05,0x04,0x05,0x06,0x07,0x08,0x07,0x06,0x05,0x04,0x03,0x02,0x01,0x00},
    // $EE: fade C->4->B with tremolo
    {0x0C,0x0B,0x0A,0x09,0x08,0x07,0x06,0x05,0x04,0x05,0x06,0x07,0x08,0x07,0x06,0x05,
     0x04,0x05,0x06,0x07,0x08,0x07,0x06,0x05,0x04,0x05,0x06,0x07,0x08,0x09,0x0A,0x0B},
    // $EF: fade in then out with tremolo
    {0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0A,0x0B,0x0C,0x0B,0x0A,0x09,0x08,
     0x07,0x06,0x05,0x04,0x05,0x06,0x07,0x08,0x09,0x08,0x07,0x06,0x05,0x04,0x03,0x01}
};

// Duty cycle patterns (8 steps)
constexpr int DUTY_TABLE[4][8] = {
    {0, 1, 0, 0, 0, 0, 0, 0}, // 12.5%
    {0, 1, 1, 0, 0, 0, 0, 0}, // 25%
    {0, 1, 1, 1, 1, 0, 0, 0}, // 50%
    {1, 0, 0, 1, 1, 1, 1, 1}  // 75%
};

// 32-step Triangle Waveform
constexpr float TRIANGLE_TABLE[32] = {
    -1.0f, -0.867f, -0.733f, -0.600f, -0.467f, -0.333f, -0.200f, -0.067f,
     0.067f,  0.200f,  0.333f,  0.467f,  0.600f,  0.733f,  0.867f,  1.0f,
     1.0f,   0.867f,  0.733f,  0.600f,  0.467f,  0.333f,  0.200f,  0.067f,
    -0.067f, -0.200f, -0.333f, -0.467f, -0.600f, -0.733f, -0.867f, -1.0f
};

// Precomputed Authentic 2A03 Non-linear Resistor DAC Curves
struct APUDACLUT {
    float pulse[31];
    float tnd[16][16]; // tri 0..15, noise 0..15

    constexpr APUDACLUT() : pulse{}, tnd{} {
        // Pulse DAC
        for (int i = 0; i < 31; ++i) {
            if (i == 0) {
                pulse[i] = 0.0f;
            } else {
                pulse[i] = 95.88f / ((8128.0f / static_cast<float>(i)) + 100.0f);
            }
        }
        // TND (Triangle + Noise + DMC) DAC
        for (int t = 0; t < 16; ++t) {
            for (int n = 0; n < 16; ++n) {
                if (t == 0 && n == 0) {
                    tnd[t][n] = 0.0f;
                } else {
                    float val = (static_cast<float>(t) / 8227.0f) + (static_cast<float>(n) / 12241.0f);
                    tnd[t][n] = 159.79f / ((1.0f / val) + 100.0f);
                }
            }
        }
    }
};

constexpr APUDACLUT DAC_TABLE{};

} // namespace

AudioSynth::AudioSynth() {
    sq1_.duty = 1; // 25% (NES standard for SQ1)
    sq2_.duty = 0; // 12.5% (NES standard for SQ2 in FF1)
    tri_.enabled = true;
    noise_.enabled = true;
}

void AudioSynth::set_score_data(const std::vector<uint8_t>& score_data) {
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    score_data_ = score_data;
}

uint32_t AudioSynth::frequency_to_phase_step(float frequency) {
    if (frequency <= 0.0f) return 0;
    // 2^32 / 44100 = 97391.54866213152
    double step = static_cast<double>(frequency) * (4294967296.0 / static_cast<double>(SAMPLE_RATE));
    if (step >= 4294967295.0) return 4294967295U;
    return static_cast<uint32_t>(step);
}

void AudioSynth::get_oscilloscope_samples(float* out_buffer, size_t count) const {
    if (!out_buffer || count == 0) return;
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    size_t copy_count = std::min(count, OSCILLOSCOPE_BUFFER_SIZE);
    size_t start_idx = (osc_head_ + OSCILLOSCOPE_BUFFER_SIZE - copy_count) % OSCILLOSCOPE_BUFFER_SIZE;
    for (size_t i = 0; i < copy_count; ++i) {
        out_buffer[i] = osc_buffer_[(start_idx + i) % OSCILLOSCOPE_BUFFER_SIZE];
    }
}

float AudioSynth::get_channel_freq(uint8_t note, int octave, bool is_triangle) {
    if (note >= 12) return 0.0f;
    int oct = std::clamp(octave, 0, 3);
    uint16_t timer_val = LUT_NOTE_FREQS[oct][note];
    if (timer_val == 0) return 0.0f;

    // CPU_CLOCK = 1.789773 MHz
    // Pulse: f = CPU_CLOCK / (16 * (t + 1))
    // Triangle: f = CPU_CLOCK / (32 * (t + 1))
    float divisor = is_triangle ? 32.0f : 16.0f;
    return CPU_CLOCK / (divisor * (static_cast<float>(timer_val) + 1.0f));
}

void AudioSynth::play_track(uint8_t track_id) {
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    if (track_id == 0 || score_data_.empty()) {
        stop_track();
        return;
    }

    current_track_id_ = track_id;
    track_playing_ = true;
    tick_counter_ = 0;

    // Silence channels immediately to cleanly eliminate any lingering previous song
    sq1_.gate = false;
    sq1_.volume = 0.0f;
    sq1_.phase = 0.0f;
    sq1_.phase_accum = 0;
    sq1_.phase_step = 0;

    sq2_.gate = false;
    sq2_.volume = 0.0f;
    sq2_.phase = 0.0f;
    sq2_.phase_accum = 0;
    sq2_.phase_step = 0;

    tri_.gate = false;
    tri_.volume = 0.0f;
    tri_.phase = 0.0f;
    tri_.phase_accum = 0;
    tri_.phase_step = 0;

    size_t song_entry = (static_cast<size_t>(track_id) - 1) * 8;
    if (song_entry + 6 > score_data_.size()) {
        track_playing_ = false;
        return;
    }

    // Reset fade state unless currently mid fade-in
    if (bgm_fade_frames_remaining_ == 0 || bgm_fading_out_) {
        bgm_fade_multiplier_ = 1.0f;
        bgm_fade_frames_remaining_ = 0;
        bgm_fading_out_ = false;
    }

    // Read pointers for SQ1, SQ2, TRI
    for (int c = 0; c < 3; ++c) {
        uint16_t ptr = score_data_[song_entry + c * 2] | (static_cast<uint16_t>(score_data_[song_entry + c * 2 + 1]) << 8);
        auto& ch = music_chans_[c];
        if (ptr >= 0x8000 && ptr - 0x8000 < score_data_.size()) {
            ch.pc = ptr - 0x8000;
            ch.octave = 2;
            ch.tempo_table = 0;
            ch.length_counter = 0;
            ch.is_rest = false;
            ch.active = true;
            ch.loop_counter = 0;
            ch.loop_dest = 0;
            ch.env_pattern = 0;
            ch.env_rate = 0x80;
            ch.env_pos = 0;
            ch.env_fraction = 0;
            ch.output_vol = 0.0f;
        } else {
            ch.pc = 0;
            ch.active = false;
        }
    }

    sq1_.enabled = true;
    sq2_.enabled = true;
    tri_.enabled = true;

    // Immediately prime all channels so they start synchronously on frame 0
    for (int c = 0; c < 3; ++c) {
        process_score_channel(c);
    }
}

void AudioSynth::stop_track() {
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    track_playing_.store(false, std::memory_order_relaxed);
    current_track_id_ = 0;
    sq1_.gate = false;
    sq1_.volume = 0.0f;
    sq1_.phase = 0.0f;
    sq1_.phase_accum = 0;
    sq1_.phase_step = 0;

    sq2_.gate = false;
    sq2_.volume = 0.0f;
    sq2_.phase = 0.0f;
    sq2_.phase_accum = 0;
    sq2_.phase_step = 0;

    tri_.gate = false;
    tri_.volume = 0.0f;
    tri_.phase = 0.0f;
    tri_.phase_accum = 0;
    tri_.phase_step = 0;

    for (auto& ch : music_chans_) {
        ch.active = false;
        ch.pc = 0;
    }
}

void AudioSynth::start_bgm_fade_out(int frames) {
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    if (!track_playing_ || frames <= 0) {
        stop_track();
        bgm_fade_multiplier_ = 0.0f;
        bgm_fade_frames_remaining_ = 0;
        return;
    }
    bgm_fade_frames_remaining_ = frames;
    bgm_fading_out_ = true;
    bgm_fade_step_ = (bgm_fade_multiplier_ > 0.0f ? bgm_fade_multiplier_ : 1.0f) / static_cast<float>(frames);
}

void AudioSynth::start_bgm_fade_in(int frames) {
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    if (frames <= 0) {
        bgm_fade_multiplier_ = 1.0f;
        bgm_fade_frames_remaining_ = 0;
        bgm_fading_out_ = false;
        return;
    }
    bgm_fade_multiplier_ = 0.0f;
    bgm_fade_frames_remaining_ = frames;
    bgm_fading_out_ = false;
    bgm_fade_step_ = 1.0f / static_cast<float>(frames);
}

bool AudioSynth::is_bgm_fading() const {
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    return bgm_fade_frames_remaining_ > 0;
}

float AudioSynth::get_bgm_fade_multiplier() const {
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    return bgm_fade_multiplier_;
}

// Authentic 16-entry NES APU Noise Timer Periods (from $400E lookup)
constexpr uint16_t NES_NOISE_PERIODS[16] = {
    4, 8, 16, 32, 64, 96, 128, 160, 202, 254, 380, 508, 762, 1016, 2034, 4068
};

float AudioSynth::timer_to_frequency(uint16_t timer_period) {
    if (timer_period < 8) return 0.0f;
    return CPU_CLOCK / (16.0f * static_cast<float>(timer_period + 1));
}

void AudioSynth::apply_apu_sweep_clock() {
    if (!sfx_state_.active || !sfx_state_.sweep.enabled) return;

    // Shift calculation on current timer period
    uint16_t delta = sfx_state_.timer_period >> sfx_state_.sweep.shift;
    uint16_t target = sfx_state_.timer_period;
    if (sfx_state_.sweep.negate) {
        target += delta;
    } else {
        // Sweep up (decrease timer):
        // Authentic NES Quirk: Pulse 1 uses 1's complement (target = timer - delta - 1),
        // Pulse 2 uses 2's complement (target = timer - delta).
        if (sfx_state_.sweep.channel_idx == 0) {
            if (target > delta) {
                target = target - delta - 1;
            } else {
                target = 0;
            }
        } else {
            if (target >= delta) {
                target -= delta;
            } else {
                target = 0;
            }
        }
    }

    // Check mute condition (timer < 8 or target > 0x7FF)
    sfx_state_.sweep.mute = (sfx_state_.timer_period < 8 || target > 0x7FF);
    if (sfx_state_.sweep.mute) {
        sfx_pulse_.volume = 0.0f;
    }

    if (sfx_state_.sweep.divider == 0) {
        sfx_state_.sweep.divider = sfx_state_.sweep.period;
        if (sfx_state_.sweep.enabled && sfx_state_.sweep.shift > 0 && !sfx_state_.sweep.mute) {
            sfx_state_.timer_period = target;
            sfx_pulse_.frequency = timer_to_frequency(sfx_state_.timer_period);
            sfx_pulse_.phase_step = frequency_to_phase_step(sfx_pulse_.frequency);
        }
    } else {
        sfx_state_.sweep.divider--;
    }
}

void AudioSynth::trigger_sfx(SoundEffect sfx, float pan) {
    std::lock_guard<std::recursive_mutex> lock(mutex_);

    // Check if this is a jingle (multi-channel authentic score track)
    if (sfx == SoundEffect::CHEST_JINGLE) {
        play_track(24); // Track 24 ($58) Treasure Chest Ditty
        return;
    } else if (sfx == SoundEffect::SAVE_JINGLE) {
        play_track(22); // Track 22 ($56) Save Game Jingle
        return;
    } else if (sfx == SoundEffect::HEAL_JINGLE) {
        play_track(23); // Track 23 ($57) HP / Status Recovery Jingle
        return;
    }

    sfx_state_.effect = sfx;
    sfx_state_.active = true;
    sfx_state_.frame_counter = 0;
    sfx_state_.duration_frames = 0;
    sfx_state_.pan = std::clamp(pan, -1.0f, 1.0f);

    // Clean baseline reset of APU registers & channel parameters
    sfx_state_.r4004 = 0;
    sfx_state_.r4005 = 0;
    sfx_state_.timer_period = 0;
    sfx_state_.sweep = APUSweepUnit{};

    sfx_state_.r400C = 0;
    sfx_state_.r400E = 0;
    sfx_state_.noise_vol = 0.0f;
    sfx_state_.noise_decay = 0.0f;
    sfx_state_.noise_step_count = 0;
    sfx_state_.current_step_idx = 0;
    sfx_state_.step_frame_counter = 0;

    sfx_state_.saw_freq = 0.0f;
    sfx_state_.saw_vol = 0.0f;
    sfx_state_.saw_decay = 0.0f;
    sfx_state_.saw_phase = 0.0f;
    sfx_state_.saw_phase_accum = 0;
    sfx_state_.saw_phase_step = 0;

    sfx_pulse_.enabled = true;
    sfx_pulse_.phase = 0.0f;
    sfx_pulse_.phase_accum = 0;
    sfx_pulse_.phase_step = 0;
    sfx_pulse_.volume = 0.0f;

    sfx_noise_.enabled = true;
    sfx_noise_.phase = 0.0f;
    sfx_noise_.phase_accum = 0;
    sfx_noise_.phase_step = 0;
    sfx_noise_.volume = 0.0f;

    switch (sfx) {
        case SoundEffect::CURSOR_MOVE:
            // Bank 0E [$AD9D :: 0x3ADAD] PlaySFX_MenuMove
            // $4004 = %01111010 (25% duty, vol 10/15)
            // $4005 = %10011011 (Sweep enable, speed 1, shift 3, negate 0 = sweep up)
            // $4006 = $20, $4007 = $10 -> Timer period T = $020 (32)
            // sq2_sfx = $10 (16 frames)
            sfx_state_.duration_frames = 16;
            sfx_state_.r4004 = 0x7A;
            sfx_state_.r4005 = 0x9B;
            sfx_state_.timer_period = 0x020;
            sfx_state_.saw_freq = 440.0f;
            sfx_state_.saw_vol = 0.06f;
            sfx_state_.saw_decay = 0.008f;
            break;

        case SoundEffect::SELECT:
            // Bank 0E [$AD84 :: 0x3AD94] PlaySFX_MenuSel
            // $4004 = %10111010 (50% duty, vol 10/15)
            // $4005 = %10111010 (Sweep enable, speed 3, shift 2, negate 0 = sweep up)
            // $4006 = $40, $4007 = $00 -> Timer period T = $040 (64)
            // sq2_sfx = $1F (31 frames)
            sfx_state_.duration_frames = 31;
            sfx_state_.r4004 = 0xBA;
            sfx_state_.r4005 = 0xBA;
            sfx_state_.timer_period = 0x040;
            sfx_state_.saw_freq = 330.0f;
            sfx_state_.saw_vol = 0.08f;
            sfx_state_.saw_decay = 0.006f;
            break;

        case SoundEffect::ERROR_BUZZ:
            // Bank 0F [$DB26 :: 0x3DB36] PlaySFX_Error
            // 16-frame staccato loop, 50% duty, rapid sweep %10001001, T = $040
            sfx_state_.duration_frames = 16;
            sfx_state_.r4004 = 0x8C;
            sfx_state_.r4005 = 0x89;
            sfx_state_.timer_period = 0x040;
            sfx_state_.saw_freq = 80.0f;
            sfx_state_.saw_vol = 0.10f;
            sfx_state_.saw_decay = 0.010f;
            break;

        case SoundEffect::DAMAGE_STEP:
            // Bank 0F [$C7FB :: 0x3C80B] MapPoisonDamage
            // $4004 = %00111010 (12.5% duty, vol 10/15)
            // $4005 = %10000001 (Sweep enable, speed 0, shift 1, negate 1 = sweep down)
            // $4006 = $60, $4007 = $60 -> Timer period T = $060 (96)
            // sq2_sfx = 6 frames
            sfx_state_.duration_frames = 6;
            sfx_state_.r4004 = 0x3A;
            sfx_state_.r4005 = 0x81;
            sfx_state_.timer_period = 0x060;
            sfx_state_.saw_freq = 70.0f;
            sfx_state_.saw_vol = 0.12f;
            sfx_state_.saw_decay = 0.03f;
            break;

        case SoundEffect::MINIGAME_SLIDE:
            // 15-Puzzle slide SFX
            sfx_state_.duration_frames = 14;
            sfx_state_.r4004 = 0x78; // 25% duty, vol 8
            sfx_state_.r4005 = 0x9A; // Sweep up, shift 2
            sfx_state_.timer_period = 0x030;
            sfx_state_.saw_freq = 175.0f;
            sfx_state_.saw_vol = 0.06f;
            sfx_state_.saw_decay = 0.01f;
            break;

        case SoundEffect::DIALOGUE_OPEN:
            // Bank 0F [$D6C7 :: 0x3D6D7] DialogueBox_Sfx (A=$8E)
            // $4004 = $38 (12.5% duty, volume 8)
            // $4005 = $8E (Sweep speed 0, shift 6 upward)
            // Freq timer = $0DC
            // sq2_sfx = 53 frames
            sfx_state_.duration_frames = 53;
            sfx_state_.r4004 = 0x38;
            sfx_state_.r4005 = 0x8E;
            sfx_state_.timer_period = 0x0DC;
            sfx_state_.noise_vol = 0.0f;
            sfx_state_.saw_freq = 160.0f;
            sfx_state_.saw_vol = 0.04f;
            sfx_state_.saw_decay = 0.003f;
            break;

        case SoundEffect::DIALOGUE_CLOSE:
            // Bank 0F [$D6C7 :: 0x3D6D7] DialogueBox_Sfx (A=$95)
            // $4004 = $38 (12.5% duty, volume 8)
            // $4005 = $95 (Sweep speed 1, shift 5 downward)
            // Freq timer = $035
            // sq2_sfx = 37 frames
            sfx_state_.duration_frames = 37;
            sfx_state_.r4004 = 0x38;
            sfx_state_.r4005 = 0x95;
            sfx_state_.timer_period = 0x035;
            sfx_state_.noise_vol = 0.0f;
            sfx_state_.saw_freq = 140.0f;
            sfx_state_.saw_vol = 0.04f;
            sfx_state_.saw_decay = 0.004f;
            break;

        case SoundEffect::PLAYER_ATTACK:
        case SoundEffect::ATTACK:
            // Bank 0C [$BFA4 :: 0x33FB4] data_BattleSoundEffects @sfx_PlayerAttack
            // 12-frame 3-stage sequence:
            //   Block 0: Frame 0..2 (3 frames) -> Vol $F ($2F), Freq $07
            //   Block 1: Frame 3..7 (5 frames) -> Vol $F ($2F), Freq $0C
            //   Block 2: Frame 8..11 (4 frames) -> Vol $F ($2F), Freq $07
            sfx_state_.duration_frames = 12;
            sfx_state_.r4004 = 0x00; // Silenced Square 2
            sfx_state_.r4005 = 0x00;
            sfx_state_.timer_period = 0;
            sfx_state_.noise_steps[0] = { 0x07, 0x0F, 3 };
            sfx_state_.noise_steps[1] = { 0x0C, 0x0F, 5 };
            sfx_state_.noise_steps[2] = { 0x07, 0x0F, 4 };
            sfx_state_.noise_step_count = 3;
            sfx_state_.current_step_idx = 0;
            sfx_state_.step_frame_counter = 0;
            sfx_state_.r400C = 0x0F;
            sfx_state_.r400E = 0x07;
            sfx_state_.noise_vol = 0.50f;
            sfx_state_.noise_decay = 0.0f;
            break;

        case SoundEffect::ENEMY_ATTACK:
        case SoundEffect::ATTACK_HIT:
        case SoundEffect::HIT:
            // Bank 0C [$BFA4 :: 0x33FB4] data_BattleSoundEffects @sfx_EnemyAttack
            // 15-frame 3-stage sequence:
            //   Block 0: Frame 0..2 (3 frames) -> Vol $F ($2F), Freq $0E (Low boom)
            //   Block 1: Frame 3..8 (6 frames) -> Vol $F ($2F), Freq $0A (Mid crunch)
            //   Block 2: Frame 9..14 (6 frames) -> Vol $F ($2F), Freq $04 (High crunch)
            sfx_state_.duration_frames = 15;
            sfx_state_.r4004 = 0x00; // Silenced Square 2
            sfx_state_.r4005 = 0x00;
            sfx_state_.timer_period = 0;
            sfx_state_.noise_steps[0] = { 0x0E, 0x0F, 3 };
            sfx_state_.noise_steps[1] = { 0x0A, 0x0F, 6 };
            sfx_state_.noise_steps[2] = { 0x04, 0x0F, 6 };
            sfx_state_.noise_step_count = 3;
            sfx_state_.current_step_idx = 0;
            sfx_state_.step_frame_counter = 0;
            sfx_state_.r400C = 0x0F;
            sfx_state_.r400E = 0x0E;
            sfx_state_.noise_vol = 0.55f;
            sfx_state_.noise_decay = 0.0f;
            break;

        case SoundEffect::CRITICAL_HIT:
            // Enhanced heavy crunch sequence
            sfx_state_.duration_frames = 18;
            sfx_state_.r4004 = 0x00;
            sfx_state_.r4005 = 0x00;
            sfx_state_.timer_period = 0;
            sfx_state_.noise_steps[0] = { 0x0E, 0x0F, 4 };
            sfx_state_.noise_steps[1] = { 0x0B, 0x0F, 6 };
            sfx_state_.noise_steps[2] = { 0x05, 0x0F, 8 };
            sfx_state_.noise_step_count = 3;
            sfx_state_.current_step_idx = 0;
            sfx_state_.step_frame_counter = 0;
            sfx_state_.r400C = 0x0F;
            sfx_state_.r400E = 0x0E;
            sfx_state_.noise_vol = 0.60f;
            sfx_state_.noise_decay = 0.0f;
            break;

        case SoundEffect::MAGIC:
        case SoundEffect::MAGIC_CAST:
        case SoundEffect::SPELL_CAST:
            // Bank 0C [$BFA4 :: 0x33FB4] data_BattleSoundEffects @sfx_Magic
            // 50-frame Square 2 continuous upward sweep, zero noise
            // $4004 = $FF (50% duty, vol 15)
            // $4005 = $FB (Fast upward sweep, period 7, shift 3)
            // Timer period = $00FB (251)
            sfx_state_.duration_frames = 50;
            sfx_state_.r4004 = 0xFF; // 50% duty, vol 15
            sfx_state_.r4005 = 0xFB; // Fast upward sweep
            sfx_state_.timer_period = 0x0FB;
            sfx_state_.noise_vol = 0.0f; // Zero noise
            sfx_state_.saw_freq = 220.0f;
            sfx_state_.saw_vol = 0.08f;
            sfx_state_.saw_decay = 0.003f;
            break;

        case SoundEffect::DOOR_OPEN:
        case SoundEffect::CHEST_OPEN:
            sfx_state_.duration_frames = 14;
            sfx_state_.r4004 = 0x78; // 25% duty, vol 8
            sfx_state_.r4005 = 0x92; // Sweep up, shift 2
            sfx_state_.timer_period = 0x060;
            sfx_state_.r400C = 0x34;
            sfx_state_.r400E = 0x0C;
            sfx_state_.noise_vol = 0.10f;
            sfx_state_.noise_decay = 0.015f;
            sfx_state_.saw_freq = 200.0f;
            sfx_state_.saw_vol = 0.06f;
            sfx_state_.saw_decay = 0.015f;
            break;

        case SoundEffect::WARP_TELEPORT:
            // Bank 0F [$DADE :: 0x3DAEE] Altar Beam Teleport
            sfx_state_.duration_frames = 36;
            sfx_state_.r4004 = 0xB8;
            sfx_state_.r4005 = 0x00;
            sfx_state_.timer_period = 0x500; // Low hum
            sfx_state_.r400C = 0x38;
            sfx_state_.r400E = 0x0E; // Low noise rumble
            sfx_state_.noise_vol = 0.25f;
            sfx_state_.noise_decay = 0.008f;
            sfx_state_.saw_freq = 400.0f;
            sfx_state_.saw_vol = 0.12f;
            sfx_state_.saw_decay = 0.008f;
            break;

        case SoundEffect::BATTLE_SWOOSH:
            sfx_state_.duration_frames = 24;
            sfx_state_.r4004 = 0x9B;
            sfx_state_.r4005 = 0x9B;
            sfx_state_.timer_period = 0x200;
            sfx_state_.r400C = 0x30;
            sfx_state_.r400E = 0x08;
            sfx_state_.noise_vol = 0.35f;
            sfx_state_.noise_decay = 0.015f;
            sfx_state_.saw_freq = 300.0f;
            sfx_state_.saw_vol = 0.20f;
            sfx_state_.saw_decay = 0.01f;
            break;

        case SoundEffect::LEVEL_UP:
        case SoundEffect::FANFARE:
            sfx_state_.duration_frames = 35;
            sfx_state_.r4004 = 0xBA; // 50% duty, vol 10
            sfx_state_.r4005 = 0x99;
            sfx_state_.timer_period = 0x06B; // C4 note ($06B)
            sfx_state_.saw_freq = 261.63f;
            sfx_state_.saw_vol = 0.10f;
            sfx_state_.saw_decay = 0.008f;
            break;

        default:
            sfx_state_.duration_frames = 12;
            sfx_state_.r4004 = 0x78;
            sfx_state_.r4005 = 0x00;
            sfx_state_.timer_period = 0x080;
            break;
    }

    // Configure Sweep Unit
    sfx_state_.sweep.enabled = (sfx_state_.r4005 & 0x80) != 0;
    sfx_state_.sweep.period = (sfx_state_.r4005 >> 4) & 0x07;
    sfx_state_.sweep.negate = (sfx_state_.r4005 & 0x08) != 0;
    sfx_state_.sweep.shift = sfx_state_.r4005 & 0x07;
    sfx_state_.sweep.divider = sfx_state_.sweep.period;
    sfx_state_.sweep.reload = true;
    sfx_state_.sweep.mute = false;
    sfx_state_.sweep.channel_idx = 1; // Pulse 2 channel for NES SFX

    // Set APU Pulse 2 hardware state
    uint8_t duty_idx = (sfx_state_.r4004 >> 6) & 0x03;
    sfx_pulse_.duty = duty_idx;
    uint8_t vol_raw = sfx_state_.r4004 & 0x0F;
    sfx_pulse_.volume = (static_cast<float>(vol_raw) / 15.0f) * 0.40f;
    sfx_pulse_.frequency = timer_to_frequency(sfx_state_.timer_period);
    sfx_pulse_.phase_step = frequency_to_phase_step(sfx_pulse_.frequency);
    sfx_pulse_.phase_accum = 0;

    // Set APU Noise hardware state (multi-stage sequence or static)
    if (sfx_state_.noise_step_count > 0) {
        uint8_t noise_idx = sfx_state_.noise_steps[0].noise_period_idx & 0x0F;
        uint16_t noise_period = NES_NOISE_PERIODS[noise_idx];
        sfx_noise_.frequency = CPU_CLOCK / static_cast<float>(noise_period);
        sfx_noise_.phase_step = frequency_to_phase_step(sfx_noise_.frequency);
        sfx_noise_.phase_accum = 0;
        sfx_noise_.volume = (static_cast<float>(sfx_state_.noise_steps[0].volume_raw) / 15.0f) * 0.50f;
        sfx_noise_.decay = 0.0f;
        sfx_noise_.periodic_mode = sfx_state_.noise_steps[0].periodic_mode;
    } else if (sfx_state_.noise_vol > 0.0f) {
        uint8_t noise_idx = sfx_state_.r400E & 0x0F;
        uint16_t noise_period = NES_NOISE_PERIODS[noise_idx];
        sfx_noise_.frequency = CPU_CLOCK / static_cast<float>(noise_period);
        sfx_noise_.phase_step = frequency_to_phase_step(sfx_noise_.frequency);
        sfx_noise_.phase_accum = 0;
        sfx_noise_.volume = sfx_state_.noise_vol;
        sfx_noise_.decay = sfx_state_.noise_decay;
        sfx_noise_.periodic_mode = ((sfx_state_.r400E & 0x80) != 0);
    } else {
        sfx_noise_.volume = 0.0f;
        sfx_noise_.phase_step = 0;
    }

    if (sfx_state_.saw_freq > 0.0f) {
        sfx_state_.saw_phase_step = frequency_to_phase_step(sfx_state_.saw_freq);
        sfx_state_.saw_phase_accum = 0;
    } else {
        sfx_state_.saw_phase_step = 0;
    }
}

void AudioSynth::update_sfx_frame(AudioMode mode) {
    if (!sfx_state_.active) return;

    sfx_state_.frame_counter++;
    if (sfx_state_.frame_counter >= sfx_state_.duration_frames) {
        sfx_state_.active = false;
        sfx_state_.noise_step_count = 0;
        sfx_state_.sweep.mute = false;
        sfx_pulse_.volume = 0.0f;
        sfx_noise_.volume = 0.0f;
        sfx_state_.saw_vol = 0.0f;
        return;
    }

    // Advance APU hardware pitch sweep unit
    apply_apu_sweep_clock();

    // Volume decay & envelope
    if (sfx_state_.effect == SoundEffect::ERROR_BUZZ) {
        // Bank 0F [$DB26] - Re-trigger initial frequency $080 and sweep every frame for 16 frames
        sfx_state_.timer_period = 0x080;
        sfx_pulse_.frequency = timer_to_frequency(0x080);
        sfx_pulse_.phase_step = frequency_to_phase_step(sfx_pulse_.frequency);
        sfx_pulse_.phase_accum = 0;
        sfx_state_.sweep.divider = sfx_state_.sweep.period;
        sfx_pulse_.volume = (static_cast<float>(sfx_state_.r4004 & 0x0F) / 15.0f) * 0.40f;
    } else {
        float current_vol = sfx_pulse_.volume;
        if (current_vol > 0.0f) {
            sfx_pulse_.volume = std::max(0.0f, current_vol - (current_vol / static_cast<float>(std::max(1, sfx_state_.duration_frames - sfx_state_.frame_counter + 1))));
        }
    }

    // Advance multi-stage noise sequence (e.g. Battle Attack, Enemy Hit, Critical Hit)
    if (sfx_state_.noise_step_count > 0 && sfx_state_.current_step_idx < sfx_state_.noise_step_count) {
        sfx_state_.step_frame_counter++;
        const auto& step = sfx_state_.noise_steps[sfx_state_.current_step_idx];
        if (sfx_state_.step_frame_counter >= step.frame_count) {
            sfx_state_.step_frame_counter = 0;
            sfx_state_.current_step_idx++;
            if (sfx_state_.current_step_idx < sfx_state_.noise_step_count) {
                const auto& next_step = sfx_state_.noise_steps[sfx_state_.current_step_idx];
                uint16_t noise_period = NES_NOISE_PERIODS[next_step.noise_period_idx & 0x0F];
                sfx_noise_.frequency = CPU_CLOCK / static_cast<float>(noise_period);
                sfx_noise_.phase_step = frequency_to_phase_step(sfx_noise_.frequency);
                sfx_noise_.volume = (static_cast<float>(next_step.volume_raw) / 15.0f) * 0.50f;
                sfx_noise_.periodic_mode = next_step.periodic_mode;
            } else {
                sfx_noise_.volume = 0.0f;
            }
        }
    } else if (sfx_state_.noise_vol > 0.0f) {
        // Standard single-stage noise volume decay
        sfx_state_.noise_vol = std::max(0.0f, sfx_state_.noise_vol - sfx_state_.noise_decay);
        sfx_noise_.volume = sfx_state_.noise_vol;
    }

    // Enhanced VRC6 Saw / Pan decay
    if (mode == AudioMode::ENHANCED_VRC6) {
        sfx_state_.saw_vol = std::max(0.0f, sfx_state_.saw_vol - sfx_state_.saw_decay);
        if (sfx_state_.effect == SoundEffect::MAGIC_CAST || sfx_state_.effect == SoundEffect::SPELL_CAST) {
            sfx_state_.pan = std::sin(static_cast<float>(sfx_state_.frame_counter) * 0.25f) * 0.35f;
        }
    }
}

void AudioSynth::process_score_channel(int chan_idx) {
    if (!track_playing_ || score_data_.empty()) return;
    auto& ch = music_chans_[chan_idx];
    if (!ch.active || ch.pc >= score_data_.size()) return;

    // Process score bytecode
    int safety = 0;
    while (safety++ < 64 && ch.pc < score_data_.size()) {
        uint8_t cmd = score_data_[ch.pc++];

        if (cmd <= 0xBF) {
            // Note: High 4 bits = note (0..11), Low 4 bits = length code (0..15)
            uint8_t note_idx = (cmd >> 4);
            uint8_t len_idx = (cmd & 0x0F);
            ch.current_note = note_idx;
            ch.length_counter = LUT_NOTE_LENGTHS[ch.tempo_table][len_idx];
            ch.is_rest = false;
            ch.env_pos = 0;
            ch.env_fraction = 0;

            float freq = get_channel_freq(note_idx, ch.octave, chan_idx == 2);
            if (chan_idx == 0) {
                sq1_.frequency = freq;
                sq1_.phase_step = frequency_to_phase_step(freq);
                sq1_.gate = true;
                uint8_t vol_raw = LUT_ENV_PATTERNS[ch.env_pattern][0];
                sq1_.volume = (static_cast<float>(vol_raw) / 15.0f) * 0.45f;
            } else if (chan_idx == 1) {
                sq2_.frequency = freq;
                sq2_.phase_step = frequency_to_phase_step(freq);
                sq2_.gate = true;
                uint8_t vol_raw = LUT_ENV_PATTERNS[ch.env_pattern][0];
                sq2_.volume = (static_cast<float>(vol_raw) / 15.0f) * 0.38f;
            } else if (chan_idx == 2) {
                tri_.frequency = freq;
                tri_.phase_step = frequency_to_phase_step(freq);
                tri_.gate = true;
                tri_.volume = 0.5f;
            }
            break;
        } else if (cmd <= 0xCF) {
            // Rest: Low 4 bits = length code
            uint8_t len_idx = (cmd & 0x0F);
            ch.length_counter = LUT_NOTE_LENGTHS[ch.tempo_table][len_idx];
            ch.is_rest = true;
            if (chan_idx == 2) {
                tri_.gate = false; // Only triangle truly silences on rest in NES FF1
            }
            break;
        } else if (cmd == 0xD0) {
            // Infinite Loop
            if (ch.pc + 2 <= score_data_.size()) {
                uint16_t dest = score_data_[ch.pc] | (static_cast<uint16_t>(score_data_[ch.pc + 1]) << 8);
                ch.pc += 2;
                if (dest >= 0x8000 && dest - 0x8000 < score_data_.size()) {
                    ch.pc = dest - 0x8000;
                }
            }
        } else if (cmd >= 0xD1 && cmd <= 0xD7) {
            // Loop Count
            uint8_t count = cmd & 0x07;
            if (ch.pc + 2 <= score_data_.size()) {
                uint16_t dest = score_data_[ch.pc] | (static_cast<uint16_t>(score_data_[ch.pc + 1]) << 8);
                ch.pc += 2;
                if (ch.loop_counter == 0) {
                    ch.loop_counter = count;
                    ch.loop_dest = (dest >= 0x8000) ? (dest - 0x8000) : 0;
                }
                if (ch.loop_counter > 1) {
                    ch.loop_counter--;
                    ch.pc = ch.loop_dest;
                } else {
                    ch.loop_counter = 0;
                }
            }
        } else if (cmd >= 0xD8 && cmd <= 0xDB) {
            // Octave select
            ch.octave = (cmd & 0x03);
        } else if (cmd >= 0xE0 && cmd <= 0xEF) {
            // Envelope pattern
            ch.env_pattern = cmd & 0x0F;
        } else if (cmd == 0xF8) {
            // Envelope speed
            if (ch.pc < score_data_.size()) {
                uint8_t speed_idx = score_data_[ch.pc++] & 0x0F;
                ch.env_rate = LUT_ENV_SPEEDS[speed_idx];
            }
        } else if (cmd >= 0xF9 && cmd <= 0xFE) {
            // Tempo select: Selects length table 0..5
            ch.tempo_table = (cmd - 0xF9) % 6;
        } else if (cmd == 0xFF) {
            // End of track
            ch.active = false;
            ch.pc = 0;
            if (chan_idx == 0) sq1_.gate = false;
            else if (chan_idx == 1) sq2_.gate = false;
            else if (chan_idx == 2) tri_.gate = false;
            break;
        }
    }
}

void AudioSynth::update_music_frame() {
    if (!track_playing_) return;

    for (int c = 0; c < 3; ++c) {
        auto& ch = music_chans_[c];
        if (!ch.active) continue;

        if (ch.length_counter > 1) {
            ch.length_counter--;
            // Step envelope pattern per 60 Hz frame
            ch.env_fraction += ch.env_rate;
            if (ch.env_fraction >= 8) {
                uint8_t step = ch.env_fraction >> 3;
                ch.env_fraction &= 7;
                ch.env_pos = std::min<uint8_t>(31, ch.env_pos + step);

                uint8_t raw_vol = LUT_ENV_PATTERNS[ch.env_pattern][ch.env_pos];
                float vol = static_cast<float>(raw_vol) / 15.0f;
                if (c == 0) sq1_.volume = vol * 0.45f;
                else if (c == 1) sq2_.volume = vol * 0.38f;
            }
        } else if (ch.length_counter == 1) {
            ch.length_counter = 0;
            process_score_channel(c);
        } else {
            process_score_channel(c);
        }
    }
}

void AudioSynth::generate_samples(
    int16_t* buffer,
    int num_frames,
    float master_vol,
    float bgm_vol,
    float sfx_vol,
    AudioMode mode
) {
    std::lock_guard<std::recursive_mutex> lock(mutex_);

    float base_bgm = master_vol * bgm_vol;
    float effective_sfx = master_vol * sfx_vol;

    for (int i = 0; i < num_frames; ++i) {
        // Step 60 Hz frame tick (every 735 samples)
        tick_counter_++;
        if (tick_counter_ >= SAMPLES_PER_FRAME) {
            tick_counter_ = 0;

            // Advance Dynamic BGM fading
            if (bgm_fade_frames_remaining_ > 0) {
                bgm_fade_frames_remaining_--;
                if (bgm_fading_out_) {
                    bgm_fade_multiplier_ = std::max(0.0f, bgm_fade_multiplier_ - bgm_fade_step_);
                    if (bgm_fade_multiplier_ <= 0.001f || bgm_fade_frames_remaining_ == 0) {
                        bgm_fade_multiplier_ = 0.0f;
                        stop_track();
                    }
                } else {
                    bgm_fade_multiplier_ = std::min(1.0f, bgm_fade_multiplier_ + bgm_fade_step_);
                    if (bgm_fade_frames_remaining_ == 0) {
                        bgm_fade_multiplier_ = 1.0f;
                    }
                }
            }

            update_music_frame();
            update_sfx_frame(mode);
            if (vehicle_ambient_ != VehicleAmbientType::NONE) {
                vehicle_ambient_frame_ += (vehicle_ambient_ == VehicleAmbientType::AIRSHIP_PROPELLER ? 2 : 1);
                float amb_freq = CPU_CLOCK / static_cast<float>(NES_NOISE_PERIODS[10]);
                sfx_noise_.phase_step = frequency_to_phase_step(amb_freq);
            }
        }

        float effective_bgm = base_bgm * bgm_fade_multiplier_;

        // --- 1. Square 1 Channel (Fixed-Point Phase Accumulator) ---
        float sq1_sample = 0.0f;
        if (sq1_.enabled && sq1_.gate && sq1_.phase_step > 0) {
            sq1_.phase_accum += sq1_.phase_step;
            int step = (sq1_.phase_accum >> 29) & 7;
            sq1_sample = (DUTY_TABLE[sq1_.duty][step] ? 1.0f : -1.0f) * sq1_.volume;
        }

        // --- 2. Square 2 Channel ---
        float sq2_sample = 0.0f;
        bool sq2_stolen = (authentic_channel_stealing_ && sfx_pulse_.volume > 0.005f);
        if (!sq2_stolen && sq2_.enabled && sq2_.gate && sq2_.phase_step > 0) {
            sq2_.phase_accum += sq2_.phase_step;
            int step = (sq2_.phase_accum >> 29) & 7;
            sq2_sample = (DUTY_TABLE[sq2_.duty & 3][step] ? 1.0f : -1.0f) * sq2_.volume;
        }

        // --- 3. Triangle Channel ---
        float tri_sample = 0.0f;
        if (tri_.enabled && tri_.gate && tri_.phase_step > 0) {
            tri_.phase_accum += tri_.phase_step;
            int step = (tri_.phase_accum >> 27) & 31;
            tri_sample = TRIANGLE_TABLE[step] * tri_.volume;
        }

        // --- 4. Enhanced VRC6 Sawtooth Channel ---
        float saw_sample = 0.0f;
        if (mode == AudioMode::ENHANCED_VRC6 && sq2_.gate && !sq2_stolen && sq2_.phase_step > 0) {
            float saw_phase_f = static_cast<float>(sq2_.phase_accum) / 4294967296.0f;
            saw_sample = (saw_phase_f * 2.0f - 1.0f) * 0.18f;
        }

        // Mix BGM
        float bgm_mixed_l = (sq1_sample * 0.45f + sq2_sample * 0.35f + tri_sample * 0.5f + saw_sample * 0.2f) * effective_bgm;
        float bgm_mixed_r = (sq1_sample * 0.35f + sq2_sample * 0.45f + tri_sample * 0.5f + saw_sample * 0.2f) * effective_bgm;

        // --- 5. SFX Synthesis ---
        float sfx_l = 0.0f;
        float sfx_r = 0.0f;
        bool sfx_active = (sfx_pulse_.volume > 0.005f || sfx_noise_.volume > 0.005f || (mode == AudioMode::ENHANCED_VRC6 && sfx_state_.saw_vol > 0.005f) || (vehicle_ambient_ != VehicleAmbientType::NONE));

        if (sfx_active) {
            // SFX Pulse
            float ps = 0.0f;
            if (sfx_pulse_.volume > 0.005f && sfx_pulse_.phase_step > 0 && !sfx_state_.sweep.mute) {
                sfx_pulse_.phase_accum += sfx_pulse_.phase_step;
                int step = (sfx_pulse_.phase_accum >> 29) & 7;
                ps = (DUTY_TABLE[sfx_pulse_.duty][step] ? 1.0f : -1.0f) * sfx_pulse_.volume;
            }

            // SFX Noise (with authentic 32k-step mode 0 vs 93-step mode 1 periodic feedback)
            float ns = 0.0f;
            if (sfx_noise_.volume > 0.005f) {
                uint32_t prev_accum = sfx_noise_.phase_accum;
                sfx_noise_.phase_accum += sfx_noise_.phase_step;
                if (sfx_noise_.phase_accum < prev_accum) {
                    uint16_t b0 = sfx_noise_.lfsr & 1;
                    uint16_t feedback_bit = sfx_noise_.periodic_mode ? ((sfx_noise_.lfsr >> 6) & 1) : ((sfx_noise_.lfsr >> 1) & 1);
                    sfx_noise_.lfsr = (sfx_noise_.lfsr >> 1) | ((b0 ^ feedback_bit) << 14);
                }
                ns = ((sfx_noise_.lfsr & 1) ? 1.0f : -1.0f) * sfx_noise_.volume;
            } else if (vehicle_ambient_ != VehicleAmbientType::NONE) {
                // Bank 0F [$C11A :: 0x3C12A] Vehicle Ambient Wave / Propeller Noise LFO
                uint32_t prev_accum = sfx_noise_.phase_accum;
                sfx_noise_.phase_accum += sfx_noise_.phase_step;
                if (sfx_noise_.phase_accum < prev_accum) {
                    uint16_t b0 = sfx_noise_.lfsr & 1;
                    uint16_t b1 = (sfx_noise_.lfsr >> 1) & 1;
                    sfx_noise_.lfsr = (sfx_noise_.lfsr >> 1) | ((b0 ^ b1) << 14);
                }
                int step = (vehicle_ambient_frame_ >> 3) & 15;
                int tri_val = (step < 8) ? step : (15 - step);
                float amb_vol = (static_cast<float>(tri_val + 1) / 8.0f) * (vehicle_ambient_ == VehicleAmbientType::AIRSHIP_PROPELLER ? 0.22f : 0.14f);
                ns = ((sfx_noise_.lfsr & 1) ? 1.0f : -1.0f) * amb_vol;
            }

            // SFX Enhanced VRC6 Softened Harmonics
            float ss = 0.0f;
            if (mode == AudioMode::ENHANCED_VRC6 && sfx_state_.saw_vol > 0.005f && sfx_state_.saw_phase_step > 0) {
                sfx_state_.saw_phase_accum += sfx_state_.saw_phase_step;
                float saw_phase_f = static_cast<float>(sfx_state_.saw_phase_accum) / 4294967296.0f;
                float soft_wave = std::sin(saw_phase_f * 6.2831853f) * 0.7f + (saw_phase_f * 2.0f - 1.0f) * 0.3f;
                ss = soft_wave * sfx_state_.saw_vol;
            }

            float mono_sfx = ps + ns + ss;
            float pan_l = 1.0f - std::max(0.0f, sfx_state_.pan);
            float pan_r = 1.0f + std::min(0.0f, sfx_state_.pan);

            float raw_sfx_l = mono_sfx * pan_l;
            float raw_sfx_r = mono_sfx * pan_r;

            // 1-Pole Low-Pass Filter on SFX Bus
            float alpha = (mode == AudioMode::ENHANCED_VRC6) ? 0.35f : 0.65f;
            sfx_lpf_l_ += alpha * (raw_sfx_l - sfx_lpf_l_);
            sfx_lpf_r_ += alpha * (raw_sfx_r - sfx_lpf_r_);

            sfx_l = sfx_lpf_l_;
            sfx_r = sfx_lpf_r_;
        } else {
            sfx_lpf_l_ = 0.0f;
            sfx_lpf_r_ = 0.0f;
        }

        sfx_l *= effective_sfx;
        sfx_r *= effective_sfx;

        // Master Sum before Analog Filters
        float master_raw_l = bgm_mixed_l + sfx_l;
        float master_raw_r = bgm_mixed_r + sfx_r;

        // --- 6. NES 3-Stage Master Analog Output Filter Chain ---
        // Stage 1: High-Pass Filter @ ~90 Hz (DC bias removal)
        constexpr float alpha_hp1 = 0.9873388f;
        float hp1_l = alpha_hp1 * (hpf1_y_prev_l_ + master_raw_l - hpf1_x_prev_l_);
        hpf1_x_prev_l_ = master_raw_l;
        hpf1_y_prev_l_ = hp1_l;

        float hp1_r = alpha_hp1 * (hpf1_y_prev_r_ + master_raw_r - hpf1_x_prev_r_);
        hpf1_x_prev_r_ = master_raw_r;
        hpf1_y_prev_r_ = hp1_r;

        // Stage 2: High-Pass Filter @ ~440 Hz (Subsonic roll-off)
        constexpr float alpha_hp2 = 0.9409997f;
        float hp2_l = alpha_hp2 * (hpf2_y_prev_l_ + hp1_l - hpf2_x_prev_l_);
        hpf2_x_prev_l_ = hp1_l;
        hpf2_y_prev_l_ = hp2_l;

        float hp2_r = alpha_hp2 * (hpf2_y_prev_r_ + hp1_r - hpf2_x_prev_r_);
        hpf2_x_prev_r_ = hp1_r;
        hpf2_y_prev_r_ = hp2_r;

        // Stage 3: Low-Pass Filter @ ~14 kHz (Anti-aliasing smoothing)
        constexpr float alpha_lp = 0.666072f;
        lpf_y_prev_l_ += alpha_lp * (hp2_l - lpf_y_prev_l_);
        lpf_y_prev_r_ += alpha_lp * (hp2_r - lpf_y_prev_r_);
        float total_l = lpf_y_prev_l_;
        float total_r = lpf_y_prev_r_;

        // In Authentic Chiptune mode, apply warm analog saturation
        if (mode == AudioMode::AUTHENTIC_CHIPTUNE) {
            total_l = std::tanh(total_l * 1.15f) * 0.95f;
            total_r = std::tanh(total_r * 1.15f) * 0.95f;
        }

        // Record into rolling oscilloscope telemetry ring buffer
        osc_buffer_[osc_head_] = (total_l + total_r) * 0.5f;
        osc_head_ = (osc_head_ + 1) % OSCILLOSCOPE_BUFFER_SIZE;

        // Final Master Output (Clamped 16-bit PCM)
        buffer[i * 2] = static_cast<int16_t>(std::clamp(total_l, -1.0f, 1.0f) * 30000.0f);
        buffer[i * 2 + 1] = static_cast<int16_t>(std::clamp(total_r, -1.0f, 1.0f) * 30000.0f);
    }
}

} // namespace ff1
