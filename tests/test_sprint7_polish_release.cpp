#include <iostream>
#include "test_harness.hpp"
#include <string>
#include <fstream>
#include "engine/qol_settings.hpp"
#include "engine/audio_engine.hpp"

using namespace ff1;

void test_us_7_1_visual_accessibility() {
    std::cout << "Running Test US-7.1: Visual Accessibility & High-Contrast Modes..." << std::endl;

    QoLSettings qol;
    // Default settings
    FF1_ASSERT(!qol.high_contrast_ui);
    FF1_ASSERT(qol.screen_shake_enabled);

    // Toggle high-contrast UI mode
    qol.high_contrast_ui = true;
    qol.screen_shake_enabled = false;
    FF1_ASSERT(qol.high_contrast_ui);
    FF1_ASSERT(!qol.screen_shake_enabled);

    std::cout << "  -> High-Contrast UI: " << (qol.high_contrast_ui ? "ENABLED" : "DISABLED") << std::endl;
    std::cout << "  -> Screen Shake: " << (qol.screen_shake_enabled ? "ENABLED" : "DISABLED") << std::endl;
    std::cout << "  -> SUCCESS: Visual accessibility and high-contrast flags verified." << std::endl;
}

void test_us_7_2_audio_volume_controls() {
    std::cout << "Running Test US-7.2: Audio Engine Volume Controls & Gain..." << std::endl;

    AudioEngine audio;
    bool init_ok = audio.init();
    FF1_ASSERT(init_ok);

    // Default volume: 100%
    FF1_ASSERT(audio.get_master_volume() == 100);
    FF1_ASSERT(audio.get_bgm_volume() == 100);
    FF1_ASSERT(audio.get_sfx_volume() == 100);

    // Set custom volumes
    audio.set_master_volume(85);
    audio.set_bgm_volume(60);
    audio.set_sfx_volume(75);

    FF1_ASSERT(audio.get_master_volume() == 85);
    FF1_ASSERT(audio.get_bgm_volume() == 60);
    FF1_ASSERT(audio.get_sfx_volume() == 75);

    std::cout << "  -> Master Volume: " << (int)audio.get_master_volume() << "%" << std::endl;
    std::cout << "  -> BGM Volume: " << (int)audio.get_bgm_volume() << "%" << std::endl;
    std::cout << "  -> SFX Volume: " << (int)audio.get_sfx_volume() << "%" << std::endl;
    std::cout << "  -> SUCCESS: Audio volume controls and mixer settings verified." << std::endl;
}

void test_us_7_3_configuration_persistence() {
    std::cout << "Running Test US-7.3: Configuration File Persistence & Serialization..." << std::endl;

    const std::string config_path = "test_sprint7_config.dat";

    // 1. Setup custom config
    QoLSettings config;
    config.active_preset = GameplayPreset::CUSTOM;
    config.crt_shader_enabled = true;
    config.audio_mode = AudioMode::AUTHENTIC_CHIPTUNE;
    config.high_contrast_ui = true;
    config.screen_shake_enabled = false;
    config.master_volume = 80;
    config.bgm_volume = 65;
    config.sfx_volume = 90;
    config.enable_dash_sprint = true;
    config.bulk_shop_purchase = true;

    // 2. Save config
    bool saved = config.save_to_file(config_path);
    FF1_ASSERT(saved);
    std::cout << "  -> Serialized config saved to " << config_path << std::endl;

    // 3. Load into fresh instance
    QoLSettings loaded_config;
    bool loaded = loaded_config.load_from_file(config_path);
    FF1_ASSERT(loaded);

    // 4. Verify deserialized integrity
    FF1_ASSERT(loaded_config.active_preset == GameplayPreset::CUSTOM);
    FF1_ASSERT(loaded_config.crt_shader_enabled == true);
    FF1_ASSERT(loaded_config.audio_mode == AudioMode::AUTHENTIC_CHIPTUNE);
    FF1_ASSERT(loaded_config.high_contrast_ui == true);
    FF1_ASSERT(loaded_config.screen_shake_enabled == false);
    FF1_ASSERT(loaded_config.master_volume == 80);
    FF1_ASSERT(loaded_config.bgm_volume == 65);
    FF1_ASSERT(loaded_config.sfx_volume == 90);
    FF1_ASSERT(loaded_config.enable_dash_sprint == true);
    FF1_ASSERT(loaded_config.bulk_shop_purchase == true);

    // Cleanup test file
    std::remove(config_path.c_str());

    std::cout << "  -> Deserialized config verified: CRT=" << (loaded_config.crt_shader_enabled ? "ON" : "OFF")
              << " | Audio=" << (loaded_config.audio_mode == AudioMode::AUTHENTIC_CHIPTUNE ? "2A03" : "VRC6")
              << " | Master Vol=" << (int)loaded_config.master_volume << "%" << std::endl;
    std::cout << "  -> SUCCESS: Configuration persistence and reload verified." << std::endl;
}

#include "core/menu_engine.hpp"
#include "core/intro_engine.hpp"
#include "core/map_engine.hpp"
#include "data/data_loader.hpp"
#include "engine/rng.hpp"

#include "data/map_loader.hpp"

void test_us_7_4_tabbed_configuration_menus() {
    std::cout << "Running Test US-7.4: Tabbed Configuration Menus & Complete Options..." << std::endl;

    DataLoader loader;
    bool data_ok = loader.load_all();
    FF1_ASSERT(data_ok);
    MapLoader map_loader;
    RNG rng;

    QoLSettings qol;
    MenuEngine menu(loader);
    menu.set_qol_settings(&qol);

    // Open Config Menu
    menu.open_main_menu();
    GameSaveData save;
    MapEngine map_eng(loader, map_loader, rng);
    AudioEngine audio;
    std::string msg;

    // Navigate to CONFIG item (index 5)
    for (int i = 0; i < 5; ++i) {
        menu.handle_input(InputKey::DOWN, save, map_eng, audio, msg);
    }
    FF1_ASSERT(menu.get_main_cursor() == 5);
    menu.handle_input(InputKey::CONFIRM, save, map_eng, audio, msg);
    FF1_ASSERT(menu.get_state() == MenuState::CONFIG_MENU);
    FF1_ASSERT(menu.get_config_tab() == ConfigTab::DISPLAY);

    // 1. In DISPLAY tab: change CRT preset to CURVED
    menu.handle_input(InputKey::RIGHT, save, map_eng, audio, msg);
    FF1_ASSERT(qol.crt_preset == CRTPreset::CURVED_VINTAGE_CRT);
    std::cout << "  -> DISPLAY Tab: CRT preset changed to CURVED_VINTAGE_CRT." << std::endl;

    // 2. Cycle to AUDIO tab via SELECT
    menu.handle_input(InputKey::SELECT, save, map_eng, audio, msg);
    FF1_ASSERT(menu.get_config_tab() == ConfigTab::AUDIO);

    // Toggle Audio mode to AUTHENTIC_CHIPTUNE
    menu.handle_input(InputKey::CONFIRM, save, map_eng, audio, msg);
    FF1_ASSERT(qol.audio_mode == AudioMode::AUTHENTIC_CHIPTUNE);

    // Adjust Master Volume (down by 5%)
    menu.handle_input(InputKey::DOWN, save, map_eng, audio, msg); // channel stealing
    menu.handle_input(InputKey::DOWN, save, map_eng, audio, msg); // master volume (index 2)
    FF1_ASSERT(menu.get_config_cursor() == 2);
    menu.handle_input(InputKey::LEFT, save, map_eng, audio, msg);
    FF1_ASSERT(qol.master_volume == 95);
    std::cout << "  -> AUDIO Tab: Mode toggled to 2A03, Master Volume reduced to 95%." << std::endl;

    // 3. Cycle to GAMEPLAY tab via SELECT
    menu.handle_input(InputKey::SELECT, save, map_eng, audio, msg);
    FF1_ASSERT(menu.get_config_tab() == ConfigTab::GAMEPLAY);

    // 4. Cycle to QOL_UI tab via SELECT
    menu.handle_input(InputKey::SELECT, save, map_eng, audio, msg);
    FF1_ASSERT(menu.get_config_tab() == ConfigTab::QOL_UI);

    // Toggle Shop Quantity Slider (index 0)
    FF1_ASSERT(qol.bulk_shop_purchase == true);
    menu.handle_input(InputKey::CONFIRM, save, map_eng, audio, msg);
    FF1_ASSERT(qol.bulk_shop_purchase == false);
    std::cout << "  -> QOL_UI Tab: Bulk shop toggle mutated." << std::endl;

    // 5. Test IntroEngine custom configuration tab navigation
    IntroEngine intro;
    intro.set_qol_settings(&qol);
    intro.reset_to_title();
    intro.handle_input(InputKey::CONFIRM, false); // New game -> Preset select
    // Move to CUSTOM
    intro.handle_input(InputKey::DOWN, false);
    intro.handle_input(InputKey::DOWN, false);
    intro.handle_input(InputKey::DOWN, false);
    intro.handle_input(InputKey::CONFIRM, false); // Open custom config
    FF1_ASSERT(intro.get_state() == IntroState::CUSTOM_CONFIG);
    FF1_ASSERT(intro.get_custom_tab() == ConfigTab::DISPLAY);

    // Cycle custom tab
    intro.handle_input(InputKey::SELECT, false);
    FF1_ASSERT(intro.get_custom_tab() == ConfigTab::AUDIO);
    std::cout << "  -> IntroEngine Custom Config: Tab navigation verified." << std::endl;

    std::cout << "  -> SUCCESS: Tabbed configuration menus verified across all 4 categories." << std::endl;
}

void test_us_7_5_inn_and_overworld_save_continuity() {
    std::cout << "Running Test US-7.5: Inn & Overworld Save Continuity & Map Resolution..." << std::endl;

    DataLoader loader;
    bool data_ok = loader.load_all();
    FF1_ASSERT(data_ok);

    MapLoader map_loader;
    bool maps_ok = map_loader.load_all_maps(&loader);
    FF1_ASSERT(maps_ok);

    RNG rng;
    MapEngine map_eng(loader, map_loader, rng);

    // 1. Test Conelia Town Inn Save (Standard Map 0 at (7, 21))
    GameSaveData inn_save;
    inn_save.gold = 1000;
    inn_save.cur_map = 0; // Conelia Town
    inn_save.in_overworld = false;
    inn_save.player_x = 7;
    inn_save.player_y = 21;
    inn_save.valid = true;

    const std::string inn_save_path = "test_inn_save.sav";
    bool saved_inn = SaveSystem::save_game(inn_save_path, inn_save);
    FF1_ASSERT(saved_inn);

    GameSaveData loaded_inn;
    bool loaded_ok = SaveSystem::load_game(inn_save_path, loaded_inn);
    FF1_ASSERT(loaded_ok);
    FF1_ASSERT(loaded_inn.in_overworld == false);
    FF1_ASSERT(loaded_inn.cur_map == 0);
    FF1_ASSERT(loaded_inn.player_x == 7);
    FF1_ASSERT(loaded_inn.player_y == 21);

    // Verify correct map is loaded (Conelia Town Standard Map, NOT Overworld)
    map_eng.load_map(loaded_inn.cur_map, loaded_inn.in_overworld ? MapType::OVERWORLD : MapType::STANDARD_MAP);
    FF1_ASSERT(map_eng.get_map_type() == MapType::STANDARD_MAP);
    FF1_ASSERT(map_eng.get_map_name() == "Conelia Town");
    FF1_ASSERT(!map_eng.get_npcs().empty());
    std::cout << "  -> Conelia Inn Save: Successfully loaded into Conelia Town (Map 0, Standard Map) at (7, 21)." << std::endl;

    // 2. Test Overworld Save (e.g. Tent/Cabin on Overworld at (153, 163))
    GameSaveData ow_save;
    ow_save.gold = 1000;
    ow_save.cur_map = 0;
    ow_save.in_overworld = true;
    ow_save.player_x = 153;
    ow_save.player_y = 163;
    ow_save.valid = true;

    const std::string ow_save_path = "test_ow_save.sav";
    bool saved_ow = SaveSystem::save_game(ow_save_path, ow_save);
    FF1_ASSERT(saved_ow);

    GameSaveData loaded_ow;
    bool loaded_ow_ok = SaveSystem::load_game(ow_save_path, loaded_ow);
    FF1_ASSERT(loaded_ow_ok);
    FF1_ASSERT(loaded_ow.in_overworld == true);
    FF1_ASSERT(loaded_ow.cur_map == 0);
    FF1_ASSERT(loaded_ow.player_x == 153);
    FF1_ASSERT(loaded_ow.player_y == 163);

    // Verify Overworld map is loaded with NO town NPCs
    map_eng.load_map(0, MapType::OVERWORLD);
    FF1_ASSERT(map_eng.get_map_type() == MapType::OVERWORLD);
    FF1_ASSERT(map_eng.get_npcs().empty());
    std::cout << "  -> Overworld Save: Successfully loaded into Overworld (256x256) with 0 standard NPCs." << std::endl;

    std::cout << "  -> SUCCESS: Inn and Overworld save continuity verified." << std::endl;
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    std::cout << "==========================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Sprint 7 Polish & Release Tests" << std::endl;
    std::cout << "==========================================" << std::endl;

    test_us_7_1_visual_accessibility();
    test_us_7_2_audio_volume_controls();
    test_us_7_3_configuration_persistence();
    test_us_7_4_tabbed_configuration_menus();
    test_us_7_5_inn_and_overworld_save_continuity();

    std::cout << "==========================================" << std::endl;
    std::cout << "ALL SPRINT 7 (POLISH-RELEASE) TESTS PASSED (100%)!" << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
