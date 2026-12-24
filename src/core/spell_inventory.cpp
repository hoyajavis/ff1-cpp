#include "spell_inventory.hpp"
#include "data/game_types.hpp"
#include <algorithm>

namespace ff1 {
namespace SpellInventory {

int find_free_slot(const GameSaveData& save) {
    for (int i = 0; i < (int)GameSaveData::SPELL_INVENTORY_CAP; ++i) {
        if (save.spell_inventory[i].spell_id == 0xFF) return i;
    }
    return -1;
}

int add_copy(GameSaveData& save, uint8_t spell_id) {
    if (spell_id == 0xFF) return -1;
    int idx = find_free_slot(save);
    if (idx < 0) return -1;
    save.spell_inventory[idx].spell_id      = spell_id;
    save.spell_inventory[idx].equipped_hero = 0xFF;
    save.spell_inventory[idx].equipped_tier = 0xFF;
    save.spell_inventory[idx].equipped_slot = 0xFF;
    return idx;
}

bool assign(GameSaveData& save, int copy_idx, uint8_t hero_idx, uint8_t tier, uint8_t slot) {
    if (copy_idx < 0 || copy_idx >= (int)GameSaveData::SPELL_INVENTORY_CAP) return false;
    if (hero_idx >= 4 || tier >= 8 || slot >= 3) return false;
    auto& copy = save.spell_inventory[copy_idx];
    if (copy.spell_id == 0xFF) return false;
    if (tier != copy.spell_id / 8) return false;
    if (!can_class_learn_spell(save.party[hero_idx].char_class, copy.spell_id)) return false;
    if (save.party[hero_idx].spells[tier][slot] != 0xFF) return false;
    if (copy.equipped_hero < 4) {
        uint8_t oh = copy.equipped_hero;
        uint8_t ot = copy.equipped_tier;
        uint8_t os = copy.equipped_slot;
        if (ot < 8 && os < 3) save.party[oh].spells[ot][os] = 0xFF;
    }
    copy.equipped_hero = hero_idx;
    copy.equipped_tier = tier;
    copy.equipped_slot = slot;
    save.party[hero_idx].spells[tier][slot] = copy.spell_id;
    return true;
}

bool unassign(GameSaveData& save, int copy_idx) {
    if (copy_idx < 0 || copy_idx >= (int)GameSaveData::SPELL_INVENTORY_CAP) return false;
    auto& copy = save.spell_inventory[copy_idx];
    if (copy.spell_id == 0xFF) return false;
    if (copy.equipped_hero == 0xFF) return false;
    uint8_t h = copy.equipped_hero;
    uint8_t t = copy.equipped_tier;
    uint8_t s = copy.equipped_slot;
    if (h < 4 && t < 8 && s < 3) save.party[h].spells[t][s] = 0xFF;
    copy.equipped_hero = 0xFF;
    copy.equipped_tier = 0xFF;
    copy.equipped_slot = 0xFF;
    return true;
}

bool move(GameSaveData& save, int copy_idx, uint8_t target_hero, uint8_t target_tier, uint8_t target_slot) {
    if (copy_idx < 0 || copy_idx >= (int)GameSaveData::SPELL_INVENTORY_CAP) return false;
    if (target_hero >= 4 || target_tier >= 8 || target_slot >= 3) return false;
    auto& copy = save.spell_inventory[copy_idx];
    if (copy.spell_id == 0xFF) return false;
    if (target_tier != copy.spell_id / 8) return false;
    if (!can_class_learn_spell(save.party[target_hero].char_class, copy.spell_id)) return false;
    if (save.party[target_hero].spells[target_tier][target_slot] != 0xFF) return false;
    if (copy.equipped_hero < 4) {
        uint8_t oh = copy.equipped_hero;
        uint8_t ot = copy.equipped_tier;
        uint8_t os = copy.equipped_slot;
        if (ot < 8 && os < 3) save.party[oh].spells[ot][os] = 0xFF;
    }
    copy.equipped_hero = target_hero;
    copy.equipped_tier = target_tier;
    copy.equipped_slot = target_slot;
    save.party[target_hero].spells[target_tier][target_slot] = copy.spell_id;
    return true;
}

void sync_hero_spells(GameSaveData& save, uint8_t hero_idx) {
    if (hero_idx >= 4) return;
    for (int t = 0; t < 8; ++t)
        for (int s = 0; s < 3; ++s)
            save.party[hero_idx].spells[t][s] = 0xFF;
    for (int i = 0; i < (int)GameSaveData::SPELL_INVENTORY_CAP; ++i) {
        const auto& copy = save.spell_inventory[i];
        if (copy.spell_id == 0xFF) continue;
        if (copy.equipped_hero != hero_idx) continue;
        if (copy.equipped_tier >= 8 || copy.equipped_slot >= 3) continue;
        save.party[hero_idx].spells[copy.equipped_tier][copy.equipped_slot] = copy.spell_id;
    }
}

void sync_all_heroes(GameSaveData& save) {
    for (uint8_t h = 0; h < 4; ++h) sync_hero_spells(save, h);
}

int count_unassigned(const GameSaveData& save, uint8_t spell_id) {
    int count = 0;
    for (int i = 0; i < (int)GameSaveData::SPELL_INVENTORY_CAP; ++i) {
        const auto& c = save.spell_inventory[i];
        if (c.spell_id == spell_id && c.equipped_hero == 0xFF) ++count;
    }
    return count;
}

int count_all_unassigned(const GameSaveData& save) {
    int count = 0;
    for (int i = 0; i < (int)GameSaveData::SPELL_INVENTORY_CAP; ++i) {
        const auto& c = save.spell_inventory[i];
        if (c.spell_id != 0xFF && c.equipped_hero == 0xFF) ++count;
    }
    return count;
}

std::vector<int> get_unassigned_copies(const GameSaveData& save) {
    std::vector<int> result;
    for (int i = 0; i < (int)GameSaveData::SPELL_INVENTORY_CAP; ++i) {
        const auto& c = save.spell_inventory[i];
        if (c.spell_id != 0xFF && c.equipped_hero == 0xFF) result.push_back(i);
    }
    return result;
}

std::vector<int> get_copies_of(const GameSaveData& save, uint8_t spell_id) {
    std::vector<int> result;
    for (int i = 0; i < (int)GameSaveData::SPELL_INVENTORY_CAP; ++i) {
        if (save.spell_inventory[i].spell_id == spell_id) result.push_back(i);
    }
    return result;
}

void migrate_from_hero_spells(GameSaveData& save) {
    for (uint8_t h = 0; h < 4; ++h) {
        for (uint8_t t = 0; t < 8; ++t) {
            for (uint8_t s = 0; s < 3; ++s) {
                uint8_t spell_id = save.party[h].spells[t][s];
                if (spell_id == 0xFF) continue;
                bool found = false;
                for (int i = 0; i < (int)GameSaveData::SPELL_INVENTORY_CAP; ++i) {
                    const auto& c = save.spell_inventory[i];
                    if (c.spell_id == spell_id && c.equipped_hero == h &&
                        c.equipped_tier == t && c.equipped_slot == s) {
                        found = true; break;
                    }
                }
                if (!found) {
                    int idx = find_free_slot(save);
                    if (idx >= 0) {
                        save.spell_inventory[idx].spell_id      = spell_id;
                        save.spell_inventory[idx].equipped_hero = h;
                        save.spell_inventory[idx].equipped_tier = t;
                        save.spell_inventory[idx].equipped_slot = s;
                    }
                }
            }
        }
    }
}

} // namespace SpellInventory
} // namespace ff1
