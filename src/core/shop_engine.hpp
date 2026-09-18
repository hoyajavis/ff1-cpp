#ifndef SHOP_ENGINE_HPP
#define SHOP_ENGINE_HPP

#include "data/game_types.hpp"
#include "data/data_loader.hpp"
#include "data/input_types.hpp"
#include "state/save_system.hpp"
#include <string>
#include <array>
#include <cstdint>

#include "engine/qol_settings.hpp"

namespace ff1 {

class AudioEngine;

enum class MenuAction {
    NONE,
    SOUND_MOVE,
    SOUND_SEL,
    SOUND_CANCEL,
    SOUND_CAST,
    CLOSE_MENU,
    SAVE_GAME_TRIGGERED,
    QUICKSAVE_SUSPEND_TRIGGERED,    // Saves quicksave.sav and signals return to title screen
    QUICKSAVE_PERSISTENT_TRIGGERED  // Saves quicksave.sav and stays in-game (toast notification)
};

enum class ShopMode {
    NONE,
    BUY_SELL_EXIT,       // [BUY | SELL | EXIT] or [BUY | EXIT]
    BUY_SELECT_ITEM,     // Selecting item/spell from shop inventory
    BUY_CHOOSE_HERO,     // "Who will take it?" (Weapons/Armor) or "Who will learn the spell?" (Magic)
    BUY_CONFIRM,         // [Price] Gold OK? (Yes / No)
    SELL_CHOOSE_HERO,    // "Whose item do you want to sell?"
    SELL_SELECT_ITEM,    // Selecting item from character's equipment
    SELL_CONFIRM,        // [SellPrice] Gold OK? (Yes / No)
    INN_PROMPT,          // [Cost] Gold OK? (Yes / No)
    INN_RESTING,         // Resting animation / sound
    CLINIC_SELECT_HERO,  // "Who shall be revived ...." (Dead characters list)
    CLINIC_CONFIRM,      // [ReviveCost] Gold OK? (Yes / No)
    // Spell Materia assignment (US-4.1) — accessible after inn rest or camp rest
    SPELL_ASSIGN_SELECT_HERO,  // Choose which hero's slots to manage
    SPELL_ASSIGN_SELECT_SLOT,  // Choose which tier/slot on that hero (or "unequip" row)
    SPELL_ASSIGN_SELECT_COPY,  // Choose which unassigned copy to put in that slot
    SPELL_ASSIGN_CONFIRM,      // YES/NO confirm before committing the assignment
    // Direct Equip confirmation (US-7.2)
    BUY_DIRECT_EQUIP_CONFIRM   // "Equip now?" (Yes / No)
};

class ShopEngine {
public:
    ShopEngine() = default;
    ~ShopEngine() = default;

    void open_shop(uint8_t shop_id, const DataLoader& loader, GameSaveData& save_data);
    void open_shop_direct(ShopType type, const std::array<uint8_t, 4>& items, const std::array<uint16_t, 4>& prices, uint32_t service_cost, GameSaveData& save_data);
    void close_shop();

    void set_qol_settings(const QoLSettings* qol) { qol_settings_ = qol; }
    const QoLSettings* get_qol_settings() const { return qol_settings_; }

    ShopMode get_shop_mode() const { return shop_mode_; }
    void set_shop_mode(ShopMode m) { shop_mode_ = m; }
    const ShopInventory& get_current_shop() const { return current_shop_; }
    uint8_t get_shop_cursor() const { return shop_cursor_; }
    uint8_t get_shop_sub_cursor() const { return shop_sub_cursor_; }
    uint8_t get_shop_item_idx() const { return shop_item_idx_; }
    uint8_t get_shop_target_hero() const { return shop_target_hero_; }
    const std::string& get_shop_dialogue() const { return shop_dialogue_; }
    uint32_t get_shop_service_cost() const { return shop_service_cost_; }
    uint8_t get_buy_quantity() const { return buy_quantity_; }
    void set_buy_quantity(uint8_t q) { buy_quantity_ = q; }
    bool is_clinic_revive_all() const { return clinic_revive_all_; }
    // Spell Materia assignment getters (US-4.1)
    uint8_t get_spell_assign_hero() const { return spell_assign_hero_; }
    uint8_t get_spell_assign_tier() const { return spell_assign_tier_; }
    uint8_t get_spell_assign_slot() const { return spell_assign_slot_; }
    int     get_spell_assign_copy_idx() const { return spell_assign_copy_idx_; }
    int     get_spell_assign_list_cursor() const { return spell_assign_list_cursor_; }

    std::string get_item_name(ShopType type, uint8_t item_id) const;
    uint32_t get_item_price(ShopType type, uint8_t item_id, const DataLoader& loader) const;
    uint32_t get_sell_price(ShopType type, uint8_t item_id, const DataLoader& loader) const;

    MenuAction handle_shop_input(
        InputKey key,
        GameSaveData& save_data,
        const DataLoader& loader,
        AudioEngine& audio,
        std::string& out_msg
    );

    static bool buy_item(uint8_t item_id, GameSaveData& save_data, uint32_t price, uint8_t quantity = 1);
    static bool buy_magic_spell(PartyCharacter& hero, uint8_t spell_id, GameSaveData& save_data, uint32_t price);
    static bool rest_at_inn(GameSaveData& save_data, uint32_t inn_price);
    static bool revive_at_clinic(PartyCharacter& hero, GameSaveData& save_data, uint32_t clinic_price);
    static uint32_t get_clinic_revive_all_cost(const GameSaveData& save_data, uint32_t clinic_price, size_t& out_dead_count);
    static bool revive_all_at_clinic(GameSaveData& save_data, uint32_t clinic_price, uint32_t& out_total_cost, size_t& out_revived_count);
    static bool sell_consumable(uint8_t item_id, GameSaveData& save_data, uint32_t sell_price, uint8_t quantity = 1);
    static bool restock_all_potions(GameSaveData& save_data, uint32_t& out_gold_spent, std::string& out_msg);

    static int calculate_shop_weapon_delta(const PartyCharacter& hero, uint8_t weapon_id, const DataLoader& loader);
    static int calculate_shop_armor_delta(const PartyCharacter& hero, uint8_t armor_id, const DataLoader& loader);
    static bool is_magic_tier_full(const PartyCharacter& hero, uint8_t tier);

private:
    ShopMode shop_mode_ = ShopMode::NONE;
    ShopInventory current_shop_;
    uint8_t shop_cursor_ = 0;
    uint8_t shop_sub_cursor_ = 0;
    uint8_t shop_item_idx_ = 0;
    uint8_t shop_target_hero_ = 0;
    uint8_t buy_quantity_ = 1;
    bool clinic_revive_all_ = false;
    uint32_t shop_service_cost_ = 0;
    std::string shop_dialogue_ = "";
    const QoLSettings* qol_settings_ = nullptr;
    // Spell Materia assignment state (US-4.1)
    uint8_t spell_assign_hero_ = 0;   // Hero index being managed
    uint8_t spell_assign_tier_ = 0;   // Tier (0-7) of the target slot
    uint8_t spell_assign_slot_ = 0;   // Slot (0-2) of the target slot
    int     spell_assign_copy_idx_ = -1; // Which copy in spell_inventory is being assigned
    int     spell_assign_list_cursor_ = 0; // Cursor in the unassigned copies list
};

} // namespace ff1

#endif // SHOP_ENGINE_HPP
