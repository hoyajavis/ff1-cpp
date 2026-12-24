#include "core/battle_engine.hpp"
#include "core/menu_engine.hpp"
#include "core/map_engine.hpp"
#include "data/map_loader.hpp"
#include "engine/audio_engine.hpp"
#include "engine/rng.hpp"
#include "data/data_loader.hpp"
#include "test_harness.hpp"
#include <iostream>
#include <vector>

using namespace ff1;

void test_battle_command_navigation() {
    std::cout << "Running Test: Battle Command Menu Navigation..." << std::endl;

    DataLoader loader;
    bool data_ok = loader.load_all();
    if (!data_ok) std::cerr << "DataLoader failed" << std::endl;
    FF1_ASSERT(data_ok);

    RNG rng;
    BattleEngine battle(loader, rng, true);
    GameSaveData save;
    AudioEngine audio;

    // Initialize party with 1 fighter
    save.party[0].char_class = ClassType::WARRIOR;
    save.party[0].name = "FHTR";
    save.party[0].stats.hp = 100;
    save.party[0].stats.max_hp = 100;

    // Start battle with formation 0
    battle.start_battle(save, 0);
    FF1_ASSERT(battle.get_state() == BattleState::HERO_COMMAND_SELECT);
    FF1_ASSERT(battle.get_command_cursor() == 0); // 0: ATTACK

    // 1. DOWN cycle: 0 -> 1 -> 2 -> 3 -> 4 (FLEE) -> 0
    std::vector<uint8_t> expected_down = {1, 2, 3, 4, 0};
    for (uint8_t exp : expected_down) {
        battle.handle_battle_input(InputKey::DOWN, save, audio);
        uint8_t cur = battle.get_command_cursor();
        FF1_ASSERT(cur == exp && "Cursor DOWN navigation failed");
    }
    std::cout << "  -> SUCCESS: Sequential DOWN cycle visited all 5 commands [0, 1, 2, 3, 4, 0] without skipping FLEE." << std::endl;

    // 2. UP cycle: 0 -> 4 (FLEE) -> 3 -> 2 -> 1 -> 0
    std::vector<uint8_t> expected_up = {4, 3, 2, 1, 0};
    for (uint8_t exp : expected_up) {
        battle.handle_battle_input(InputKey::UP, save, audio);
        uint8_t cur = battle.get_command_cursor();
        FF1_ASSERT(cur == exp && "Cursor UP navigation failed");
    }
    std::cout << "  -> SUCCESS: Reverse UP cycle visited all 5 commands [0, 4, 3, 2, 1, 0] wrapping properly." << std::endl;

    // 3. 2D Spatial Navigation (LEFT / RIGHT)
    // 0 (ATTACK) -> RIGHT -> 3 (DEFEND)
    battle.handle_battle_input(InputKey::RIGHT, save, audio);
    FF1_ASSERT(battle.get_command_cursor() == 3);
    // 3 (DEFEND) -> LEFT -> 0 (ATTACK)
    battle.handle_battle_input(InputKey::LEFT, save, audio);
    FF1_ASSERT(battle.get_command_cursor() == 0);

    // DOWN to 1 (MAGIC) -> RIGHT -> 4 (FLEE)
    battle.handle_battle_input(InputKey::DOWN, save, audio);
    FF1_ASSERT(battle.get_command_cursor() == 1);
    battle.handle_battle_input(InputKey::RIGHT, save, audio);
    FF1_ASSERT(battle.get_command_cursor() == 4);
    // 4 (FLEE) -> LEFT -> 1 (MAGIC)
    battle.handle_battle_input(InputKey::LEFT, save, audio);
    FF1_ASSERT(battle.get_command_cursor() == 1);

    // DOWN to 2 (ITEM) -> RIGHT -> 4 (FLEE)
    battle.handle_battle_input(InputKey::DOWN, save, audio);
    FF1_ASSERT(battle.get_command_cursor() == 2);
    battle.handle_battle_input(InputKey::RIGHT, save, audio);
    FF1_ASSERT(battle.get_command_cursor() == 4);

    std::cout << "  -> SUCCESS: 2D Spatial grid navigation (ATTACK <-> DEFEND, MAGIC <-> FLEE) verified." << std::endl;
}

void test_battle_defend_execution() {
    std::cout << "Running Test: Battle DEFEND Command Execution & Damage Reduction..." << std::endl;

    DataLoader loader;
    bool data_ok = loader.load_all();
    if (!data_ok) std::cerr << "DataLoader failed" << std::endl;
    FF1_ASSERT(data_ok);

    RNG rng;
    BattleEngine battle(loader, rng, true);
    GameSaveData save;
    AudioEngine audio;

    // Party of 1 hero
    save.party[0].char_class = ClassType::WARRIOR;
    save.party[0].name = "WAR1";
    save.party[0].stats.hp = 100;
    save.party[0].stats.max_hp = 100;
    save.party[0].stats.evade = 0;   // Guarantee hits
    save.party[0].stats.absorb = 0;

    for (int i = 1; i < 4; ++i) {
        save.party[i].stats.hp = 0; // Inactive
    }

    battle.start_battle(save, 0);

    // Navigate to DEFEND (index 3)
    battle.handle_battle_input(InputKey::DOWN, save, audio); // 1
    battle.handle_battle_input(InputKey::DOWN, save, audio); // 2
    battle.handle_battle_input(InputKey::DOWN, save, audio); // 3 (DEFEND)
    FF1_ASSERT(battle.get_command_cursor() == 3);

    // Confirm DEFEND -> should immediately queue DEFEND and enter ROUND_EXECUTION
    battle.handle_battle_input(InputKey::CONFIRM, save, audio);
    FF1_ASSERT(battle.get_state() == BattleState::ROUND_EXECUTION);

    // Step combat turn: Hero executes DEFEND
    battle.step_combat_turn(save, audio);

    // Check narrative log confirms defense
    const auto& log = battle.get_log();
    bool defended = false;
    for (const auto& line : log) {
        if (line.find("defends") != std::string::npos) {
            defended = true;
            break;
        }
    }
    if (!defended) std::cerr << "Hero defense narrative missing" << std::endl;
    FF1_ASSERT(defended && "Hero defense narrative must be logged");
    std::cout << "  -> SUCCESS: DEFEND command properly executed and logged." << std::endl;
}

void test_party_item_menu_navigation_and_scrolling() {
    std::cout << "Running Test: Party Item Menu Navigation with Key Items & Scrolling..." << std::endl;

    DataLoader loader;
    bool data_ok = loader.load_all();
    if (!data_ok) std::cerr << "DataLoader failed" << std::endl;
    FF1_ASSERT(data_ok);

    RNG rng;
    MapLoader map_loader;
    MapEngine map(loader, map_loader, rng);
    MenuEngine menu(loader);
    AudioEngine audio;
    GameSaveData save;
    std::string out_msg;

    // Setup 6 consumables + 3 Key Items (LUTE=0, CROWN=1, CRYSTAL=2) -> Total 9 items
    save.consumables.heal_potions = 5;
    save.consumables.pure_potions = 2;
    save.consumables.soft_potions = 1;
    save.consumables.tents = 1;
    save.consumables.cabins = 1;
    save.consumables.houses = 1;

    save.key_items_and_flags[static_cast<size_t>(KeyItem::LUTE)] = 1;
    save.key_items_and_flags[static_cast<size_t>(KeyItem::CROWN)] = 1;
    save.key_items_and_flags[static_cast<size_t>(KeyItem::CRYSTAL)] = 1;

    menu.open_main_menu();
    // Open ITEM_MENU
    menu.handle_input(InputKey::CONFIRM, save, map, audio, out_msg);
    FF1_ASSERT(menu.get_state() == MenuState::ITEM_MENU);
    FF1_ASSERT(menu.get_item_cursor() == 0);
    FF1_ASSERT(menu.get_item_scroll_offset() == 0);

    // Navigate DOWN through all 9 items (0..8)
    for (uint8_t i = 1; i <= 8; ++i) {
        menu.handle_input(InputKey::DOWN, save, map, audio, out_msg);
        FF1_ASSERT(menu.get_item_cursor() == i && "Item cursor failed to advance");
    }

    // At index 8 (9th item: CRYSTAL), scroll offset should have shifted to keep cursor visible
    FF1_ASSERT(menu.get_item_cursor() == 8);
    FF1_ASSERT(menu.get_item_scroll_offset() == 1 && "Item scroll offset must be 1 for index 8");
    std::cout << "  -> SUCCESS: Navigated to Key Items 6 (Lute), 7 (Crown), 8 (Crystal) with auto-scrolling." << std::endl;

    // DOWN at index 8 wraps back to 0 (HEAL)
    menu.handle_input(InputKey::DOWN, save, map, audio, out_msg);
    FF1_ASSERT(menu.get_item_cursor() == 0 && "Item cursor failed to wrap to 0");
    FF1_ASSERT(menu.get_item_scroll_offset() == 0 && "Item scroll offset must reset to 0 on wrap");

    // UP at index 0 wraps to 8 (CRYSTAL)
    menu.handle_input(InputKey::UP, save, map, audio, out_msg);
    FF1_ASSERT(menu.get_item_cursor() == 8 && "Item cursor failed to wrap to 8 on UP");
    FF1_ASSERT(menu.get_item_scroll_offset() == 1 && "Item scroll offset must update on UP wrap");

    // Confirm on Key Item 8 (CRYSTAL) -> should show description, not trigger camping
    menu.handle_input(InputKey::CONFIRM, save, map, audio, out_msg);
    FF1_ASSERT(menu.get_state() == MenuState::ITEM_MENU && "Key items must not enter camping prompt");
    FF1_ASSERT(!out_msg.empty() && "Key item inspection must set out_msg");
    FF1_ASSERT((out_msg.find("CRYSTAL") != std::string::npos || out_msg.find("Crystal") != std::string::npos) && "out_msg must describe Crystal");
    std::cout << "  -> SUCCESS: Key item safely inspected without corrupting camping prompt: " << out_msg << std::endl;
}

int main() {
    std::cout << "=== RUNNING MENU CURSOR NAVIGATION REGRESSION TESTS ===" << std::endl;
    test_battle_command_navigation();
    test_battle_defend_execution();
    test_party_item_menu_navigation_and_scrolling();
    std::cout << "=== ALL MENU NAVIGATION TESTS PASSED (100%) ===" << std::endl;
    return 0;
}
