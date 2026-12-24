#include "test_harness.hpp"
#include "engine/audio_engine.hpp"
#include "engine/audio_synth.hpp"
#include "engine/input_manager.hpp"
#include "engine/qol_settings.hpp"
#include "engine/rng.hpp"
#include "state/save_system.hpp"
#include "data/data_loader.hpp"
#include "data/map_loader.hpp"
#include "data/game_types.hpp"
#include "core/intro_engine.hpp"
#include "core/map_engine.hpp"
#include "ui/pixel_surface.hpp"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

using namespace ff1;

// Compile-time Rule of Five verification (C2, C3)
static_assert(!std::is_copy_constructible_v<AudioEngine>, "AudioEngine must not be copy-constructible");
static_assert(!std::is_copy_assignable_v<AudioEngine>, "AudioEngine must not be copy-assignable");
static_assert(!std::is_move_constructible_v<AudioEngine>, "AudioEngine must not be move-constructible");
static_assert(!std::is_move_assignable_v<AudioEngine>, "AudioEngine must not be move-assignable");

static_assert(!std::is_copy_constructible_v<InputManager>, "InputManager must not be copy-constructible");
static_assert(!std::is_copy_assignable_v<InputManager>, "InputManager must not be copy-assignable");
static_assert(!std::is_move_constructible_v<InputManager>, "InputManager must not be move-constructible");
static_assert(!std::is_move_assignable_v<InputManager>, "InputManager must not be move-assignable");

static void test_audio_atomics() {
    std::cout << "[Suite 1] AudioEngine & AudioSynth atomic settings..." << std::endl;
    AudioEngine audio;
    audio.set_master_volume(75);
    audio.set_bgm_volume(60);
    audio.set_sfx_volume(85);
    audio.set_audio_mode(AudioMode::AUTHENTIC_CHIPTUNE);
    audio.set_channel_stealing(true);
    audio.set_vehicle_ambient(2);

    FF1_ASSERT(audio.get_master_volume() == 75);
    FF1_ASSERT(audio.get_bgm_volume() == 60);
    FF1_ASSERT(audio.get_sfx_volume() == 85);
    FF1_ASSERT(audio.get_audio_mode() == AudioMode::AUTHENTIC_CHIPTUNE);
    FF1_ASSERT(audio.is_channel_stealing_enabled() == true);
    FF1_ASSERT(audio.get_synth()->get_vehicle_ambient() == VehicleAmbientType::AIRSHIP_PROPELLER);

    audio.set_audio_mode(AudioMode::ENHANCED_VRC6);
    audio.set_channel_stealing(false);
    audio.set_vehicle_ambient(0);
    FF1_ASSERT(audio.get_audio_mode() == AudioMode::ENHANCED_VRC6);
    FF1_ASSERT(audio.is_channel_stealing_enabled() == false);
    FF1_ASSERT(audio.get_synth()->get_vehicle_ambient() == VehicleAmbientType::NONE);
    std::cout << "  PASS" << std::endl;
}

static void test_save_system_v4_and_integrity() {
    std::cout << "[Suite 2] SaveSystem v4 (shared_bag, mana_crystals, CRC32, legacy v3)..." << std::endl;
    const std::string path = "test_p1_save_v4.sav";
    std::remove(path.c_str());

    GameSaveData orig{};
    orig.gold = 54321;
    orig.cur_map = 12;
    orig.in_overworld = false;
    orig.player_x = 16;
    orig.player_y = 20;
    orig.party[0].name = "FIGHT";
    orig.party[0].char_class = ClassType::WARRIOR;
    orig.party[0].level = 10;
    orig.party[1].name = "THIEF";
    orig.party[1].char_class = ClassType::THIEF;
    orig.party[2].name = "WHITE";
    orig.party[2].char_class = ClassType::WHITE_MAGE;
    orig.party[3].name = "BLACK";
    orig.party[3].char_class = ClassType::BLACK_MAGE;
    orig.consumables.mana_crystals = 17;
    orig.shared_bag[0] = {1, 21, 2};
    orig.shared_bag[15] = {2, 9, 1};
    orig.shared_bag[31] = {3, 6, 42};

    FF1_ASSERT(SaveSystem::save_game(path, orig));
    FF1_ASSERT(SaveSystem::has_suspend_save(path));

    // Round-trip load
    GameSaveData loaded{};
    FF1_ASSERT(SaveSystem::load_game(path, loaded));
    FF1_ASSERT(loaded.valid);
    FF1_ASSERT(loaded.gold == 54321);
    FF1_ASSERT(loaded.consumables.mana_crystals == 17);
    FF1_ASSERT(loaded.shared_bag[0].type == 1 && loaded.shared_bag[0].id == 21 && loaded.shared_bag[0].quantity == 2);
    FF1_ASSERT(loaded.shared_bag[15].type == 2 && loaded.shared_bag[15].id == 9 && loaded.shared_bag[15].quantity == 1);
    FF1_ASSERT(loaded.shared_bag[31].type == 3 && loaded.shared_bag[31].id == 6 && loaded.shared_bag[31].quantity == 42);

    // Bit-flip corruption must fail CRC32 and leave caller's GameSaveData untouched
    {
        std::fstream f(path, std::ios::binary | std::ios::in | std::ios::out);
        FF1_ASSERT(f.is_open());
        f.seekg(24, std::ios::beg);
        char b = 0;
        f.get(b);
        f.seekp(24, std::ios::beg);
        f.put(static_cast<char>(b ^ 0x55));
    }
    FF1_ASSERT(!SaveSystem::has_suspend_save(path));
    GameSaveData sentinel{};
    sentinel.gold = 99999;
    sentinel.consumables.mana_crystals = 5;
    FF1_ASSERT(!SaveSystem::load_game(path, sentinel));
    FF1_ASSERT(sentinel.gold == 99999);
    FF1_ASSERT(sentinel.consumables.mana_crystals == 5);

    // Truncated file must fail
    {
        std::ofstream trunc(path, std::ios::binary | std::ios::trunc);
        trunc.write("FF1SAVE\0", 8);
        const uint8_t ver4[4] = {4, 0, 0, 0};
        trunc.write(reinterpret_cast<const char*>(ver4), 4);
        trunc.write("short", 5);
    }
    FF1_ASSERT(!SaveSystem::load_game(path, sentinel));
    FF1_ASSERT(!SaveSystem::has_suspend_save(path));

    // Bare 4-byte "FF1S" stub must be rejected by has_suspend_save
    {
        std::ofstream stub(path, std::ios::binary | std::ios::trunc);
        stub.write("FF1S", 4);
    }
    FF1_ASSERT(!SaveSystem::has_suspend_save(path));

    // Legacy v3 save (strip v4 tail & CRC from a freshly written v4 save and patch version=3)
    FF1_ASSERT(SaveSystem::save_game(path, orig));
    {
        std::ifstream in(path, std::ios::binary | std::ios::ate);
        std::streamsize sz = in.tellg();
        in.seekg(0, std::ios::beg);
        std::string bytes(static_cast<size_t>(sz), '\0');
        in.read(&bytes[0], sz);
        in.close();
        // Remove 1 (mana_crystals) + 96 (shared_bag) + 4 (CRC32) = 101 bytes
        FF1_ASSERT(bytes.size() > 101);
        bytes.resize(bytes.size() - 101);
        bytes[8] = 3; // version = 3
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    }
    GameSaveData legacy_loaded{};
    legacy_loaded.consumables.mana_crystals = 99;
    FF1_ASSERT(SaveSystem::load_game(path, legacy_loaded));
    FF1_ASSERT(legacy_loaded.gold == 54321);
    FF1_ASSERT(legacy_loaded.consumables.mana_crystals == 0);
    FF1_ASSERT(legacy_loaded.shared_bag[0].type == 0);

    std::remove(path.c_str());
    std::cout << "  PASS" << std::endl;
}

static void test_qol_settings_v2_and_clamping() {
    std::cout << "[Suite 3] QoLSettings v2 (5 omitted flags, CRC32, clamping, legacy v1)..." << std::endl;
    const std::string cfg_path = "test_p1_qol_v2.dat";
    std::remove(cfg_path.c_str());

    QoLSettings orig;
    orig.widescreen_canvas_426x240 = true;
    orig.ambient_dungeon_automap = false;
    orig.ambient_party_vitals_hud = false;
    orig.zero_layer_action_trays = false;
    orig.three_pane_shop_ui = false;
    orig.master_volume = 80;
    orig.crt_preset = CRTPreset::CRT_LOTTES;
    orig.quicksave_mode = QuicksaveMode::PERSISTENT;

    FF1_ASSERT(orig.save_to_file(cfg_path));

    QoLSettings loaded;
    FF1_ASSERT(loaded.load_from_file(cfg_path));
    FF1_ASSERT(loaded.widescreen_canvas_426x240 == true);
    FF1_ASSERT(loaded.ambient_dungeon_automap == false);
    FF1_ASSERT(loaded.ambient_party_vitals_hud == false);
    FF1_ASSERT(loaded.zero_layer_action_trays == false);
    FF1_ASSERT(loaded.three_pane_shop_ui == false);
    FF1_ASSERT(loaded.master_volume == 80);
    FF1_ASSERT(loaded.crt_preset == CRTPreset::CRT_LOTTES);
    FF1_ASSERT(loaded.quicksave_mode == QuicksaveMode::PERSISTENT);

    // Corrupt CRC32 must fail and leave caller's settings untouched
    {
        std::fstream f(cfg_path, std::ios::binary | std::ios::in | std::ios::out);
        f.seekg(8, std::ios::beg);
        char b = 0;
        f.get(b);
        f.seekp(8, std::ios::beg);
        f.put(static_cast<char>(b ^ 0xFF));
    }
    QoLSettings untouched;
    untouched.master_volume = 42;
    FF1_ASSERT(!untouched.load_from_file(cfg_path));
    FF1_ASSERT(untouched.master_volume == 42);

    // Legacy v1 file with out-of-range enums & volumes > 100 must load & clamp cleanly
    {
        std::ofstream legacy(cfg_path, std::ios::binary | std::ios::trunc);
        legacy.write("FF1C", 4);
        std::vector<uint8_t> v1(33, 0);
        v1[0] = 99;  // invalid active_preset (not 0xFF sentinel)
        v1[3] = 77;  // invalid crt_preset
        v1[4] = 88;  // invalid audio_mode
        v1[10] = 66; // invalid retarget_mode
        v1[24] = 250; // master_volume > 100
        v1[25] = 200; // bgm_volume > 100
        v1[26] = 150; // sfx_volume > 100
        v1[27] = 55;  // invalid controller_prompt_style
        v1[32] = 44;  // invalid quicksave_mode
        legacy.write(reinterpret_cast<const char*>(v1.data()), static_cast<std::streamsize>(v1.size()));
    }
    QoLSettings clamped;
    FF1_ASSERT(clamped.load_from_file(cfg_path));
    FF1_ASSERT(clamped.active_preset == GameplayPreset::MODERN_ENHANCED);
    FF1_ASSERT(clamped.crt_preset == CRTPreset::AUTHENTIC_CRT);
    FF1_ASSERT(clamped.audio_mode == AudioMode::ENHANCED_VRC6);
    FF1_ASSERT(clamped.retarget_mode == RetargetMode::SMART_RETARGET);
    FF1_ASSERT(clamped.master_volume == 100);
    FF1_ASSERT(clamped.bgm_volume == 100);
    FF1_ASSERT(clamped.sfx_volume == 100);
    FF1_ASSERT(clamped.controller_prompt_style == ControllerPromptStyle::XBOX);
    FF1_ASSERT(clamped.quicksave_mode == QuicksaveMode::SUSPEND);

    std::remove(cfg_path.c_str());
    std::cout << "  PASS" << std::endl;
}

static void test_bounds_ub_and_null_guards() {
    std::cout << "[Suite 4] Bounds, UB & null guards (DataLoader, game_types, PixelSurface, IntroEngine, MapEngine)..." << std::endl;

    // 1. can_class_equip_* shift UB & class >= 12 bypass (C6)
    FF1_ASSERT(!DataLoader::can_class_equip_weapon(ClassType::NONE, 0));
    FF1_ASSERT(!DataLoader::can_class_equip_armor(ClassType::NONE, 0));
    FF1_ASSERT(!DataLoader::can_class_equip_weapon(static_cast<ClassType>(12), 0));
    FF1_ASSERT(!DataLoader::can_class_equip_armor(static_cast<ClassType>(12), 0));
    FF1_ASSERT(!DataLoader::can_class_equip_weapon(ClassType::WARRIOR, 40));
    FF1_ASSERT(!DataLoader::can_class_equip_armor(ClassType::WARRIOR, 40));

    // 2. can_class_learn_spell >= 64 guard (C6)
    FF1_ASSERT(!can_class_learn_spell(ClassType::BLACK_WIZARD, 0xFF));
    FF1_ASSERT(!can_class_learn_spell(ClassType::WHITE_WIZARD, 64));
    FF1_ASSERT(!can_class_learn_spell(ClassType::NONE, 0));

    // 3. DataLoader::get_skill wraparound guard (H2) & decompress_standard_map RLE clamp (H13)
    DataLoader loader("");
    if (loader.load_all()) {
        const auto& sk_ff = loader.get_skill(0xFF);
        FF1_ASSERT(sk_ff.effectivity == 0 && sk_ff.effect == 0 && sk_ff.hit_rate == 0);
        const auto& sk_26 = loader.get_skill(26);
        FF1_ASSERT(sk_26.effectivity == 0 && sk_26.effect == 0 && sk_26.hit_rate == 0);

        for (uint8_t m = 0; m < 64; ++m) {
            auto layout = loader.decompress_standard_map(m);
            FF1_ASSERT(layout.size() <= 4096);
        }
    }

    // 4. PixelSurface negative actual_x must clip rather than wrap to previous scanline (H7)
    std::vector<uint32_t> fb(16 * 16, 0x11223344u);
    PixelSurface surf(fb, 16, 16, 16, -2, 0);
    surf.set_pixel(0, 1, 0xDEADBEEFu); // actual_x = -2, actual_y = 1 -> must NOT touch (14, 0)
    FF1_ASSERT(fb[0 * 16 + 14] == 0x11223344u);
    FF1_ASSERT(surf.get_pixel(0, 1) == 0u);
    surf.set_pixel(2, 1, 0xCAFEBABEu); // actual_x = 0, actual_y = 1 -> valid
    FF1_ASSERT(fb[1 * 16 + 0] == 0xCAFEBABEu);
    FF1_ASSERT(surf.get_pixel(2, 1) == 0xCAFEBABEu);

    // 5. IntroEngine CUSTOM_CONFIG with qol_settings_ == nullptr must not crash (C11)
    IntroEngine intro;
    intro.set_qol_settings(nullptr);
    intro.start_startup_wizard();
    // Navigate PRESET_SELECT cursor 0 -> 3 (CUSTOM...) and confirm
    intro.handle_input(InputKey::DOWN, false);
    intro.handle_input(InputKey::DOWN, false);
    intro.handle_input(InputKey::DOWN, false);
    intro.handle_input(InputKey::CONFIRM, false);
    FF1_ASSERT(intro.get_state() == IntroState::CUSTOM_CONFIG);
    for (int tab = 0; tab < 4; ++tab) {
        intro.handle_input(InputKey::RIGHT, false);
        intro.handle_input(InputKey::CONFIRM, false);
        intro.handle_input(InputKey::SELECT, false);
    }

    // 6. MapEngine with empty bank_00 must safely handle tile/teleport checks without OOB (C11)
    DataLoader empty_loader("");
    MapLoader empty_maps("");
    RNG rng;
    MapEngine map_engine(empty_loader, empty_maps, rng);
    map_engine.load_map(65, MapType::STANDARD_MAP); // out-of-range map_id >= 64
    GameSaveData save{};
    save.player_x = 10;
    save.player_y = 10;
    std::string msg;
    map_engine.move_player(Direction::RIGHT, save, msg);
    map_engine.check_interaction(save, msg);

    std::cout << "  PASS" << std::endl;
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    std::cout << "==================================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Phase 1 Safety & Persistence" << std::endl;
    std::cout << "==================================================" << std::endl;

    test_audio_atomics();
    test_save_system_v4_and_integrity();
    test_qol_settings_v2_and_clamping();
    test_bounds_ub_and_null_guards();

    std::cout << "ALL PHASE 1 SAFETY & PERSISTENCE TESTS PASSED!" << std::endl;
    return 0;
}
