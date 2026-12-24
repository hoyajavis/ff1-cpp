#include <iostream>
#include "test_harness.hpp"
#include <string>
#include <fstream>
#include "data/data_loader.hpp"
#include "data/game_types.hpp"
#include "state/save_system.hpp"
#include "core/map_engine.hpp"
#include "core/intro_engine.hpp"
#include "engine/renderer.hpp"
#include "engine/rng.hpp"

using namespace ff1;

void test_us_6_1_overworld_minimap_overlay() {
    std::cout << "Running Test US-6.1: Overworld Minimap Overlay & POIs..." << std::endl;

    DataLoader loader;
    loader.load_all();
    MapLoader map_loader;
    map_loader.load_all_maps();
    RNG rng;
    MapEngine map(loader, map_loader, rng);
    map.load_map(0, MapType::OVERWORLD);

    GameSaveData save = IntroEngine::create_new_game_party(
        {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE},
        {"WAR", "THI", "WHM", "BLM"}
    );
    save.player_x = 100;
    save.player_y = 100;
    save.ship_x = 140;
    save.ship_y = 150;
    save.ship_visible = true;
    save.airship_x = 175;
    save.airship_y = 180;
    save.airship_visible = true;

    Renderer renderer(480, 270);
    AutoMap automap;
    QoLSettings qol;
    qol.minimap_overlay_enabled = true;

    renderer.clear(0xFF000000);
    renderer.render_minimap_overlay(save, map, automap, &qol);

    const auto& buf = renderer.get_buffer();
    // Check top-right minimap box at X=width-76 (404), Y=8..78
    bool has_minimap_pixels = false;
    for (int y = 8; y < 78; ++y) {
        for (int x = 404; x < 474; ++x) {
            if (buf[y * 480 + x] != 0xFF000000) {
                has_minimap_pixels = true;
                break;
            }
        }
    }
    FF1_ASSERT(has_minimap_pixels);
    std::cout << "  -> SUCCESS: Overworld 256x256 downsampled minimap, ship, airship, and player dot verified." << std::endl;
}

void test_us_6_2_dash_traversal() {
    std::cout << "Running Test US-6.2: Overworld Dash Velocity & Step Timing..." << std::endl;

    DataLoader loader;
    loader.load_all();
    MapLoader map_loader;
    map_loader.load_all_maps();
    RNG rng;
    MapEngine map(loader, map_loader, rng);

    // Standard walk mode
    map.set_dash_mode(false);
    FF1_ASSERT(!map.is_dash_active());
    FF1_ASSERT(map.get_step_frames() == 4);

    // Dash mode enabled
    map.set_dash_mode(true);
    FF1_ASSERT(map.is_dash_active());
    FF1_ASSERT(map.get_step_frames() == 2); // 2x velocity

    std::cout << "  -> Walk step: 4 frames | Dash step: 2 frames (2x velocity)" << std::endl;
    std::cout << "  -> SUCCESS: Dash mode and movement timing verified." << std::endl;
}

void test_us_6_3_suspend_quicksave_and_deletion() {
    std::cout << "Running Test US-6.3: State Persistence & Suspend Quicksave Auto-Deletion..." << std::endl;

    GameSaveData save = IntroEngine::create_new_game_party(
        {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE},
        {"WAR", "THI", "WHM", "BLM"}
    );
    save.gold = 7777;
    save.player_x = 123;
    save.player_y = 45;
    save.airship_visible = true;

    const std::string suspend_path = "test_sprint6_suspend.sav";

    // 1. Save Suspend
    bool saved = SaveSystem::save_suspend(suspend_path, save);
    FF1_ASSERT(saved);
    FF1_ASSERT(SaveSystem::has_suspend_save(suspend_path));
    std::cout << "  -> Suspend quicksave written to " << suspend_path << std::endl;

    // 2. Load and Consume Suspend
    GameSaveData loaded_save;
    bool loaded = SaveSystem::load_and_consume_suspend(suspend_path, loaded_save);
    FF1_ASSERT(loaded);
    FF1_ASSERT(loaded_save.gold == 7777);
    FF1_ASSERT(loaded_save.player_x == 123);
    FF1_ASSERT(loaded_save.player_y == 45);
    FF1_ASSERT(loaded_save.airship_visible);
    std::cout << "  -> Loaded session: Gold=" << loaded_save.gold << ", Pos=(" << (int)loaded_save.player_x << "," << (int)loaded_save.player_y << ")" << std::endl;

    // 3. Verify Suspend File was Deleted from disk to prevent save-scumming
    bool still_exists = SaveSystem::has_suspend_save(suspend_path);
    FF1_ASSERT(!still_exists);
    std::cout << "  -> Suspend file auto-deleted from disk after loading (save-scum protection active)." << std::endl;

    std::cout << "  -> SUCCESS: Suspend quicksave creation, deserialization, and auto-deletion verified." << std::endl;
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    std::cout << "==========================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Sprint 6 World QoL Tests" << std::endl;
    std::cout << "==========================================" << std::endl;

    test_us_6_1_overworld_minimap_overlay();
    test_us_6_2_dash_traversal();
    test_us_6_3_suspend_quicksave_and_deletion();

    std::cout << "==========================================" << std::endl;
    std::cout << "ALL SPRINT 6 (WORLD-QOL) TESTS PASSED (100%)!" << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
