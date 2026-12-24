#include "test_harness.hpp"
#include <cstring>
#include "data/game_types.hpp"
#include "state/save_system.hpp"
#include "core/spell_inventory.hpp"
#include <cstdio>

using namespace ff1;

static GameSaveData make_party() {
    GameSaveData s;
    s.party[0].name = "BLU";
    s.party[0].char_class = ClassType::BLACK_MAGE;
    s.party[1].name = "WHT";
    s.party[1].char_class = ClassType::WHITE_MAGE;
    s.party[2].name = "WAR";
    s.party[2].char_class = ClassType::WARRIOR;
    s.party[3].name = "RED";
    s.party[3].char_class = ClassType::RED_MAGE;
    s.gold = 99999;
    return s;
}

static void test_add_and_assign() {
    printf("Suite 1: add_copy and assign...\n");
    auto s = make_party();
    // FIRE = spell_id 4 (Black, tier 0)
    int ci = SpellInventory::add_copy(s, 4);
    FF1_ASSERT(ci >= 0);
    FF1_ASSERT(s.spell_inventory[ci].spell_id == 4);
    FF1_ASSERT(s.spell_inventory[ci].equipped_hero == 0xFF);
    bool ok = SpellInventory::assign(s, ci, 0, 0, 0);
    FF1_ASSERT(ok);
    FF1_ASSERT(s.spell_inventory[ci].equipped_hero == 0);
    FF1_ASSERT(s.spell_inventory[ci].equipped_tier == 0);
    FF1_ASSERT(s.spell_inventory[ci].equipped_slot == 0);
    FF1_ASSERT(s.party[0].spells[0][0] == 4);
    printf("  PASS\n");
}

static void test_duplicate_purchase() {
    printf("Suite 2: duplicate purchase for different heroes...\n");
    auto s = make_party();
    int ci0 = SpellInventory::add_copy(s, 4);
    int ci1 = SpellInventory::add_copy(s, 4);
    FF1_ASSERT(ci0 >= 0 && ci1 >= 0 && ci0 != ci1);
    FF1_ASSERT(SpellInventory::assign(s, ci0, 0, 0, 0));
    // hero1 is WHITE_MAGE, cannot learn Black spell — should fail
    bool wm_fail = SpellInventory::assign(s, ci1, 1, 0, 0);
    FF1_ASSERT(!wm_fail);
    // Assign to hero3 RED_MAGE who can learn Black tier 1
    FF1_ASSERT(SpellInventory::assign(s, ci1, 3, 0, 0));
    FF1_ASSERT(s.party[0].spells[0][0] == 4);
    FF1_ASSERT(s.party[3].spells[0][0] == 4);
    auto copies = SpellInventory::get_copies_of(s, 4);
    FF1_ASSERT(copies.size() == 2);
    printf("  PASS\n");
}

static void test_unassign() {
    printf("Suite 3: unassign returns to pool...\n");
    auto s = make_party();
    int ci = SpellInventory::add_copy(s, 4);
    SpellInventory::assign(s, ci, 0, 0, 0);
    FF1_ASSERT(s.party[0].spells[0][0] == 4);
    bool ok = SpellInventory::unassign(s, ci);
    FF1_ASSERT(ok);
    FF1_ASSERT(s.party[0].spells[0][0] == 0xFF);
    FF1_ASSERT(s.spell_inventory[ci].equipped_hero == 0xFF);
    FF1_ASSERT(SpellInventory::count_unassigned(s, 4) == 1);
    printf("  PASS\n");
}

static void test_move() {
    printf("Suite 4: move between heroes...\n");
    auto s = make_party();
    int ci = SpellInventory::add_copy(s, 4);
    SpellInventory::assign(s, ci, 0, 0, 0);
    FF1_ASSERT(s.party[0].spells[0][0] == 4);
    bool ok = SpellInventory::move(s, ci, 3, 0, 0);
    FF1_ASSERT(ok);
    FF1_ASSERT(s.party[0].spells[0][0] == 0xFF);
    FF1_ASSERT(s.party[3].spells[0][0] == 4);
    printf("  PASS\n");
}

static void test_eligibility() {
    printf("Suite 5: class eligibility gate...\n");
    auto s = make_party();
    int ci = SpellInventory::add_copy(s, 4); // FIRE = Black magic
    bool ok = SpellInventory::assign(s, ci, 2, 0, 0); // hero2=WARRIOR
    FF1_ASSERT(!ok);
    FF1_ASSERT(s.spell_inventory[ci].equipped_hero == 0xFF); // still unassigned
    printf("  PASS\n");
}

static void test_cap() {
    printf("Suite 6: inventory cap at 128...\n");
    auto s = make_party();
    for (int i = 0; i < 128; ++i) {
        int ci = SpellInventory::add_copy(s, 4);
        FF1_ASSERT(ci >= 0);
    }
    int ci = SpellInventory::add_copy(s, 4);
    FF1_ASSERT(ci == -1);
    printf("  PASS\n");
}

static void test_sync() {
    printf("Suite 7: sync_hero_spells rebuilds spell array...\n");
    auto s = make_party();
    int ci = SpellInventory::add_copy(s, 4);
    SpellInventory::assign(s, ci, 0, 0, 0);
    // Deliberately corrupt the spell array
    s.party[0].spells[0][0] = 0xFF;
    SpellInventory::sync_hero_spells(s, 0);
    FF1_ASSERT(s.party[0].spells[0][0] == 4);
    printf("  PASS\n");
}

static void test_migrate() {
    printf("Suite 8: migrate_from_hero_spells (v2 save emulation)...\n");
    auto s = make_party();
    // Simulate v2 save: spells embedded directly in hero slots
    s.party[0].spells[0][0] = 4; // FIRE on hero0
    s.party[3].spells[0][0] = 4; // FIRE on hero3 (RED_MAGE)
    SpellInventory::migrate_from_hero_spells(s);
    auto copies = SpellInventory::get_copies_of(s, 4);
    FF1_ASSERT(copies.size() == 2);
    bool found0 = false, found3 = false;
    for (int idx : copies) {
        if (s.spell_inventory[idx].equipped_hero == 0) found0 = true;
        if (s.spell_inventory[idx].equipped_hero == 3) found3 = true;
    }
    FF1_ASSERT(found0);
    FF1_ASSERT(found3);
    printf("  PASS\n");
}

int main() {
    printf("=== test_spell_inventory ===\n");
    test_add_and_assign();
    test_duplicate_purchase();
    test_unassign();
    test_move();
    test_eligibility();
    test_cap();
    test_sync();
    test_migrate();
    printf("All tests passed.\n");
    return 0;
}
