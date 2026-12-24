#include "test_harness.hpp"
#include <cstdio>
#include <fstream>
#include "data/game_types.hpp"
#include "data/data_loader.hpp"
#include "state/save_system.hpp"
#include "engine/qol_settings.hpp"
#include "core/menu_engine.hpp"
#include "core/intro_engine.hpp"
#include "core/map_engine.hpp"
#include "data/map_loader.hpp"
#include "engine/rng.hpp"
#include "engine/audio_engine.hpp"

using namespace ff1;

static GameSaveData make_test_party() {
    GameSaveData s;
    s.party[0].name = "WAR1";
    s.party[0].char_class = ClassType::WARRIOR;
    s.party[0].level = 5;
    s.party[0].stats.hp = 120;
    s.party[0].stats.max_hp = 120;

    s.party[1].name = "THI2";
    s.party[1].char_class = ClassType::THIEF;
    s.party[1].level = 5;

    s.party[2].name = "WHT3";
    s.party[2].char_class = ClassType::WHITE_MAGE;
    s.party[2].level = 5;

    s.party[3].name = "BLK4";
    s.party[3].char_class = ClassType::BLACK_MAGE;
    s.party[3].level = 5;

    s.gold = 12345;
    s.cur_map = 3; // Marsh Cave
    s.player_x = 14;
    s.player_y = 22;
    s.in_overworld = false;
    return s;
}

static void test_qol_preset_quicksave_modes() {
    printf("Suite 1: QoL Preset Quicksave Modes...\n");
    QoLSettings qol;
    // Default modern preset
    FF1_ASSERT(qol.active_preset == GameplayPreset::MODERN_ENHANCED);
    FF1_ASSERT(qol.quicksave_mode == QuicksaveMode::SUSPEND);

    // PURIST preset must disable quicksaving entirely (authentic 1987 NES)
    qol.apply_preset(GameplayPreset::PURIST_1987);
    FF1_ASSERT(qol.active_preset == GameplayPreset::PURIST_1987);
    FF1_ASSERT(qol.quicksave_mode == QuicksaveMode::OFF);

    // FAST_FORWARD preset must enable persistent quicksaving
    qol.apply_preset(GameplayPreset::FAST_FORWARD);
    FF1_ASSERT(qol.active_preset == GameplayPreset::FAST_FORWARD);
    FF1_ASSERT(qol.quicksave_mode == QuicksaveMode::PERSISTENT);

    // Re-apply MODERN preset
    qol.apply_preset(GameplayPreset::MODERN_ENHANCED);
    FF1_ASSERT(qol.active_preset == GameplayPreset::MODERN_ENHANCED);
    FF1_ASSERT(qol.quicksave_mode == QuicksaveMode::SUSPEND);

    printf("  PASS\n");
}

static void test_config_file_io_roundtrip() {
    printf("Suite 2: Config file I/O roundtrip with QuicksaveMode...\n");
    const std::string cfg_path = "test_qol_cfg.dat";

    QoLSettings out_cfg;
    out_cfg.quicksave_mode = QuicksaveMode::PERSISTENT;
    bool saved = out_cfg.save_to_file(cfg_path);
    FF1_ASSERT(saved);

    QoLSettings in_cfg;
    bool loaded = in_cfg.load_from_file(cfg_path);
    FF1_ASSERT(loaded);
    FF1_ASSERT(in_cfg.quicksave_mode == QuicksaveMode::PERSISTENT);

    // Test OFF mode serialization
    out_cfg.quicksave_mode = QuicksaveMode::OFF;
    saved = out_cfg.save_to_file(cfg_path);
    FF1_ASSERT(saved);
    loaded = in_cfg.load_from_file(cfg_path);
    FF1_ASSERT(loaded);
    FF1_ASSERT(in_cfg.quicksave_mode == QuicksaveMode::OFF);

    std::remove(cfg_path.c_str());
    printf("  PASS\n");
}

static void test_suspend_save_and_consume() {
    printf("Suite 3: Suspend Save Bookmark & Single-Use Consumption...\n");
    const std::string suspend_file = "test_quicksave.sav";
    std::remove(suspend_file.c_str()); // ensure clean slate

    FF1_ASSERT(!SaveSystem::has_suspend_save(suspend_file));

    GameSaveData original = make_test_party();
    bool saved = SaveSystem::save_suspend(suspend_file, original);
    FF1_ASSERT(saved);
    FF1_ASSERT(SaveSystem::has_suspend_save(suspend_file));

    // Load and consume (bookmark should be deleted)
    GameSaveData loaded;
    bool load_ok = SaveSystem::load_and_consume_suspend(suspend_file, loaded);
    FF1_ASSERT(load_ok);
    FF1_ASSERT(loaded.gold == 12345);
    FF1_ASSERT(loaded.cur_map == 3);
    FF1_ASSERT(loaded.player_x == 14);
    FF1_ASSERT(loaded.player_y == 22);
    FF1_ASSERT(loaded.party[0].name == "WAR1");
    FF1_ASSERT(loaded.party[0].stats.hp == 120);

    // File MUST be deleted on disk to prevent save-scumming
    FF1_ASSERT(!SaveSystem::has_suspend_save(suspend_file));
    GameSaveData second_attempt;
    bool second_ok = SaveSystem::load_and_consume_suspend(suspend_file, second_attempt);
    FF1_ASSERT(!second_ok); // Second attempt must fail

    printf("  PASS\n");
}

static void test_persistent_save_retention() {
    printf("Suite 4: Persistent Quicksave File Retention...\n");
    const std::string persist_file = "test_persistent.sav";
    std::remove(persist_file.c_str());

    GameSaveData original = make_test_party();
    bool saved = SaveSystem::save_suspend(persist_file, original);
    FF1_ASSERT(saved);
    FF1_ASSERT(SaveSystem::has_suspend_save(persist_file));

    // Load without deleting (persistent mode)
    GameSaveData loaded1;
    bool ok1 = SaveSystem::load_game(persist_file, loaded1);
    FF1_ASSERT(ok1);
    FF1_ASSERT(loaded1.gold == 12345);

    // File MUST still exist for reload
    FF1_ASSERT(SaveSystem::has_suspend_save(persist_file));
    GameSaveData loaded2;
    bool ok2 = SaveSystem::load_game(persist_file, loaded2);
    FF1_ASSERT(ok2);
    FF1_ASSERT(loaded2.gold == 12345);

    // Manual cleanup
    SaveSystem::delete_suspend(persist_file);
    FF1_ASSERT(!SaveSystem::has_suspend_save(persist_file));

    printf("  PASS\n");
}

static void test_menu_engine_quicksave_actions() {
    printf("Suite 5: MenuEngine Quicksave Navigation & Actions...\n");
    DataLoader loader;
    MapLoader map_loader;
    RNG rng;
    MapEngine map_engine(loader, map_loader, rng);
    AudioEngine audio;
    GameSaveData save_data = make_test_party();
    std::string out_msg;

    MenuEngine menu(loader);
    QoLSettings qol;
    menu.set_qol_settings(&qol);

    // 1. Purist / OFF mode: selecting SAVE rejects action
    qol.quicksave_mode = QuicksaveMode::OFF;
    menu.open_main_menu();
    // Navigate down to item 6 (SAVE)
    for (int i = 0; i < 6; ++i) {
        menu.handle_input(InputKey::DOWN, save_data, map_engine, audio, out_msg);
    }
    FF1_ASSERT(menu.get_main_cursor() == 6);
    MenuAction act_off = menu.handle_input(InputKey::CONFIRM, save_data, map_engine, audio, out_msg);
    FF1_ASSERT(act_off == MenuAction::SOUND_CANCEL);
    FF1_ASSERT(out_msg == "Saves only at Inn or Tent.");
    FF1_ASSERT(menu.get_state() == MenuState::MAIN_MENU);

    // 2. Modern / SUSPEND mode: selecting SAVE opens QUICKSAVE_PROMPT
    qol.quicksave_mode = QuicksaveMode::SUSPEND;
    menu.handle_input(InputKey::CONFIRM, save_data, map_engine, audio, out_msg);
    FF1_ASSERT(menu.get_state() == MenuState::QUICKSAVE_PROMPT);
    FF1_ASSERT(menu.get_quicksave_confirm_cursor() == 0); // YES

    // Toggle to NO then back to YES
    menu.handle_input(InputKey::RIGHT, save_data, map_engine, audio, out_msg);
    FF1_ASSERT(menu.get_quicksave_confirm_cursor() == 1); // NO
    menu.handle_input(InputKey::LEFT, save_data, map_engine, audio, out_msg);
    FF1_ASSERT(menu.get_quicksave_confirm_cursor() == 0); // YES

    // Confirm YES in SUSPEND mode -> QUICKSAVE_SUSPEND_TRIGGERED & menu closed
    MenuAction act_suspend = menu.handle_input(InputKey::CONFIRM, save_data, map_engine, audio, out_msg);
    FF1_ASSERT(act_suspend == MenuAction::QUICKSAVE_SUSPEND_TRIGGERED);
    FF1_ASSERT(menu.get_state() == MenuState::CLOSED);

    // 3. Persistent mode: selecting SAVE -> PROMPT -> YES -> QUICKSAVE_PERSISTENT_TRIGGERED
    qol.quicksave_mode = QuicksaveMode::PERSISTENT;
    menu.open_main_menu();
    for (int i = 0; i < 6; ++i) {
        menu.handle_input(InputKey::DOWN, save_data, map_engine, audio, out_msg);
    }
    menu.handle_input(InputKey::CONFIRM, save_data, map_engine, audio, out_msg);
    FF1_ASSERT(menu.get_state() == MenuState::QUICKSAVE_PROMPT);
    MenuAction act_persist = menu.handle_input(InputKey::CONFIRM, save_data, map_engine, audio, out_msg);
    FF1_ASSERT(act_persist == MenuAction::QUICKSAVE_PERSISTENT_TRIGGERED);
    FF1_ASSERT(menu.get_state() == MenuState::MAIN_MENU);

    // 4. Cancel from prompt returns to MAIN_MENU
    menu.handle_input(InputKey::CONFIRM, save_data, map_engine, audio, out_msg);
    FF1_ASSERT(menu.get_state() == MenuState::QUICKSAVE_PROMPT);
    MenuAction act_cancel = menu.handle_input(InputKey::CANCEL, save_data, map_engine, audio, out_msg);
    FF1_ASSERT(act_cancel == MenuAction::SOUND_CANCEL);
    FF1_ASSERT(menu.get_state() == MenuState::MAIN_MENU);

    printf("  PASS\n");
}

static void test_config_tab_qol_ui_quicksave_cycling() {
    printf("Suite 6: Config Menu QOL_UI Quicksave Setting Cycling...\n");
    DataLoader loader;
    MapLoader map_loader;
    RNG rng;
    MapEngine map_engine(loader, map_loader, rng);
    AudioEngine audio;
    GameSaveData save_data = make_test_party();
    std::string out_msg;

    MenuEngine menu(loader);
    QoLSettings qol;
    menu.set_qol_settings(&qol);

    menu.open_main_menu();
    // Open CONFIG menu (cursor index 5)
    for (int i = 0; i < 5; ++i) {
        menu.handle_input(InputKey::DOWN, save_data, map_engine, audio, out_msg);
    }
    menu.handle_input(InputKey::CONFIRM, save_data, map_engine, audio, out_msg);
    FF1_ASSERT(menu.get_state() == MenuState::CONFIG_MENU);

    // Switch to QOL_UI tab (tab 3)
    menu.set_config_tab(ConfigTab::QOL_UI);
    // Navigate to cursor 9 (Quicksave option)
    for (int i = 0; i < 9; ++i) {
        menu.handle_input(InputKey::DOWN, save_data, map_engine, audio, out_msg);
    }
    FF1_ASSERT(menu.get_config_cursor() == 9);

    // Initial value is SUSPEND
    FF1_ASSERT(qol.quicksave_mode == QuicksaveMode::SUSPEND);

    // Cycle right: SUSPEND -> PERSISTENT
    menu.handle_input(InputKey::RIGHT, save_data, map_engine, audio, out_msg);
    FF1_ASSERT(qol.quicksave_mode == QuicksaveMode::PERSISTENT);
    FF1_ASSERT(qol.active_preset == GameplayPreset::CUSTOM);

    // Cycle right: PERSISTENT -> OFF
    menu.handle_input(InputKey::RIGHT, save_data, map_engine, audio, out_msg);
    FF1_ASSERT(qol.quicksave_mode == QuicksaveMode::OFF);

    // Cycle right: OFF -> SUSPEND
    menu.handle_input(InputKey::RIGHT, save_data, map_engine, audio, out_msg);
    FF1_ASSERT(qol.quicksave_mode == QuicksaveMode::SUSPEND);

    // Cycle left: SUSPEND -> OFF
    menu.handle_input(InputKey::LEFT, save_data, map_engine, audio, out_msg);
    FF1_ASSERT(qol.quicksave_mode == QuicksaveMode::OFF);

    printf("  PASS\n");
}

int main() {
    printf("========================================\n");
    printf("RUNNING TEST SUITE: Quicksave / Suspend\n");
    printf("========================================\n");

    test_qol_preset_quicksave_modes();
    test_config_file_io_roundtrip();
    test_suspend_save_and_consume();
    test_persistent_save_retention();
    test_menu_engine_quicksave_actions();
    test_config_tab_qol_ui_quicksave_cycling();

    printf("========================================\n");
    printf("ALL QUICKSAVE TESTS PASSED (6/6 SUITES)\n");
    printf("========================================\n");
    return 0;
}
