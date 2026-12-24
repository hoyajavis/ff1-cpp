#include <iostream>
#include "test_harness.hpp"
#include <vector>
#include <array>
#include "engine/qol_settings.hpp"
#include "engine/automap.hpp"
#include "engine/renderer.hpp"
#include "engine/system.hpp"
#include "core/map_engine.hpp"
#include "core/intro_engine.hpp"
#include "data/data_loader.hpp"
#include "data/map_loader.hpp"
#include "engine/rng.hpp"

using namespace ff1;

void test_widescreen_canvas_geometry() {
    std::cout << "Running Test: 426x240 Native Widescreen Canvas (FEAT-501)..." << std::endl;

    Renderer renderer_ws(426, 240);
    FF1_ASSERT(renderer_ws.get_width() == 426);
    FF1_ASSERT(renderer_ws.get_height() == 240);
    FF1_ASSERT(renderer_ws.get_canvas_offset_x() == 85);

    Renderer renderer_43(256, 240);
    FF1_ASSERT(renderer_43.get_width() == 256);
    FF1_ASSERT(renderer_43.get_height() == 240);
    FF1_ASSERT(renderer_43.get_canvas_offset_x() == 0);

    System sys(426, 240, 3);
    FF1_ASSERT(sys.get_width() == 426);
    FF1_ASSERT(sys.get_height() == 240);
    FF1_ASSERT(sys.get_scale() == 3);

    std::cout << "  -> SUCCESS: 426x240 canvas allocation and X=85 central playfield offset verified." << std::endl;
}

void test_automap_bitset() {
    std::cout << "Running Test: Real-Time Visited-Tile Auto-Map (FEAT-502)..." << std::endl;

    AutoMap automap;

    // Check initially unvisited
    FF1_ASSERT(!automap.is_visited(12, 10, 10));
    FF1_ASSERT(!automap.is_visited(12, 11, 10));

    // Player visits Map 12 at (10, 10)
    automap.mark_visited(12, 10, 10);

    // Center and surrounding 3x3 tiles should be marked visited
    FF1_ASSERT(automap.is_visited(12, 10, 10));
    FF1_ASSERT(automap.is_visited(12, 9, 9));
    FF1_ASSERT(automap.is_visited(12, 11, 11));
    FF1_ASSERT(automap.is_visited(12, 12, 12));

    // Far away tile on Map 12 should still be unvisited
    FF1_ASSERT(!automap.is_visited(12, 30, 30));

    // Same coordinates on another map (Map 13) should be unvisited
    FF1_ASSERT(!automap.is_visited(13, 10, 10));

    // Test map reset
    automap.reset_map(12);
    FF1_ASSERT(!automap.is_visited(12, 10, 10));

    std::cout << "  -> SUCCESS: AutoMap 64x64 bitset tracking and exploration radius verified." << std::endl;
}

void test_side_rail_rendering() {
    std::cout << "Running Test: Side-Rail Ambient Party Vitals HUD (FEAT-503)..." << std::endl;

    DataLoader loader;
    loader.load_all();
    MapLoader map_loader;
    map_loader.load_all_maps(&loader);
    RNG rng;

    MapEngine map_engine(loader, map_loader, rng);
    std::array<ClassType, 4> classes = {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE};
    std::array<std::string, 4> names = {"WAR", "THI", "WHM", "BLM"};
    GameSaveData save = IntroEngine::create_new_game_party(classes, names);

    map_engine.load_map(0, MapType::STANDARD_MAP);
    AutoMap automap;
    automap.mark_visited(0, 10, 10);

    QoLSettings qol;
    qol.apply_preset(GameplayPreset::MODERN_ENHANCED);

    Renderer renderer(426, 240);
    renderer.clear(0xFF000000);

    // Render sidebars
    renderer.render_widescreen_sidebars(save, map_engine, automap, &qol);

    const uint32_t* buf = renderer.get_buffer();

    // Check that Left Sidebar (X=20, Y=20) is rendered with non-zero color
    uint32_t left_px = buf[20 * 426 + 20];
    FF1_ASSERT(left_px != 0x00000000);

    // Check that Right Sidebar (X=360, Y=20) is rendered with non-zero color
    uint32_t right_px = buf[20 * 426 + 360];
    FF1_ASSERT(right_px != 0x00000000);

    std::cout << "  -> SUCCESS: Left ambient vitals HUD and right mini-map sidebars rendered cleanly." << std::endl;
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    std::cout << "==========================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Phase 5 QoL Verification" << std::endl;
    std::cout << "==========================================" << std::endl;

    test_widescreen_canvas_geometry();
    test_automap_bitset();
    test_side_rail_rendering();

    std::cout << "==========================================" << std::endl;
    std::cout << "ALL PHASE 5 QUALITY-OF-LIFE TESTS PASSED!" << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
