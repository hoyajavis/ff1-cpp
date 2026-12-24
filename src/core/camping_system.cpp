#include "camping_system.hpp"
#include "spell_inventory.hpp"
#include <algorithm>

namespace ff1 {

bool CampingSystem::use_consumable_potion(GameSaveData& save_data, uint8_t item_idx, uint8_t target_hero_idx, std::string& out_msg) {
    if (target_hero_idx >= 4) return false;
    auto& hero = save_data.party[target_hero_idx];

    if (item_idx == 0) { // HEAL Potion (+30 HP)
        if (save_data.consumables.heal_potions == 0) {
            out_msg = "Out of HEAL potions!";
            return false;
        }
        if (hero.stats.hp == 0 || (hero.status_ailments & Status::DEATH)) {
            out_msg = "It has no effect on the fallen.";
            return false;
        }
        hero.stats.hp = std::min<uint16_t>(hero.stats.max_hp, hero.stats.hp + 30);
        save_data.consumables.heal_potions--;
        out_msg = hero.name + " recovered 30 HP!";
        return true;
    } else if (item_idx == 1) { // PURE Potion (Antidote)
        if (save_data.consumables.pure_potions == 0) {
            out_msg = "Out of PURE potions!";
            return false;
        }
        if (!(hero.status_ailments & Status::POISON)) {
            out_msg = hero.name + " is not poisoned.";
            return false;
        }
        hero.status_ailments &= ~Status::POISON;
        save_data.consumables.pure_potions--;
        out_msg = hero.name + " was cured of poison!";
        return true;
    } else if (item_idx == 2) { // SOFT Potion (Gold Needle)
        if (save_data.consumables.soft_potions == 0) {
            out_msg = "Out of SOFT potions!";
            return false;
        }
        if (!(hero.status_ailments & Status::STONE)) {
            out_msg = hero.name + " is not petrified.";
            return false;
        }
        hero.status_ailments &= ~Status::STONE;
        save_data.consumables.soft_potions--;
        out_msg = hero.name + " was cured of stone!";
        return true;
    }

    return false;
}

bool CampingSystem::use_mana_crystal(GameSaveData& save_data, uint8_t target_hero_idx, uint8_t tier, std::string& out_msg) {
    if (target_hero_idx >= 4 || tier >= 8) return false;
    if (save_data.consumables.mana_crystals == 0) {
        out_msg = "Out of MANA CRYSTALS!";
        return false;
    }

    auto& hero = save_data.party[target_hero_idx];
    if (hero.stats.hp == 0 || (hero.status_ailments & Status::DEATH)) {
        out_msg = "It has no effect on the fallen.";
        return false;
    }

    if (hero.stats.max_mp[tier] == 0) {
        out_msg = hero.name + " has no spell slots in Tier " + std::to_string(tier + 1) + "!";
        return false;
    }

    if (hero.stats.mp[tier] >= hero.stats.max_mp[tier]) {
        out_msg = hero.name + "'s Tier " + std::to_string(tier + 1) + " MP is already full!";
        return false;
    }

    hero.stats.mp[tier]++;
    save_data.consumables.mana_crystals--;
    out_msg = hero.name + " restored 1 MP in Tier " + std::to_string(tier + 1) + "!";
    return true;
}

// Moved a spell copy from one hero slot to another via SpellInventory.
// pool_slot is now interpreted as the spell_inventory index of the copy to move.
bool CampingSystem::swap_memorized_spell(GameSaveData& save_data, uint8_t hero_idx, uint8_t tier, uint8_t prepared_slot, uint8_t pool_slot, std::string& out_msg) {
    if (hero_idx >= 4 || tier >= 8 || prepared_slot >= 3) return false;
    // pool_slot is the index into spell_inventory of the unassigned copy to place
    int copy_idx = static_cast<int>(pool_slot);
    if (copy_idx < 0 || copy_idx >= (int)GameSaveData::SPELL_INVENTORY_CAP) return false;
    if (SpellInventory::assign(save_data, copy_idx, hero_idx, tier, prepared_slot)) {
        out_msg = "Prepared spell updated in Tier " + std::to_string(tier + 1) + "!";
        return true;
    }
    out_msg = "Cannot assign spell to that slot.";
    return false;
}

bool CampingSystem::execute_camping_rest(GameSaveData& save_data, uint8_t camping_type, std::string& out_msg) {
    if (camping_type == 0) { // TENT
        if (save_data.consumables.tents == 0) {
            out_msg = "No TENT in inventory!";
            return false;
        }
        save_data.consumables.tents--;
        for (auto& hero : save_data.party) {
            if (hero.stats.hp > 0 && !(hero.status_ailments & Status::DEATH)) {
                hero.stats.hp = std::min<uint16_t>(hero.stats.max_hp, hero.stats.hp + 30);
            }
        }
        SaveSystem::save_game("ff1_save.sav", save_data);
        out_msg = "Pitched TENT! Recovered 30 HP. Game Saved!";
        return true;
    } else if (camping_type == 1) { // CABIN
        if (save_data.consumables.cabins == 0) {
            out_msg = "No CABIN in inventory!";
            return false;
        }
        save_data.consumables.cabins--;
        for (auto& hero : save_data.party) {
            if (hero.stats.hp > 0 && !(hero.status_ailments & Status::DEATH)) {
                hero.stats.hp = std::min<uint16_t>(hero.stats.max_hp, hero.stats.hp + 60);
                for (int t = 0; t < 8; ++t) {
                    hero.stats.mp[t] = std::min<uint8_t>(hero.stats.max_mp[t], hero.stats.mp[t] + 3);
                }
            }
        }
        SaveSystem::save_game("ff1_save.sav", save_data);
        out_msg = "Stayed in CABIN! Restored 60 HP, MP. Game Saved!";
        return true;
    } else if (camping_type == 2) { // HOUSE
        if (save_data.consumables.houses == 0) {
            out_msg = "No HOUSE in inventory!";
            return false;
        }
        save_data.consumables.houses--;
        for (auto& hero : save_data.party) {
            if (hero.stats.hp > 0 && !(hero.status_ailments & Status::DEATH)) {
                hero.stats.hp = hero.stats.max_hp;
                hero.stats.mp = hero.stats.max_mp;
            }
        }
        SaveSystem::save_game("ff1_save.sav", save_data);
        out_msg = "Rested in HOUSE! Fully restored HP, MP. Game Saved!";
        return true;
    }

    return false;
}

bool CampingSystem::is_field_spell(uint8_t spell_id) {
    // Authentic NES Field Spells (Global 0..63 Spell IDs)
    switch (spell_id) {
        case 0:  // CURE
        case 16: // CUR2
        case 19: // HEAL
        case 24: // PURE
        case 32: // CUR3
        case 33: // LIFE
        case 35: // HEL2
        case 38: // WARP
        case 40: // SOFT
        case 41: // EXIT
        case 48: // CUR4
        case 51: // HEL3
        case 56: // LIF2
            return true;
        default:
            return false;
    }
}

bool CampingSystem::cast_field_spell(PartyCharacter& caster, uint8_t spell_id, uint8_t tier, GameSaveData& save_data, uint8_t target_idx, std::string& out_msg) {
    if (tier >= 8) return false;
    if (caster.stats.hp == 0 || (caster.status_ailments & (Status::DEATH | Status::STONE))) {
        out_msg = caster.name + " cannot cast spells!";
        return false;
    }
    if (caster.stats.mp[tier] == 0) {
        out_msg = "Not enough MP in Tier " + std::to_string(tier + 1) + "!";
        return false;
    }
    if (target_idx >= 4) return false;
    auto& target = save_data.party[target_idx];

    bool cast_success = false;

    switch (spell_id) {
        case 0: // CURE
            if (target.stats.hp > 0) {
                target.stats.hp = std::min<uint16_t>(target.stats.max_hp, target.stats.hp + 24);
                out_msg = target.name + " recovered 24 HP!";
                cast_success = true;
            }
            break;
        case 16: // CUR2
            if (target.stats.hp > 0) {
                target.stats.hp = std::min<uint16_t>(target.stats.max_hp, target.stats.hp + 50);
                out_msg = target.name + " recovered 50 HP!";
                cast_success = true;
            }
            break;
        case 32: // CUR3
            if (target.stats.hp > 0) {
                target.stats.hp = std::min<uint16_t>(target.stats.max_hp, target.stats.hp + 100);
                out_msg = target.name + " recovered 100 HP!";
                cast_success = true;
            }
            break;
        case 48: // CUR4
            if (target.stats.hp > 0) {
                target.stats.hp = target.stats.max_hp;
                target.status_ailments &= ~(Status::POISON | Status::BLIND | Status::SILENCE | Status::SLEEP | Status::PARALYSIS);
                out_msg = target.name + " fully restored!";
                cast_success = true;
            }
            break;
        case 19: // HEAL
        case 35: // HEL2
        case 51: // HEL3
            {
                uint16_t heal_amt = (spell_id == 19) ? 18 : ((spell_id == 35) ? 36 : 72);
                for (auto& hero : save_data.party) {
                    if (hero.stats.hp > 0) {
                        hero.stats.hp = std::min<uint16_t>(hero.stats.max_hp, hero.stats.hp + heal_amt);
                    }
                }
                out_msg = "Party recovered " + std::to_string(heal_amt) + " HP!";
                cast_success = true;
            }
            break;
        case 24: // PURE
            if (target.status_ailments & Status::POISON) {
                target.status_ailments &= ~Status::POISON;
                out_msg = target.name + " cured of poison!";
                cast_success = true;
            } else {
                out_msg = target.name + " is not poisoned.";
            }
            break;
        case 40: // SOFT
            if (target.status_ailments & Status::STONE) {
                target.status_ailments &= ~Status::STONE;
                out_msg = target.name + " cured of stone!";
                cast_success = true;
            } else {
                out_msg = target.name + " is not petrified.";
            }
            break;
        case 33: // LIFE
            if (target.stats.hp == 0 || (target.status_ailments & Status::DEATH)) {
                target.stats.hp = 1;
                target.status_ailments &= ~(Status::DEATH | Status::STONE);
                out_msg = target.name + " revived with 1 HP!";
                cast_success = true;
            } else {
                out_msg = target.name + " is already alive.";
            }
            break;
        case 56: // LIF2
            if (target.stats.hp == 0 || (target.status_ailments & Status::DEATH)) {
                target.stats.hp = target.stats.max_hp;
                target.status_ailments &= ~(Status::DEATH | Status::STONE);
                out_msg = target.name + " resurrected with full HP!";
                cast_success = true;
            } else {
                out_msg = target.name + " is already alive.";
            }
            break;
        default:
            out_msg = "Spell cannot be cast here.";
            break;
    }

    if (cast_success) {
        caster.stats.mp[tier]--;
    }

    return cast_success;
}

} // namespace ff1
