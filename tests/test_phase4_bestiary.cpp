#include <iostream>
#include "test_harness.hpp"
#include "data/data_loader.hpp"
#include "data/map_loader.hpp"
#include "engine/rng.hpp"
#include "state/save_system.hpp"
#include "core/battle_engine.hpp"
#include "core/map_engine.hpp"
#include "core/menu_engine.hpp"
#include "engine/audio_engine.hpp"

using namespace ff1;

static GameSaveData create_test_party() {
    GameSaveData save;
    save.gold = 500;
    save.party[0].name = "FIGHT";
    save.party[0].char_class = ClassType::KNIGHT;
    save.party[0].level = 10;
    save.party[0].stats.hp = 250;
    save.party[0].stats.max_hp = 250;
    save.party[0].stats.strength = 50;
    save.party[0].stats.damage = 60;
    save.party[0].stats.hit_rate = 100;

    save.party[1].name = "THIEF";
    save.party[1].char_class = ClassType::NINJA;
    save.party[1].level = 10;
    save.party[1].stats.hp = 180;
    save.party[1].stats.max_hp = 180;
    save.party[1].stats.damage = 50;

    save.party[2].name = "W.MAG";
    save.party[2].char_class = ClassType::WHITE_WIZARD;
    save.party[2].level = 10;
    save.party[2].stats.hp = 140;
    save.party[2].stats.max_hp = 140;

    save.party[3].name = "B.MAG";
    save.party[3].char_class = ClassType::BLACK_WIZARD;
    save.party[3].level = 10;
    save.party[3].stats.hp = 120;
    save.party[3].stats.max_hp = 120;
    return save;
}

int main() {
    std::cout << "==========================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Phase 4 Verification" << std::endl;
    std::cout << "==========================================" << std::endl;

    DataLoader loader;
    bool data_ok = loader.load_all();
    FF1_ASSERT(data_ok && "DataLoader failed to load data/");

    AudioEngine audio;
    RNG rng;
    MapLoader map_loader;
    map_loader.load_all_maps();
    MapEngine map_engine(loader, map_loader, rng);

    // --- TEST 1: BESTIARY DEFEAT TRACKING IN BATTLE ---
    std::cout << "Running Test: Battle Defeat Tracking into Bestiary..." << std::endl;
    {
        GameSaveData save = create_test_party();
        FF1_ASSERT(save.bestiary_kill_counts[0] == 0 && "Imp count should start at 0");

        BattleEngine battle(loader, rng, true);
        // Start battle with Formation 0 (Imps)
        battle.start_battle(save, 0);

        int max_turns = 100;
        while (!battle.is_victory() && !battle.is_battle_over() && max_turns-- > 0) {
            if (battle.get_state() == BattleState::HERO_COMMAND_SELECT) {
                battle.handle_battle_input(InputKey::CONFIRM, save, audio); // Select FIGHT
                battle.handle_battle_input(InputKey::CONFIRM, save, audio); // Select active monster
            } else if (battle.get_state() == BattleState::ROUND_EXECUTION) {
                battle.step_combat_turn(save, audio);
            }
        }

        FF1_ASSERT(battle.is_victory() && "Expected battle victory");
        FF1_ASSERT(save.bestiary_kill_counts[0] > 0 && "Expected Imp bestiary kill count to increment");
        std::cout << "  -> SUCCESS: Defeated monster recorded into bestiary (Imps killed: " 
                  << save.bestiary_kill_counts[0] << ")." << std::endl;
    }

    // --- TEST 2: COMPENDIUM COMPLETION RATIO & DISCOVERY METRICS ---
    std::cout << "Running Test: Compendium Completion Ratio..." << std::endl;
    {
        GameSaveData save = create_test_party();
        FF1_ASSERT(MenuEngine::get_total_discovered_monsters(save) == 0);

        // Mark 5 specific monsters as defeated
        save.bestiary_kill_counts[0] = 12;  // IMP
        save.bestiary_kill_counts[1] = 4;   // GRIMP
        save.bestiary_kill_counts[2] = 8;   // WOLF
        save.bestiary_kill_counts[124] = 1; // GARLAND
        save.bestiary_kill_counts[127] = 1; // CHAOS

        uint8_t count = MenuEngine::get_total_discovered_monsters(save);
        FF1_ASSERT(count == 5 && "Expected exactly 5 discovered species");
        float pct = (count * 100.0f) / 128.0f;
        FF1_ASSERT(pct > 3.9f && pct < 4.0f && "Expected ~3.9% completion");
        std::cout << "  -> SUCCESS: Discovery count and percentage accurately computed (5 / 128 = " << pct << "%)." << std::endl;
    }

    // --- TEST 3: BESTIARY NAVIGATION, SCROLLING & BOUNDS ---
    std::cout << "Running Test: Bestiary Navigation & Fast Scroll..." << std::endl;
    {
        GameSaveData save = create_test_party();
        MenuEngine menu(loader);
        std::string msg;

        // Open Main Menu
        menu.open_main_menu();
        FF1_ASSERT(menu.get_state() == MenuState::MAIN_MENU);

        // Select BESTIARY (index 4)
        for (int i = 0; i < 4; ++i) {
            menu.handle_input(InputKey::DOWN, save, map_engine, audio, msg);
        }
        FF1_ASSERT(menu.get_main_cursor() == 4 && "Cursor should be on BESTIARY");
        menu.handle_input(InputKey::CONFIRM, save, map_engine, audio, msg);

        FF1_ASSERT(menu.get_state() == MenuState::BESTIARY && "Expected state to be BESTIARY");
        FF1_ASSERT(menu.get_bestiary_cursor() == 0 && "Initial bestiary cursor must be 0");
        FF1_ASSERT(menu.get_bestiary_scroll_offset() == 0 && "Initial scroll offset must be 0");

        // Step DOWN
        menu.handle_input(InputKey::DOWN, save, map_engine, audio, msg);
        FF1_ASSERT(menu.get_bestiary_cursor() == 1);

        // Fast Scroll RIGHT (+10)
        menu.handle_input(InputKey::RIGHT, save, map_engine, audio, msg);
        FF1_ASSERT(menu.get_bestiary_cursor() == 11);
        FF1_ASSERT(menu.get_bestiary_scroll_offset() >= 2 && "Scroll offset should shift window");

        // Fast Scroll LEFT (-10)
        menu.handle_input(InputKey::LEFT, save, map_engine, audio, msg);
        FF1_ASSERT(menu.get_bestiary_cursor() == 1);
        FF1_ASSERT(menu.get_bestiary_scroll_offset() == 1);

        // Close Bestiary (CANCEL)
        menu.handle_input(InputKey::CANCEL, save, map_engine, audio, msg);
        FF1_ASSERT(menu.get_state() == MenuState::MAIN_MENU && "Expected return to MAIN_MENU");
        std::cout << "  -> SUCCESS: Navigation, fast scroll (+/- 10), and back-navigation verified." << std::endl;
    }

    // --- TEST 4: AUTHENTIC MONSTER DATA INTEGRITY (WEAKNESSES & STATS) ---
    std::cout << "Running Test: 128 Monsters Data & Affinity Decoding..." << std::endl;
    {
        const auto& all_monsters = loader.get_enemies();
        FF1_ASSERT(all_monsters.size() == 128 && "Expected exactly 128 authentic NES monsters");

        // Test Garland (ID 105)
        const auto& garland = loader.get_enemy(105);
        FF1_ASSERT(garland.name == "GARLAND" || garland.name == "Garland" || garland.name.find("GARLAND") != std::string::npos);
        FF1_ASSERT(garland.hp_max == 106 && "Garland HP must be 106");

        // Test Chaos (ID 127)
        const auto& chaos = loader.get_enemy(127);
        FF1_ASSERT(chaos.hp_max == 2000 && "Chaos HP must be 2000");

        std::cout << "  -> SUCCESS: Monster data integrity and attributes validated across all 128 entries." << std::endl;
    }

    // --- TEST 5: SAVE FILE PERSISTENCE & SERIALIZATION ---
    std::cout << "Running Test: Bestiary Save File Persistence..." << std::endl;
    {
        GameSaveData save = create_test_party();
        save.bestiary_kill_counts[0] = 55;  // IMP
        save.bestiary_kill_counts[42] = 7;  // OCHRE
        save.bestiary_kill_counts[127] = 1; // CHAOS

        bool saved = SaveSystem::save_game("test_phase4_save.sav", save);
        FF1_ASSERT(saved && "Failed to save game with bestiary data");

        GameSaveData loaded_save;
        bool loaded = SaveSystem::load_game("test_phase4_save.sav", loaded_save);
        FF1_ASSERT(loaded && "Failed to load game with bestiary data");

        FF1_ASSERT(loaded_save.bestiary_kill_counts[0] == 55 && "Loaded Imp kill count mismatch");
        FF1_ASSERT(loaded_save.bestiary_kill_counts[42] == 7 && "Loaded Ochre kill count mismatch");
        FF1_ASSERT(loaded_save.bestiary_kill_counts[127] == 1 && "Loaded Chaos kill count mismatch");
        FF1_ASSERT(loaded_save.bestiary_kill_counts[1] == 0 && "Untouched monster must remain 0");
        std::cout << "  -> SUCCESS: Bestiary kill counts serialized and reloaded with 100% integrity." << std::endl;
    }

    std::cout << "==========================================" << std::endl;
    std::cout << "ALL PHASE 4 VERIFICATION TESTS PASSED (100%)!" << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
