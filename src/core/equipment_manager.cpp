#include "equipment_manager.hpp"
#include <algorithm>

namespace ff1 {

void EquipmentManager::recalculate_hero_stats(PartyCharacter& hero, const DataLoader& loader) {
    int total_absorb = 0;
    int total_evade_penalty = 0;
    int bonus_damage = 0;
    int bonus_hit = 0;
    int weapon_crit = 0;
    bool has_equipped_weapon = false;
    bool has_equipped_armor = false;

    // Check equipped weapons (only slots where is_weapon_equipped is true)
    for (size_t i = 0; i < 4; ++i) {
        if (hero.is_weapon_equipped(i)) {
            uint8_t w_id = hero.weapons[i];
            const auto& wdata = loader.get_weapon(w_id);
            bonus_damage += wdata.damage;
            bonus_hit += wdata.hit_rate;
            weapon_crit = std::max<int>(weapon_crit, wdata.crit_rate);
            has_equipped_weapon = true;
        }
    }

    // Check equipped armors (only slots where is_armor_equipped is true)
    for (size_t i = 0; i < 4; ++i) {
        if (hero.is_armor_equipped(i)) {
            uint8_t a_id = hero.armors[i];
            const auto& adata = loader.get_armor(a_id);
            total_absorb += adata.absorb;
            total_evade_penalty += adata.evade_penalty;
            has_equipped_armor = true;
        }
    }

    // Black Belt / Master unarmed/unarmored rules (bank_0C.asm lines 5719-5750)
    if (hero.char_class == ClassType::BLACK_BELT || hero.char_class == ClassType::MASTER) {
        if (!has_equipped_armor) {
            total_absorb = hero.level;
        }
        if (!has_equipped_weapon) {
            weapon_crit = hero.level * 2;
        }
    }

    hero.stats.absorb = total_absorb;
    hero.stats.evade = std::max(0, 48 + hero.stats.agility - total_evade_penalty);
    if ((hero.char_class == ClassType::BLACK_BELT || hero.char_class == ClassType::MASTER) && !has_equipped_weapon) {
        hero.stats.damage = hero.level * 2;
    } else {
        hero.stats.damage = (hero.stats.strength / 2) + bonus_damage;
    }
    hero.stats.hit_rate = 5 + (hero.level * 3) + bonus_hit;
    hero.stats.crit_rate = weapon_crit;
}

bool EquipmentManager::equip_weapon(PartyCharacter& hero, uint8_t weapon_slot, uint8_t item_id, const DataLoader& loader) {
    if (weapon_slot >= 4) return false;
    if (item_id != 0xFF && !DataLoader::can_class_equip_weapon(hero.char_class, item_id)) {
        return false;
    }
    hero.weapons[weapon_slot] = item_id;
    if (item_id != 0xFF) {
        for (size_t s = 0; s < 4; ++s) hero.weapon_equipped[s] = false;
        hero.weapon_equipped[weapon_slot] = true;
    } else {
        hero.weapon_equipped[weapon_slot] = false;
    }
    recalculate_hero_stats(hero, loader);
    return true;
}

bool EquipmentManager::equip_armor(PartyCharacter& hero, uint8_t armor_slot, uint8_t item_id, const DataLoader& loader) {
    if (armor_slot >= 4) return false;
    if (item_id != 0xFF && !DataLoader::can_class_equip_armor(hero.char_class, item_id)) {
        return false;
    }
    hero.armors[armor_slot] = item_id;
    if (item_id != 0xFF) {
        uint8_t atype = DataLoader::get_armor_type(item_id);
        for (size_t s = 0; s < 4; ++s) {
            if (hero.armors[s] != 0xFF && hero.armor_equipped[s]) {
                if (DataLoader::get_armor_type(hero.armors[s]) == atype) {
                    hero.armor_equipped[s] = false;
                }
            }
        }
        hero.armor_equipped[armor_slot] = true;
    } else {
        hero.armor_equipped[armor_slot] = false;
    }
    recalculate_hero_stats(hero, loader);
    return true;
}

bool EquipmentManager::toggle_equipment_slot(PartyCharacter& hero, uint8_t slot_idx, const DataLoader& loader) {
    if (slot_idx < 4) { // Weapon slot (0..3)
        uint8_t wep_id = hero.weapons[slot_idx];
        if (wep_id == 0xFF) return false;

        if (hero.weapon_equipped[slot_idx]) {
            // Unequip weapon
            hero.weapon_equipped[slot_idx] = false;
        } else {
            // Check permission before equipping
            if (!DataLoader::can_class_equip_weapon(hero.char_class, wep_id)) {
                return false;
            }
            // Unequip all other weapons (single-weapon constraint)
            for (size_t s = 0; s < 4; ++s) {
                hero.weapon_equipped[s] = false;
            }
            hero.weapon_equipped[slot_idx] = true;
        }
    } else if (slot_idx < 8) { // Armor slot (4..7)
        size_t arm_slot = slot_idx - 4;
        uint8_t arm_id = hero.armors[arm_slot];
        if (arm_id == 0xFF) return false;

        if (hero.armor_equipped[arm_slot]) {
            // Unequip armor
            hero.armor_equipped[arm_slot] = false;
        } else {
            // Check permission before equipping
            if (!DataLoader::can_class_equip_armor(hero.char_class, arm_id)) {
                return false;
            }
            uint8_t arm_type = DataLoader::get_armor_type(arm_id);
            // Unequip any other equipped armor of the SAME type (0=Body, 1=Shield, 2=Helmet, 3=Gauntlet)
            for (size_t s = 0; s < 4; ++s) {
                if (hero.armors[s] != 0xFF && hero.armor_equipped[s]) {
                    if (DataLoader::get_armor_type(hero.armors[s]) == arm_type) {
                        hero.armor_equipped[s] = false;
                    }
                }
            }
            hero.armor_equipped[arm_slot] = true;
        }
    }
    recalculate_hero_stats(hero, loader);
    return true;
}

void EquipmentManager::trade_equipment_slots(PartyCharacter& hero_a, uint8_t slot_a, PartyCharacter& hero_b, uint8_t slot_b, const DataLoader& loader) {
    if (slot_a < 4 && slot_b < 4) {
        std::swap(hero_a.weapons[slot_a], hero_b.weapons[slot_b]);
        std::swap(hero_a.weapon_equipped[slot_a], hero_b.weapon_equipped[slot_b]);
        // If recipient cannot equip, clear equipped flag
        if (hero_a.weapons[slot_a] != 0xFF && hero_a.weapon_equipped[slot_a]) {
            if (!DataLoader::can_class_equip_weapon(hero_a.char_class, hero_a.weapons[slot_a])) {
                hero_a.weapon_equipped[slot_a] = false;
            }
        }
        if (hero_b.weapons[slot_b] != 0xFF && hero_b.weapon_equipped[slot_b]) {
            if (!DataLoader::can_class_equip_weapon(hero_b.char_class, hero_b.weapons[slot_b])) {
                hero_b.weapon_equipped[slot_b] = false;
            }
        }
    } else if (slot_a >= 4 && slot_b >= 4) {
        size_t a_idx = slot_a - 4;
        size_t b_idx = slot_b - 4;
        std::swap(hero_a.armors[a_idx], hero_b.armors[b_idx]);
        std::swap(hero_a.armor_equipped[a_idx], hero_b.armor_equipped[b_idx]);
        // If recipient cannot equip, clear equipped flag
        if (hero_a.armors[a_idx] != 0xFF && hero_a.armor_equipped[a_idx]) {
            if (!DataLoader::can_class_equip_armor(hero_a.char_class, hero_a.armors[a_idx])) {
                hero_a.armor_equipped[a_idx] = false;
            }
        }
        if (hero_b.armors[b_idx] != 0xFF && hero_b.armor_equipped[b_idx]) {
            if (!DataLoader::can_class_equip_armor(hero_b.char_class, hero_b.armors[b_idx])) {
                hero_b.armor_equipped[b_idx] = false;
            }
        }
    }
    recalculate_hero_stats(hero_a, loader);
    recalculate_hero_stats(hero_b, loader);
}

void EquipmentManager::drop_equipment_slot(PartyCharacter& hero, uint8_t slot_idx, const DataLoader& loader) {
    if (slot_idx < 4) {
        hero.weapons[slot_idx] = 0xFF;
        hero.weapon_equipped[slot_idx] = false;
    } else if (slot_idx < 8) {
        hero.armors[slot_idx - 4] = 0xFF;
        hero.armor_equipped[slot_idx - 4] = false;
    }
    recalculate_hero_stats(hero, loader);
}

EquipStatDiff EquipmentManager::calculate_weapon_diff(const PartyCharacter& hero, uint8_t weapon_id, const DataLoader& loader) {
    EquipStatDiff diff;
    diff.current_atk = hero.stats.damage;
    diff.current_hit = hero.stats.hit_rate;
    diff.current_def = hero.stats.absorb;
    diff.current_eva = hero.stats.evade;

    diff.can_equip = DataLoader::can_class_equip_weapon(hero.char_class, weapon_id);
    if (!diff.can_equip) {
        diff.projected_atk = diff.current_atk;
        diff.projected_hit = diff.current_hit;
        diff.projected_def = diff.current_def;
        diff.projected_eva = diff.current_eva;
        return diff;
    }

    PartyCharacter sim_hero = hero;
    sim_hero.weapons[0] = weapon_id;
    sim_hero.weapon_equipped[0] = true;
    for (size_t s = 1; s < 4; ++s) sim_hero.weapon_equipped[s] = false;
    recalculate_hero_stats(sim_hero, loader);

    diff.projected_atk = sim_hero.stats.damage;
    diff.projected_hit = sim_hero.stats.hit_rate;
    diff.projected_def = sim_hero.stats.absorb;
    diff.projected_eva = sim_hero.stats.evade;

    diff.atk_delta = diff.projected_atk - diff.current_atk;
    diff.hit_delta = diff.projected_hit - diff.current_hit;
    diff.def_delta = diff.projected_def - diff.current_def;
    diff.eva_delta = diff.projected_eva - diff.current_eva;
    return diff;
}

EquipStatDiff EquipmentManager::calculate_armor_diff(const PartyCharacter& hero, uint8_t armor_id, const DataLoader& loader) {
    EquipStatDiff diff;
    diff.current_atk = hero.stats.damage;
    diff.current_hit = hero.stats.hit_rate;
    diff.current_def = hero.stats.absorb;
    diff.current_eva = hero.stats.evade;

    diff.can_equip = DataLoader::can_class_equip_armor(hero.char_class, armor_id);
    if (!diff.can_equip) {
        diff.projected_atk = diff.current_atk;
        diff.projected_hit = diff.current_hit;
        diff.projected_def = diff.current_def;
        diff.projected_eva = diff.current_eva;
        return diff;
    }

    PartyCharacter sim_hero = hero;
    uint8_t atype = DataLoader::get_armor_type(armor_id);
    // Find slot or replace same armor type
    int target_slot = 0;
    for (size_t s = 0; s < 4; ++s) {
        if (sim_hero.armors[s] != 0xFF && sim_hero.armor_equipped[s]) {
            if (DataLoader::get_armor_type(sim_hero.armors[s]) == atype) {
                target_slot = static_cast<int>(s);
                break;
            }
        }
    }
    sim_hero.armors[target_slot] = armor_id;
    sim_hero.armor_equipped[target_slot] = true;
    recalculate_hero_stats(sim_hero, loader);

    diff.projected_atk = sim_hero.stats.damage;
    diff.projected_hit = sim_hero.stats.hit_rate;
    diff.projected_def = sim_hero.stats.absorb;
    diff.projected_eva = sim_hero.stats.evade;

    diff.atk_delta = diff.projected_atk - diff.current_atk;
    diff.hit_delta = diff.projected_hit - diff.current_hit;
    diff.def_delta = diff.projected_def - diff.current_def;
    diff.eva_delta = diff.projected_eva - diff.current_eva;
    return diff;
}

bool EquipmentManager::add_to_shared_bag(GameSaveData& save_data, uint8_t type, uint8_t id, uint8_t qty) {
    if (type == 0 || id == 0xFF) return false;

    // Stack if already exists (for consumables)
    if (type == 3) {
        for (auto& item : save_data.shared_bag) {
            if (item.type == type && item.id == id) {
                item.quantity = static_cast<uint8_t>(std::min(99, item.quantity + qty));
                return true;
            }
        }
    }

    // Find first empty slot in 32-slot bag
    for (auto& item : save_data.shared_bag) {
        if (item.type == 0 || item.id == 0xFF) {
            item.type = type;
            item.id = id;
            item.quantity = qty;
            return true;
        }
    }
    return false; // Bag is full!
}

bool EquipmentManager::remove_from_shared_bag(GameSaveData& save_data, size_t bag_slot, uint8_t qty) {
    if (bag_slot >= 32) return false;
    auto& item = save_data.shared_bag[bag_slot];
    if (item.type == 0 || item.id == 0xFF) return false;

    if (item.quantity > qty) {
        item.quantity -= qty;
    } else {
        item.type = 0;
        item.id = 0xFF;
        item.quantity = 0;
    }
    return true;
}

bool EquipmentManager::transfer_char_weapon_to_bag(GameSaveData& save_data, size_t hero_idx, size_t weapon_slot) {
    if (hero_idx >= 4 || weapon_slot >= 4) return false;
    auto& hero = save_data.party[hero_idx];
    uint8_t w_id = hero.weapons[weapon_slot];
    if (w_id == 0xFF) return false;

    if (!add_to_shared_bag(save_data, 1, w_id, 1)) {
        return false; // Bag full
    }
    hero.weapons[weapon_slot] = 0xFF;
    hero.weapon_equipped[weapon_slot] = false;
    return true;
}

bool EquipmentManager::transfer_char_armor_to_bag(GameSaveData& save_data, size_t hero_idx, size_t armor_slot) {
    if (hero_idx >= 4 || armor_slot >= 4) return false;
    auto& hero = save_data.party[hero_idx];
    uint8_t a_id = hero.armors[armor_slot];
    if (a_id == 0xFF) return false;

    if (!add_to_shared_bag(save_data, 2, a_id, 1)) {
        return false; // Bag full
    }
    hero.armors[armor_slot] = 0xFF;
    hero.armor_equipped[armor_slot] = false;
    return true;
}

bool EquipmentManager::transfer_bag_item_to_char(GameSaveData& save_data, size_t bag_slot, size_t hero_idx, const DataLoader& loader) {
    if (hero_idx >= 4 || bag_slot >= 32) return false;
    auto& hero = save_data.party[hero_idx];
    auto& bitem = save_data.shared_bag[bag_slot];
    if (bitem.type == 0 || bitem.id == 0xFF) return false;

    if (bitem.type == 1) { // Weapon
        for (size_t s = 0; s < 4; ++s) {
            if (hero.weapons[s] == 0xFF) {
                hero.weapons[s] = bitem.id;
                hero.weapon_equipped[s] = false;
                remove_from_shared_bag(save_data, bag_slot, 1);
                recalculate_hero_stats(hero, loader);
                return true;
            }
        }
    } else if (bitem.type == 2) { // Armor
        for (size_t s = 0; s < 4; ++s) {
            if (hero.armors[s] == 0xFF) {
                hero.armors[s] = bitem.id;
                hero.armor_equipped[s] = false;
                remove_from_shared_bag(save_data, bag_slot, 1);
                recalculate_hero_stats(hero, loader);
                return true;
            }
        }
    }
    return false; // Hero inventory full
}

} // namespace ff1
