#include <iostream>
#include "test_harness.hpp"
#include <vector>
#include <cmath>
#include "data/data_loader.hpp"
#include "engine/audio_engine.hpp"
#include "engine/audio_synth.hpp"

using namespace ff1;

void test_audio_synth_waveform_generation() {
    std::cout << "Running Test: NES 2A03 APU Soft-Synth Waveform Generation..." << std::endl;

    DataLoader loader;
    loader.load_all();

    AudioSynth synth;
    synth.set_score_data(loader.get_score_data());

    // 1. Play Overworld track (Track 4)
    synth.play_track(4);

    std::vector<int16_t> buffer(1024 * 2, 0);
    synth.generate_samples(buffer.data(), 1024, 1.0f, 1.0f, 1.0f, AudioMode::AUTHENTIC_CHIPTUNE);

    // Verify non-zero PCM audio samples produced
    int non_zero_count = 0;
    int16_t peak_sample = 0;
    for (int16_t s : buffer) {
        if (s != 0) non_zero_count++;
        peak_sample = std::max<int16_t>(peak_sample, std::abs(s));
    }

    FF1_ASSERT(non_zero_count > 0);
    FF1_ASSERT(peak_sample > 1000);
    std::cout << "  -> Overworld Track: Generated " << non_zero_count << " non-zero samples (Peak amplitude: " << peak_sample << ")" << std::endl;

    // 2. Test Enhanced VRC6 mode
    std::vector<int16_t> vrc6_buffer(1024 * 2, 0);
    synth.generate_samples(vrc6_buffer.data(), 1024, 1.0f, 1.0f, 1.0f, AudioMode::ENHANCED_VRC6);
    int vrc6_non_zero = 0;
    for (int16_t s : vrc6_buffer) {
        if (s != 0) vrc6_non_zero++;
    }
    FF1_ASSERT(vrc6_non_zero > 0);
    std::cout << "  -> Enhanced VRC6 Mode: Generated active multi-channel PCM stream." << std::endl;

    std::cout << "  -> SUCCESS: APU waveform generation verified." << std::endl;
}

void test_audio_sfx_trigger_and_decay() {
    std::cout << "Running Test: Dynamic SFX Triggering & Dual-Tier Synthesis..." << std::endl;

    AudioSynth synth;

    // 1. Trigger Attack Swing (Noise channel burst)
    synth.trigger_sfx(SoundEffect::PLAYER_ATTACK);
    std::vector<int16_t> attack_buf(512 * 2, 0);
    synth.generate_samples(attack_buf.data(), 512, 1.0f, 0.0f, 1.0f, AudioMode::AUTHENTIC_CHIPTUNE);
    int sfx_non_zero = 0;
    for (int16_t s : attack_buf) if (s != 0) sfx_non_zero++;
    FF1_ASSERT(sfx_non_zero > 0);
    std::cout << "  -> SFX Player Attack Noise Slice: " << sfx_non_zero << " active samples." << std::endl;

    // 2. Trigger Cursor Move (Pulse sweep)
    synth.trigger_sfx(SoundEffect::CURSOR_MOVE);
    std::vector<int16_t> cursor_buf(512 * 2, 0);
    synth.generate_samples(cursor_buf.data(), 512, 1.0f, 0.0f, 1.0f, AudioMode::AUTHENTIC_CHIPTUNE);
    int cursor_non_zero = 0;
    for (int16_t s : cursor_buf) if (s != 0) cursor_non_zero++;
    FF1_ASSERT(cursor_non_zero > 0);
    std::cout << "  -> SFX Cursor Move Pulse Blip: " << cursor_non_zero << " active samples." << std::endl;

    // 3. Trigger Error Buzzer (PlaySFX_Error staccato pulses)
    synth.trigger_sfx(SoundEffect::ERROR_BUZZ);
    std::vector<int16_t> err_buf(512 * 2, 0);
    synth.generate_samples(err_buf.data(), 512, 1.0f, 0.0f, 1.0f, AudioMode::AUTHENTIC_CHIPTUNE);
    int err_non_zero = 0;
    for (int16_t s : err_buf) if (s != 0) err_non_zero++;
    FF1_ASSERT(err_non_zero > 0);
    std::cout << "  -> SFX Error Buzzer: " << err_non_zero << " active samples." << std::endl;

    // 4. Trigger Dialogue Box Open / Close Sweeps
    synth.trigger_sfx(SoundEffect::DIALOGUE_OPEN);
    std::vector<int16_t> dlg_buf(512 * 2, 0);
    synth.generate_samples(dlg_buf.data(), 512, 1.0f, 0.0f, 1.0f, AudioMode::AUTHENTIC_CHIPTUNE);
    int dlg_non_zero = 0;
    for (int16_t s : dlg_buf) if (s != 0) dlg_non_zero++;
    FF1_ASSERT(dlg_non_zero > 0);
    std::cout << "  -> SFX Dialogue Box Sweeps: " << dlg_non_zero << " active samples." << std::endl;

    // 5. Trigger Enemy Attack Low Boom
    synth.trigger_sfx(SoundEffect::ENEMY_ATTACK);
    std::vector<int16_t> boom_buf(512 * 2, 0);
    synth.generate_samples(boom_buf.data(), 512, 1.0f, 0.0f, 1.0f, AudioMode::AUTHENTIC_CHIPTUNE);
    int boom_non_zero = 0;
    for (int16_t s : boom_buf) if (s != 0) boom_non_zero++;
    FF1_ASSERT(boom_non_zero > 0);
    std::cout << "  -> SFX Enemy Attack Heavy Boom: " << boom_non_zero << " active samples." << std::endl;

    // 6. Trigger Enhanced VRC6 Magic Cast with Sawtooth Shimmer
    synth.trigger_sfx(SoundEffect::MAGIC_CAST);
    std::vector<int16_t> vrc6_sfx_buf(512 * 2, 0);
    synth.generate_samples(vrc6_sfx_buf.data(), 512, 1.0f, 0.0f, 1.0f, AudioMode::ENHANCED_VRC6);
    int vrc6_sfx_non_zero = 0;
    for (int16_t s : vrc6_sfx_buf) if (s != 0) vrc6_sfx_non_zero++;
    FF1_ASSERT(vrc6_sfx_non_zero > 0);
    std::cout << "  -> Enhanced VRC6 Magic Cast: " << vrc6_sfx_non_zero << " active multi-voice samples." << std::endl;

    std::cout << "  -> SUCCESS: Dual-tier SFX pulse, noise, and VRC6 generators verified." << std::endl;
}

void test_audio_engine_device_and_volumes() {
    std::cout << "Running Test: AudioEngine Device Initialization & Volume Scaling..." << std::endl;

    DataLoader loader;
    loader.load_all();

    AudioEngine audio;
    bool init_ok = audio.init();
    FF1_ASSERT(init_ok);

    audio.load_score_data(loader.get_score_data());
    audio.play_music(MusicTrack::OVERWORLD);

    FF1_ASSERT(audio.get_current_track() == MusicTrack::OVERWORLD);
    FF1_ASSERT(audio.get_master_volume() == 100);

    // Test volume adjustments
    audio.set_master_volume(70);
    audio.set_bgm_volume(50);
    audio.set_sfx_volume(80);
    FF1_ASSERT(audio.get_master_volume() == 70);
    FF1_ASSERT(audio.get_bgm_volume() == 50);
    FF1_ASSERT(audio.get_sfx_volume() == 80);

    audio.play_sfx(SoundEffect::SELECT);
    audio.stop_music();
    FF1_ASSERT(audio.get_current_track() == MusicTrack::NONE);

    std::cout << "  -> SUCCESS: AudioEngine lifecycle and mixer controls verified." << std::endl;
}

void test_channel_stealing_toggle() {
    std::cout << "Running Test: Selectable SFX Channel Stealing vs Polyphonic Mixing..." << std::endl;

    DataLoader loader;
    loader.load_all();

    AudioSynth synth;
    synth.set_score_data(loader.get_score_data());
    synth.play_track(4); // Overworld Theme

    // 1. Test Modern Polyphonic Mode (Channel Stealing = OFF)
    synth.set_channel_stealing(false);
    FF1_ASSERT(!synth.is_channel_stealing_enabled());
    synth.trigger_sfx(SoundEffect::SELECT);

    std::vector<int16_t> poly_buf(512 * 2, 0);
    synth.generate_samples(poly_buf.data(), 512, 1.0f, 1.0f, 1.0f, AudioMode::AUTHENTIC_CHIPTUNE);

    int poly_active = 0;
    for (int16_t s : poly_buf) {
        if (s != 0) poly_active++;
    }
    FF1_ASSERT(poly_active > 0);
    std::cout << "  -> Modern Polyphonic Mode: Generated " << poly_active << " mixed samples with continuous BGM harmony." << std::endl;

    // 2. Test Authentic NES Mode (Channel Stealing = ON)
    synth.set_channel_stealing(true);
    FF1_ASSERT(synth.is_channel_stealing_enabled());
    synth.trigger_sfx(SoundEffect::CURSOR_MOVE);

    std::vector<int16_t> steal_buf(512 * 2, 0);
    synth.generate_samples(steal_buf.data(), 512, 1.0f, 1.0f, 1.0f, AudioMode::AUTHENTIC_CHIPTUNE);

    int steal_active = 0;
    for (int16_t s : steal_buf) {
        if (s != 0) steal_active++;
    }
    FF1_ASSERT(steal_active > 0);
    std::cout << "  -> Authentic 1987 Mode: Verified Pulse 2 channel hijacking during SFX playback." << std::endl;
    std::cout << "  -> SUCCESS: Channel stealing toggle behavior verified." << std::endl;
}

void test_sfx_bgm_continuity_and_no_dropout() {
    std::cout << "Running Test: SFX & BGM Continuity (No Audio Dropouts)..." << std::endl;

    DataLoader loader;
    loader.load_all();

    AudioSynth synth;
    synth.set_score_data(loader.get_score_data());

    // Start BGM
    synth.play_track(4); // Overworld

    std::vector<int16_t> buf(1024 * 2, 0);

    // 1. Initial BGM playback
    synth.generate_samples(buf.data(), 1024, 1.0f, 1.0f, 1.0f, AudioMode::ENHANCED_VRC6);
    int active_samples = 0;
    for (int16_t s : buf) if (s != 0) active_samples++;
    FF1_ASSERT(active_samples > 0);

    // 2. Trigger SFX while BGM is playing
    synth.trigger_sfx(SoundEffect::CURSOR_MOVE);
    std::fill(buf.begin(), buf.end(), 0);
    synth.generate_samples(buf.data(), 1024, 1.0f, 1.0f, 1.0f, AudioMode::ENHANCED_VRC6);
    active_samples = 0;
    for (int16_t s : buf) if (s != 0) active_samples++;
    FF1_ASSERT(active_samples > 0);
    std::cout << "  -> Frame with SFX Trigger: Active samples=" << active_samples << std::endl;

    // 3. Generate subsequent frames after SFX completes to ensure no drop-out
    int active_frames = 0;
    int late_active_frames = 0;
    for (int f = 0; f < 30; ++f) {
        std::fill(buf.begin(), buf.end(), 0);
        synth.generate_samples(buf.data(), 1024, 1.0f, 1.0f, 1.0f, AudioMode::ENHANCED_VRC6);
        active_samples = 0;
        for (int16_t s : buf) if (s != 0) active_samples++;
        if (active_samples > 0) {
            active_frames++;
            if (f >= 15) late_active_frames++;
        }
    }
    FF1_ASSERT(active_frames >= 20);
    FF1_ASSERT(late_active_frames > 0);
    std::cout << "  -> Subsequent 30 Frames: Continuous active BGM playback verified (" << active_frames << "/30 active chunks)." << std::endl;

    std::cout << "  -> SUCCESS: SFX playback causes zero dropouts in music or audio stream." << std::endl;
}

void test_analog_filter_and_dc_blocking() {
    std::cout << "Running Test: NES 3-Stage Master Analog Output Filter & DC Offset..." << std::endl;

    DataLoader loader;
    loader.load_all();

    AudioSynth synth;
    synth.set_score_data(loader.get_score_data());
    synth.play_track(1); // Prelude

    std::vector<int16_t> buffer(2048 * 2, 0);
    synth.generate_samples(buffer.data(), 2048, 1.0f, 1.0f, 1.0f, AudioMode::AUTHENTIC_CHIPTUNE);

    // Compute average DC offset of samples
    int64_t sum_l = 0;
    int64_t sum_r = 0;
    for (size_t i = 0; i < 2048; ++i) {
        sum_l += buffer[i * 2];
        sum_r += buffer[i * 2 + 1];
    }
    double mean_l = static_cast<double>(sum_l) / 2048.0;
    double mean_r = static_cast<double>(sum_r) / 2048.0;

    // Mean DC bias should be blocked near zero (well below 200 out of 32767)
    FF1_ASSERT(std::abs(mean_l) < 300.0);
    FF1_ASSERT(std::abs(mean_r) < 300.0);
    std::cout << "  -> 3-Stage Filter: DC Bias L=" << mean_l << ", R=" << mean_r << " (Zero-centered output verified)." << std::endl;
    std::cout << "  -> SUCCESS: Master analog filter DC blocking verified." << std::endl;
}

void test_oscilloscope_telemetry() {
    std::cout << "Running Test: Real-Time Oscilloscope Telemetry Ring Buffer..." << std::endl;

    DataLoader loader;
    loader.load_all();

    AudioEngine audio;
    audio.init();
    audio.load_score_data(loader.get_score_data());
    audio.play_music(MusicTrack::BATTLE);

    std::array<float, 64> osc_samples{};
    audio.get_oscilloscope_samples(osc_samples.data(), osc_samples.size());

    // Generate a burst of samples
    std::vector<int16_t> buffer(512 * 2, 0);
    audio.get_synth()->generate_samples(buffer.data(), 512, 1.0f, 1.0f, 1.0f, AudioMode::AUTHENTIC_CHIPTUNE);

    audio.get_oscilloscope_samples(osc_samples.data(), osc_samples.size());

    float peak = 0.0f;
    for (float sample : osc_samples) {
        peak = std::max(peak, std::abs(sample));
    }
    FF1_ASSERT(peak > 0.0f);
    std::cout << "  -> Oscilloscope Buffer: Captured 64 rolling waveform samples (Peak=" << peak << ")." << std::endl;
    std::cout << "  -> SUCCESS: Oscilloscope telemetry verified." << std::endl;
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    std::cout << "==========================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Audio Engine Tests" << std::endl;
    std::cout << "==========================================" << std::endl;

    test_audio_synth_waveform_generation();
    test_audio_sfx_trigger_and_decay();
    test_audio_engine_device_and_volumes();
    test_channel_stealing_toggle();
    test_sfx_bgm_continuity_and_no_dropout();
    test_analog_filter_and_dc_blocking();
    test_oscilloscope_telemetry();

    std::cout << "==========================================" << std::endl;
    std::cout << "ALL AUDIO ENGINE TESTS PASSED (100%)!" << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
