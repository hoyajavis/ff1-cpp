#include <iostream>
#include "test_harness.hpp"
#include "data/data_loader.hpp"
#include "data/map_loader.hpp"
#include "engine/rng.hpp"
#include "state/save_system.hpp"
#include "core/shop_engine.hpp"
#include "engine/audio_engine.hpp"

using namespace ff1;

static GameSaveData create_test_party() {
    GameSaveData save;
    save.gold = 5000;

    save.party[0].name = "FIGHT";
    save.party[0].char_class = ClassType::KNIGHT;
    save.party[0].level = 10;
    save.party[0].stats.hp = 250;
    save.party[0].stats.max_hp = 250;

    save.party[1].name = "THIEF";
    save.party[1].char_class = ClassType::THIEF;
    save.party[1].level = 10;
    save.party[1].stats.hp = 180;
    save.party[1].stats.max_hp = 180;

    save.party[2].name = "W.MAG";
    save.party[2].char_class = ClassType::WHITE_MAGE;
    save.party[2].level = 10;
    save.party[2].stats.hp = 140;
    save.party[2].stats.max_hp = 140;

    save.party[3].name = "B.MAG";
    save.party[3].char_class = ClassType::BLACK_MAGE;
    save.party[3].level = 10;
    save.party[3].stats.hp = 120;
    save.party[3].stats.max_hp = 120;

    save.consumables.heal_potions = 10;
    save.consumables.pure_potions = 5;
    save.consumables.soft_potions = 2;
    save.consumables.tents = 1;
    save.consumables.cabins = 0;
    save.consumables.houses = 0;

    return save;
}

void test_bulk_buying_logic() {
    std::cout << "[TEST] Running test_bulk_buying_logic..." << std::endl;
    GameSaveData save = create_test_party();

    // 1. Buy 1 potion: gold -60, heal +1
    uint32_t initial_gold = save.gold;
    uint8_t initial_heals = save.consumables.heal_potions;
    bool ok = ShopEngine::buy_item(0, save, 60, 1);
    FF1_ASSERT(ok);
    FF1_ASSERT(save.gold == initial_gold - 60);
    FF1_ASSERT(save.consumables.heal_potions == initial_heals + 1);

    // 2. Buy 10 potions in bulk: gold -600, heal +10
    initial_gold = save.gold;
    initial_heals = save.consumables.heal_potions;
    ok = ShopEngine::buy_item(0, save, 60, 10);
    FF1_ASSERT(ok);
    FF1_ASSERT(save.gold == initial_gold - 600);
    FF1_ASSERT(save.consumables.heal_potions == initial_heals + 10);

    // 3. Insufficient gold failure
    save.gold = 50;
    ok = ShopEngine::buy_item(0, save, 60, 1);
    FF1_ASSERT(!ok);

    // 4. Inventory cap (99) failure
    save.gold = 10000;
    save.consumables.heal_potions = 95;
    ok = ShopEngine::buy_item(0, save, 60, 10); // 95 + 10 > 99
    FF1_ASSERT(!ok);
    FF1_ASSERT(save.consumables.heal_potions == 95);

    // Exact boundary to 99
    ok = ShopEngine::buy_item(0, save, 60, 4); // 95 + 4 = 99
    FF1_ASSERT(ok);
    FF1_ASSERT(save.consumables.heal_potions == 99);

    std::cout << "  -> test_bulk_buying_logic passed!" << std::endl;
}

void test_bulk_selling_logic() {
    std::cout << "[TEST] Running test_bulk_selling_logic..." << std::endl;
    GameSaveData save = create_test_party();

    // Base price of Heal potion is 60, sell price is 30 (50%)
    uint32_t initial_gold = save.gold;
    uint8_t initial_heals = save.consumables.heal_potions;
    bool ok = ShopEngine::sell_consumable(0, save, 30, 5);
    FF1_ASSERT(ok);
    FF1_ASSERT(save.gold == initial_gold + 150);
    FF1_ASSERT(save.consumables.heal_potions == initial_heals - 5);

    // Soft potion (base 800, sell 400)
    initial_gold = save.gold;
    ok = ShopEngine::sell_consumable(2, save, 400, 2);
    FF1_ASSERT(ok);
    FF1_ASSERT(save.gold == initial_gold + 800);
    FF1_ASSERT(save.consumables.soft_potions == 0);

    // Cannot sell more than owned
    ok = ShopEngine::sell_consumable(2, save, 400, 1);
    FF1_ASSERT(!ok);

    // Zero quantity cannot be sold
    ok = ShopEngine::sell_consumable(0, save, 30, 0);
    FF1_ASSERT(!ok);

    std::cout << "  -> test_bulk_selling_logic passed!" << std::endl;
}

void test_interactive_bulk_shop_input() {
    std::cout << "[TEST] Running test_interactive_bulk_shop_input..." << std::endl;
    DataLoader loader;
    AudioEngine audio;
    std::string out_msg;
    GameSaveData save = create_test_party();

    ShopEngine shop;
    // Open Item Shop: items = {0 (HEAL), 1 (pURE), 2 (SOFT), 3 (TENT)}
    shop.open_shop_direct(ShopType::ITEM, {0, 1, 2, 3}, {60, 75, 800, 75}, 0, save);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_SELL_EXIT);

    // Select BUY (cursor 0)
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, out_msg);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_SELECT_ITEM);

    // Select HEAL (slot 0)
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, out_msg);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_CONFIRM);
    FF1_ASSERT(shop.get_buy_quantity() == 1);

    // RIGHT_increments quantity
    shop.handle_shop_input(InputKey::RIGHT, save, loader, audio, out_msg);
    FF1_ASSERT(shop.get_buy_quantity() == 2);
    shop.handle_shop_input(InputKey::RIGHT, save, loader, audio, out_msg);
    FF1_ASSERT(shop.get_buy_quantity() == 3);

    // LEFT_decrements quantity
    shop.handle_shop_input(InputKey::LEFT, save, loader, audio, out_msg);
    FF1_ASSERT(shop.get_buy_quantity() == 2);

    // SELECT jumps to max affordable/carryable
    // 10 owned, max carryable = 89. Gold 5000, max affordable = 5000/60 = 83.
    // max_qty = 83.
    shop.handle_shop_input(InputKey::SELECT, save, loader, audio, out_msg);
    FF1_ASSERT(shop.get_buy_quantity() == 83);

    // UP / DOWN toggles YES (0) and NO (1)
    FF1_ASSERT(shop.get_shop_sub_cursor() == 0);
    shop.handle_shop_input(InputKey::DOWN, save, loader, audio, out_msg);
    FF1_ASSERT(shop.get_shop_sub_cursor() == 1); // NO
    shop.handle_shop_input(InputKey::UP, save, loader, audio, out_msg);
    FF1_ASSERT(shop.get_shop_sub_cursor() == 0); // YES

    // Toggle to NO and confirm -> should cancel
    shop.handle_shop_input(InputKey::DOWN, save, loader, audio, out_msg);
    FF1_ASSERT(shop.get_shop_sub_cursor() == 1);
    uint32_t gold_before = save.gold;
    uint8_t heal_before = save.consumables.heal_potions;
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, out_msg);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_SELECT_ITEM);
    FF1_ASSERT(save.gold == gold_before);
    FF1_ASSERT(save.consumables.heal_potions == heal_before);

    // Re-select HEAL, choose quantity 5, confirm YES
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, out_msg);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_CONFIRM);
    for (int i = 0; i < 4; ++i) {
        shop.handle_shop_input(InputKey::RIGHT, save, loader, audio, out_msg);
    }
    FF1_ASSERT(shop.get_buy_quantity() == 5);
    FF1_ASSERT(shop.get_shop_sub_cursor() == 0); // YES
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, out_msg);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_SELECT_ITEM);
    FF1_ASSERT(save.gold == gold_before - 300);
    FF1_ASSERT(save.consumables.heal_potions == heal_before + 5);


    std::cout << "  -> test_interactive_bulk_shop_input passed!" << std::endl;
}

void test_interactive_item_shop_selling() {
    std::cout << "[TEST] Running test_interactive_item_shop_selling..." << std::endl;
    DataLoader loader;
    AudioEngine audio;
    std::string out_msg;
    GameSaveData save = create_test_party();

    ShopEngine shop;
    shop.open_shop_direct(ShopType::ITEM, {0, 1, 2, 3}, {60, 75, 800, 75}, 0, save);

    // Navigate to SELL (cursor 1 in BUY_SELL_EXIT)
    shop.handle_shop_input(InputKey::DOWN, save, loader, audio, out_msg);
    FF1_ASSERT(shop.get_shop_cursor() == 1);

    // Confirm SELL -> transitions directly to SELL_SELECT_ITEM for consumables
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, out_msg);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::SELL_SELECT_ITEM);

    // Slot 0 is HEAL (we have 10 potions)
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, out_msg);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::SELL_CONFIRM);
    FF1_ASSERT(shop.get_buy_quantity() == 1);

    // Increment to sell 4 potions
    shop.handle_shop_input(InputKey::RIGHT, save, loader, audio, out_msg);
    shop.handle_shop_input(InputKey::RIGHT, save, loader, audio, out_msg);
    shop.handle_shop_input(InputKey::RIGHT, save, loader, audio, out_msg);
    FF1_ASSERT(shop.get_buy_quantity() == 4);

    // Confirm YES (sub_cursor 0)
    uint32_t gold_before = save.gold;
    uint8_t heal_before = save.consumables.heal_potions;
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, out_msg);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::SELL_SELECT_ITEM);
    // 4 potions sold at 30 GP each = +120 GP
    FF1_ASSERT(save.gold == gold_before + 120);
    FF1_ASSERT(save.consumables.heal_potions == heal_before - 4);

    std::cout << "  -> test_interactive_item_shop_selling passed!" << std::endl;
}

void test_clinic_revive_all_logic() {
    std::cout << "[TEST] Running test_clinic_revive_all_logic..." << std::endl;
    GameSaveData save = create_test_party();

    // 0 heroes dead
    size_t dead_count = 0;
    uint32_t cost = ShopEngine::get_clinic_revive_all_cost(save, 40, dead_count);
    FF1_ASSERT(cost == 0);
    FF1_ASSERT(dead_count == 0);

    // Hero 1 dies
    save.party[1].stats.hp = 0;
    save.party[1].status_ailments |= Status::DEATH;

    cost = ShopEngine::get_clinic_revive_all_cost(save, 40, dead_count);
    FF1_ASSERT(cost == 40);
    FF1_ASSERT(dead_count == 1);

    // Hero 3 petrified (STONE)
    save.party[3].stats.hp = 50;
    save.party[3].status_ailments |= Status::STONE;


    cost = ShopEngine::get_clinic_revive_all_cost(save, 40, dead_count);
    FF1_ASSERT(cost == 80);
    FF1_ASSERT(dead_count == 2);

    // Insufficient gold failure
    save.gold = 50;
    uint32_t total_cost = 0;
    size_t revived = 0;
    bool ok = ShopEngine::revive_all_at_clinic(save, 40, total_cost, revived);
    FF1_ASSERT(!ok);
    FF1_ASSERT(save.gold == 50);


    // Sufficient gold success
    save.gold = 1000;
    ok = ShopEngine::revive_all_at_clinic(save, 40, total_cost, revived);
    FF1_ASSERT(ok);
    FF1_ASSERT(total_cost == 80);
    FF1_ASSERT(revived == 2);
    FF1_ASSERT(save.gold == 1000 - 80);
    FF1_ASSERT(save.party[1].stats.hp == 1);
    FF1_ASSERT(!(save.party[1].status_ailments & Status::DEATH));
    FF1_ASSERT(save.party[3].stats.hp == 1);
    FF1_ASSERT(!(save.party[3].status_ailments & Status::STONE));

    std::cout << "  -> test_clinic_revive_all_logic passed!" << std::endl;
}

void test_interactive_clinic_flow() {
    std::cout << "[TEST] Running test_interactive_clinic_flow..." << std::endl;
    DataLoader loader;
    AudioEngine audio;
    std::string out_msg;
    GameSaveData save = create_test_party();

    ShopEngine shop;

    // 1. Clinic with 0 dead heroes -> reports nobody dead
    shop.open_shop_direct(ShopType::CLINIC, {0, 0, 0, 0}, {0, 0, 0, 0}, 40, save);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::CLINIC_SELECT_HERO);
    MenuAction action = shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, out_msg);
    FF1_ASSERT(action == MenuAction::CLOSE_MENU);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::NONE);

    // 2. Clinic with 1 dead hero (Hero 2)
    save.party[2].stats.hp = 0;
    save.party[2].status_ailments |= Status::DEATH;
    shop.open_shop_direct(ShopType::CLINIC, {0, 0, 0, 0}, {0, 0, 0, 0}, 40, save);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::CLINIC_SELECT_HERO);

    // Confirm selects Hero 2 directly
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, out_msg);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::CLINIC_CONFIRM);
    FF1_ASSERT(!shop.is_clinic_revive_all());
    FF1_ASSERT(shop.get_shop_target_hero() == 2);

    // Confirm YES revives Hero 2
    uint32_t gold_before = save.gold;
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, out_msg);
    FF1_ASSERT(save.gold == gold_before - 40);
    FF1_ASSERT(save.party[2].stats.hp == 1);
    FF1_ASSERT(!(save.party[2].status_ailments & Status::DEATH));

    // 3. Clinic with 2 dead heroes (Hero 1 & Hero 3)
    save.party[1].stats.hp = 0;
    save.party[1].status_ailments |= Status::DEATH;
    save.party[3].stats.hp = 0;
    save.party[3].status_ailments |= Status::DEATH;

    shop.open_shop_direct(ShopType::CLINIC, {0, 0, 0, 0}, {0, 0, 0, 0}, 40, save);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::CLINIC_SELECT_HERO);

    // Option 0 is REVIVE ALL
    FF1_ASSERT(shop.get_shop_cursor() == 0);
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, out_msg);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::CLINIC_CONFIRM);
    FF1_ASSERT(shop.is_clinic_revive_all());

    // Confirm YES revives ALL fallen heroes
    gold_before = save.gold;
    shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, out_msg);
    FF1_ASSERT(save.gold == gold_before - 80);
    FF1_ASSERT(save.party[1].stats.hp == 1);
    FF1_ASSERT(!(save.party[1].status_ailments & Status::DEATH));
    FF1_ASSERT(save.party[3].stats.hp == 1);
    FF1_ASSERT(!(save.party[3].status_ailments & Status::DEATH));

    std::cout << "  -> test_interactive_clinic_flow passed!" << std::endl;
}

int main() {
    std::cout << "=== FF1-CPP BULK PURCHASING & CLINIC REVIVE ALL TESTS ===" << std::endl;
    test_bulk_buying_logic();
    test_bulk_selling_logic();
    test_interactive_bulk_shop_input();
    test_interactive_item_shop_selling();
    test_clinic_revive_all_logic();
    test_interactive_clinic_flow();
    std::cout << "=== ALL 6 BULK & CLINIC TEST SUITES PASSED (100%) ===" << std::endl;
    return 0;
}
