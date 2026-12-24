#include <iostream>
#include "test_harness.hpp"
#include <string>
#include "data/data_loader.hpp"
#include "data/game_types.hpp"
#include "core/shop_engine.hpp"
#include "core/menu_engine.hpp"
#include "core/camping_system.hpp"
#include "core/intro_engine.hpp"
#include "core/spell_inventory.hpp"
#include "engine/rng.hpp"

using namespace ff1;

void test_us_4_1_spellbook_pool_and_memorization() {
    std::cout << "Running Test US-4.1: Spell Materia Party Inventory..." << std::endl;

    DataLoader loader;
    loader.load_all();

    GameSaveData save = IntroEngine::create_new_game_party(
        {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE},
        {"WAR", "THI", "WHM", "BLM"}
    );

    auto& blm = save.party[3]; // Black Mage (index 3)
    FF1_ASSERT(blm.char_class == ClassType::BLACK_MAGE);

    // Tier 1 Black Spells: FIRE=0x04, SLEP=0x05, LOCK=0x06, LIT=0x07
    // Buy 3 spells for BLM -- should fill active slots
    int ci0 = SpellInventory::add_copy(save, 0x04); // FIRE
    int ci1 = SpellInventory::add_copy(save, 0x05); // SLEP
    int ci2 = SpellInventory::add_copy(save, 0x06); // LOCK
    FF1_ASSERT(ci0 >= 0 && ci1 >= 0 && ci2 >= 0);
    SpellInventory::assign(save, ci0, 3, 0, 0);
    SpellInventory::assign(save, ci1, 3, 0, 1);
    SpellInventory::assign(save, ci2, 3, 0, 2);

    // Verify all 3 are in active slots
    FF1_ASSERT(blm.spells[0][0] == 0x04);
    FF1_ASSERT(blm.spells[0][1] == 0x05);
    FF1_ASSERT(blm.spells[0][2] == 0x06);

    // Buy a 4th spell (LIT) -- tier full, stays unassigned in pool
    int ci3 = SpellInventory::add_copy(save, 0x07); // LIT
    FF1_ASSERT(ci3 >= 0);
    // Don't assign yet -- it stays in the pool
    FF1_ASSERT(save.spell_inventory[ci3].equipped_hero == 0xFF);
    FF1_ASSERT(SpellInventory::count_unassigned(save, 0x07) == 1);

    // Active slots still contain FIRE, SLEP, LOCK
    FF1_ASSERT(blm.spells[0][0] == 0x04);
    FF1_ASSERT(blm.spells[0][1] == 0x05);
    FF1_ASSERT(blm.spells[0][2] == 0x06);

    // Swap SLEP (slot 1) with LIT from pool (using SpellInventory::unassign + assign)
    // First unassign SLEP
    SpellInventory::unassign(save, ci1);
    FF1_ASSERT(blm.spells[0][1] == 0xFF);
    // Assign LIT to slot 1
    SpellInventory::assign(save, ci3, 3, 0, 1);
    FF1_ASSERT(blm.spells[0][1] == 0x07); // Now LIT is active!
    std::cout << "  -> Active slots after swap: [" << (int)blm.spells[0][0] << ", " << (int)blm.spells[0][1] << ", " << (int)blm.spells[0][2] << "]" << std::endl;
    std::cout << "  -> SUCCESS: Spell Materia inventory and swap verified." << std::endl;
}

void test_us_4_2_mana_crystals_and_resource_economy() {
    std::cout << "Running Test US-4.2: Mana Crystals & Resource Economy..." << std::endl;

    GameSaveData save = IntroEngine::create_new_game_party(
        {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE},
        {"WAR", "THI", "WHM", "BLM"}
    );

    auto& whm = save.party[2]; // White Mage
    whm.stats.max_mp[0] = 3;
    whm.stats.mp[0] = 0; // Completely depleted Tier 1 MP

    save.consumables.mana_crystals = 2; // Found 2 mana crystals in dungeon

    std::string msg;
    // 1. Use 1st Mana Crystal
    bool used1 = CampingSystem::use_mana_crystal(save, 2, 0, msg);
    FF1_ASSERT(used1);
    FF1_ASSERT(whm.stats.mp[0] == 1);
    FF1_ASSERT(save.consumables.mana_crystals == 1);
    std::cout << "  -> " << msg << std::endl;

    // 2. Use 2nd Mana Crystal
    bool used2 = CampingSystem::use_mana_crystal(save, 2, 0, msg);
    FF1_ASSERT(used2);
    FF1_ASSERT(whm.stats.mp[0] == 2);
    FF1_ASSERT(save.consumables.mana_crystals == 0);
    std::cout << "  -> " << msg << std::endl;

    // 3. Attempt to use when out of crystals
    bool used3 = CampingSystem::use_mana_crystal(save, 2, 0, msg);
    FF1_ASSERT(!used3);
    FF1_ASSERT(whm.stats.mp[0] == 2);
    std::cout << "  -> Empty check: " << msg << std::endl;

    // 4. Give crystal, top off to max (3/3), and attempt overflow
    save.consumables.mana_crystals = 2;
    whm.stats.mp[0] = 3;
    bool used_full = CampingSystem::use_mana_crystal(save, 2, 0, msg);
    FF1_ASSERT(!used_full);
    FF1_ASSERT(whm.stats.mp[0] == 3);
    FF1_ASSERT(save.consumables.mana_crystals == 2); // Not consumed
    std::cout << "  -> Full MP check: " << msg << std::endl;

    // 5. Attempt to use on Fighter with 0 max MP
    bool used_fighter = CampingSystem::use_mana_crystal(save, 0, 0, msg);
    FF1_ASSERT(!used_fighter);
    std::cout << "  -> Non-caster check: " << msg << std::endl;

    std::cout << "  -> SUCCESS: Mana Crystals resource balance mechanics verified." << std::endl;
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    std::cout << "==========================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Sprint 4 Systems Tests" << std::endl;
    std::cout << "==========================================" << std::endl;

    test_us_4_1_spellbook_pool_and_memorization();
    test_us_4_2_mana_crystals_and_resource_economy();

    std::cout << "==========================================" << std::endl;
    std::cout << "ALL SPRINT 4 (SYSTEMS) TESTS PASSED (100%)!" << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
