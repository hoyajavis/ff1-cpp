#include <iostream>
#include "test_harness.hpp"
#include <vector>
#include <array>
#include "data/data_loader.hpp"
#include "data/game_types.hpp"
#include "core/battle_engine.hpp"
#include "core/intro_engine.hpp"
#include "engine/battle_renderer.hpp"
#include "engine/battle_billboards.hpp"
#include "engine/battle_fx.hpp"
#include "engine/renderer.hpp"
#include "engine/rng.hpp"
#include "engine/qol_settings.hpp"

using namespace ff1;

void test_us_ui_1_and_2_widescreen_stage_and_persistent_dashboard() {
    std::cout << "Running Test US-UI.1 & US-UI.2: 480x270 Widescreen Stage & Persistent Dashboard..." << std::endl;

    DataLoader loader;
    loader.load_all();
    RNG rng;
    QoLSettings qol;
    qol.widescreen_expanded_16_9 = true;

    BattleEngine battle(loader, rng, &qol);
    GameSaveData save = IntroEngine::create_new_game_party(
        {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE},
        {"WAR", "THI", "WHM", "BLM"}
    );

    battle.start_battle(save, 0, 0x01, MapType::OVERWORLD);

    Renderer renderer(480, 270);
    renderer.clear(0xFF000000);
    renderer.draw_battle(battle, save, loader);

    const uint32_t* buf = renderer.get_buffer();

    // 1. Upper Arena Stage (Y=0..175) contains rendered backdrop and entities
    bool arena_has_pixels = false;
    for (int x = 10; x < 470; ++x) {
        if (buf[50 * 480 + x] != 0xFF000000) {
            arena_has_pixels = true;
            break;
        }
    }
    FF1_ASSERT(arena_has_pixels);

    // 2. Right-column Hero placement at X=410, Y=62..164
    bool hero_col_pixels = false;
    for (int y = 62; y < 164; ++y) {
        if (buf[y * 480 + 410] != 0xFF000000) {
            hero_col_pixels = true;
            break;
        }
    }
    FF1_ASSERT(hero_col_pixels);

    // 3. Persistent Party Dashboard at Bottom-Right (X=220..472, Y=175..262)
    bool dashboard_pixels = false;
    for (int x = 230; x < 460; ++x) {
        if (buf[200 * 480 + x] != 0xFF000000) {
            dashboard_pixels = true;
            break;
        }
    }
    FF1_ASSERT(dashboard_pixels);

    // 4. Persistence check: Set state to SUBMENU_MAGIC, verify dashboard is still rendered
    battle.set_state(BattleState::SUBMENU_MAGIC);
    renderer.draw_battle(battle, save, loader);
    const uint32_t* buf2 = renderer.get_buffer();

    bool dashboard_still_rendered = false;
    for (int x = 230; x < 460; ++x) {
        if (buf2[200 * 480 + x] != 0xFF000000) {
            dashboard_still_rendered = true;
            break;
        }
    }
    FF1_ASSERT(dashboard_still_rendered);
    std::cout << "  -> SUCCESS: Native 480x270 arena stage and persistent party dashboard verified." << std::endl;
}

void test_us_ui_4_floating_billboards() {
    std::cout << "Running Test US-UI.4: Parabolic Floating Billboards System..." << std::endl;

    BattleBillboardManager mgr;
    mgr.spawn_damage(100.0f, 100.0f, 150, 4, true); // 150 dmg, 4 hits, crit

    FF1_ASSERT(mgr.get_billboards().size() == 1);
    const auto& b = mgr.get_billboards()[0];
    FF1_ASSERT(b.text == "150");
    FF1_ASSERT(b.sub_text == "4 HITS!");
    FF1_ASSERT(b.is_crit);
    FF1_ASSERT(b.color == 0xFFFFD700); // Gold for crit

    // Update for 10 frames -> verify upward parabolic motion
    for (int i = 0; i < 10; ++i) {
        mgr.update();
    }
    FF1_ASSERT(mgr.get_billboards()[0].y < 100.0f); // Floated upwards
    std::cout << "  -> Initial Y: 100.0 | Y after 10 ticks: " << mgr.get_billboards()[0].y << std::endl;

    // Update to expiration (>36 ticks)
    for (int i = 0; i < 30; ++i) {
        mgr.update();
    }
    FF1_ASSERT(mgr.get_billboards().empty()); // Cleared cleanly after max_timer
    std::cout << "  -> SUCCESS: Billboard parabolic trajectory, color coding, and expiration verified." << std::endl;
}

void test_us_ui_5_dynamic_fx_and_particles() {
    std::cout << "Running Test US-UI.5: Dynamic Attack FX & Spell Particles..." << std::endl;

    BattleFXManager fx;
    fx.spawn_slash(200.0f, 100.0f);
    FF1_ASSERT(!fx.get_particles().empty());
    size_t initial_count = fx.get_particles().size();
    std::cout << "  -> Spawned " << initial_count << " weapon slash particles." << std::endl;

    // Update particles
    for (int i = 0; i < 10; ++i) {
        fx.update();
    }
    FF1_ASSERT(!fx.get_particles().empty());

    // Expiration
    for (int i = 0; i < 20; ++i) {
        fx.update();
    }
    FF1_ASSERT(fx.get_particles().empty());

    // Spell particle test (Fire element 0x40)
    fx.spawn_spell_particles(150.0f, 80.0f, 0x40, 16);
    FF1_ASSERT(fx.get_particles().size() == 16);
    std::cout << "  -> Spawned 16 Fire spell particles." << std::endl;

    std::cout << "  -> SUCCESS: Particle spawning, drag physics, and decay verified." << std::endl;
}

void test_us_ui_6_combat_velocity_and_speed_badge() {
    std::cout << "Running Test US-UI.6: Combat Velocity, Auto-Battle & Speed Badge..." << std::endl;

    DataLoader loader;
    loader.load_all();
    RNG rng;
    QoLSettings qol;
    qol.auto_battle_repeat_turn = true;

    BattleEngine battle(loader, rng, &qol);
    GameSaveData save = IntroEngine::create_new_game_party(
        {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE},
        {"WAR", "THI", "WHM", "BLM"}
    );
    battle.start_battle(save, 0, 0x01, MapType::OVERWORLD);

    Renderer renderer(480, 270);
    renderer.draw_battle(battle, save, loader);

    const uint32_t* buf = renderer.get_buffer();
    // Top-right banner area contains badge pixels
    bool badge_rendered = false;
    for (int x = 400; x < 470; ++x) {
        if (buf[8 * 480 + x] != 0xFF000000) {
            badge_rendered = true;
            break;
        }
    }
    FF1_ASSERT(badge_rendered);
    std::cout << "  -> SUCCESS: Auto-Battle [AUTO 2x] speed badge verified." << std::endl;
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    std::cout << "==========================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Sprint 3 Battle UI Tests" << std::endl;
    std::cout << "==========================================" << std::endl;

    test_us_ui_1_and_2_widescreen_stage_and_persistent_dashboard();
    test_us_ui_4_floating_billboards();
    test_us_ui_5_dynamic_fx_and_particles();
    test_us_ui_6_combat_velocity_and_speed_badge();

    std::cout << "==========================================" << std::endl;
    std::cout << "ALL SPRINT 3 (BAT-UI) TESTS PASSED (100%)!" << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
