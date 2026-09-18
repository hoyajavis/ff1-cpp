#ifndef EQUIPMENT_MANAGER_HPP
#define EQUIPMENT_MANAGER_HPP

#include "data/game_types.hpp"
#include "data/data_loader.hpp"
#include "state/save_system.hpp"
#include <cstdint>

namespace ff1 {

struct EquipStatDiff {
    int current_atk = 0;
    int projected_atk = 0;
    int atk_delta = 0;

    int current_hit = 0;
    int projected_hit = 0;
    int hit_delta = 0;

    int current_def = 0;
    int projected_def = 0;
    int def_delta = 0;

    int current_eva = 0;
    int projected_eva = 0;
    int eva_delta = 0;

    bool can_equip = true;
};

class EquipmentManager {
public:
    static void recalculate_hero_stats(PartyCharacter& hero, const DataLoader& loader);
    static bool equip_weapon(PartyCharacter& hero, uint8_t weapon_slot, uint8_t item_id, const DataLoader& loader);
    static bool equip_armor(PartyCharacter& hero, uint8_t armor_slot, uint8_t item_id, const DataLoader& loader);
    static bool toggle_equipment_slot(PartyCharacter& hero, uint8_t slot_idx, const DataLoader& loader);
    static void trade_equipment_slots(PartyCharacter& hero_a, uint8_t slot_a, PartyCharacter& hero_b, uint8_t slot_b, const DataLoader& loader);
    static void drop_equipment_slot(PartyCharacter& hero, uint8_t slot_idx, const DataLoader& loader);

    // Live Stat Comparison (US-5.2)
    static EquipStatDiff calculate_weapon_diff(const PartyCharacter& hero, uint8_t weapon_id, const DataLoader& loader);
    static EquipStatDiff calculate_armor_diff(const PartyCharacter& hero, uint8_t armor_id, const DataLoader& loader);

    // Shared Party Bag Operations (US-5.1)
    static bool add_to_shared_bag(GameSaveData& save_data, uint8_t type, uint8_t id, uint8_t qty = 1);
    static bool remove_from_shared_bag(GameSaveData& save_data, size_t bag_slot, uint8_t qty = 1);
    static bool transfer_char_weapon_to_bag(GameSaveData& save_data, size_t hero_idx, size_t weapon_slot);
    static bool transfer_char_armor_to_bag(GameSaveData& save_data, size_t hero_idx, size_t armor_slot);
    static bool transfer_bag_item_to_char(GameSaveData& save_data, size_t bag_slot, size_t hero_idx, const DataLoader& loader);
};

} // namespace ff1

#endif // EQUIPMENT_MANAGER_HPP
