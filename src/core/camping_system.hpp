#ifndef CAMPING_SYSTEM_HPP
#define CAMPING_SYSTEM_HPP

#include "data/game_types.hpp"
#include "data/data_loader.hpp"
#include "state/save_system.hpp"
#include <string>
#include <cstdint>

namespace ff1 {

class CampingSystem {
public:
    static bool use_consumable_potion(GameSaveData& save_data, uint8_t item_idx, uint8_t target_hero_idx, std::string& out_msg);
    static bool use_mana_crystal(GameSaveData& save_data, uint8_t target_hero_idx, uint8_t tier, std::string& out_msg);
    static bool swap_memorized_spell(GameSaveData& save_data, uint8_t hero_idx, uint8_t tier, uint8_t prepared_slot, uint8_t pool_slot, std::string& out_msg);
    static bool execute_camping_rest(GameSaveData& save_data, uint8_t camping_type, std::string& out_msg);
    static bool is_field_spell(uint8_t spell_id);
    static bool cast_field_spell(PartyCharacter& caster, uint8_t spell_id, uint8_t tier, GameSaveData& save_data, uint8_t target_idx, std::string& out_msg);
};

} // namespace ff1

#endif // CAMPING_SYSTEM_HPP
