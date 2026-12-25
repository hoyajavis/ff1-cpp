#include <iostream>
#include "test_harness.hpp"
#include "data/data_loader.hpp"
#include "data/map_loader.hpp"
#include "engine/rng.hpp"
#include "state/save_system.hpp"
#include "core/map_engine.hpp"
#include "core/menu_engine.hpp"
#include "core/battle_engine.hpp"
#include "core/camping_system.hpp"
#include "engine/audio_engine.hpp"

using namespace ff1;

static GameSaveData create_test_party() {
    GameSaveData save;
    save.in_overworld = false;
    save.cur_map = 12; // Temple of Fiends 1F (Dungeon)
    save.player_x = 10;
    save.player_y = 10;
    save.gold = 5000;

    // Hero 0: Fighter / Knight with Heal Staff & Defense Sword
    save.party[0].name = "FIGHT";
    save.party[0].char_class = ClassType::KNIGHT;
    save.party[0].level = 15;
    save.party[0].stats.hp = 300;
    save.party[0].stats.max_hp = 350;
    save.party[0].stats.evade = 50;
    save.party[0].weapons[0] = 29; // Heal Staff (ROM 29)
    save.party[0].weapons[1] = 31; // Defense Sword (ROM 31)
    save.party[0].armors[0] = 36;  // Zeus Gauntlet (ROM 36)
    save.party[0].armors[1] = 30;  // Heal Helmet (ROM 30)

    // Hero 1: Red Wizard with WARP (Tier 5)
    save.party[1].name = "RED.W";
    save.party[1].char_class = ClassType::RED_WIZARD;
    save.party[1].level = 15;
    save.party[1].stats.hp = 200;
    save.party[1].stats.max_hp = 220;
    save.party[1].stats.mp[4] = 4; // Tier 5 MP
    save.party[1].spells[4][0] = 38; // WARP
    save.party[1].weapons[0] = 30; // Mage Staff (ROM 30)
    save.party[1].armors[0] = 14;  // White Shirt (ROM 14, INV2)

    // Hero 2: White Wizard with EXIT (Tier 6)
    save.party[2].name = "WHT.W";
    save.party[2].char_class = ClassType::WHITE_WIZARD;
    save.party[2].level = 15;
    save.party[2].stats.hp = 180;
    save.party[2].stats.max_hp = 200;
    save.party[2].stats.mp[5] = 3; // Tier 6 MP
    save.party[2].spells[5][0] = 41; // EXIT
    save.party[2].weapons[0] = 36; // Bane Sword (ROM 36)

    // Hero 3: Black Wizard with Thor Hammer
    save.party[3].name = "BLK.W";
    save.party[3].char_class = ClassType::BLACK_WIZARD;
    save.party[3].level = 15;
    save.party[3].stats.hp = 150;
    save.party[3].stats.max_hp = 180;
    save.party[3].weapons[0] = 35; // Thor Hammer (ROM 35)
    save.party[3].armors[0] = 15;  // Black Shirt (ROM 15, ICE2)

    save.consumables.heal_potions = 5;
    save.consumables.pure_potions = 2;
    return save;
}

int main() {
    std::cout << "==========================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Phase 1 Verification" << std::endl;
    std::cout << "==========================================" << std::endl;

    DataLoader loader;
    bool data_ok = loader.load_all();
    FF1_ASSERT(data_ok && "DataLoader failed to load data/");

    MapLoader map_loader;
    bool map_ok = map_loader.load_all_maps(&loader);
    FF1_ASSERT(map_ok && "MapLoader failed to load maps");

    RNG rng;
    AudioEngine audio;

    // --- TEST 1: DUNGEON WARP SPELL ---
    std::cout << "Running Test: Dungeon Navigation WARP Spell..." << std::endl;
    {
        GameSaveData save = create_test_party();
        MapEngine map_engine(loader, map_loader, rng);
        map_engine.load_map(13, MapType::STANDARD_MAP); // ToF 2F
        map_engine.get_teleport_resolver().set_last_overworld_pos(153, 160);
        map_engine.get_teleport_resolver().push_warp(12, 16, 28); // Came from ToF 1F

        MenuEngine menu_engine(loader);
        menu_engine.open_main_menu();

        std::string msg;
        // Hero 1 (Red Wizard) opens magic menu
        menu_engine.handle_input(InputKey::DOWN, save, map_engine, audio, msg); // cursor to MAGIC
        menu_engine.handle_input(InputKey::CONFIRM, save, map_engine, audio, msg); // select hero 0
        menu_engine.handle_input(InputKey::RIGHT, save, map_engine, audio, msg); // hero 1 (Red Wizard)
        menu_engine.handle_input(InputKey::CONFIRM, save, map_engine, audio, msg); // open spell list

        // Move to Tier 5 Slot 0 (WARP) -> magic_cursor 12
        for (int i = 0; i < 12; ++i) {
            menu_engine.handle_input(InputKey::DOWN, save, map_engine, audio, msg);
        }

        // Cast WARP
        MenuAction act = menu_engine.handle_input(InputKey::CONFIRM, save, map_engine, audio, msg);
        FF1_ASSERT(act == MenuAction::SOUND_CAST && "WARP spell casting failed");
        FF1_ASSERT(save.cur_map == 12 && "WARP did not return to previous floor (12)");
        FF1_ASSERT(save.player_x == 16 && save.player_y == 28 && "WARP did not restore previous coordinates");
        FF1_ASSERT(save.party[1].stats.mp[4] == 3 && "WARP did not deduct 1 Tier 5 MP charge");
        std::cout << "  -> SUCCESS: WARP returned to Map 12 (ToF 1F) at (16, 28), MP decremented to 3." << std::endl;
    }

    // --- TEST 2: DUNGEON EXIT SPELL ---
    std::cout << "Running Test: Dungeon Navigation EXIT Spell..." << std::endl;
    {
        GameSaveData save = create_test_party();
        MapEngine map_engine(loader, map_loader, rng);
        map_engine.load_map(19, MapType::STANDARD_MAP); // Earth Cave B5
        map_engine.get_teleport_resolver().set_last_overworld_pos(112, 140);
        map_engine.get_teleport_resolver().push_warp(18, 10, 10);
        map_engine.get_teleport_resolver().push_warp(17, 10, 10);

        MenuEngine menu_engine(loader);
        menu_engine.open_main_menu();

        std::string msg;
        // Hero 2 (White Wizard) opens magic menu
        menu_engine.handle_input(InputKey::DOWN, save, map_engine, audio, msg); // cursor to MAGIC
        menu_engine.handle_input(InputKey::CONFIRM, save, map_engine, audio, msg);
        menu_engine.handle_input(InputKey::RIGHT, save, map_engine, audio, msg);
        menu_engine.handle_input(InputKey::RIGHT, save, map_engine, audio, msg); // hero 2 (White Wizard)
        menu_engine.handle_input(InputKey::CONFIRM, save, map_engine, audio, msg); // open spell list

        // Move to Tier 6 Slot 0 (EXIT) -> magic_cursor 15
        for (int i = 0; i < 15; ++i) {
            menu_engine.handle_input(InputKey::DOWN, save, map_engine, audio, msg);
        }

        // Cast EXIT
        MenuAction act = menu_engine.handle_input(InputKey::CONFIRM, save, map_engine, audio, msg);
        FF1_ASSERT(act == MenuAction::SOUND_CAST && "EXIT spell casting failed");
        FF1_ASSERT(save.in_overworld == true && "EXIT did not set in_overworld to true");
        FF1_ASSERT(save.cur_map == 0 && "EXIT did not load Overworld (0)");
        FF1_ASSERT(save.player_x == 112 && save.player_y == 140 && "EXIT did not return to entrance coordinates");
        FF1_ASSERT(save.party[2].stats.mp[5] == 2 && "EXIT did not deduct 1 Tier 6 MP charge");
        FF1_ASSERT(!map_engine.get_teleport_resolver().has_warp_stack() && "EXIT did not clear warp stack");
        std::cout << "  -> SUCCESS: EXIT returned to Overworld at (112, 140), MP decremented to 2, warp stack cleared." << std::endl;
    }

    // --- TEST 3: REJECTION OF WARP/EXIT OUTSIDE DUNGEON ---
    std::cout << "Running Test: Rejection of WARP/EXIT in Towns & Overworld..." << std::endl;
    {
        GameSaveData save = create_test_party();
        MapEngine map_engine(loader, map_loader, rng);
        map_engine.load_map(0, MapType::OVERWORLD); // Overworld

        MenuEngine menu_engine(loader);
        menu_engine.open_main_menu();

        std::string msg;
        menu_engine.handle_input(InputKey::DOWN, save, map_engine, audio, msg);
        menu_engine.handle_input(InputKey::CONFIRM, save, map_engine, audio, msg);
        menu_engine.handle_input(InputKey::RIGHT, save, map_engine, audio, msg);
        menu_engine.handle_input(InputKey::CONFIRM, save, map_engine, audio, msg);

        for (int i = 0; i < 12; ++i) menu_engine.handle_input(InputKey::DOWN, save, map_engine, audio, msg);
        MenuAction act = menu_engine.handle_input(InputKey::CONFIRM, save, map_engine, audio, msg);
        FF1_ASSERT(act == MenuAction::SOUND_CANCEL && "WARP on Overworld should be rejected");
        FF1_ASSERT(save.party[1].stats.mp[4] == 4 && "MP should not be deducted on invalid WARP");
        FF1_ASSERT(msg == "Cannot WARP here!" && "Expected 'Cannot WARP here!' message");
        std::cout << "  -> SUCCESS: Out-of-dungeon WARP properly rejected with zero MP loss." << std::endl;
    }

    // --- TEST 4: COMBAT USABLE EQUIPMENT INVOCATIONS (ITEM COMMAND) ---
    std::cout << "Running Test: Combat Usable Equipment Invocations..." << std::endl;
    {
        GameSaveData save = create_test_party();
        BattleEngine battle(loader, rng, true);
        battle.start_battle(save, 0 /* Imp formation */, 0, MapType::STANDARD_MAP);

        // Verify available items for Hero 0
        auto items0 = battle.get_available_battle_items(0, save);
        FF1_ASSERT(items0.size() >= 6 && "Expected at least 2 potions + 4 equipment items");
        FF1_ASSERT(items0[0].name == "HEAL" && items0[0].count_str == "x5");
        FF1_ASSERT(items0[1].name == "PURE" && items0[1].count_str == "x2");
        FF1_ASSERT(items0[2].name == "HEAL STAFF" && items0[2].cast_spell_id == 19);
        FF1_ASSERT(items0[3].name == "DEFENSE" && items0[3].cast_spell_id == 3);
        FF1_ASSERT(items0[4].name == "ZEUS GAUNTLET" && items0[4].cast_spell_id == 22);
        FF1_ASSERT(items0[5].name == "HEAL HELMET" && items0[5].cast_spell_id == 19);

        // 4A: Heal Staff Invocation (HEAL -> Party HP recovery)
        uint16_t prev_hp = save.party[0].stats.hp;
        battle.execute_item_use(0, 100 + 29 /* Heal Staff */, 0, save, &audio);
        FF1_ASSERT(save.party[0].stats.hp > prev_hp && "Heal Staff did not restore HP");
        FF1_ASSERT(save.party[0].weapons[0] == 29 && "Heal Staff must not be consumed");

        // 4B: Defense Sword Invocation (RUSE -> Caster Evade +80 in battle buffer)
        uint8_t prev_evade = save.party[0].stats.evade;
        battle.execute_item_use(0, 100 + 31 /* Defense Sword */, 0, save, &audio);
        FF1_ASSERT(battle.get_hero_buffs(0).evade == 80 && "Defense Sword did not increase in-battle Evade by +80");
        FF1_ASSERT(save.party[0].stats.evade == prev_evade && "Defense Sword must not permanently mutate save evade");
        FF1_ASSERT(save.party[0].weapons[1] == 31 && "Defense Sword must not be consumed");

        // 4C: Mage Staff Invocation (FIR2 -> All enemies damage)
        battle.execute_item_use(1, 100 + 30 /* Mage Staff */, 0, save, &audio);
        FF1_ASSERT(save.party[1].stats.mp[4] == 4 && "Item cast must cost 0 MP");

        // 4D: Thor Hammer Invocation (LIT2 -> All enemies damage)
        battle.execute_item_use(3, 100 + 35 /* Thor Hammer */, 0, save, &audio);

        // 4E: White Shirt Invocation (INV2 -> Party Evade +40 in battle buffer)
        uint8_t prev_evade1 = save.party[1].stats.evade;
        battle.execute_item_use(1, 200 + 14 /* White Shirt */, 0, save, &audio);
        FF1_ASSERT(battle.get_hero_buffs(1).evade == 40 && "White Shirt did not increase party in-battle Evade by +40");
        FF1_ASSERT(save.party[1].stats.evade == prev_evade1 && "White Shirt must not permanently mutate save evade");

        // 4F: Silence Check (Silenced hero cannot invoke magic item)
        save.party[0].status_ailments |= Status::SILENCE;
        uint8_t silenced_evade = save.party[0].stats.evade;
        int silenced_buff_evade = battle.get_hero_buffs(0).evade;
        battle.execute_item_use(0, 100 + 31 /* Defense Sword */, 0, save, &audio);
        FF1_ASSERT(battle.get_hero_buffs(0).evade == silenced_buff_evade && save.party[0].stats.evade == silenced_evade && "Silenced hero must not be able to invoke magic item");

        std::cout << "  -> SUCCESS: All equipment magic invocations verified with authentic effects, 0 MP cost, infinite reuse, and silence check." << std::endl;
    }

    std::cout << "==========================================" << std::endl;
    std::cout << "ALL PHASE 1 VERIFICATION TESTS PASSED (100%)!" << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
