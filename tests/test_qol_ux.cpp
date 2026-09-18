#define SDL_MAIN_HANDLED
#include <iostream>
#include <cassert>
#include <array>
#include <string>
#include "engine/qol_settings.hpp"
#include "engine/audio_engine.hpp"
#include "engine/rng.hpp"
#include "core/intro_engine.hpp"
#include "core/menu_engine.hpp"
#include "core/map_engine.hpp"
#include "data/data_loader.hpp"
#include "data/map_loader.hpp"
#include "state/save_system.hpp"

using namespace ff1;

void test_master_preset_selection() {
    std::cout << "Running Test: 4.1 Master Gameplay Presets (One-Click Setup)..." << std::endl;

    QoLSettings qol;
    IntroEngine intro;
    intro.set_qol_settings(&qol);

    // Initial state: INTRO_STORY -> TITLE_SCREEN
    intro.handle_input(InputKey::START, false);
    assert(intro.get_state() == IntroState::TITLE_SCREEN);

    // Press CONFIRM on NEW GAME (default cursor 1) -> enters PRESET_SELECT
    intro.handle_input(InputKey::CONFIRM, false);
    assert(intro.get_state() == IntroState::PRESET_SELECT);
    assert(intro.get_preset_cursor() == 0); // Default: MODERN ENHANCED

    // 1. Test selecting PURIST 1987 NES (cursor 1)
    intro.handle_input(InputKey::DOWN, false);
    assert(intro.get_preset_cursor() == 1);
    intro.handle_input(InputKey::CONFIRM, false);

    assert(intro.get_state() == IntroState::PARTY_CREATION_CLASS);
    assert(qol.active_preset == GameplayPreset::PURIST_1987);
    assert(qol.retarget_mode == RetargetMode::AUTHENTIC_NES);
    assert(qol.bulk_shop_purchase == false);
    assert(qol.fix_nes_spell_bugs == false);
    assert(qol.enable_dash_sprint == false);

    // 2. Test selecting FAST-FORWARD (cursor 2)
    intro.reset_to_title();
    intro.handle_input(InputKey::CONFIRM, false); // -> PRESET_SELECT
    intro.handle_input(InputKey::DOWN, false); // 1
    intro.handle_input(InputKey::DOWN, false); // 2: FAST-FORWARD
    intro.handle_input(InputKey::CONFIRM, false);

    assert(intro.get_state() == IntroState::PARTY_CREATION_CLASS);
    assert(qol.active_preset == GameplayPreset::FAST_FORWARD);
    assert(qol.turbo_fast_forward == true);
    assert(qol.auto_battle_repeat_turn == true);

    std::cout << "  -> SUCCESS: One-click master presets correctly apply configuration." << std::endl;
}

void test_progressive_disclosure_custom_menu() {
    std::cout << "Running Test: 4.2 Progressive Disclosure Custom Config Submenu..." << std::endl;

    QoLSettings qol;
    IntroEngine intro;
    intro.set_qol_settings(&qol);

    intro.reset_to_title();
    intro.handle_input(InputKey::CONFIRM, false); // -> PRESET_SELECT
    intro.handle_input(InputKey::UP, false);      // Wrap to 3: CUSTOM...
    assert(intro.get_preset_cursor() == 3);

    intro.handle_input(InputKey::CONFIRM, false); // -> CUSTOM_CONFIG
    assert(intro.get_state() == IntroState::CUSTOM_CONFIG);
    assert(intro.get_custom_cursor() == 0); // 0: Widescreen

    // Toggle option 0 (Widescreen 16:9)
    bool prev_ws = qol.widescreen_canvas_426x240;
    intro.handle_input(InputKey::CONFIRM, false);
    assert(qol.widescreen_canvas_426x240 != prev_ws);
    (void)prev_ws;
    assert(qol.active_preset == GameplayPreset::CUSTOM);

    // Navigate to option 3 (Smart Retargeting)
    intro.handle_input(InputKey::DOWN, false); // 1
    intro.handle_input(InputKey::DOWN, false); // 2
    intro.handle_input(InputKey::DOWN, false); // 3: Retargeting
    assert(intro.get_custom_cursor() == 3);

    intro.handle_input(InputKey::CONFIRM, false);
    assert(qol.retarget_mode == RetargetMode::AUTHENTIC_NES);

    // Navigate to DONE (index 11)
    intro.handle_input(InputKey::UP, false); // Wrap to 11
    assert(intro.get_custom_cursor() == 11);
    intro.handle_input(InputKey::CONFIRM, false);

    assert(intro.get_state() == IntroState::PARTY_CREATION_CLASS);

    std::cout << "  -> SUCCESS: Granular custom options toggle accurately and persist." << std::endl;
}

void test_mid_game_realtime_config() {
    std::cout << "Running Test: 4.4 Mid-Game Flexibility & Real-Time Config Switching..." << std::endl;

    DataLoader loader;
    MenuEngine menu(loader);
    QoLSettings qol;
    menu.set_qol_settings(&qol);

    GameSaveData save{};
    std::string msg;
    AudioEngine dummy_audio;
    MapEngine dummy_map(loader, *(new MapLoader()), *(new RNG()));

    // Open Main Menu
    menu.open_main_menu();
    assert(menu.get_state() == MenuState::MAIN_MENU);

    // Navigate to CONFIG (index 5)
    menu.handle_input(InputKey::UP, save, dummy_map, dummy_audio, msg);
    assert(menu.get_main_cursor() == 5); // Wrapped to 5 (CONFIG)

    // Open CONFIG_MENU
    menu.handle_input(InputKey::CONFIRM, save, dummy_map, dummy_audio, msg);
    assert(menu.get_state() == MenuState::CONFIG_MENU);
    assert(menu.get_config_cursor() == 0); // Preset row

    // Cycle preset to PURIST 1987
    menu.handle_input(InputKey::RIGHT, save, dummy_map, dummy_audio, msg);
    assert(qol.active_preset == GameplayPreset::PURIST_1987);
    assert(qol.enable_dash_sprint == false);

    // Move to Option 11 (Dash Sprint) and turn it ON
    menu.handle_input(InputKey::UP, save, dummy_map, dummy_audio, msg); // index 11
    assert(menu.get_config_cursor() == 11);
    menu.handle_input(InputKey::CONFIRM, save, dummy_map, dummy_audio, msg);
    assert(qol.enable_dash_sprint == true);
    assert(qol.active_preset == GameplayPreset::CUSTOM);

    // Exit back to Main Menu
    menu.handle_input(InputKey::CANCEL, save, dummy_map, dummy_audio, msg);
    assert(menu.get_state() == MenuState::MAIN_MENU);

    std::cout << "  -> SUCCESS: Real-time mid-game config switching validated." << std::endl;
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    std::cout << "==========================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Section 4 UX Verification" << std::endl;
    std::cout << "==========================================" << std::endl;

    test_master_preset_selection();
    test_progressive_disclosure_custom_menu();
    test_mid_game_realtime_config();

    std::cout << "==========================================" << std::endl;
    std::cout << "ALL SECTION 4 QUALITY-OF-LIFE UX TESTS PASSED!" << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
