#include "shop_engine.hpp"
#include "equipment_manager.hpp"
#include "spell_inventory.hpp"
#include "data/game_data_utils.hpp"
#include "engine/audio_engine.hpp"
#include <algorithm>
#include <vector>

namespace ff1 {

// Authentic NES Weapon Base Prices
static const uint32_t lut_WeaponPrices[40] = {
    10, 5, 5, 10, 10,
    550, 550, 200, 200, 175,
    4000, 200, 800, 550, 1500,
    2000, 450, 800, 4000, 2500,
    4500, 10000, 15000, 8000, 8000,
    20000, 8000, 6000, 5000, 12345,
    50000, 10000, 25000, 25000, 40000,
    30000, 65000, 40000, 60000, 65535
};

// Authentic NES Armor Base Prices
static const uint32_t lut_ArmorPrices[40] = {
    10, 50, 80, 800, 45000,
    7500, 30000, 30000, 60000, 60000,
    200, 1000, 2500, 15000, 10000,
    20000, 25000, 15, 100, 2500,
    10000, 10000, 15000, 40000, 2500,
    20000, 5, 100, 450, 2500,
    10000, 20000, 50000, 20000, 20000,
    20000, 10000, 15000, 20000, 30000
};

// Authentic Consumable Item Prices
static const uint32_t lut_ConsumablePrices[7] = {
    60, 75, 800, 75, 250, 1000, 50000
};


std::string ShopEngine::get_item_name(ShopType type, uint8_t item_id) const {
    if (item_id == 0xFF) return "--";
    switch (type) {
        case ShopType::WEAPON:
            return data_utils::get_weapon_name(item_id);
        case ShopType::ARMOR:
            return data_utils::get_armor_name(item_id);
        case ShopType::WHITE_MAGIC:
        case ShopType::BLACK_MAGIC:
            return data_utils::get_spell_name(item_id);
        case ShopType::ITEM:
        case ShopType::CARAVAN:
            return data_utils::get_consumable_name(item_id);
        default:
            return "ITEM";
    }
}

uint32_t ShopEngine::get_item_price(ShopType type, uint8_t item_id, const DataLoader& loader) const {
    if (item_id == 0xFF) return 0;
    switch (type) {
        case ShopType::WEAPON: {
            uint8_t raw = item_id + 0x1C;
            uint16_t p = loader.get_item_price(raw);
            return (p > 0) ? p : ((item_id < 40) ? lut_WeaponPrices[item_id] : 100);
        }
        case ShopType::ARMOR: {
            uint8_t raw = item_id + 0x44;
            uint16_t p = loader.get_item_price(raw);
            return (p > 0) ? p : ((item_id < 40) ? lut_ArmorPrices[item_id] : 100);
        }
        case ShopType::WHITE_MAGIC:
        case ShopType::BLACK_MAGIC: {
            uint8_t tier = item_id / 8;
            return data_utils::get_spell_tier_price(tier);
        }
        case ShopType::ITEM: {
            static const uint8_t raw_map[7] = { 0x19, 0x1A, 0x1B, 0x16, 0x17, 0x18, 0x0F };
            if (item_id < 7) {
                uint16_t p = loader.get_item_price(raw_map[item_id]);
                return (p > 0) ? p : lut_ConsumablePrices[item_id];
            }
            return 100;
        }
        case ShopType::CARAVAN: {
            uint16_t p = loader.get_item_price(0x0F);
            return (p > 0) ? p : 50000;
        }
        default:
            return 100;
    }
}

uint32_t ShopEngine::get_sell_price(ShopType type, uint8_t item_id, const DataLoader& loader) const {
    // In NES FF1: Sell_Price = Base_Price >> 1 (50% base price)
    return get_item_price(type, item_id, loader) >> 1;
}


bool ShopEngine::buy_item(uint8_t item_id, GameSaveData& save_data, uint32_t price, uint8_t quantity) {
    if (quantity == 0) return false;
    uint64_t total = static_cast<uint64_t>(price) * quantity;
    if (static_cast<uint64_t>(save_data.gold) < total) return false;

    if (item_id >= 6) return false;
    uint8_t* slot = data_utils::consumable_slot_ptr(save_data.consumables, item_id);
    if (!slot || static_cast<int>(*slot) + quantity > 99) return false;
    *slot = static_cast<uint8_t>(*slot + quantity);

    save_data.gold -= static_cast<uint32_t>(total);
    return true;
}

bool ShopEngine::restock_all_potions(GameSaveData& save_data, uint32_t& out_gold_spent, std::string& out_msg) {
    out_gold_spent = 0;
    uint8_t heal_needed = (save_data.consumables.heal_potions < 99) ? (99 - save_data.consumables.heal_potions) : 0;
    uint8_t pure_needed = (save_data.consumables.pure_potions < 99) ? (99 - save_data.consumables.pure_potions) : 0;
    uint8_t soft_needed = (save_data.consumables.soft_potions < 99) ? (99 - save_data.consumables.soft_potions) : 0;

    if (heal_needed == 0 && pure_needed == 0 && soft_needed == 0) {
        out_msg = "All potion bags are already full (99)!";
        return false;
    }

    // Prioritize Heal (60 GP), then Pure (75 GP), then Soft (800 GP)
    uint8_t heal_bought = static_cast<uint8_t>(std::min<uint32_t>(heal_needed, save_data.gold / 60));
    save_data.gold -= (heal_bought * 60);
    save_data.consumables.heal_potions += heal_bought;
    out_gold_spent += (heal_bought * 60);

    uint8_t pure_bought = static_cast<uint8_t>(std::min<uint32_t>(pure_needed, save_data.gold / 75));
    save_data.gold -= (pure_bought * 75);
    save_data.consumables.pure_potions += pure_bought;
    out_gold_spent += (pure_bought * 75);

    uint8_t soft_bought = static_cast<uint8_t>(std::min<uint32_t>(soft_needed, save_data.gold / 800));
    save_data.gold -= (soft_bought * 800);
    save_data.consumables.soft_potions += soft_bought;
    out_gold_spent += (soft_bought * 800);

    if (out_gold_spent == 0) {
        out_msg = "Not enough gold to restock potions!";
        return false;
    }

    out_msg = "Restocked potions for " + std::to_string(out_gold_spent) + " GP!";
    return true;
}

bool ShopEngine::buy_magic_spell(PartyCharacter& hero, uint8_t spell_id, GameSaveData& save_data, uint32_t price) {
    if (save_data.gold < price) return false;
    if (!can_class_learn_spell(hero.char_class, spell_id)) return false;
    if (SpellInventory::find_free_slot(save_data) < 0) return false;

    // Find this hero's index in the party
    uint8_t hero_idx = 0xFF;
    for (uint8_t h = 0; h < 4; ++h) {
        if (&save_data.party[h] == &hero) { hero_idx = h; break; }
    }
    if (hero_idx == 0xFF) return false;

    int copy_idx = SpellInventory::add_copy(save_data, spell_id);
    if (copy_idx < 0) return false;

    save_data.gold -= price;

    // Try to assign to first free slot for this hero in this tier
    uint8_t tier = spell_id / 8;
    for (int slot = 0; slot < 3; ++slot) {
        if (hero.spells[tier][slot] == 0xFF) {
            SpellInventory::assign(save_data, copy_idx, hero_idx, tier, static_cast<uint8_t>(slot));
            break;
        }
    }
    return true;
}

bool ShopEngine::rest_at_inn(GameSaveData& save_data, uint32_t inn_price) {
    if (save_data.gold < inn_price) return false;

    save_data.gold -= inn_price;
    for (auto& hero : save_data.party) {
        if (hero.stats.hp > 0 && !(hero.status_ailments & Status::DEATH)) {
            hero.stats.hp = hero.stats.max_hp;
            hero.stats.mp = hero.stats.max_mp;
            hero.status_ailments &= ~(Status::POISON | Status::BLIND | Status::SILENCE | Status::SLEEP | Status::PARALYSIS);
        }
    }

    SaveSystem::save_game("ff1_save.sav", save_data);
    return true;
}

bool ShopEngine::revive_at_clinic(PartyCharacter& hero, GameSaveData& save_data, uint32_t clinic_price) {
    if (save_data.gold < clinic_price) return false;
    if (hero.stats.hp > 0 && !(hero.status_ailments & (Status::DEATH | Status::STONE))) return false;

    save_data.gold -= clinic_price;
    hero.stats.hp = 1;
    hero.status_ailments &= ~(Status::DEATH | Status::STONE);
    return true;
}

uint32_t ShopEngine::get_clinic_revive_all_cost(const GameSaveData& save_data, uint32_t clinic_price, size_t& out_dead_count) {
    out_dead_count = 0;
    for (const auto& hero : save_data.party) {
        if (hero.stats.hp == 0 || (hero.status_ailments & (Status::DEATH | Status::STONE))) {
            out_dead_count++;
        }
    }
    return static_cast<uint32_t>(out_dead_count) * clinic_price;
}

bool ShopEngine::revive_all_at_clinic(GameSaveData& save_data, uint32_t clinic_price, uint32_t& out_total_cost, size_t& out_revived_count) {
    out_total_cost = get_clinic_revive_all_cost(save_data, clinic_price, out_revived_count);
    if (out_revived_count == 0) return false;
    if (save_data.gold < out_total_cost) return false;

    save_data.gold -= out_total_cost;
    for (auto& hero : save_data.party) {
        if (hero.stats.hp == 0 || (hero.status_ailments & (Status::DEATH | Status::STONE))) {
            hero.stats.hp = 1;
            hero.status_ailments &= ~(Status::DEATH | Status::STONE);
        }
    }
    return true;
}

bool ShopEngine::sell_consumable(uint8_t item_id, GameSaveData& save_data, uint32_t sell_price, uint8_t quantity) {
    if (quantity == 0) return false;

    if (item_id >= 6) return false;
    uint8_t* count_ptr = data_utils::consumable_slot_ptr(save_data.consumables, item_id);
    if (!count_ptr) return false;

    if (*count_ptr < quantity) return false;

    *count_ptr -= quantity;
    uint32_t earnings = sell_price * quantity;
    save_data.gold = std::min<uint32_t>(999999, save_data.gold + earnings);
    return true;
}

int ShopEngine::calculate_shop_weapon_delta(const PartyCharacter& hero, uint8_t weapon_id, const DataLoader& loader) {
    if (!DataLoader::can_class_equip_weapon(hero.char_class, weapon_id)) return 0;
    auto diff = EquipmentManager::calculate_weapon_diff(hero, weapon_id, loader);
    return diff.atk_delta;
}

int ShopEngine::calculate_shop_armor_delta(const PartyCharacter& hero, uint8_t armor_id, const DataLoader& loader) {
    if (!DataLoader::can_class_equip_armor(hero.char_class, armor_id)) return 0;
    auto diff = EquipmentManager::calculate_armor_diff(hero, armor_id, loader);
    return diff.def_delta;
}

bool ShopEngine::is_magic_tier_full(const PartyCharacter& hero, uint8_t tier) {
    if (tier >= 8) return true;
    for (int slot = 0; slot < 3; ++slot) {
        if (hero.spells[tier][slot] == 0xFF) return false;
    }
    return true;
}


} // namespace ff1
