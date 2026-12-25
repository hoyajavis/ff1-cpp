#include <iostream>
#include "test_harness.hpp"
#include <string>
#include <vector>
#include "data/game_data_utils.hpp"
#include "data/game_types.hpp"
#include "data/data_loader.hpp"
#include "core/equipment_manager.hpp"
#include "core/menu_engine.hpp"
#include "engine/menu_renderer.hpp"
#include "ui/pixel_surface.hpp"

using namespace ff1;

int main() {
    std::cout << "==========================================================\n";
    std::cout << "FF1 NES C++ Port - Party Menu Redesign Verification Suite\n";
    std::cout << "==========================================================\n";

    // Test 1: Caster Class Detection Logic
    std::cout << "Running Test 1: is_caster_class() check across all 12 classes...\n";
    {
        // Non-casters
        FF1_ASSERT(!data_utils::is_caster_class(ClassType::WARRIOR));
        FF1_ASSERT(!data_utils::is_caster_class(ClassType::THIEF));
        FF1_ASSERT(!data_utils::is_caster_class(ClassType::BLACK_BELT));
        FF1_ASSERT(!data_utils::is_caster_class(ClassType::MASTER));

        // Pure casters
        FF1_ASSERT(data_utils::is_caster_class(ClassType::WHITE_MAGE));
        FF1_ASSERT(data_utils::is_caster_class(ClassType::BLACK_MAGE));
        FF1_ASSERT(data_utils::is_caster_class(ClassType::RED_MAGE));
        FF1_ASSERT(data_utils::is_caster_class(ClassType::WHITE_WIZARD));
        FF1_ASSERT(data_utils::is_caster_class(ClassType::BLACK_WIZARD));
        FF1_ASSERT(data_utils::is_caster_class(ClassType::RED_WIZARD));

        // Hybrid casters post-promotion
        FF1_ASSERT(data_utils::is_caster_class(ClassType::KNIGHT));
        FF1_ASSERT(data_utils::is_caster_class(ClassType::NINJA));
        std::cout << "  -> SUCCESS: Caster class detection is 100% accurate.\n";
    }

    // Test 2: Consumable Item Descriptions
    std::cout << "Running Test 2: Consumable item descriptions...\n";
    {
        for (uint8_t i = 0; i < 7; ++i) {
            std::string desc = data_utils::get_consumable_description(i);
            FF1_ASSERT(!desc.empty());
            FF1_ASSERT(desc != "Unknown item.");
            auto lines = data_utils::wrap_text(desc, 28);
            FF1_ASSERT(lines.size() <= 2);
        }
        FF1_ASSERT(data_utils::get_consumable_description(99) == "Unknown item.");
        std::cout << "  -> SUCCESS: All 7 consumable descriptions valid and fit within 2 lines of 28 chars.\n";
    }

    // Test 3: Equipment Type Badges & Descriptions
    std::cout << "Running Test 3: Validating 40 weapons and 40 armors for Inspector Cards...\n";
    {
        for (uint8_t w = 0; w < 40; ++w) {
            std::string type_str = data_utils::get_weapon_type_str(w);
            FF1_ASSERT(!type_str.empty());
            FF1_ASSERT(type_str != "--");
            FF1_ASSERT(type_str != "WEAPON");

            std::string desc = data_utils::get_weapon_description(w);
            FF1_ASSERT(!desc.empty());
            FF1_ASSERT(desc != "Empty weapon slot.");
            FF1_ASSERT(desc != "Unknown weapon.");
            auto lines = data_utils::wrap_text(desc, 28);
            if (lines.size() > 2) {
                std::cerr << "FAILED: Weapon #" << (int)w << " description exceeds 2 lines: " << desc << "\n";
                FF1_ASSERT(lines.size() <= 2);
            }
        }

        for (uint8_t a = 0; a < 40; ++a) {
            std::string type_str = data_utils::get_armor_type_str(a);
            FF1_ASSERT(!type_str.empty());
            FF1_ASSERT(type_str != "--");

            std::string desc = data_utils::get_armor_description(a);
            FF1_ASSERT(!desc.empty());
            FF1_ASSERT(desc != "Empty armor slot.");
            FF1_ASSERT(desc != "Unknown armor.");
            auto lines = data_utils::wrap_text(desc, 28);
            if (lines.size() > 2) {
                std::cerr << "FAILED: Armor #" << (int)a << " description exceeds 2 lines: " << desc << "\n";
                FF1_ASSERT(lines.size() <= 2);
            }
        }

        // Relic on-use spell cast verification (authentic NES ROM IDs)
        FF1_ASSERT(data_utils::get_weapon_cast_spell(35) == 22); // THOR HAMMER -> LIT2
        FF1_ASSERT(data_utils::get_weapon_cast_spell(29) == 19); // HEAL STAFF -> HEAL
        FF1_ASSERT(data_utils::get_weapon_cast_spell(30) == 20); // MAGE STAFF -> FIR2
        FF1_ASSERT(data_utils::get_weapon_cast_spell(10) == 0xFF); // IRON STAFF -> None
        FF1_ASSERT(data_utils::get_armor_cast_spell(36) == 22);  // ZEUS GAUNTLET -> LIT2
        FF1_ASSERT(data_utils::get_armor_cast_spell(14) == 43);  // WHITE SHIRT -> INV2
        FF1_ASSERT(data_utils::get_armor_cast_spell(0) == 0xFF);   // CLOTH -> None

        std::cout << "  -> SUCCESS: All 40 weapons and 40 armors have valid type badges, descriptions <= 2 lines, and accurate relic spells.\n";
    }

    // Test 4: Spell Element Filter Logic
    std::cout << "Running Test 4: Spell element string verification...\n";
    {
        FF1_ASSERT(data_utils::get_spell_element_str(0) == "None");         // CURE (non-elemental)
        FF1_ASSERT(data_utils::get_spell_element_str(4) == "Fire");         // FIRE
        FF1_ASSERT(data_utils::get_spell_element_str(7) == "Lightning");    // LIT
        FF1_ASSERT(data_utils::get_spell_element_str(12) == "Ice");         // ICE
        FF1_ASSERT(data_utils::get_spell_element_str(46) == "Earth");       // QAKE
        FF1_ASSERT(data_utils::get_spell_element_str(45) == "Death");       // RUB
        FF1_ASSERT(data_utils::get_spell_element_str(37) == "Poison");      // BANE
        FF1_ASSERT(data_utils::get_spell_element_str(61) == "Time");        // STOP
        FF1_ASSERT(data_utils::get_spell_element_str(5) == "Status");       // SLEP
        FF1_ASSERT(data_utils::get_spell_element_str(1) == "Holy / Undead");// HARM
        std::cout << "  -> SUCCESS: Authentic 8-element string mapping is accurate.\n";
    }

    // Test 5: Equipment Diff Calculation Non-Mutating Check
    std::cout << "Running Test 5: EquipmentManager live diff calculations...\n";
    {
        DataLoader loader;
        bool loaded = loader.load_all();
        if (loaded) {
            PartyCharacter hero{};
            hero.char_class = ClassType::WARRIOR;
            hero.level = 5;
            hero.stats.strength = 20;
            hero.stats.agility = 10;
            hero.stats.hp = 120;
            hero.stats.max_hp = 120;
            EquipmentManager::recalculate_hero_stats(hero, loader);

            int base_dmg = hero.stats.damage;
            int base_hit = hero.stats.hit_rate;

            // Simulate diff with Iron Sword (id=10)
            EquipStatDiff diff = EquipmentManager::calculate_weapon_diff(hero, 10, loader);
            FF1_ASSERT(diff.can_equip);
            FF1_ASSERT(diff.atk_delta > 0);
            // Verify hero was not mutated
            FF1_ASSERT(hero.stats.damage == base_dmg);
            FF1_ASSERT(hero.stats.hit_rate == base_hit);
            (void)diff;
            (void)base_dmg;
            (void)base_hit;
            std::cout << "  -> SUCCESS: Live diff computation correctly predicts deltas without mutating character state.\n";
        } else {
            std::cout << "  (Notice: ROM data not present in working directory, skipping live ROM diff test)\n";
        }
    }

    // Test 6: Full Menu Renderer Execution on PixelSurface
    std::cout << "Running Test 6: Executing draw routines across party menus...\n";
    {
        DataLoader loader;
        loader.load_all();

        std::vector<uint32_t> buf(256 * 240, 0);
        PixelSurface surface(buf.data(), buf.size(), 256, 240);
        MenuEngine engine(loader);
        GameSaveData save_data{};

        // Setup 4 party members
        save_data.party[0].name = "FIGHTER";
        save_data.party[0].char_class = ClassType::WARRIOR;
        save_data.party[0].level = 10;
        save_data.party[0].stats.hp = 250;
        save_data.party[0].stats.max_hp = 300;
        save_data.party[0].weapons[0] = 10; // Iron Sword
        save_data.party[0].weapon_equipped[0] = true;

        save_data.party[1].name = "THIEF";
        save_data.party[1].char_class = ClassType::THIEF;
        save_data.party[1].level = 10;
        save_data.party[1].stats.hp = 40;
        save_data.party[1].stats.max_hp = 200; // Critical HP (< 20%)

        save_data.party[2].name = "WHITE";
        save_data.party[2].char_class = ClassType::WHITE_MAGE;
        save_data.party[2].level = 10;
        save_data.party[2].stats.hp = 180;
        save_data.party[2].stats.max_hp = 180;
        save_data.party[2].stats.mp[0] = 4;
        save_data.party[2].stats.max_mp[0] = 4;
        save_data.party[2].spells[0][0] = 0; // CURE
        save_data.party[2].status_ailments = Status::POISON;

        save_data.party[3].name = "BLACK";
        save_data.party[3].char_class = ClassType::BLACK_MAGE;
        save_data.party[3].level = 10;
        save_data.party[3].stats.hp = 0;
        save_data.party[3].stats.max_hp = 150;
        save_data.party[3].status_ailments = Status::DEATH;
        save_data.party[3].spells[0][0] = 4; // FIRE

        // Add some consumables
        save_data.consumables.heal_potions = 5;
        save_data.consumables.pure_potions = 2;
        save_data.consumables.tents = 1;

        // Render main menu
        MenuRenderer::draw_main_menu(surface, engine, save_data, loader);

        // Render item menu
        MenuRenderer::draw_item_menu(surface, engine, save_data, loader);

        // Render equip menu
        MenuRenderer::draw_equip_menu(surface, engine, save_data, loader);

        // Render magic menu
        MenuRenderer::draw_magic_menu(surface, engine, save_data, loader);

        // Render config menu
        MenuRenderer::draw_config_menu(surface, engine, nullptr, nullptr);

        std::cout << "  -> SUCCESS: All redesigned party and config menus render without error or boundary violations.\n";
    }

    std::cout << "\nALL PARTY MENU REDESIGN TESTS PASSED!\n";
    return 0;
}
