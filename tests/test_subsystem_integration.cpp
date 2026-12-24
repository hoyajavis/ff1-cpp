#include <iostream>
#include "test_harness.hpp"
#include <vector>
#include <string>
#include "data/data_loader.hpp"
#include "data/map_loader.hpp"
#include "engine/rng.hpp"
#include "state/save_system.hpp"
#include "core/shop_engine.hpp"
#include "core/menu_engine.hpp"
#include "core/map_engine.hpp"
#include "core/equipment_manager.hpp"
#include "core/spell_inventory.hpp"

using namespace ff1;

static GameSaveData create_test_party() {
    GameSaveData save;
    save.gold = 50000;

    // Hero 0: Fighter with Shortsword (ID 7) and Chain Mail (ID 17)
    save.party[0].name = "WAR";
    save.party[0].char_class = ClassType::WARRIOR;
    save.party[0].level = 5;
    save.party[0].stats.hp = 150;
    save.party[0].stats.max_hp = 150;
    save.party[0].stats.strength = 15;
    save.party[0].stats.agility = 10;
    save.party[0].weapons[0] = 7; // Shortsword (DMG 15)
    save.party[0].weapon_equipped[0] = true;
    for (int i = 1; i < 4; ++i) save.party[0].weapons[i] = 0xFF;
    save.party[0].armors[0] = 17; // Chain Mail (ABS 15)
    save.party[0].armor_equipped[0] = true;
    for (int i = 1; i < 4; ++i) save.party[0].armors[i] = 0xFF;

    // Hero 1: Thief
    save.party[1].name = "THI";
    save.party[1].char_class = ClassType::THIEF;
    save.party[1].level = 5;
    save.party[1].stats.hp = 120;
    save.party[1].stats.max_hp = 120;
    save.party[1].weapons[0] = 6; // Scimitar (DMG 10)
    save.party[1].weapon_equipped[0] = true;
    for (int i = 1; i < 4; ++i) save.party[1].weapons[i] = 0xFF;
    for (int i = 0; i < 4; ++i) save.party[1].armors[i] = 0xFF;

    // Hero 2: White Mage
    save.party[2].name = "WHT";
    save.party[2].char_class = ClassType::WHITE_MAGE;
    save.party[2].level = 5;
    save.party[2].stats.hp = 100;
    save.party[2].stats.max_hp = 100;
    save.party[2].stats.mp[0] = 4;
    for (int i = 0; i < 4; ++i) save.party[2].weapons[i] = 0xFF;
    for (int i = 0; i < 4; ++i) save.party[2].armors[i] = 0xFF;

    // Hero 3: Black Mage
    save.party[3].name = "BLK";
    save.party[3].char_class = ClassType::BLACK_MAGE;
    save.party[3].level = 5;
    save.party[3].stats.hp = 90;
    save.party[3].stats.max_hp = 90;
    save.party[3].stats.mp[0] = 4;
    for (int i = 0; i < 4; ++i) save.party[3].weapons[i] = 0xFF;
    for (int i = 0; i < 4; ++i) save.party[3].armors[i] = 0xFF;

    save.consumables.heal_potions = 3;
    save.consumables.pure_potions = 1;
    save.key_items_and_flags[static_cast<size_t>(KeyItem::CROWN)] = 1;
    save.key_items_and_flags[static_cast<size_t>(KeyItem::MYSTIC_KEY)] = 1;

    return save;
}

// -------------------------------------------------------------
// Test 1: Shop Direct Equip Flow (US-7.2)
// -------------------------------------------------------------
static void test_shop_direct_equip(const DataLoader& loader) {
    std::cout << "Test 1: Shop Direct Equip Flow (US-7.2)..." << std::endl;
    GameSaveData save = create_test_party();
    EquipmentManager::recalculate_hero_stats(save.party[0], loader);
    uint8_t init_dmg = save.party[0].stats.damage;

    AudioEngine audio;
    ShopEngine shop;
    std::string msg;

    // Coneria Weapon Shop (shop_id = 1)
    shop.open_shop(1, loader, save);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_SELL_EXIT);

    // 1. Select BUY -> BUY_SELECT_ITEM
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_SELECT_ITEM);

    // 2. Select first weapon (Rapier / Dagger in slot 0)
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_CHOOSE_HERO);

    // 3. Choose Hero 0 (Fighter)
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_CONFIRM);

    // 4. Confirm purchase (YES) -> Triggers BUY_DIRECT_EQUIP_CONFIRM
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_DIRECT_EQUIP_CONFIRM && "Expected BUY_DIRECT_EQUIP_CONFIRM mode");

    // 5. Confirm Direct Equip (YES is default sub-cursor 0)
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_SELECT_ITEM && "Expected return to BUY_SELECT_ITEM after direct equip");

    // Verify hero 0 has newly purchased weapon equipped in weapon slot 1
    EquipmentManager::recalculate_hero_stats(save.party[0], loader);
    FF1_ASSERT(save.party[0].weapons[1] != 0xFF && "Purchased weapon should be in slot 1");
    FF1_ASSERT(save.party[0].weapon_equipped[1] == true && "New weapon should be equipped");
    FF1_ASSERT(save.party[0].weapon_equipped[0] == false && "Old weapon should be unequipped");
    std::cout << "  PASS: Direct equip purchased weapon onto Hero 0, old DMG "
              << (int)init_dmg << " -> new DMG " << (int)save.party[0].stats.damage << std::endl;
}

// -------------------------------------------------------------
// Test 2: Inn Spell Materia Assignment Flow (US-4.1, US-7.5)
// -------------------------------------------------------------
static void test_inn_spell_materia_assignment(const DataLoader& loader) {
    std::cout << "Test 2: Inn Spell Materia Assignment Flow (US-7.5)..." << std::endl;
    GameSaveData save = create_test_party();
    AudioEngine audio;
    ShopEngine shop;
    std::string msg;

    // Add FIRE (ID 4) to party spell materia pool
    int copy_fire = SpellInventory::add_copy(save, 4);
    FF1_ASSERT(copy_fire >= 0);

    // Open Coneria Inn (shop_id = 51)
    shop.open_shop(51, loader, save);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::INN_PROMPT);

    // Rest at Inn (YES) -> INN_RESTING
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::INN_RESTING);

    // Wake up from resting -> Transitions to SPELL_ASSIGN_SELECT_HERO because unassigned spells exist!
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::SPELL_ASSIGN_SELECT_HERO);

    // Select Hero 3 (Black Mage): move down 3 times
    shop.handle_shop_input(InputKey::DOWN, save, loader, audio, msg);
    shop.handle_shop_input(InputKey::DOWN, save, loader, audio, msg);
    shop.handle_shop_input(InputKey::DOWN, save, loader, audio, msg);
    FF1_ASSERT(shop.get_shop_cursor() == 3);

    // Confirm Hero 3 -> SPELL_ASSIGN_SELECT_SLOT
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::SPELL_ASSIGN_SELECT_SLOT);
    FF1_ASSERT(shop.get_spell_assign_hero() == 3);

    // Confirm slot 0 (Tier 0 Slot 0) -> SPELL_ASSIGN_SELECT_COPY
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::SPELL_ASSIGN_SELECT_COPY);

    // Confirm assigning FIRE copy
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::SPELL_ASSIGN_SELECT_SLOT);

    // Verify spell was assigned to Black Mage
    FF1_ASSERT(save.party[3].spells[0][0] == 4 && "Black Mage should now have FIRE in Tier 1 Slot 1");
    FF1_ASSERT(save.spell_inventory[copy_fire].equipped_hero == 3);

    std::cout << "  PASS: Spell Materia FIRE successfully assigned to Black Mage via Inn flow" << std::endl;
}

// -------------------------------------------------------------
// Test 3: Shared Bag Item Tabs (US-6.2)
// -------------------------------------------------------------
static void test_item_menu_category_tabs(const DataLoader& loader, const MapLoader& map_loader, RNG& rng) {
    std::cout << "Test 3: Shared Bag Item Tabs (US-6.2)..." << std::endl;
    GameSaveData save = create_test_party();
    AudioEngine audio;
    MapEngine map_engine(loader, map_loader, rng);
    std::string dummy_msg;

    MenuEngine menu(loader);
    menu.open_main_menu();
    FF1_ASSERT(menu.get_state() == MenuState::MAIN_MENU);

    // Open Item Menu
    menu.handle_input(InputKey::CONFIRM, save, map_engine, audio, dummy_msg);
    FF1_ASSERT(menu.get_state() == MenuState::ITEM_MENU);

    // Default tab is ALL
    FF1_ASSERT(menu.get_item_tab() == ItemTab::ALL);

    // Switch Tab to CONSUMABLES via RIGHT
    menu.handle_input(InputKey::RIGHT, save, map_engine, audio, dummy_msg);
    FF1_ASSERT(menu.get_item_tab() == ItemTab::CONSUMABLES);

    // Switch Tab to KEY_ITEMS via RIGHT
    menu.handle_input(InputKey::RIGHT, save, map_engine, audio, dummy_msg);
    FF1_ASSERT(menu.get_item_tab() == ItemTab::KEY_ITEMS);

    // Wrap around to ALL via RIGHT
    menu.handle_input(InputKey::RIGHT, save, map_engine, audio, dummy_msg);
    FF1_ASSERT(menu.get_item_tab() == ItemTab::ALL);

    // Switch Tab to KEY_ITEMS via LEFT
    menu.handle_input(InputKey::LEFT, save, map_engine, audio, dummy_msg);
    FF1_ASSERT(menu.get_item_tab() == ItemTab::KEY_ITEMS);

    std::cout << "  PASS: Item tabs cycle properly between ALL, CONSUMABLES, and KEY_ITEMS" << std::endl;
}

// -------------------------------------------------------------
// Test 4: Post-Battle Hazard & Encounter Grace Period
// -------------------------------------------------------------
static void test_post_battle_grace_period(const DataLoader&, const MapLoader&, RNG& rng) {
    std::cout << "Test 4: Post-Battle Hazard & Encounter Grace Period..." << std::endl;
    // Use unloaded mock loader so mock hazard tile 6 is walkable (bank_00.dat marks tile 6 solid on standard tilesets)
    DataLoader mock_loader;
    MapLoader mock_map_loader;
    MapEngine map(mock_loader, mock_map_loader, rng);
    GameSaveData save = create_test_party();

    // Set grace steps to 2
    map.set_hazard_grace_steps(2);
    FF1_ASSERT(map.get_hazard_grace_steps() == 2);

    // Encounter check must be suppressed during grace
    FF1_ASSERT(!map.check_encounter(VehicleType::WALK) && "Encounter must be suppressed during grace");

    // Setup lava tile at (10, 11)
    map.load_map(4, MapType::STANDARD_MAP); // Mt Gulg or standard map
    save.player_x = 10;
    save.player_y = 10;
    map.set_tile_at(10, 11, 6); // Lava tile south of player

    uint16_t hp_before = save.party[0].stats.hp;
    std::string msg;
    int spike = -1, shop = -1;

    // Step 1: Move south onto lava tile
    bool moved1 = map.move_player(Direction::DOWN, save, msg, spike, shop);
    FF1_ASSERT(moved1);
    FF1_ASSERT(map.get_hazard_grace_steps() == 1);
    FF1_ASSERT(save.party[0].stats.hp == hp_before && "Lava hazard damage must be ignored on grace step 1");
    FF1_ASSERT(!map.check_encounter(VehicleType::WALK) && "Encounter must still be suppressed on grace step 1");

    // Step 2: Move north back to safe tile
    bool moved2 = map.move_player(Direction::UP, save, msg, spike, shop);
    FF1_ASSERT(moved2);
    FF1_ASSERT(map.get_hazard_grace_steps() == 0);

    // Step 3: Grace has expired; moving south onto lava tile again should inflict hazard damage!
    bool moved3 = map.move_player(Direction::DOWN, save, msg, spike, shop);
    FF1_ASSERT(moved3);
    FF1_ASSERT(save.party[0].stats.hp == hp_before - 1 && "Lava hazard damage should apply once grace period ends");

    std::cout << "  PASS: 2-step post-battle grace successfully blocked lava hazard damage and random encounters" << std::endl;
}

// -------------------------------------------------------------
// Test 5: Field Poison Step Damage
// -------------------------------------------------------------
static void test_poison_step_damage(const DataLoader& loader, const MapLoader& map_loader, RNG& rng) {
    std::cout << "Test 5: Field Poison Step Damage..." << std::endl;
    MapEngine map(loader, map_loader, rng);
    GameSaveData save = create_test_party();

    map.load_map(0, MapType::OVERWORLD);
    save.player_x = 153;
    save.player_y = 163;
    map.set_tile_at(153, 164, 0); // Walkable grass south of player
    save.vehicle = static_cast<uint8_t>(VehicleType::WALK);

    // Poison Hero 0
    save.party[0].status_ailments |= Status::POISON;
    uint16_t hp_before = save.party[0].stats.hp;

    std::string msg;
    int spike = -1, shop = -1;
    // Step on foot
    map.move_player(Direction::DOWN, save, msg, spike, shop);
    FF1_ASSERT(save.party[0].stats.hp == hp_before - 1 && "Poisoned hero on foot should lose 1 HP per step");
    FF1_ASSERT(msg.find("Poison") != std::string::npos);

    std::cout << "  PASS: Poison step damage correctly applied on field movement" << std::endl;
}

int main() {
    std::cout << "============================================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Subsystem Integration & Synergy Verification" << std::endl;
    std::cout << "============================================================" << std::endl;

    DataLoader loader;
    bool data_ok = loader.load_all();
    FF1_ASSERT(data_ok && "DataLoader failed to load data/");

    MapLoader map_loader;
    map_loader.load_all_maps(&loader);

    RNG rng;

    test_shop_direct_equip(loader);
    test_inn_spell_materia_assignment(loader);
    test_item_menu_category_tabs(loader, map_loader, rng);
    test_post_battle_grace_period(loader, map_loader, rng);
    test_poison_step_damage(loader, map_loader, rng);

    std::cout << "============================================================" << std::endl;
    std::cout << "All Subsystem Holistic Integration Tests PASSED (5/5 Suites)!" << std::endl;
    std::cout << "============================================================" << std::endl;

    return 0;
}
