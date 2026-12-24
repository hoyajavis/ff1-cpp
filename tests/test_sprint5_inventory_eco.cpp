#include <iostream>
#include "test_harness.hpp"
#include <string>
#include "data/data_loader.hpp"
#include "data/game_types.hpp"
#include "core/equipment_manager.hpp"
#include "core/shop_engine.hpp"
#include "core/intro_engine.hpp"
#include "engine/rng.hpp"

using namespace ff1;

void test_us_5_1_shared_party_bag_and_transfers() {
    std::cout << "Running Test US-5.1: Shared Party Bag (32 Slots) & Transfers..." << std::endl;

    DataLoader loader;
    loader.load_all();

    GameSaveData save = IntroEngine::create_new_game_party(
        {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE},
        {"WAR", "THI", "WHM", "BLM"}
    );

    auto& war = save.party[0];
    war.weapons[0] = 0; // Wooden Nunchaku / Club
    war.weapon_equipped[0] = true;
    EquipmentManager::recalculate_hero_stats(war, loader);

    // 1. Add weapon to shared bag
    bool added1 = EquipmentManager::add_to_shared_bag(save, 1, 15, 1); // Silver Sword (ID 15)
    FF1_ASSERT(added1);
    FF1_ASSERT(save.shared_bag[0].type == 1);
    FF1_ASSERT(save.shared_bag[0].id == 15);
    FF1_ASSERT(save.shared_bag[0].quantity == 1);

    // 2. Transfer Warrior's equipped weapon to bag
    bool transferred_to_bag = EquipmentManager::transfer_char_weapon_to_bag(save, 0, 0);
    FF1_ASSERT(transferred_to_bag);
    FF1_ASSERT(war.weapons[0] == 0xFF);
    FF1_ASSERT(!war.weapon_equipped[0]);
    FF1_ASSERT(save.shared_bag[1].type == 1);
    FF1_ASSERT(save.shared_bag[1].id == 0); // Club stored in slot 1 of bag

    // 3. Transfer Silver Sword from bag (slot 0) to Warrior
    bool transferred_to_hero = EquipmentManager::transfer_bag_item_to_char(save, 0, 0, loader);
    FF1_ASSERT(transferred_to_hero);
    FF1_ASSERT(war.weapons[0] == 15); // Silver Sword now in Warrior inventory
    FF1_ASSERT(save.shared_bag[0].type == 0); // Slot 0 freed

    // 4. Fill all 32 slots and verify overflow protection
    for (size_t i = 0; i < 32; ++i) {
        save.shared_bag[i].type = 1;
        save.shared_bag[i].id = static_cast<uint8_t>(i);
        save.shared_bag[i].quantity = 1;
    }
    bool overflow_check = EquipmentManager::add_to_shared_bag(save, 1, 99, 1);
    FF1_ASSERT(!overflow_check); // Bag full!
    std::cout << "  -> SUCCESS: 32-slot shared bag storage, transfer, and overflow protection verified." << std::endl;
}

void test_us_5_2_stat_comparator_and_direct_equip() {
    std::cout << "Running Test US-5.2: Shop Comparison HUD, Live Stat Deltas & Direct Equip..." << std::endl;

    DataLoader loader;
    loader.load_all();

    GameSaveData save = IntroEngine::create_new_game_party(
        {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE},
        {"WAR", "THI", "WHM", "BLM"}
    );

    auto& war = save.party[0];
    war.stats.strength = 20; // ATK base = 10
    EquipmentManager::equip_weapon(war, 0, 1, loader); // Small Knife (ID 1: damage 5, hit 10)
    FF1_ASSERT(war.stats.damage == 15);

    // 1. Calculate weapon diff against Weapon ID 16 (damage 23, hit 15)
    EquipStatDiff wdiff = EquipmentManager::calculate_weapon_diff(war, 16, loader);
    FF1_ASSERT(wdiff.can_equip);
    FF1_ASSERT(wdiff.current_atk == 15);
    FF1_ASSERT(wdiff.projected_atk == 33); // 10 + 23 = 33
    FF1_ASSERT(wdiff.atk_delta == 18);
    FF1_ASSERT(wdiff.hit_delta == 5);
    std::cout << "  -> Weapon Diff: Current ATK " << wdiff.current_atk << " -> Projected " << wdiff.projected_atk << " (Delta: +" << wdiff.atk_delta << ")" << std::endl;

    // 2. Calculate armor diff for Black Mage against Iron Armor (ID 3: can_equip == false)
    auto& blm = save.party[3];
    EquipStatDiff adiff = EquipmentManager::calculate_armor_diff(blm, 3, loader);
    FF1_ASSERT(!adiff.can_equip);
    std::cout << "  -> Black Mage Armor Check: can_equip == " << (adiff.can_equip ? "true" : "false") << " (Correctly rejected)" << std::endl;

    // 3. Shop Purchase with Direct Equip
    save.gold = 5000;
    AudioEngine audio;
    ShopEngine shop;
    shop.open_shop_direct(ShopType::WEAPON, {16, 0xFF, 0xFF, 0xFF}, {1000, 0, 0, 0}, 0, save);
    const uint32_t expected_price = shop.get_item_price(ShopType::WEAPON, 16, loader);
    FF1_ASSERT(expected_price > 0);
    shop.set_shop_mode(ShopMode::BUY_SELECT_ITEM);
    std::string out_msg;
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, out_msg); // Select weapon 16
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, out_msg); // Choose Warrior (Hero 0)
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, out_msg); // Confirm purchase -> BUY_DIRECT_EQUIP_CONFIRM
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, out_msg); // Confirm direct equip (YES)

    FF1_ASSERT(save.gold == 5000 - expected_price);
    FF1_ASSERT(war.is_weapon_equipped(1)); // Newly bought weapon equipped
    FF1_ASSERT(war.weapons[1] == 16);
    FF1_ASSERT(war.stats.damage == 33);
    std::cout << "  -> Shop Direct Equip Result: " << shop.get_shop_dialogue() << " | Warrior Damage: " << (int)war.stats.damage << std::endl;

    std::cout << "  -> SUCCESS: Stat comparator, deltas, and shop direct equip verified." << std::endl;
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    std::cout << "==========================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Sprint 5 Inventory & Eco Tests" << std::endl;
    std::cout << "==========================================" << std::endl;

    test_us_5_1_shared_party_bag_and_transfers();
    test_us_5_2_stat_comparator_and_direct_equip();

    std::cout << "==========================================" << std::endl;
    std::cout << "ALL SPRINT 5 (INVENTORY-ECO) TESTS PASSED (100%)!" << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
