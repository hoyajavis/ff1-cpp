#ifndef GAME_DATA_UTILS_HPP
#define GAME_DATA_UTILS_HPP

#include "game_types.hpp"
#include <string>
#include <vector>
#include <cstdint>

namespace ff1::data_utils {

// Text Formatting & Word Wrapping
std::vector<std::string> wrap_text(const std::string& text, size_t max_chars);

// Name Lookups
std::string get_weapon_name(uint8_t item_id);
std::string get_armor_name(uint8_t item_id);
std::string get_spell_name(uint8_t spell_id);
std::string get_consumable_name(uint8_t item_id);
const char* get_class_name(uint8_t class_id);
const char* get_class_name(ClassType class_type);
std::string get_standard_map_name(uint8_t map_id);

// Spell Description & Information Lookups
std::string get_spell_description(uint8_t spell_id);
std::string get_spell_target_str(uint8_t spell_id);
std::string get_spell_element_str(uint8_t spell_id);
std::string get_spell_eligible_classes_str(uint8_t spell_id);
std::string get_monster_skill_name(uint8_t raw_skill_id);

// Class / Caster Queries
bool is_caster_class(ClassType ct);

// Consumable Item Descriptions
std::string get_consumable_description(uint8_t item_id);  // 0..6

// Equipment Type Badges & Descriptions
std::string get_weapon_type_str(uint8_t weapon_id);
std::string get_armor_type_str(uint8_t armor_id);
std::string get_weapon_description(uint8_t weapon_id);
std::string get_armor_description(uint8_t armor_id);
uint8_t get_weapon_cast_spell(uint8_t weapon_id);
uint8_t get_armor_cast_spell(uint8_t armor_id);

// Experience Table & Level Calculations
uint32_t get_exp_for_level(uint8_t level);
uint32_t get_exp_needed_for_next_level(uint8_t current_level, uint32_t current_exp);

// Authentic Magic Spell Tier Prices (tier 0..7)
uint32_t get_spell_tier_price(uint8_t tier);

// Unified Consumable Slot Accessor (0=HEAL, 1=PURE, 2=SOFT, 3=TENT, 4=CABIN, 5=HOUSE, 6=MANA)
uint8_t* consumable_slot_ptr(Consumables& c, uint8_t item_id);
const uint8_t* consumable_slot_ptr(const Consumables& c, uint8_t item_id);

} // namespace ff1::data_utils

#endif // GAME_DATA_UTILS_HPP
