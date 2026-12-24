#include <iostream>
#include "test_harness.hpp"
#include "data/data_loader.hpp"
#include "data/map_loader.hpp"
#include "engine/rng.hpp"
#include "state/save_system.hpp"
#include "core/shop_engine.hpp"
#include "core/equipment_manager.hpp"
#include "engine/audio_engine.hpp"

using namespace ff1;

static GameSaveData create_test_party() {
    GameSaveData save;
    save.gold = 10000;

    // Hero 0: Fighter / Knight with Short Sword (ID 5, DMG 15) & Chain Armor (ID 2, ABS 15)
    save.party[0].name = "FIGHT";
    save.party[0].char_class = ClassType::KNIGHT;
    save.party[0].level = 10;
    save.party[0].stats.hp = 250;
    save.party[0].stats.max_hp = 250;
    save.party[0].stats.strength = 24;
    save.party[0].weapons[0] = 5; // Short Sword (DMG 15)
    save.party[0].weapon_equipped[0] = true;
    save.party[0].armors[0] = 2; // Chain Armor (ABS 15)
    save.party[0].armor_equipped[0] = true;

    // Hero 1: Thief with Scimitar (ID 7, DMG 10)
    save.party[1].name = "THIEF";
    save.party[1].char_class = ClassType::THIEF;
    save.party[1].level = 10;
    save.party[1].stats.hp = 180;
    save.party[1].stats.max_hp = 180;
    save.party[1].stats.strength = 16;
    save.party[1].weapons[0] = 7; // Scimitar (DMG 10)
    save.party[1].weapon_equipped[0] = true;

    // Hero 2: White Mage with 3 spells in Tier 1 (CURE, HARM, FOG)
    save.party[2].name = "W.MAG";
    save.party[2].char_class = ClassType::WHITE_MAGE;
    save.party[2].level = 10;
    save.party[2].stats.hp = 140;
    save.party[2].stats.max_hp = 140;
    save.party[2].spells[0][0] = 0; // CURE
    save.party[2].spells[0][1] = 1; // HARM
    save.party[2].spells[0][2] = 2; // FOG
    save.party[2].stats.mp[0] = 5;

    // Hero 3: Black Mage
    save.party[3].name = "B.MAG";
    save.party[3].char_class = ClassType::BLACK_MAGE;
    save.party[3].level = 10;
    save.party[3].stats.hp = 120;
    save.party[3].stats.max_hp = 120;
    save.party[3].stats.mp[0] = 5;

    save.consumables.heal_potions = 5;
    save.consumables.pure_potions = 2;
    return save;
}

int main() {
    std::cout << "==========================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Phase 3 Verification" << std::endl;
    std::cout << "==========================================" << std::endl;

    DataLoader loader;
    bool data_ok = loader.load_all();
    FF1_ASSERT(data_ok && "DataLoader failed to load data/");

    AudioEngine audio;

    // --- TEST 1: EQUIPMENT STAT DELTA PREVIEWS & USABILITY ---
    std::cout << "Running Test: Equipment Stat Delta Previews..." << std::endl;
    {
        GameSaveData save = create_test_party();
        EquipmentManager::recalculate_hero_stats(save.party[0], loader);
        EquipmentManager::recalculate_hero_stats(save.party[1], loader);

        // 1A. Weapon Delta: Flame Sword (ID 21, DMG 19, equippable by Knight & Thief)
        // Knight currently has Short Sword (ID 5, DMG 15) -> Delta should be +4
        int knight_wep_delta = ShopEngine::calculate_shop_weapon_delta(save.party[0], 21, loader);
        FF1_ASSERT(knight_wep_delta == 4 && "Expected Flame Sword delta for Knight to be +4");

        // Thief currently has Scimitar (ID 7, DMG 10) -> Delta should be +9
        int thief_wep_delta = ShopEngine::calculate_shop_weapon_delta(save.party[1], 21, loader);
        FF1_ASSERT(thief_wep_delta == 9 && "Expected Flame Sword delta for Thief to be +9");

        // White Mage & Black Mage cannot equip Flame Sword (ID 21) -> Ineligible
        bool wmag_can_equip = DataLoader::can_class_equip_weapon(save.party[2].char_class, 21);
        bool bmag_can_equip = DataLoader::can_class_equip_weapon(save.party[3].char_class, 21);
        FF1_ASSERT(!wmag_can_equip && "White Mage must not equip Flame Sword");
        FF1_ASSERT(!bmag_can_equip && "Black Mage must not equip Flame Sword");
        std::cout << "  -> SUCCESS: Weapon stat deltas verified (+4 for Knight, +9 for Thief, Ineligible for Mages)." << std::endl;

        // 1B. Armor Delta: Iron Armor (ID 3, ABS 24)
        // Knight currently has Chain Armor (ID 2, ABS 15) -> Delta should be +9
        int knight_arm_delta = ShopEngine::calculate_shop_armor_delta(save.party[0], 3, loader);
        FF1_ASSERT(knight_arm_delta == 9 && "Expected Iron Armor delta for Knight to be +9");

        // Thief cannot equip Iron Armor (ID 3)
        bool thief_can_iron = DataLoader::can_class_equip_armor(save.party[1].char_class, 3);
        FF1_ASSERT(!thief_can_iron && "Thief must not equip Iron Armor");
        std::cout << "  -> SUCCESS: Armor stat deltas verified (+9 DEF for Knight, Ineligible for Thief)." << std::endl;
    }

    // --- TEST 2: MAGIC TIER 3-SPELL CAPACITY ENFORCEMENT ---
    std::cout << "Running Test: Magic Tier 3-Spell Limit Enforcement..." << std::endl;
    {
        GameSaveData save = create_test_party();

        // White Mage has 3 spells in Tier 1 (CURE, HARM, FOG)
        bool tier1_full = ShopEngine::is_magic_tier_full(save.party[2], 0);
        FF1_ASSERT(tier1_full && "Expected Tier 1 to be full for White Mage");

        // White Mage Tier 2 has 0 spells -> not full
        bool tier2_full = ShopEngine::is_magic_tier_full(save.party[2], 1);
        FF1_ASSERT(!tier2_full && "Expected Tier 2 to NOT be full");

        // Attempting to learn RUSE (Spell ID 3, Tier 1)
        uint32_t prev_gold = save.gold;
        ShopEngine shop;
        // Open Conelia White Magic Shop (Shop 21: CURE, HARM, FOG, RUSE)
        shop.open_shop(21, loader, save);

        std::string msg;
        shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg); // BUY -> BUY_SELECT_ITEM
        // Select RUSE (index 3)
        shop.handle_shop_input(InputKey::DOWN, save, loader, audio, msg);
        shop.handle_shop_input(InputKey::DOWN, save, loader, audio, msg);
        shop.handle_shop_input(InputKey::DOWN, save, loader, audio, msg);
        shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg); // confirm spell choice -> choose hero

        // Select Hero 2 (White Mage)
        shop.handle_shop_input(InputKey::DOWN, save, loader, audio, msg);
        shop.handle_shop_input(InputKey::DOWN, save, loader, audio, msg);
        // Confirm Hero 2 (White Mage) -> enters BUY_CONFIRM (routes to party pool when tier is full, US-4.1)
        shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg);
        FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_CONFIRM && "Expected BUY_CONFIRM for party-pool spell purchase");

        // Confirm YES -> purchases RUSE (100 GP) into unassigned party spell pool without overwriting active Tier 1 slots
        shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg);
        FF1_ASSERT(save.gold == prev_gold - 100 && "Tier 1 spell costs 100 GP");
        FF1_ASSERT(save.party[2].spells[0][0] == 0 && save.party[2].spells[0][1] == 1 && save.party[2].spells[0][2] == 2);
        FF1_ASSERT(shop.get_shop_dialogue().find("party pool") != std::string::npos && "Expected party pool message when tier is full");
        std::cout << "  -> SUCCESS: Full magic tier preserves 3 active slots and routes 4th spell to party pool." << std::endl;
    }

    // --- TEST 3: BULK ITEM PURCHASING & QUANTITY STEPPER ---
    std::cout << "Running Test: Bulk Item Purchasing & Quantity Stepper..." << std::endl;
    {
        GameSaveData save = create_test_party();
        ShopEngine shop;
        // Open Conelia Item Shop (Shop 100 or direct)
        std::array<uint8_t, 4> items = {0 /* HEAL */, 1 /* PURE */, 2 /* SOFT */, 3 /* TENT */};
        std::array<uint16_t, 4> prices = {60, 75, 800, 75};
        shop.open_shop_direct(ShopType::ITEM, items, prices, 0, save);

        std::string msg;
        shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg); // BUY -> BUY_SELECT_ITEM
        // Select HEAL potion (index 0)
        shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg); // Enter BUY_CONFIRM

        FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_CONFIRM && "Expected BUY_CONFIRM mode");
        FF1_ASSERT(shop.get_buy_quantity() == 1 && "Initial quantity must be 1");

        // Step +1 (RIGHT)
        shop.handle_shop_input(InputKey::RIGHT, save, loader, audio, msg);
        FF1_ASSERT(shop.get_buy_quantity() == 2 && "Quantity should increment to 2");

        // Step +10 via RIGHT (+1 each; UP/DOWN toggle YES/NO in ShopEngine)
        for (int i = 0; i < 10; ++i) {
            shop.handle_shop_input(InputKey::RIGHT, save, loader, audio, msg);
        }
        FF1_ASSERT(shop.get_buy_quantity() == 12 && "Quantity should increment to 12");

        // Step -1 (LEFT)
        shop.handle_shop_input(InputKey::LEFT, save, loader, audio, msg);
        FF1_ASSERT(shop.get_buy_quantity() == 11 && "Quantity should decrement to 11");

        // Confirm purchase of 11 HEAL potions (60 GP each = 660 GP)
        uint32_t prev_gold = save.gold;
        uint8_t prev_potions = save.consumables.heal_potions;
        shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg);

        FF1_ASSERT(save.gold == prev_gold - 660 && "Expected 660 GP deducted");
        FF1_ASSERT(save.consumables.heal_potions == prev_potions + 11 && "Expected 11 potions added");
        std::cout << "  -> SUCCESS: Bulk item purchasing and multi-step quantity controls verified." << std::endl;
    }

    // --- TEST 4: MAGIC SHOP FLOW A (SPELL FIRST -> CHOOSE HERO -> CONFIRM) ---
    std::cout << "Running Test: Magic Shop Flow A (Spell First -> Choose Hero -> Confirm)..." << std::endl;
    {
        GameSaveData save = create_test_party();
        // Clear White Mage's tier 1 spells so they can learn CURE
        for (int s = 0; s < 3; ++s) {
            save.party[2].spells[0][s] = 0xFF;
        }

        ShopEngine shop;
        // Open Conelia White Magic Shop (Shop 21: CURE (0), HARM (1), FOG (2), RUSE (3))
        shop.open_shop(21, loader, save);
        std::string msg;

        // 1. Initial State: BUY_SELL_EXIT
        FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_SELL_EXIT);
        FF1_ASSERT(shop.get_shop_cursor() == 0); // Pointing to BUY

        // 2. Select BUY -> Must transition to BUY_SELECT_ITEM (browsing spells), NOT BUY_CHOOSE_HERO!
        shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg);
        FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_SELECT_ITEM && "BUY must transition to spell selection first!");
        FF1_ASSERT(shop.get_shop_cursor() == 0); // Pointing to first spell (CURE)

        // 3. Navigate DOWN to second spell (HARM) then third spell (FOG)
        shop.handle_shop_input(InputKey::DOWN, save, loader, audio, msg);
        FF1_ASSERT(shop.get_shop_cursor() == 1); // HARM
        shop.handle_shop_input(InputKey::DOWN, save, loader, audio, msg);
        FF1_ASSERT(shop.get_shop_cursor() == 2); // FOG

        // 4. Confirm FOG (Spell ID 2) -> Must transition to BUY_CHOOSE_HERO with shop_item_idx_ == 2
        shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg);
        FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_CHOOSE_HERO && "Confirming spell must transition to hero selection");
        FF1_ASSERT(shop.get_shop_item_idx() == 2 && "Selected item index must be FOG (ID 2)");
        FF1_ASSERT(shop.get_shop_cursor() == 0); // Pointing to Hero 0 (Knight/Warrior)

        // 5. Ineligible Hero Validation: Thief (Hero 1) cannot learn FOG (Knight/Hero 0 can!)
        shop.handle_shop_input(InputKey::DOWN, save, loader, audio, msg); // Pointing to Hero 1 (Thief)
        MenuAction inelig_act = shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg);
        FF1_ASSERT(inelig_act == MenuAction::SOUND_CANCEL && "Selecting ineligible hero must be rejected");
        FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_CHOOSE_HERO && "Must remain on hero selection on rejection");

        // 6. Test CANCEL from BUY_CHOOSE_HERO -> Returns to BUY_SELECT_ITEM
        shop.handle_shop_input(InputKey::CANCEL, save, loader, audio, msg);
        FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_SELECT_ITEM && "CANCEL in hero selection must return to spell list");

        // 7. Cursor was reset to 0 (CURE) on CANCEL; confirm CURE and proceed to White Mage
        FF1_ASSERT(shop.get_shop_cursor() == 0); // CURE
        shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg);
        FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_CHOOSE_HERO);
        FF1_ASSERT(shop.get_shop_item_idx() == 0); // CURE

        // Navigate to Hero 2 (White Mage)
        shop.handle_shop_input(InputKey::DOWN, save, loader, audio, msg);
        shop.handle_shop_input(InputKey::DOWN, save, loader, audio, msg);
        FF1_ASSERT(shop.get_shop_cursor() == 2); // White Mage

        // 8. Confirm White Mage -> Must transition to BUY_CONFIRM
        shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg);
        FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_CONFIRM && "Eligible hero confirmation must enter BUY_CONFIRM");
        FF1_ASSERT(shop.get_shop_dialogue().find("CURE") != std::string::npos && "Dialogue must confirm CURE");
        FF1_ASSERT(shop.get_shop_sub_cursor() == 0); // Pointing to YES

        // 9. Confirm YES -> Purchase CURE for 100 GP
        uint32_t prev_gold = save.gold;
        shop.handle_shop_input(InputKey::CONFIRM, save, loader, audio, msg);
        FF1_ASSERT(save.gold == prev_gold - 100 && "Gold must be deducted by 100 GP");
        FF1_ASSERT(save.party[2].spells[0][0] == 0 && "White Mage must have learned CURE in slot 0");
        FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_SELECT_ITEM && "After purchase, must return to spell list");

        // 10. Press CANCEL from BUY_SELECT_ITEM -> Returns to BUY_SELL_EXIT
        shop.handle_shop_input(InputKey::CANCEL, save, loader, audio, msg);
        FF1_ASSERT(shop.get_shop_mode() == ShopMode::BUY_SELL_EXIT && "CANCEL in spell list must return to main shop menu");

        std::cout << "  -> SUCCESS: Magic Shop Flow A completely verified (Browse Spells -> Pick Hero -> Confirm -> Return)." << std::endl;
    }

    std::cout << "==========================================" << std::endl;
    std::cout << "ALL PHASE 3 VERIFICATION TESTS PASSED (100%)!" << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
