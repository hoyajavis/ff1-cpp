#include <iostream>
#include "test_harness.hpp"
#include <vector>
#include <array>
#include "engine/qol_settings.hpp"
#include "core/shop_engine.hpp"
#include "core/intro_engine.hpp"
#include "data/data_loader.hpp"

using namespace ff1;

void test_bulk_purchasing() {
    std::cout << "Running Test: Quantity Slider & Bulk Purchasing (FEAT-101)..." << std::endl;

    std::array<ClassType, 4> classes = {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE};
    std::array<std::string, 4> names = {"WAR", "THI", "WHM", "BLM"};
    GameSaveData save = IntroEngine::create_new_game_party(classes, names);

    save.gold = 10000;
    save.consumables.heal_potions = 0;

    // Buy 20 Heal Potions (Item 0) @ 60 GP each
    bool bought = ShopEngine::buy_item(0, save, 60, 20);
    FF1_ASSERT(bought);
    FF1_ASSERT(save.gold == 10000 - 1200);
    FF1_ASSERT(save.consumables.heal_potions == 20);

    // Attempting to buy 85 more (20 + 85 = 105 > 99 max limit) should fail/reject
    bool overflow_buy = ShopEngine::buy_item(0, save, 60, 85);
    FF1_ASSERT(!overflow_buy);
    FF1_ASSERT(save.consumables.heal_potions == 20);

    // Buy remaining 79 to hit exact 99 cap
    bought = ShopEngine::buy_item(0, save, 60, 79);
    FF1_ASSERT(bought);
    FF1_ASSERT(save.consumables.heal_potions == 99);
    FF1_ASSERT(save.gold == 8800 - (79 * 60));

    std::cout << "  -> SUCCESS: Multi-item purchasing and 99-item inventory limits verified." << std::endl;
}

void test_potion_restock_shortcut() {
    std::cout << "Running Test: One-Touch Potion Restock Shortcut (FEAT-102)..." << std::endl;

    std::array<ClassType, 4> classes = {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE};
    std::array<std::string, 4> names = {"WAR", "THI", "WHM", "BLM"};
    GameSaveData save = IntroEngine::create_new_game_party(classes, names);

    save.gold = 100000;
    save.consumables.heal_potions = 50;  // 49 needed @ 60 = 2,940
    save.consumables.pure_potions = 10;  // 89 needed @ 75 = 6,675
    save.consumables.soft_potions = 2;   // 97 needed @ 800 = 77,600
    // Total cost = 87,215 GP

    uint32_t spent = 0;
    std::string msg;
    bool restocked = ShopEngine::restock_all_potions(save, spent, msg);

    FF1_ASSERT(restocked);
    FF1_ASSERT(spent == 87215);
    FF1_ASSERT(save.gold == 100000 - 87215);
    FF1_ASSERT(save.consumables.heal_potions == 99);
    FF1_ASSERT(save.consumables.pure_potions == 99);
    FF1_ASSERT(save.consumables.soft_potions == 99);

    std::cout << "  -> " << msg << std::endl;
    std::cout << "  -> SUCCESS: Potion restock accurately calculated and topped off inventory." << std::endl;
}

void test_class_compatibility_indicators() {
    std::cout << "Running Test: In-Shop Class Compatibility (FEAT-304)..." << std::endl;

    // Weapon 5 = Iron Sword (Fighter, Red Mage, Ninja)
    FF1_ASSERT(DataLoader::can_class_equip_weapon(ClassType::WARRIOR, 5) == true);
    FF1_ASSERT(DataLoader::can_class_equip_weapon(ClassType::KNIGHT, 5) == true);
    FF1_ASSERT(DataLoader::can_class_equip_weapon(ClassType::WHITE_MAGE, 5) == false);
    FF1_ASSERT(DataLoader::can_class_equip_weapon(ClassType::BLACK_MAGE, 5) == false);

    // Armor 1 = Wooden Armor (Fighter, Knight, Red Mage, Red Wiz, Ninja)
    FF1_ASSERT(DataLoader::can_class_equip_armor(ClassType::WARRIOR, 1) == true);
    FF1_ASSERT(DataLoader::can_class_equip_armor(ClassType::BLACK_MAGE, 1) == false);
    FF1_ASSERT(DataLoader::can_class_equip_armor(ClassType::WHITE_MAGE, 1) == false);

    std::cout << "  -> SUCCESS: Class equipment permissions match authentic NES ROM bitmasks." << std::endl;
}

int main() {
    std::cout << "==========================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Phase 4 QoL Verification" << std::endl;
    std::cout << "==========================================" << std::endl;

    test_bulk_purchasing();
    test_potion_restock_shortcut();
    test_class_compatibility_indicators();

    std::cout << "==========================================" << std::endl;
    std::cout << "ALL PHASE 4 QUALITY-OF-LIFE TESTS PASSED!" << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
