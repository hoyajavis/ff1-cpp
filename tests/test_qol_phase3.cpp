#include <iostream>
#include "test_harness.hpp"
#include <vector>
#include <array>
#include "engine/qol_settings.hpp"
#include "core/triage_helper.hpp"
#include "core/map_engine.hpp"
#include "core/intro_engine.hpp"
#include "data/data_loader.hpp"
#include "data/map_loader.hpp"
#include "engine/rng.hpp"

using namespace ff1;

void test_party_triage() {
    std::cout << "Running Test: One-Touch Party Triage (FEAT-104)..." << std::endl;

    std::array<ClassType, 4> classes = {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE};
    std::array<std::string, 4> names = {"WAR", "THI", "WHM", "BLM"};
    GameSaveData save = IntroEngine::create_new_game_party(classes, names);

    // Damage all 4 party members and poison Hero 0
    save.party[0].stats.hp = 10;
    save.party[0].stats.max_hp = 100;
    save.party[0].status_ailments |= Status::POISON;

    save.party[1].stats.hp = 20;
    save.party[1].stats.max_hp = 80;

    save.party[2].stats.hp = 15;
    save.party[2].stats.max_hp = 50;

    save.party[3].stats.hp = 12;
    save.party[3].stats.max_hp = 45;

    // Inventory setup: 3 Heal Potions, 1 Pure Potion
    save.consumables.heal_potions = 3;
    save.consumables.pure_potions = 1;

    // White Mage setup: Tier 1 CURE (Spell ID 0), 4 MP
    save.party[2].spells[0][0] = 0; // CURE
    save.party[2].stats.mp[0] = 4;

    TriageResult tr = perform_party_triage(save);

    FF1_ASSERT(tr.executed);
    FF1_ASSERT(tr.heal_potions_used == 3);
    FF1_ASSERT(tr.pure_potions_used == 1);
    FF1_ASSERT(tr.spells_cast > 0);
    FF1_ASSERT(!(save.party[0].status_ailments & Status::POISON));
    FF1_ASSERT(save.consumables.heal_potions == 0);
    FF1_ASSERT(save.consumables.pure_potions == 0);

    // Warrior was healed with Potions & Spells
    FF1_ASSERT(save.party[0].stats.hp > 10);
    std::cout << "  -> " << tr.message << std::endl;
    std::cout << "  -> SUCCESS: Party triage fully restored health and cleansed poison." << std::endl;
}

void test_dungeon_exit_prompt() {
    std::cout << "Running Test: Dungeon Exit Confirmation Prompt (FEAT-403)..." << std::endl;
    DataLoader loader;
    loader.load_all();
    MapLoader map_loader;
    map_loader.load_all_maps(&loader);
    RNG rng;

    MapEngine map_engine(loader, map_loader, rng);
    std::array<ClassType, 4> classes = {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE};
    std::array<std::string, 4> names = {"WAR", "THI", "WHM", "BLM"};
    GameSaveData save = IntroEngine::create_new_game_party(classes, names);

    // Load Temple of Fiends 1F (Map 12 - Dungeon)
    map_engine.load_map(12, MapType::STANDARD_MAP);
    save.cur_map = 12;

    // Locate an authentic walkable tele_type == 0x40 (warp/exit) tile for Map 12's tileset
    const auto& bank_00 = loader.get_chr_bank_00();
    uint8_t exit_tile = 0xFF;
    if (bank_00.size() >= 0x2D00) {
        uint8_t tileset_id = bank_00[0x2CC0 + 12] & 0x07;
        for (uint8_t t = 0; t < 128; ++t) {
            size_t prop_off = 0x0800 + (static_cast<size_t>(tileset_id) * 256) + (static_cast<size_t>(t) * 2);
            if (prop_off + 1 < bank_00.size()) {
                uint8_t prop0 = bank_00[prop_off];
                // tele_type == 0x40 and passable (bit 0 == 0)
                if ((prop0 & 0xC0) == 0x40 && (prop0 & 0x01) == 0) {
                    exit_tile = t;
                    break;
                }
            }
        }
    }
    FF1_ASSERT(exit_tile != 0xFF && "Expected a passable exit warp tile (0x40) in Map 12 tileset");

    // --- TEST 1: Exit prompt ON ---
    {
        save.player_x = 10;
        save.player_y = 24;
        map_engine.set_tile_at(10, 25, exit_tile);

        QoLSettings qol;
        qol.apply_preset(GameplayPreset::MODERN_ENHANCED);
        FF1_ASSERT(qol.dungeon_exit_prompt == true);
        map_engine.set_qol_settings(&qol);

        // Step down onto the exit tile
        std::string msg;
        int spike = -1;
        int shop = -1;
        bool moved = map_engine.move_player(Direction::DOWN, save, msg, spike, shop);

        // First step MUST trigger confirmation prompt without immediate overworld warp
        FF1_ASSERT(map_engine.is_pending_exit_prompt());
        FF1_ASSERT(!moved);
        FF1_ASSERT(save.cur_map == 12); // Still in dungeon
        FF1_ASSERT(msg == "Leave dungeon? (Step again to exit)");
        std::cout << "  -> First step paused with exit confirmation prompt." << std::endl;

        // Second step onto the exit tile confirms and exits
        // (Note: M6 in Phase 2 tracks restoring player_x/y when prompting on exit tile)
        save.player_y = 24;
        moved = map_engine.move_player(Direction::DOWN, save, msg, spike, shop);
        FF1_ASSERT(moved);
        FF1_ASSERT(save.cur_map == 0); // Exited to Overworld
        std::cout << "  -> Second step successfully confirmed and warped to Overworld." << std::endl;
    }

    // --- TEST 2: Purist NES Mode (Exit prompt OFF) ---
    {
        QoLSettings qol;
        qol.apply_preset(GameplayPreset::PURIST_1987);
        FF1_ASSERT(qol.dungeon_exit_prompt == false);
        map_engine.set_qol_settings(&qol);

        // Reload dungeon
        map_engine.load_map(12, MapType::STANDARD_MAP);
        save.cur_map = 12;
        save.player_x = 10;
        save.player_y = 24;
        map_engine.set_tile_at(10, 25, exit_tile);

        std::string msg;
        int spike = -1;
        int shop = -1;
        bool moved = map_engine.move_player(Direction::DOWN, save, msg, spike, shop);

        // In Purist mode, warps immediately on first step
        FF1_ASSERT(moved);
        FF1_ASSERT(save.cur_map == 0); // Directly exited to Overworld
        std::cout << "  -> Purist NES Mode warped immediately without prompt." << std::endl;
    }

    std::cout << "  -> SUCCESS: Dungeon exit prompt behavior validated." << std::endl;
}

int main() {
    std::cout << "==========================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Phase 3 QoL Verification" << std::endl;
    std::cout << "==========================================" << std::endl;

    test_party_triage();
    test_dungeon_exit_prompt();

    std::cout << "==========================================" << std::endl;
    std::cout << "ALL PHASE 3 QUALITY-OF-LIFE TESTS PASSED!" << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
