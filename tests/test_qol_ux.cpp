#include <iostream>
#include "test_harness.hpp"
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
    FF1_ASSERT(intro.get_state() == IntroState::TITLE_SCREEN);

    // Press CONFIRM on NEW GAME (default cursor 1) -> enters PRESET_SELECT
    intro.handle_input(InputKey::CONFIRM, false);
    FF1_ASSERT(intro.get_state() == IntroState::PRESET_SELECT);
    FF1_ASSERT(intro.get_preset_cursor() == 0); // Default: MODERN ENHANCED

    // 1. Test selecting PURIST 1987 NES (cursor 1)
    intro.handle_input(InputKey::DOWN, false);
    FF1_ASSERT(intro.get_preset_cursor() == 1);
    intro.handle_input(InputKey::CONFIRM, false);

    FF1_ASSERT(intro.get_state() == IntroState::PARTY_CREATION_CLASS);
    FF1_ASSERT(qol.active_preset == GameplayPreset::PURIST_1987);
    FF1_ASSERT(qol.retarget_mode == RetargetMode::AUTHENTIC_NES);
    FF1_ASSERT(qol.bulk_shop_purchase == false);
    FF1_ASSERT(qol.fix_nes_spell_bugs == false);
    FF1_ASSERT(qol.enable_dash_sprint == false);

    // 2. Test selecting FAST-FORWARD (cursor 2)
    intro.reset_to_title();
    intro.handle_input(InputKey::CONFIRM, false); // -> PRESET_SELECT
    intro.handle_input(InputKey::DOWN, false); // 1
    intro.handle_input(InputKey::DOWN, false); // 2: FAST-FORWARD
    intro.handle_input(InputKey::CONFIRM, false);

    FF1_ASSERT(intro.get_state() == IntroState::PARTY_CREATION_CLASS);
    FF1_ASSERT(qol.active_preset == GameplayPreset::FAST_FORWARD);
    FF1_ASSERT(qol.turbo_fast_forward == true);
    FF1_ASSERT(qol.auto_battle_repeat_turn == true);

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
    FF1_ASSERT(intro.get_preset_cursor() == 3);

    intro.handle_input(InputKey::CONFIRM, false); // -> CUSTOM_CONFIG
    FF1_ASSERT(intro.get_state() == IntroState::CUSTOM_CONFIG);
    FF1_ASSERT(intro.get_custom_cursor() == 0); // 0: CRT Preset

    // Toggle option 1 (Widescreen 16:9) on DISPLAY tab
    bool prev_ws = qol.widescreen_canvas_426x240;
    intro.handle_input(InputKey::DOWN, false); // 1: Widescreen
    intro.handle_input(InputKey::CONFIRM, false);
    FF1_ASSERT(qol.widescreen_canvas_426x240 != prev_ws);
    (void)prev_ws;

    // Switch to GAMEPLAY tab (DISPLAY -> AUDIO -> GAMEPLAY)
    intro.handle_input(InputKey::SELECT, false); // AUDIO
    intro.handle_input(InputKey::SELECT, false); // GAMEPLAY
    // Navigate to option 1 (Smart Retargeting)
    intro.handle_input(InputKey::DOWN, false); // 1: Retargeting
    FF1_ASSERT(intro.get_custom_cursor() == 1);

    intro.handle_input(InputKey::CONFIRM, false);
    FF1_ASSERT(qol.retarget_mode == RetargetMode::AUTHENTIC_NES);
    FF1_ASSERT(qol.active_preset == GameplayPreset::CUSTOM);

    // Navigate to DONE (index 6 on GAMEPLAY tab: 6 opts + DONE)
    intro.handle_input(InputKey::UP, false); // 0
    intro.handle_input(InputKey::UP, false); // Wrap to 6: DONE
    FF1_ASSERT(intro.get_custom_cursor() == 6);
    intro.handle_input(InputKey::CONFIRM, false);

    FF1_ASSERT(intro.get_state() == IntroState::PARTY_CREATION_CLASS);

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
    MapLoader dummy_map_loader;
    RNG dummy_rng;
    MapEngine dummy_map(loader, dummy_map_loader, dummy_rng);

    // Open Main Menu
    menu.open_main_menu();
    FF1_ASSERT(menu.get_state() == MenuState::MAIN_MENU);

    // Navigate to CONFIG (index 5 out of 7 items)
    for (int i = 0; i < 5; ++i) {
        menu.handle_input(InputKey::DOWN, save, dummy_map, dummy_audio, msg);
    }
    FF1_ASSERT(menu.get_main_cursor() == 5); // CONFIG

    // Open CONFIG_MENU
    menu.handle_input(InputKey::CONFIRM, save, dummy_map, dummy_audio, msg);
    FF1_ASSERT(menu.get_state() == MenuState::CONFIG_MENU);
    FF1_ASSERT(menu.get_config_cursor() == 0);

    // Switch to GAMEPLAY tab (DISPLAY -> AUDIO -> GAMEPLAY)
    menu.handle_input(InputKey::SELECT, save, dummy_map, dummy_audio, msg); // AUDIO
    menu.handle_input(InputKey::SELECT, save, dummy_map, dummy_audio, msg); // GAMEPLAY
    FF1_ASSERT(menu.get_config_cursor() == 0); // Preset row

    // Cycle preset to PURIST 1987
    menu.handle_input(InputKey::RIGHT, save, dummy_map, dummy_audio, msg);
    FF1_ASSERT(qol.active_preset == GameplayPreset::PURIST_1987);
    FF1_ASSERT(qol.enable_dash_sprint == false);

    // Move to Option 4 (Dash Sprint) and turn it ON
    for (int i = 0; i < 4; ++i) {
        menu.handle_input(InputKey::DOWN, save, dummy_map, dummy_audio, msg);
    }
    FF1_ASSERT(menu.get_config_cursor() == 4);
    menu.handle_input(InputKey::CONFIRM, save, dummy_map, dummy_audio, msg);
    FF1_ASSERT(qol.enable_dash_sprint == true);
    FF1_ASSERT(qol.active_preset == GameplayPreset::CUSTOM);

    // Exit back to Main Menu
    menu.handle_input(InputKey::CANCEL, save, dummy_map, dummy_audio, msg);
    FF1_ASSERT(menu.get_state() == MenuState::MAIN_MENU);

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
