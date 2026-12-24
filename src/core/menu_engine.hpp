#ifndef MENU_ENGINE_HPP
#define MENU_ENGINE_HPP

#include "data/game_types.hpp"
#include "data/data_loader.hpp"
#include "data/input_types.hpp"
#include "state/save_system.hpp"
#include "equipment_manager.hpp"
#include "camping_system.hpp"
#include "shop_engine.hpp"
#include "engine/qol_settings.hpp"
#include <string>
#include <vector>
#include <array>
#include <cstdint>

namespace ff1 {

// Forward declarations
class MapEngine;
class AudioEngine;

enum class MenuState {
    CLOSED,
    MAIN_MENU,
    ITEM_MENU,
    ITEM_TARGET_SELECT,
    CAMPING_SAVE_PROMPT,
    MAGIC_MENU,
    MAGIC_TARGET_SELECT,
    EQUIP_MENU,
    STATUS_MENU,
    LINEUP_SELECT,
    WORLD_MAP_SCREEN,
    SHOP,
    CONFIG_MENU,
    BESTIARY,
    QUICKSAVE_PROMPT   // Suspend/Quicksave confirmation modal
};

enum class EquipTab : uint8_t {
    EQUIP = 0,
    TRADE = 1,
    DROP = 2
};

enum class ItemTab : uint8_t {
    ALL = 0,
    CONSUMABLES = 1,
    KEY_ITEMS = 2
};

struct ItemMenuEntry {
    std::string name;
    int consumable_id = -1; // 0..5 standard, 6=mana crystal, -1=key item
    KeyItem key_item = KeyItem::COUNT;
    bool is_key = false;
};

class MenuEngine {
public:
    explicit MenuEngine(const DataLoader& loader);
    ~MenuEngine() = default;

    MenuEngine(const MenuEngine&) = delete;
    MenuEngine& operator=(const MenuEngine&) = delete;
    MenuEngine(MenuEngine&&) = delete;
    MenuEngine& operator=(MenuEngine&&) = delete;

    void open_main_menu();
    void open_world_map();
    void close_menu();

    MenuState get_state() const { return current_state_; }
    void set_state(MenuState s) { current_state_ = s; }

    // Navigation Accessors
    uint8_t get_main_cursor() const { return main_cursor_; }
    uint8_t get_char_cursor() const { return char_cursor_; }
    uint8_t get_item_cursor() const { return item_cursor_; }
    uint8_t get_item_scroll_offset() const { return item_scroll_offset_; }
    uint8_t get_magic_cursor() const { return magic_cursor_; }
    EquipTab get_equip_tab() const { return equip_tab_; }
    uint8_t get_equip_slot_cursor() const { return equip_slot_cursor_; }
    uint8_t get_target_char_cursor() const { return target_char_cursor_; }
    uint8_t get_camping_confirm_cursor() const { return camping_confirm_cursor_; }
    uint8_t get_quicksave_confirm_cursor() const { return quicksave_confirm_cursor_; }
    int get_trade_stage() const { return trade_stage_; }
    uint8_t get_trade_src_char() const { return trade_src_char_; }
    uint8_t get_trade_src_slot() const { return trade_src_slot_; }
    uint8_t get_selected_spell_id() const { return selected_spell_id_; }
    uint8_t get_selected_spell_tier() const { return selected_spell_tier_; }
    uint8_t get_config_cursor() const { return config_cursor_; }
    uint8_t get_bestiary_cursor() const { return bestiary_cursor_; }
    uint8_t get_bestiary_scroll_offset() const { return bestiary_scroll_offset_; }
    static uint8_t get_total_discovered_monsters(const GameSaveData& save_data);
    ConfigTab get_config_tab() const { return config_tab_; }
    void set_config_tab(ConfigTab tab) { config_tab_ = tab; }

    // Shop Subsystem Accessors (Delegated to ShopEngine)
    ShopMode get_shop_mode() const { return shop_engine_.get_shop_mode(); }
    const ShopInventory& get_current_shop() const { return shop_engine_.get_current_shop(); }
    uint8_t get_shop_cursor() const { return shop_engine_.get_shop_cursor(); }
    uint8_t get_shop_sub_cursor() const { return shop_engine_.get_shop_sub_cursor(); }
    uint8_t get_shop_item_idx() const { return shop_engine_.get_shop_item_idx(); }
    uint8_t get_shop_target_hero() const { return shop_engine_.get_shop_target_hero(); }
    const std::string& get_shop_dialogue() const { return shop_engine_.get_shop_dialogue(); }
    uint32_t get_shop_service_cost() const { return shop_engine_.get_shop_service_cost(); }
    bool is_clinic_revive_all() const { return shop_engine_.is_clinic_revive_all(); }
    uint8_t get_spell_assign_hero() const { return shop_engine_.get_spell_assign_hero(); }
    uint8_t get_spell_assign_tier() const { return shop_engine_.get_spell_assign_tier(); }
    uint8_t get_spell_assign_slot() const { return shop_engine_.get_spell_assign_slot(); }
    int     get_spell_assign_copy_idx() const { return shop_engine_.get_spell_assign_copy_idx(); }
    int     get_spell_assign_list_cursor() const { return shop_engine_.get_spell_assign_list_cursor(); }

    ItemTab get_item_tab() const { return item_tab_; }
    void set_item_tab(ItemTab tab) { item_tab_ = tab; }
    static std::vector<ItemMenuEntry> build_item_menu_entries(const GameSaveData& save_data, ItemTab tab);

    const ShopEngine& get_shop_engine() const { return shop_engine_; }
    ShopEngine& get_shop_engine_mut() { return shop_engine_; }

    std::string get_item_name(ShopType type, uint8_t item_id) const {
        return shop_engine_.get_item_name(type, item_id);
    }
    uint32_t get_item_price(ShopType type, uint8_t item_id) const {
        return shop_engine_.get_item_price(type, item_id, loader_);
    }
    uint32_t get_sell_price(ShopType type, uint8_t item_id) const {
        return shop_engine_.get_sell_price(type, item_id, loader_);
    }

    static std::string get_weapon_name(uint8_t item_id);
    static std::string get_armor_name(uint8_t item_id);
    static std::string get_spell_name(uint8_t item_id);
    static std::string get_consumable_name(uint8_t item_id);

    // Input Handling
    MenuAction handle_input(
        InputKey key,
        GameSaveData& save_data,
        MapEngine& map_engine,
        AudioEngine& audio,
        std::string& out_msg
    );

    // Equipment Manager (Delegated to EquipmentManager)
    bool equip_weapon(PartyCharacter& hero, uint8_t weapon_slot, uint8_t item_id) {
        return EquipmentManager::equip_weapon(hero, weapon_slot, item_id, loader_);
    }
    bool equip_armor(PartyCharacter& hero, uint8_t armor_slot, uint8_t item_id) {
        return EquipmentManager::equip_armor(hero, armor_slot, item_id, loader_);
    }
    void recalculate_hero_stats(PartyCharacter& hero) {
        EquipmentManager::recalculate_hero_stats(hero, loader_);
    }
    bool toggle_equipment_slot(PartyCharacter& hero, uint8_t slot_idx) {
        return EquipmentManager::toggle_equipment_slot(hero, slot_idx, loader_);
    }
    void trade_equipment_slots(PartyCharacter& hero_a, uint8_t slot_a, PartyCharacter& hero_b, uint8_t slot_b) {
        EquipmentManager::trade_equipment_slots(hero_a, slot_a, hero_b, slot_b, loader_);
    }
    void drop_equipment_slot(PartyCharacter& hero, uint8_t slot_idx) {
        EquipmentManager::drop_equipment_slot(hero, slot_idx, loader_);
    }

    // Consumables & Camping Pipeline (Delegated to CampingSystem)
    bool use_consumable_potion(GameSaveData& save_data, uint8_t item_idx, uint8_t target_hero_idx, std::string& out_msg) {
        return CampingSystem::use_consumable_potion(save_data, item_idx, target_hero_idx, out_msg);
    }
    bool use_mana_crystal(GameSaveData& save_data, uint8_t target_hero_idx, uint8_t tier, std::string& out_msg) {
        return CampingSystem::use_mana_crystal(save_data, target_hero_idx, tier, out_msg);
    }
    bool swap_memorized_spell(GameSaveData& save_data, uint8_t hero_idx, uint8_t tier, uint8_t prepared_slot, uint8_t pool_slot, std::string& out_msg) {
        return CampingSystem::swap_memorized_spell(save_data, hero_idx, tier, prepared_slot, pool_slot, out_msg);
    }
    bool execute_camping_rest(GameSaveData& save_data, uint8_t camping_type, std::string& out_msg) {
        return CampingSystem::execute_camping_rest(save_data, camping_type, out_msg);
    }

    // Field Magic Casting (Delegated to CampingSystem)
    bool is_field_spell(uint8_t spell_id) const {
        return CampingSystem::is_field_spell(spell_id);
    }
    bool cast_field_spell(PartyCharacter& caster, uint8_t spell_id, uint8_t tier, GameSaveData& save_data, uint8_t target_idx, std::string& out_msg) {
        return CampingSystem::cast_field_spell(caster, spell_id, tier, save_data, target_idx, out_msg);
    }

    // EXP and Level Math
    static uint32_t get_exp_for_level(uint8_t level);
    static uint32_t get_exp_needed_for_next_level(uint8_t current_level, uint32_t current_exp);

    // Shop Transactions (Delegated to ShopEngine)
    void open_shop(uint8_t shop_id, GameSaveData& save_data) {
        current_state_ = MenuState::SHOP;
        shop_engine_.open_shop(shop_id, loader_, save_data);
    }
    void open_shop_direct(ShopType type, const std::array<uint8_t, 4>& items, const std::array<uint16_t, 4>& prices, uint32_t service_cost, GameSaveData& save_data) {
        current_state_ = MenuState::SHOP;
        shop_engine_.open_shop_direct(type, items, prices, service_cost, save_data);
    }
    void set_qol_settings(QoLSettings* qol) {
        qol_settings_ = qol;
        shop_engine_.set_qol_settings(qol);
    }
    const QoLSettings* get_qol_settings() const { return qol_settings_; }
    uint8_t get_buy_quantity() const { return shop_engine_.get_buy_quantity(); }

    bool buy_item(uint8_t item_id, GameSaveData& save_data, uint32_t price, uint8_t quantity = 1) {
        return ShopEngine::buy_item(item_id, save_data, price, quantity);
    }
    bool buy_magic_spell(PartyCharacter& hero, uint8_t spell_id, GameSaveData& save_data, uint32_t price) {
        return ShopEngine::buy_magic_spell(hero, spell_id, save_data, price);
    }
    bool rest_at_inn(GameSaveData& save_data, uint32_t inn_price) {
        return ShopEngine::rest_at_inn(save_data, inn_price);
    }
    bool revive_at_clinic(PartyCharacter& hero, GameSaveData& save_data, uint32_t clinic_price) {
        return ShopEngine::revive_at_clinic(hero, save_data, clinic_price);
    }
    bool restock_all_potions(GameSaveData& save_data, uint32_t& out_gold_spent, std::string& out_msg) {
        return ShopEngine::restock_all_potions(save_data, out_gold_spent, out_msg);
    }
    static uint32_t get_clinic_revive_all_cost(const GameSaveData& save_data, uint32_t clinic_price, size_t& out_dead_count) {
        return ShopEngine::get_clinic_revive_all_cost(save_data, clinic_price, out_dead_count);
    }
    static bool revive_all_at_clinic(GameSaveData& save_data, uint32_t clinic_price, uint32_t& out_total_cost, size_t& out_revived_count) {
        return ShopEngine::revive_all_at_clinic(save_data, clinic_price, out_total_cost, out_revived_count);
    }
    static bool sell_consumable(uint8_t item_id, GameSaveData& save_data, uint32_t sell_price, uint8_t quantity = 1) {
        return ShopEngine::sell_consumable(item_id, save_data, sell_price, quantity);
    }

    // Bahamut Class Promotion
    bool promote_party_classes(GameSaveData& save_data, std::string& out_message);

    // Lineup Manager
    void reorder_party_lineup(GameSaveData& save_data, size_t slot_a, size_t slot_b);

    // Shop Input Handlers
    MenuAction handle_shop_input(
        InputKey key,
        GameSaveData& save_data,
        AudioEngine& audio,
        std::string& out_msg
    );
    MenuAction handle_shop_input(
        InputKey key,
        GameSaveData& save_data,
        AudioEngine& audio
    );

private:
    const DataLoader& loader_;
    ShopEngine shop_engine_;
    MenuState current_state_ = MenuState::CLOSED;
    QoLSettings* qol_settings_ = nullptr;

    // Cursors
    uint8_t main_cursor_ = 0;          // 0: ITEM, 1: MAGIC, 2: EQUIP, 3: STATUS, 4: BESTIARY, 5: CONFIG, 6: SAVE
    ConfigTab config_tab_ = ConfigTab::DISPLAY;
    uint8_t config_cursor_ = 0;        // index within active tab
    uint8_t char_cursor_ = 0;          // 0..3 party character
    ItemTab item_tab_ = ItemTab::ALL;
    uint8_t item_cursor_ = 0;          // 0..N item index
    uint8_t item_scroll_offset_ = 0;   // 0..N scroll offset
    int selected_consumable_id_ = -1;  // Selected consumable id for ITEM_TARGET_SELECT
    uint8_t magic_cursor_ = 0;         // 0..23 (8 tiers x 3 slots)
    EquipTab equip_tab_ = EquipTab::EQUIP;
    uint8_t equip_slot_cursor_ = 0;    // 0..3 weapon, 4..7 armor
    uint8_t target_char_cursor_ = 0;   // 0..3 target party member

    // Camping State
    uint8_t camping_type_ = 0;         // 0: TENT, 1: CABIN, 2: HOUSE
    uint8_t camping_confirm_cursor_ = 0; // 0: YES, 1: NO

    // Quicksave Prompt State
    uint8_t quicksave_confirm_cursor_ = 0; // 0: YES, 1: NO

    // Trade State
    int trade_stage_ = 0;              // 0: Select src item, 1: Select dest hero & item
    uint8_t trade_src_char_ = 0;
    uint8_t trade_src_slot_ = 0;

    // Magic Casting State
    uint8_t selected_spell_id_ = 0xFF;
    uint8_t selected_spell_tier_ = 0;

    // Lineup Swap State
    int lineup_swap_stage_ = 0;        // 0: Select Hero A, 1: Select Hero B
    uint8_t lineup_src_char_ = 0;

    // Bestiary State
    uint8_t bestiary_cursor_ = 0;        // 0..127
    uint8_t bestiary_scroll_offset_ = 0; // 0..118
};

} // namespace ff1

#endif // MENU_ENGINE_HPP
