#include <iostream>
#include <vector>
#include <cmath>
#include "test_harness.hpp"
#include "engine/transition_engine.hpp"
#include "engine/audio_engine.hpp"
#include "engine/audio_synth.hpp"
#include "engine/qol_settings.hpp"
#include "core/battle_engine.hpp"
#include "data/data_loader.hpp"
#include "engine/rng.hpp"
#include "ui/pixel_surface.hpp"

using namespace ff1;

int main() {
    std::cout << "==========================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Phase 5 Verification" << std::endl;
    std::cout << "==========================================" << std::endl;

    // --- TEST 1: BATTLE ENTRANCE SCANLINE CURTAIN WIPE ---
    std::cout << "Running Test 1: Battle Scanline Curtain Wipe Timing & Geometry..." << std::endl;
    {
        TransitionEngine transition;
        FF1_ASSERT(!transition.is_active() && "Initial state should be inactive");

        transition.start_battle_wipe(24);
        FF1_ASSERT(transition.is_active() && "Transition should be active after start");
        FF1_ASSERT(transition.get_type() == TransitionType::BATTLE_WIPE);
        FF1_ASSERT(transition.get_total_frames() == 24);
        FF1_ASSERT(transition.get_frame() == 0);

        // Advance 12 frames (50% progress)
        for (int i = 0; i < 12; ++i) {
            transition.update();
        }
        FF1_ASSERT(transition.get_frame() == 12);
        FF1_ASSERT(std::abs(transition.get_progress_ratio() - 0.5f) < 0.01f);

        // Render onto 256x240 white canvas
        std::vector<uint32_t> test_pixels(256 * 240, 0xFFFFFFFF);
        PixelSurface surf(test_pixels.data(), test_pixels.size(), 256, 240, 256, 0, 0);
        transition.render(surf);

        // Top 60 rows should be black (0xFF000000)
        FF1_ASSERT(surf.get_pixel(128, 10) == 0xFF000000 && "Top scanlines should be blacked out");
        FF1_ASSERT(surf.get_pixel(128, 50) == 0xFF000000 && "Top scanlines should be blacked out");

        // Middle 120 rows (Y=60..180) should remain white (0xFFFFFFFF)
        FF1_ASSERT(surf.get_pixel(128, 120) == 0xFFFFFFFF && "Center field scanlines should remain visible");

        // Bottom 60 rows (Y=180..240) should be black (0xFF000000)
        FF1_ASSERT(surf.get_pixel(128, 190) == 0xFF000000 && "Bottom scanlines should be blacked out");
        FF1_ASSERT(surf.get_pixel(128, 230) == 0xFF000000 && "Bottom scanlines should be blacked out");

        // Advance remaining 12 frames to finish
        for (int i = 0; i < 12; ++i) {
            transition.update();
        }
        FF1_ASSERT(!transition.is_active() && "Wipe should finish and become inactive after 24 frames");
        std::cout << "  -> SUCCESS: 24-frame top-bottom scanline curtain wipe verified." << std::endl;
    }

    // --- TEST 2: 4-STEP PALETTE BRIGHTNESS FADE ---
    std::cout << "Running Test 2: 4-Step Palette Brightness Fade (Map Teleports)..." << std::endl;
    {
        TransitionEngine transition;
        transition.start_map_fade_out(12); // 12 frames = 3 frames per discrete step
        FF1_ASSERT(transition.is_active());
        FF1_ASSERT(transition.get_type() == TransitionType::MAP_FADE_OUT);

        // Step 0: 100% luminance
        std::vector<uint32_t> test_pixels(100, 0xFF808080); // mid-gray
        PixelSurface surf(test_pixels.data(), test_pixels.size(), 10, 10, 10, 0, 0);
        transition.render(surf);
        FF1_ASSERT(((surf.get_pixel(0, 0) >> 16) & 0xFF) == 0x80 && "Step 0 must be 100% luminance");

        // Step 1: 66% luminance (frame 4)
        for (int i = 0; i < 4; ++i) transition.update();
        test_pixels.assign(100, 0xFF808080);
        surf = PixelSurface(test_pixels.data(), test_pixels.size(), 10, 10, 10, 0, 0);
        transition.render(surf);
        uint8_t r_step1 = (surf.get_pixel(0, 0) >> 16) & 0xFF;
        FF1_ASSERT(r_step1 < 0x80 && r_step1 > 0x40 && "Step 1 must be dimmed (~66%)");

        // Step 2: 33% luminance (frame 7)
        for (int i = 0; i < 3; ++i) transition.update();
        test_pixels.assign(100, 0xFF808080);
        surf = PixelSurface(test_pixels.data(), test_pixels.size(), 10, 10, 10, 0, 0);
        transition.render(surf);
        uint8_t r_step2 = (surf.get_pixel(0, 0) >> 16) & 0xFF;
        FF1_ASSERT(r_step2 < r_step1 && r_step2 > 0x10 && "Step 2 must be dark (~33%)");

        // Step 3: 0% luminance (frame 10 - Full Black)
        for (int i = 0; i < 3; ++i) transition.update();
        test_pixels.assign(100, 0xFF808080);
        surf = PixelSurface(test_pixels.data(), test_pixels.size(), 10, 10, 10, 0, 0);
        transition.render(surf);
        uint8_t r_step3 = (surf.get_pixel(0, 0) >> 16) & 0xFF;
        FF1_ASSERT(r_step3 == 0x00 && "Step 3 must be complete black (0%)");

        // Complete fade
        for (int i = 0; i < 2; ++i) transition.update();
        FF1_ASSERT(!transition.is_active());

        // Test Fade-In
        transition.start_map_fade_in(12);
        FF1_ASSERT(transition.is_active());
        test_pixels.assign(100, 0xFF808080);
        surf = PixelSurface(test_pixels.data(), test_pixels.size(), 10, 10, 10, 0, 0);
        transition.render(surf);
        FF1_ASSERT(((surf.get_pixel(0, 0) >> 16) & 0xFF) == 0x00 && "Fade-In frame 0 starts at black");

        std::cout << "  -> SUCCESS: 4-step discrete palette brightness fade (100% -> 66% -> 33% -> 0%) verified." << std::endl;
    }

    // --- TEST 3: SPATIAL STEREO COMBAT AUDIO PANNING ---
    std::cout << "Running Test 3: Spatial Stereo Combat Audio Panning..." << std::endl;
    {
        AudioSynth synth;

        // 1. Monster Attack: Pan = -0.7f (Left Channel Biased)
        synth.trigger_sfx(SoundEffect::ENEMY_ATTACK, -0.7f);
        std::vector<int16_t> monster_audio(1024 * 2, 0);
        synth.generate_samples(monster_audio.data(), 1024, 1.0f, 0.0f, 1.0f, AudioMode::ENHANCED_VRC6);

        int64_t left_energy_monster = 0;
        int64_t right_energy_monster = 0;
        for (size_t i = 0; i < 1024; ++i) {
            left_energy_monster += std::abs(monster_audio[i * 2]);
            right_energy_monster += std::abs(monster_audio[i * 2 + 1]);
        }
        FF1_ASSERT(left_energy_monster > right_energy_monster && "Left channel must be louder for monster attacks");

        // 2. Hero Attack: Pan = +0.7f (Right Channel Biased)
        synth.trigger_sfx(SoundEffect::PLAYER_ATTACK, 0.7f);
        std::vector<int16_t> hero_audio(1024 * 2, 0);
        synth.generate_samples(hero_audio.data(), 1024, 1.0f, 0.0f, 1.0f, AudioMode::ENHANCED_VRC6);

        int64_t left_energy_hero = 0;
        int64_t right_energy_hero = 0;
        for (size_t i = 0; i < 1024; ++i) {
            left_energy_hero += std::abs(hero_audio[i * 2]);
            right_energy_hero += std::abs(hero_audio[i * 2 + 1]);
        }
        FF1_ASSERT(right_energy_hero > left_energy_hero && "Right channel must be louder for hero attacks");

        std::cout << "  -> SUCCESS: Spatial stereo panning verified (Monster: Left=" 
                  << left_energy_monster << " > Right=" << right_energy_monster 
                  << " | Hero: Right=" << right_energy_hero << " > Left=" << left_energy_hero << ")." << std::endl;
    }

    // --- TEST 4: QOL SETTINGS INTEGRATION & TOGGLE VALIDATION ---
    std::cout << "Running Test 4: QoL Settings & Transition Toggles..." << std::endl;
    {
        QoLSettings settings;
        FF1_ASSERT(settings.enable_battle_transitions == true);
        FF1_ASSERT(settings.enable_map_fade_transitions == true);
        FF1_ASSERT(settings.enable_spatial_stereo_audio == true);

        // Toggle off
        settings.enable_battle_transitions = false;
        settings.enable_map_fade_transitions = false;
        settings.enable_spatial_stereo_audio = false;

        FF1_ASSERT(!settings.enable_battle_transitions);
        FF1_ASSERT(!settings.enable_map_fade_transitions);
        FF1_ASSERT(!settings.enable_spatial_stereo_audio);

        std::cout << "  -> SUCCESS: Transition configuration toggles and QoL flags verified." << std::endl;
    }

    // --- TEST 5: DYNAMIC AUDIO FADES ---
    std::cout << "Running Test 5: Dynamic Audio Fades (BGM decrescendo & ramp)..." << std::endl;
    {
        DataLoader loader;
        FF1_ASSERT(loader.load_all());
        AudioSynth synth;
        synth.set_score_data(loader.get_score_data());
        synth.play_track(4); // Overworld track
        FF1_ASSERT(synth.get_bgm_fade_multiplier() == 1.0f);
        FF1_ASSERT(!synth.is_bgm_fading());

        // Start fade-out over 24 frames
        synth.start_bgm_fade_out(24);
        FF1_ASSERT(synth.is_bgm_fading());

        // Generate 12 frames of audio (12 * 735 samples)
        std::vector<int16_t> audio_buf(12 * 735 * 2, 0);
        synth.generate_samples(audio_buf.data(), 12 * 735, 1.0f, 1.0f, 0.0f, AudioMode::ENHANCED_VRC6);
        FF1_ASSERT(synth.is_bgm_fading());
        float mid_mult = synth.get_bgm_fade_multiplier();
        FF1_ASSERT(mid_mult < 0.8f && mid_mult > 0.2f && "Midpoint fade multiplier should be ~0.5");
        (void)mid_mult;

        // Generate remaining 12 frames
        synth.generate_samples(audio_buf.data(), 12 * 735, 1.0f, 1.0f, 0.0f, AudioMode::ENHANCED_VRC6);
        FF1_ASSERT(!synth.is_bgm_fading());
        FF1_ASSERT(synth.get_bgm_fade_multiplier() == 0.0f && "Completed fade-out reaches 0 volume");

        // Test fade-in over 16 frames
        synth.play_track(7); // Town theme
        synth.start_bgm_fade_in(16);
        FF1_ASSERT(synth.is_bgm_fading());
        FF1_ASSERT(synth.get_bgm_fade_multiplier() == 0.0f);

        synth.generate_samples(audio_buf.data(), 8 * 735, 1.0f, 1.0f, 0.0f, AudioMode::ENHANCED_VRC6);
        float in_mid_mult = synth.get_bgm_fade_multiplier();
        FF1_ASSERT(in_mid_mult > 0.3f && in_mid_mult < 0.7f && "Midpoint fade-in multiplier should be ~0.5");
        (void)in_mid_mult;

        synth.generate_samples(audio_buf.data(), 8 * 735, 1.0f, 1.0f, 0.0f, AudioMode::ENHANCED_VRC6);
        FF1_ASSERT(!synth.is_bgm_fading());
        FF1_ASSERT(synth.get_bgm_fade_multiplier() == 1.0f && "Completed fade-in reaches 1.0 volume");

        std::cout << "  -> SUCCESS: Dynamic BGM fade-out and fade-in verified." << std::endl;
    }

    // --- TEST 6: PURIST 1987 MONO CENTERING & BATTLE ENGINE SPATIAL AUDIO ---
    std::cout << "Running Test 6: Purist 1987 Mono Centering and Spatial Audio Toggle..." << std::endl;
    {
        QoLSettings settings;
        settings.apply_preset(GameplayPreset::PURIST_1987);
        FF1_ASSERT(!settings.enable_spatial_stereo_audio);
        FF1_ASSERT(!settings.enable_battle_transitions);
        FF1_ASSERT(!settings.enable_map_fade_transitions);

        DataLoader loader;
        RNG rng;
        BattleEngine battle(loader, rng, &settings);
        FF1_ASSERT(battle.get_spatial_pan(0.5f) == 0.0f);
        FF1_ASSERT(battle.get_spatial_pan(-0.5f) == 0.0f);

        settings.apply_preset(GameplayPreset::MODERN_ENHANCED);
        FF1_ASSERT(settings.enable_spatial_stereo_audio);
        BattleEngine modern_battle(loader, rng, &settings);
        FF1_ASSERT(modern_battle.get_spatial_pan(0.5f) == 0.5f);
        FF1_ASSERT(modern_battle.get_spatial_pan(-0.5f) == -0.5f);

        // Verify that pan = 0.0f generates equal power in L and R
        AudioSynth synth;
        synth.trigger_sfx(SoundEffect::PLAYER_ATTACK, 0.0f);
        std::vector<int16_t> mono_audio(1024 * 2, 0);
        synth.generate_samples(mono_audio.data(), 1024, 1.0f, 0.0f, 1.0f, AudioMode::ENHANCED_VRC6);
        int64_t mono_l = 0, mono_r = 0;
        for (size_t i = 0; i < 1024; ++i) {
            mono_l += std::abs(mono_audio[i * 2]);
            mono_r += std::abs(mono_audio[i * 2 + 1]);
        }
        FF1_ASSERT(std::abs(mono_l - mono_r) < 10 && "Mono audio must have equal energy in L and R channels");

        std::cout << "  -> SUCCESS: Purist 1987 mono centering and BattleEngine spatial audio verified." << std::endl;
    }

    std::cout << "==========================================" << std::endl;
    std::cout << "ALL PHASE 5 VERIFICATION TESTS PASSED (100%)!" << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
