#include "shop_engine.hpp"
#include "equipment_manager.hpp"
#include "spell_inventory.hpp"
#include "data/game_data_utils.hpp"
#include "engine/audio_engine.hpp"
#include <algorithm>
#include <vector>

namespace ff1 {

void ShopEngine::open_shop(uint8_t shop_id, const DataLoader& loader, GameSaveData& save_data) {
    (void)save_data;
    shop_cursor_ = 0;
    shop_sub_cursor_ = 0;
    shop_item_idx_ = 0;
    shop_target_hero_ = 0;
    buy_quantity_ = 1;
    clinic_revive_all_ = false;

    const auto& all_shops = loader.get_shops();
    if (!all_shops.empty()) {
        if (shop_id == 0 || shop_id >= all_shops.size() || all_shops[shop_id].shop_id == 0) {
            shop_mode_ = ShopMode::NONE;
            shop_dialogue_ = "Shop is closed.";
            return;
        }
        current_shop_ = all_shops[shop_id];
    } else {
        current_shop_.shop_id = shop_id;
        current_shop_.type = ShopType::WEAPON;
        current_shop_.items = {0, 1, 2, 3};
        current_shop_.prices = {10, 5, 5, 10};
    }

    if (current_shop_.type == ShopType::INN) {
        shop_mode_ = ShopMode::INN_PROMPT;
        shop_service_cost_ = (current_shop_.prices[0] > 0) ? current_shop_.prices[0] : 30;
        shop_dialogue_ = "Stay the night for " + std::to_string(shop_service_cost_) + " GP?";
    } else if (current_shop_.type == ShopType::CLINIC) {
        shop_mode_ = ShopMode::CLINIC_SELECT_HERO;
        shop_service_cost_ = (current_shop_.prices[0] > 0) ? current_shop_.prices[0] : 40;
        shop_dialogue_ = "Who shall be revived?";
    } else {
        shop_mode_ = ShopMode::BUY_SELL_EXIT;
        shop_dialogue_ = "Welcome! What would you like to do?";
    }
}

void ShopEngine::open_shop_direct(
    ShopType type,
    const std::array<uint8_t, 4>& items,
    const std::array<uint16_t, 4>& prices,
    uint32_t service_cost,
    GameSaveData& save_data
) {
    (void)save_data;
    shop_cursor_ = 0;
    shop_sub_cursor_ = 0;
    shop_item_idx_ = 0;
    shop_target_hero_ = 0;
    buy_quantity_ = 1;
    clinic_revive_all_ = false;

    current_shop_.shop_id = 99;
    current_shop_.type = type;
    current_shop_.items = items;
    current_shop_.prices = prices;
    shop_service_cost_ = service_cost;

    if (type == ShopType::INN) {
        shop_mode_ = ShopMode::INN_PROMPT;
        shop_dialogue_ = "Stay the night for " + std::to_string(shop_service_cost_) + " GP?";
    } else if (type == ShopType::CLINIC) {
        shop_mode_ = ShopMode::CLINIC_SELECT_HERO;
        shop_dialogue_ = "Who shall be revived?";
    } else {
        shop_mode_ = ShopMode::BUY_SELL_EXIT;
        shop_dialogue_ = "Welcome! What would you like to do?";
    }
}

void ShopEngine::close_shop() {
    shop_mode_ = ShopMode::NONE;
}


MenuAction ShopEngine::handle_shop_input(
    InputKey key,
    GameSaveData& save_data,
    const DataLoader& loader,
    AudioEngine& audio,
    std::string& out_msg
) {
    (void)audio;
    MenuAction action = MenuAction::NONE;

    switch (shop_mode_) {
        case ShopMode::BUY_SELL_EXIT: {
            int max_options = (current_shop_.type == ShopType::WEAPON || current_shop_.type == ShopType::ARMOR || current_shop_.type == ShopType::ITEM) ? 3 : 2;
            if (key == InputKey::UP) {
                shop_cursor_ = (shop_cursor_ + max_options - 1) % max_options;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::DOWN) {
                shop_cursor_ = (shop_cursor_ + 1) % max_options;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::CONFIRM) {
                if (shop_cursor_ == 0) { // BUY
                    shop_mode_ = ShopMode::BUY_SELECT_ITEM;
                    shop_cursor_ = 0;
                    shop_dialogue_ = "What would you like?";
                    action = MenuAction::SOUND_SEL;
                } else if (shop_cursor_ == 1 && max_options == 3) { // SELL
                    if (current_shop_.type == ShopType::ITEM) {
                        bool has_any = (save_data.consumables.heal_potions > 0 ||
                                        save_data.consumables.pure_potions > 0 ||
                                        save_data.consumables.soft_potions > 0 ||
                                        save_data.consumables.tents > 0 ||
                                        save_data.consumables.cabins > 0 ||
                                        save_data.consumables.houses > 0);
                        if (!has_any) {
                            shop_dialogue_ = "You have no items to sell!";
                            action = MenuAction::SOUND_CANCEL;
                        } else {
                            shop_mode_ = ShopMode::SELL_SELECT_ITEM;
                            shop_cursor_ = 0;
                            shop_dialogue_ = "Which item to sell?";
                            action = MenuAction::SOUND_SEL;
                        }
                    } else {
                        shop_mode_ = ShopMode::SELL_CHOOSE_HERO;
                        shop_cursor_ = 0;
                        shop_dialogue_ = "Whose item do you want to sell?";
                        action = MenuAction::SOUND_SEL;
                    }
                } else { // EXIT
                    close_shop();
                    out_msg = "Please come again!";
                    action = MenuAction::CLOSE_MENU;
                }
            } else if (key == InputKey::CANCEL) {
                close_shop();
                out_msg = "Please come again!";
                action = MenuAction::CLOSE_MENU;
            }
            break;
        }

        case ShopMode::BUY_SELECT_ITEM: {
            if (key == InputKey::UP) {
                shop_cursor_ = (shop_cursor_ + 3) % 4;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::DOWN) {
                shop_cursor_ = (shop_cursor_ + 1) % 4;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::CONFIRM) {
                uint8_t item_id = current_shop_.items[shop_cursor_];
                if (item_id == 0xFF) {
                    shop_dialogue_ = "No item in that slot.";
                    action = MenuAction::SOUND_CANCEL;
                } else {
                    shop_item_idx_ = item_id;
                    if (current_shop_.type == ShopType::WEAPON || current_shop_.type == ShopType::ARMOR) {
                        shop_mode_ = ShopMode::BUY_CHOOSE_HERO;
                        shop_cursor_ = 0;
                        shop_dialogue_ = "Who will take it?";
                        action = MenuAction::SOUND_SEL;
                    } else if (current_shop_.type == ShopType::WHITE_MAGIC || current_shop_.type == ShopType::BLACK_MAGIC) {
                        shop_mode_ = ShopMode::BUY_CHOOSE_HERO;
                        shop_cursor_ = 0;
                        shop_dialogue_ = "Who will learn it?";
                        action = MenuAction::SOUND_SEL;
                    } else { // ITEM or CARAVAN
                        buy_quantity_ = 1;
                        uint32_t price = get_item_price(current_shop_.type, item_id, loader);
                        shop_mode_ = ShopMode::BUY_CONFIRM;
                        shop_sub_cursor_ = 0;
                        if (current_shop_.type == ShopType::ITEM) {
                            shop_dialogue_ = get_item_name(current_shop_.type, item_id) + " x" + std::to_string(buy_quantity_) + " for " + std::to_string(price * buy_quantity_) + " GP. OK?";
                        } else {
                            shop_dialogue_ = get_item_name(current_shop_.type, item_id) + " for " + std::to_string(price) + " GP. OK?";
                        }
                        action = MenuAction::SOUND_SEL;
                    }
                }
            } else if (current_shop_.type == ShopType::ITEM && key == InputKey::AUTO_REPEAT) {
                bool restock_enabled = (qol_settings_ != nullptr) ? qol_settings_->quick_restock_shortcut : true;
                if (restock_enabled) {
                    uint32_t spent = 0;
                    if (restock_all_potions(save_data, spent, out_msg)) {
                        shop_dialogue_ = out_msg;
                        action = MenuAction::SOUND_SEL;
                        break;
                    }
                }
            } else if (key == InputKey::CANCEL) {
                shop_mode_ = ShopMode::BUY_SELL_EXIT;
                shop_cursor_ = 0;
                shop_dialogue_ = "What else can I do for you?";
                action = MenuAction::SOUND_CANCEL;
            }
            break;
        }

        case ShopMode::BUY_CHOOSE_HERO: {
            if (key == InputKey::UP) {
                shop_cursor_ = (shop_cursor_ + 3) % 4;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::DOWN) {
                shop_cursor_ = (shop_cursor_ + 1) % 4;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::CONFIRM) {
                shop_target_hero_ = shop_cursor_;
                if (current_shop_.type == ShopType::WHITE_MAGIC || current_shop_.type == ShopType::BLACK_MAGIC) {
                    auto& hero = save_data.party[shop_target_hero_];
                    uint8_t spell_id = shop_item_idx_;
                    if (!can_class_learn_spell(hero.char_class, spell_id)) {
                        shop_dialogue_ = hero.name + " cannot learn this spell!";
                        action = MenuAction::SOUND_CANCEL;
                    } else if (SpellInventory::find_free_slot(save_data) < 0) {
                        shop_dialogue_ = "Spell inventory is full (128 copies max)!";
                        action = MenuAction::SOUND_CANCEL;
                    } else {
                        uint32_t price = get_item_price(current_shop_.type, spell_id, loader);
                        shop_mode_ = ShopMode::BUY_CONFIRM;
                        shop_sub_cursor_ = 0;
                        shop_dialogue_ = get_item_name(current_shop_.type, spell_id) + " for " + std::to_string(price) + " GP. OK?";
                        action = MenuAction::SOUND_SEL;
                    }
                } else {
                    // Check capacity
                    auto& hero = save_data.party[shop_target_hero_];
                    bool has_room = false;
                    if (current_shop_.type == ShopType::WEAPON) {
                        for (uint8_t w : hero.weapons) if (w == 0xFF) { has_room = true; break; }
                    } else {
                        for (uint8_t a : hero.armors) if (a == 0xFF) { has_room = true; break; }
                    }

                    if (!has_room) {
                        shop_dialogue_ = hero.name + " cannot carry anymore!";
                        action = MenuAction::SOUND_CANCEL;
                    } else {
                        uint32_t price = get_item_price(current_shop_.type, shop_item_idx_, loader);
                        shop_mode_ = ShopMode::BUY_CONFIRM;
                        shop_sub_cursor_ = 0;

                        if (current_shop_.type == ShopType::WEAPON) {
                            auto diff = EquipmentManager::calculate_weapon_diff(hero, shop_item_idx_, loader);
                            if (!diff.can_equip) {
                                shop_dialogue_ = hero.name + " cannot equip! Buy anyway for " + std::to_string(price) + " GP?";
                            } else {
                                std::string delta_str = (diff.atk_delta >= 0 ? "+" : "") + std::to_string(diff.atk_delta);
                                shop_dialogue_ = hero.name + " [ATK: " + std::to_string(diff.current_atk) + "->" + std::to_string(diff.projected_atk) + " (" + delta_str + ")] " + std::to_string(price) + " GP. OK?";
                            }
                        } else if (current_shop_.type == ShopType::ARMOR) {
                            auto diff = EquipmentManager::calculate_armor_diff(hero, shop_item_idx_, loader);
                            if (!diff.can_equip) {
                                shop_dialogue_ = hero.name + " cannot equip! Buy anyway for " + std::to_string(price) + " GP?";
                            } else {
                                std::string delta_str = (diff.def_delta >= 0 ? "+" : "") + std::to_string(diff.def_delta);
                                shop_dialogue_ = hero.name + " [DEF: " + std::to_string(diff.current_def) + "->" + std::to_string(diff.projected_def) + " (" + delta_str + ")] " + std::to_string(price) + " GP. OK?";
                            }
                        } else {
                            shop_dialogue_ = get_item_name(current_shop_.type, shop_item_idx_) + " for " + std::to_string(price) + " GP. OK?";
                        }
                        action = MenuAction::SOUND_SEL;
                    }
                }
            } else if (key == InputKey::CANCEL) {
                shop_mode_ = ShopMode::BUY_SELECT_ITEM;
                shop_cursor_ = 0;
                shop_dialogue_ = "What would you like?";
                action = MenuAction::SOUND_CANCEL;
            }
            break;
        }

        case ShopMode::BUY_CONFIRM: {
            bool is_consumable = (current_shop_.type == ShopType::ITEM);
            bool bulk_enabled = (qol_settings_ != nullptr) ? qol_settings_->bulk_shop_purchase : true;

            if (is_consumable && bulk_enabled) {
                uint32_t unit_price = get_item_price(current_shop_.type, shop_item_idx_, loader);
                uint8_t current_owned = 0;
                if (shop_item_idx_ == 0) current_owned = save_data.consumables.heal_potions;
                else if (shop_item_idx_ == 1) current_owned = save_data.consumables.pure_potions;
                else if (shop_item_idx_ == 2) current_owned = save_data.consumables.soft_potions;
                else if (shop_item_idx_ == 3) current_owned = save_data.consumables.tents;
                else if (shop_item_idx_ == 4) current_owned = save_data.consumables.cabins;
                else if (shop_item_idx_ == 5) current_owned = save_data.consumables.houses;

                uint8_t max_inventory = (current_owned < 99) ? (99 - current_owned) : 0;
                uint32_t max_affordable = (unit_price > 0) ? (save_data.gold / unit_price) : 99;
                uint8_t max_qty = static_cast<uint8_t>(std::min<uint32_t>(max_inventory, max_affordable));
                if (max_qty == 0) max_qty = 1;

                if (key == InputKey::RIGHT) {
                    if (buy_quantity_ < max_qty) {
                        buy_quantity_++;
                        shop_dialogue_ = get_item_name(current_shop_.type, shop_item_idx_) + " x" + std::to_string(buy_quantity_) + " for " + std::to_string(unit_price * buy_quantity_) + " GP. OK?";
                        action = MenuAction::SOUND_MOVE;
                    }
                    break;
                } else if (key == InputKey::LEFT) {
                    if (buy_quantity_ > 1) {
                        buy_quantity_--;
                        shop_dialogue_ = get_item_name(current_shop_.type, shop_item_idx_) + " x" + std::to_string(buy_quantity_) + " for " + std::to_string(unit_price * buy_quantity_) + " GP. OK?";
                        action = MenuAction::SOUND_MOVE;
                    }
                    break;
                } else if (key == InputKey::SELECT) {
                    buy_quantity_ = max_qty;
                    shop_dialogue_ = get_item_name(current_shop_.type, shop_item_idx_) + " x" + std::to_string(buy_quantity_) + " for " + std::to_string(unit_price * buy_quantity_) + " GP. OK?";
                    action = MenuAction::SOUND_MOVE;
                    break;
                }
            }

            if (key == InputKey::UP || key == InputKey::DOWN) {
                shop_sub_cursor_ ^= 1;
                action = MenuAction::SOUND_MOVE;
            } else if (!is_consumable && (key == InputKey::LEFT || key == InputKey::RIGHT)) {
                shop_sub_cursor_ ^= 1;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::CONFIRM) {
                if (shop_sub_cursor_ == 0) { // YES
                    uint32_t unit_price = get_item_price(current_shop_.type, shop_item_idx_, loader);
                    uint8_t qty = (is_consumable && bulk_enabled) ? buy_quantity_ : 1;
                    uint64_t total_price = static_cast<uint64_t>(unit_price) * qty;

                    if (static_cast<uint64_t>(save_data.gold) < total_price) {
                        shop_dialogue_ = "You cannot afford it!";
                        action = MenuAction::SOUND_CANCEL;
                    } else {
                        if (current_shop_.type == ShopType::WEAPON) {
                            auto& hero = save_data.party[shop_target_hero_];
                            int slot = -1;
                            for (int i = 0; i < 4; ++i) {
                                if (hero.weapons[i] == 0xFF) {
                                    hero.weapons[i] = shop_item_idx_;
                                    slot = i;
                                    break;
                                }
                            }
                            if (slot < 0) {
                                shop_dialogue_ = hero.name + " is carrying too many weapons!";
                                action = MenuAction::SOUND_CANCEL;
                            } else {
                                save_data.gold -= total_price;
                                if (DataLoader::can_class_equip_weapon(hero.char_class, shop_item_idx_)) {
                                    shop_dialogue_ = "Bought " + get_item_name(current_shop_.type, shop_item_idx_) + "! Equip to " + hero.name + " now?";
                                    shop_mode_ = ShopMode::BUY_DIRECT_EQUIP_CONFIRM;
                                    shop_sub_cursor_ = 0; // Default: YES
                                    action = MenuAction::SOUND_SEL;
                                } else {
                                    shop_dialogue_ = "Bought " + get_item_name(current_shop_.type, shop_item_idx_) + "! " + hero.name + " cannot equip this.";
                                    shop_mode_ = ShopMode::BUY_SELECT_ITEM;
                                    action = MenuAction::SOUND_SEL;
                                }
                            }
                        } else if (current_shop_.type == ShopType::ARMOR) {
                            auto& hero = save_data.party[shop_target_hero_];
                            int slot = -1;
                            for (int i = 0; i < 4; ++i) {
                                if (hero.armors[i] == 0xFF) {
                                    hero.armors[i] = shop_item_idx_;
                                    slot = i;
                                    break;
                                }
                            }
                            if (slot < 0) {
                                shop_dialogue_ = hero.name + " is carrying too much armor!";
                                action = MenuAction::SOUND_CANCEL;
                            } else {
                                save_data.gold -= total_price;
                                if (DataLoader::can_class_equip_armor(hero.char_class, shop_item_idx_)) {
                                    shop_dialogue_ = "Bought " + get_item_name(current_shop_.type, shop_item_idx_) + "! Equip to " + hero.name + " now?";
                                    shop_mode_ = ShopMode::BUY_DIRECT_EQUIP_CONFIRM;
                                    shop_sub_cursor_ = 0; // Default: YES
                                    action = MenuAction::SOUND_SEL;
                                } else {
                                    shop_dialogue_ = "Bought " + get_item_name(current_shop_.type, shop_item_idx_) + "! " + hero.name + " cannot equip this.";
                                    shop_mode_ = ShopMode::BUY_SELECT_ITEM;
                                    action = MenuAction::SOUND_SEL;
                                }
                            }
                        } else if (current_shop_.type == ShopType::WHITE_MAGIC || current_shop_.type == ShopType::BLACK_MAGIC) {
                            auto& hero = save_data.party[shop_target_hero_];
                            uint8_t tier = shop_item_idx_ / 8;
                            // Add a new copy to party inventory
                            int copy_idx = SpellInventory::add_copy(save_data, shop_item_idx_);
                            save_data.gold -= total_price;
                            bool active_equipped = false;
                            if (copy_idx >= 0) {
                                // Try to assign it to the first free slot of this hero in this tier
                                for (int s = 0; s < 3; ++s) {
                                    if (hero.spells[tier][s] == 0xFF) {
                                        SpellInventory::assign(save_data, copy_idx, shop_target_hero_, tier, static_cast<uint8_t>(s));
                                        active_equipped = true;
                                        break;
                                    }
                                }
                            }
                            if (active_equipped) {
                                shop_dialogue_ = hero.name + " learned " + get_item_name(current_shop_.type, shop_item_idx_) + "!";
                            } else {
                                shop_dialogue_ = hero.name + " — " + get_item_name(current_shop_.type, shop_item_idx_) + " added to party pool! Assign at an Inn.";
                            }
                            shop_mode_ = ShopMode::BUY_SELECT_ITEM;
                            action = MenuAction::SOUND_CAST;
                        } else if (current_shop_.type == ShopType::CARAVAN && shop_item_idx_ == 6) { // BOTTLE
                            save_data.gold -= total_price;
                            save_data.key_items_and_flags[static_cast<size_t>(KeyItem::BOTTLE)] = 1;
                            save_data.key_items_and_flags[QuestFlag::CARAVAN_BOTTLE_BOUGHT] = 1;
                            shop_dialogue_ = "Bought FAIRY BOTTLE! Take care of the fairy!";
                            shop_mode_ = ShopMode::BUY_SELL_EXIT;
                            action = MenuAction::SOUND_SEL;
                        } else {
                            // Consumables / Items
                            if (buy_item(shop_item_idx_, save_data, unit_price, qty)) {
                                shop_dialogue_ = "Thank you! What else?";
                                shop_mode_ = ShopMode::BUY_SELECT_ITEM;
                                action = MenuAction::SOUND_SEL;
                            } else {
                                shop_dialogue_ = "Cannot carry any more!";
                                shop_mode_ = ShopMode::BUY_SELECT_ITEM;
                                action = MenuAction::SOUND_CANCEL;
                            }
                        }
                    }
                } else { // NO
                    shop_dialogue_ = "Too bad... Something else?";
                    shop_mode_ = ShopMode::BUY_SELECT_ITEM;
                    action = MenuAction::SOUND_CANCEL;
                }
            } else if (key == InputKey::CANCEL) {
                shop_dialogue_ = "Too bad... Something else?";
                shop_mode_ = ShopMode::BUY_SELECT_ITEM;
                action = MenuAction::SOUND_CANCEL;
            }
            break;
        }

        case ShopMode::BUY_DIRECT_EQUIP_CONFIRM: {
            if (key == InputKey::UP || key == InputKey::DOWN) {
                shop_sub_cursor_ ^= 1;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::CONFIRM) {
                auto& hero = save_data.party[shop_target_hero_];
                if (shop_sub_cursor_ == 0) { // YES -> Equip now
                    if (current_shop_.type == ShopType::WEAPON) {
                        for (int i = 0; i < 4; ++i) {
                            if (hero.weapons[i] == shop_item_idx_ && !hero.is_weapon_equipped(i)) {
                                EquipmentManager::equip_weapon(hero, static_cast<uint8_t>(i), shop_item_idx_, loader);
                                break;
                            }
                        }
                    } else if (current_shop_.type == ShopType::ARMOR) {
                        for (int i = 0; i < 4; ++i) {
                            if (hero.armors[i] == shop_item_idx_ && !hero.is_armor_equipped(i)) {
                                EquipmentManager::equip_armor(hero, static_cast<uint8_t>(i), shop_item_idx_, loader);
                                break;
                            }
                        }
                    }
                    EquipmentManager::recalculate_hero_stats(hero, loader);
                    shop_dialogue_ = "Equipped " + get_item_name(current_shop_.type, shop_item_idx_) + " on " + hero.name + "! What else?";
                    action = MenuAction::SOUND_CAST;
                } else { // NO -> Leave unequipped in bag
                    shop_dialogue_ = "Placed in " + hero.name + "'s pack. What else?";
                    action = MenuAction::SOUND_SEL;
                }
                shop_mode_ = ShopMode::BUY_SELECT_ITEM;
            } else if (key == InputKey::CANCEL) {
                auto& hero = save_data.party[shop_target_hero_];
                shop_dialogue_ = "Placed in " + hero.name + "'s pack. What else?";
                shop_mode_ = ShopMode::BUY_SELECT_ITEM;
                action = MenuAction::SOUND_CANCEL;
            }
            break;
        }

        case ShopMode::SELL_CHOOSE_HERO: {
            if (key == InputKey::UP) {
                shop_cursor_ = (shop_cursor_ + 3) % 4;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::DOWN) {
                shop_cursor_ = (shop_cursor_ + 1) % 4;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::CONFIRM) {
                shop_target_hero_ = shop_cursor_;
                auto& hero = save_data.party[shop_target_hero_];
                bool has_any = false;
                if (current_shop_.type == ShopType::WEAPON) {
                    for (uint8_t w : hero.weapons) if (w != 0xFF) { has_any = true; break; }
                } else {
                    for (uint8_t a : hero.armors) if (a != 0xFF) { has_any = true; break; }
                }

                if (!has_any) {
                    shop_dialogue_ = hero.name + " has nothing to sell!";
                    action = MenuAction::SOUND_CANCEL;
                } else {
                    shop_mode_ = ShopMode::SELL_SELECT_ITEM;
                    shop_cursor_ = 0;
                    shop_dialogue_ = "Which item to sell?";
                    action = MenuAction::SOUND_SEL;
                }
            } else if (key == InputKey::CANCEL) {
                shop_mode_ = ShopMode::BUY_SELL_EXIT;
                shop_cursor_ = 1;
                shop_dialogue_ = "What else can I do for you?";
                action = MenuAction::SOUND_CANCEL;
            }
            break;
        }

        case ShopMode::SELL_SELECT_ITEM: {
            if (current_shop_.type == ShopType::ITEM) {
                if (key == InputKey::UP) {
                    shop_cursor_ = (shop_cursor_ + 5) % 6;
                    action = MenuAction::SOUND_MOVE;
                } else if (key == InputKey::DOWN) {
                    shop_cursor_ = (shop_cursor_ + 1) % 6;
                    action = MenuAction::SOUND_MOVE;
                } else if (key == InputKey::CONFIRM) {
                    uint8_t owned = 0;
                    if (shop_cursor_ == 0) owned = save_data.consumables.heal_potions;
                    else if (shop_cursor_ == 1) owned = save_data.consumables.pure_potions;
                    else if (shop_cursor_ == 2) owned = save_data.consumables.soft_potions;
                    else if (shop_cursor_ == 3) owned = save_data.consumables.tents;
                    else if (shop_cursor_ == 4) owned = save_data.consumables.cabins;
                    else if (shop_cursor_ == 5) owned = save_data.consumables.houses;

                    if (owned == 0) {
                        shop_dialogue_ = "You don't have any of those!";
                        action = MenuAction::SOUND_CANCEL;
                    } else {
                        shop_item_idx_ = shop_cursor_;
                        buy_quantity_ = 1;
                        uint32_t sell_price = get_sell_price(current_shop_.type, shop_item_idx_, loader);
                        shop_mode_ = ShopMode::SELL_CONFIRM;
                        shop_sub_cursor_ = 0;
                        shop_dialogue_ = get_item_name(current_shop_.type, shop_item_idx_) + " x" + std::to_string(buy_quantity_) + " for " + std::to_string(sell_price * buy_quantity_) + " GP. OK?";
                        action = MenuAction::SOUND_SEL;
                    }
                } else if (key == InputKey::CANCEL) {
                    shop_mode_ = ShopMode::BUY_SELL_EXIT;
                    shop_cursor_ = 1;
                    shop_dialogue_ = "What else can I do for you?";
                    action = MenuAction::SOUND_CANCEL;
                }
            } else {
                if (key == InputKey::UP) {
                    shop_cursor_ = (shop_cursor_ + 3) % 4;
                    action = MenuAction::SOUND_MOVE;
                } else if (key == InputKey::DOWN) {
                    shop_cursor_ = (shop_cursor_ + 1) % 4;
                    action = MenuAction::SOUND_MOVE;
                } else if (key == InputKey::CONFIRM) {
                    auto& hero = save_data.party[shop_target_hero_];
                    uint8_t item_id = (current_shop_.type == ShopType::WEAPON) ? hero.weapons[shop_cursor_] : hero.armors[shop_cursor_];
                    if (item_id == 0xFF) {
                        shop_dialogue_ = "Nothing in that slot!";
                        action = MenuAction::SOUND_CANCEL;
                    } else {
                        shop_item_idx_ = item_id;
                        uint32_t sell_price = get_sell_price(current_shop_.type, item_id, loader);
                        shop_mode_ = ShopMode::SELL_CONFIRM;
                        shop_sub_cursor_ = 0;
                        shop_dialogue_ = get_item_name(current_shop_.type, item_id) + " for " + std::to_string(sell_price) + " GP. OK?";
                        action = MenuAction::SOUND_SEL;
                    }
                } else if (key == InputKey::CANCEL) {
                    shop_mode_ = ShopMode::SELL_CHOOSE_HERO;
                    shop_cursor_ = shop_target_hero_;
                    shop_dialogue_ = "Whose item do you want to sell?";
                    action = MenuAction::SOUND_CANCEL;
                }
            }
            break;
        }

        case ShopMode::SELL_CONFIRM: {
            bool is_consumable = (current_shop_.type == ShopType::ITEM);
            if (is_consumable) {
                uint32_t unit_sell_price = get_sell_price(current_shop_.type, shop_item_idx_, loader);
                uint8_t current_owned = 0;
                if (shop_item_idx_ == 0) current_owned = save_data.consumables.heal_potions;
                else if (shop_item_idx_ == 1) current_owned = save_data.consumables.pure_potions;
                else if (shop_item_idx_ == 2) current_owned = save_data.consumables.soft_potions;
                else if (shop_item_idx_ == 3) current_owned = save_data.consumables.tents;
                else if (shop_item_idx_ == 4) current_owned = save_data.consumables.cabins;
                else if (shop_item_idx_ == 5) current_owned = save_data.consumables.houses;

                uint8_t max_qty = (current_owned > 0) ? current_owned : 1;

                if (key == InputKey::RIGHT) {
                    if (buy_quantity_ < max_qty) {
                        buy_quantity_++;
                        shop_dialogue_ = get_item_name(current_shop_.type, shop_item_idx_) + " x" + std::to_string(buy_quantity_) + " for " + std::to_string(unit_sell_price * buy_quantity_) + " GP. OK?";
                        action = MenuAction::SOUND_MOVE;
                    }
                    break;
                } else if (key == InputKey::LEFT) {
                    if (buy_quantity_ > 1) {
                        buy_quantity_--;
                        shop_dialogue_ = get_item_name(current_shop_.type, shop_item_idx_) + " x" + std::to_string(buy_quantity_) + " for " + std::to_string(unit_sell_price * buy_quantity_) + " GP. OK?";
                        action = MenuAction::SOUND_MOVE;
                    }
                    break;
                } else if (key == InputKey::SELECT) {
                    buy_quantity_ = max_qty;
                    shop_dialogue_ = get_item_name(current_shop_.type, shop_item_idx_) + " x" + std::to_string(buy_quantity_) + " for " + std::to_string(unit_sell_price * buy_quantity_) + " GP. OK?";
                    action = MenuAction::SOUND_MOVE;
                    break;
                }
            }

            if (key == InputKey::UP || key == InputKey::DOWN) {
                shop_sub_cursor_ ^= 1;
                action = MenuAction::SOUND_MOVE;
            } else if (!is_consumable && (key == InputKey::LEFT || key == InputKey::RIGHT)) {
                shop_sub_cursor_ ^= 1;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::CONFIRM) {
                if (shop_sub_cursor_ == 0) { // YES
                    if (is_consumable) {
                        uint32_t unit_sell_price = get_sell_price(current_shop_.type, shop_item_idx_, loader);
                        sell_consumable(shop_item_idx_, save_data, unit_sell_price, buy_quantity_);
                        uint32_t total_earned = unit_sell_price * buy_quantity_;
                        shop_dialogue_ = "Sold for " + std::to_string(total_earned) + " GP! Anything else?";
                        shop_mode_ = ShopMode::SELL_SELECT_ITEM;
                        action = MenuAction::SOUND_SEL;
                    } else {
                        auto& hero = save_data.party[shop_target_hero_];
                        uint32_t sell_price = get_sell_price(current_shop_.type, shop_item_idx_, loader);
                        if (current_shop_.type == ShopType::WEAPON) {
                            hero.weapons[shop_cursor_] = 0xFF;
                            hero.weapon_equipped[shop_cursor_] = false;
                            // Compact weapon slots
                            std::vector<std::pair<uint8_t, bool>> remaining;
                            for (int i = 0; i < 4; ++i) {
                                if (hero.weapons[i] != 0xFF) {
                                    remaining.push_back({hero.weapons[i], hero.weapon_equipped[i]});
                                }
                            }
                            for (int i = 0; i < 4; ++i) {
                                if (i < static_cast<int>(remaining.size())) {
                                    hero.weapons[i] = remaining[i].first;
                                    hero.weapon_equipped[i] = remaining[i].second;
                                } else {
                                    hero.weapons[i] = 0xFF;
                                    hero.weapon_equipped[i] = false;
                                }
                            }
                        } else {
                            hero.armors[shop_cursor_] = 0xFF;
                            hero.armor_equipped[shop_cursor_] = false;
                            // Compact armor slots
                            std::vector<std::pair<uint8_t, bool>> remaining;
                            for (int i = 0; i < 4; ++i) {
                                if (hero.armors[i] != 0xFF) {
                                    remaining.push_back({hero.armors[i], hero.armor_equipped[i]});
                                }
                            }
                            for (int i = 0; i < 4; ++i) {
                                if (i < static_cast<int>(remaining.size())) {
                                    hero.armors[i] = remaining[i].first;
                                    hero.armor_equipped[i] = remaining[i].second;
                                } else {
                                    hero.armors[i] = 0xFF;
                                    hero.armor_equipped[i] = false;
                                }
                            }
                        }
                        EquipmentManager::recalculate_hero_stats(hero, loader);
                        save_data.gold = std::min<uint32_t>(999999, save_data.gold + sell_price);
                        shop_dialogue_ = "Sold for " + std::to_string(sell_price) + " GP! Anything else?";
                        shop_mode_ = ShopMode::SELL_CHOOSE_HERO;
                        action = MenuAction::SOUND_SEL;
                    }
                } else { // NO
                    shop_dialogue_ = "Too bad... Something else?";
                    shop_mode_ = ShopMode::SELL_SELECT_ITEM;
                    action = MenuAction::SOUND_CANCEL;
                }
            } else if (key == InputKey::CANCEL) {
                shop_dialogue_ = "Cancelled sale.";
                shop_mode_ = ShopMode::SELL_SELECT_ITEM;
                action = MenuAction::SOUND_CANCEL;
            }
            break;
        }

        case ShopMode::INN_PROMPT: {
            if (key == InputKey::LEFT || key == InputKey::RIGHT || key == InputKey::UP || key == InputKey::DOWN) {
                shop_sub_cursor_ ^= 1;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::CONFIRM) {
                if (shop_sub_cursor_ == 0) { // YES
                    if (save_data.gold < shop_service_cost_) {
                        shop_dialogue_ = "You cannot afford to stay here!";
                        action = MenuAction::SOUND_CANCEL;
                    } else {
                        save_data.gold -= shop_service_cost_;
                        for (auto& hero : save_data.party) {
                            if (hero.stats.hp > 0 && !(hero.status_ailments & Status::DEATH)) {
                                hero.stats.hp = hero.stats.max_hp;
                                hero.stats.mp = hero.stats.max_mp;
                                hero.status_ailments &= ~(Status::POISON | Status::BLIND | Status::SILENCE | Status::SLEEP | Status::PARALYSIS);
                            }
                        }
                        SaveSystem::save_game("ff1_save.sav", save_data);
                        shop_mode_ = ShopMode::INN_RESTING;
                        shop_dialogue_ = "Rested and saved! Hold RESET while turning POWER off.";
                        action = MenuAction::SAVE_GAME_TRIGGERED;
                    }
                } else { // NO
                    close_shop();
                    out_msg = "Please come again!";
                    action = MenuAction::CLOSE_MENU;
                }
            } else if (key == InputKey::CANCEL) {
                close_shop();
                out_msg = "Please come again!";
                action = MenuAction::CLOSE_MENU;
            }
            break;
        }

        case ShopMode::INN_RESTING: {
            if (key == InputKey::CONFIRM || key == InputKey::CANCEL || key == InputKey::START) {
                // After resting, check if there are unassigned spell copies to distribute
                bool has_unassigned = SpellInventory::count_all_unassigned(save_data) > 0;
                if (has_unassigned && key != InputKey::CANCEL) {
                    // Offer spell reassignment (CANCEL / B skips it)
                    spell_assign_hero_ = 0;
                    shop_cursor_ = 0;
                    shop_mode_ = ShopMode::SPELL_ASSIGN_SELECT_HERO;
                    shop_dialogue_ = "Unassigned spells in party pool. Assign now? (B=Skip)";
                    action = MenuAction::SOUND_SEL;
                } else {
                    close_shop();
                    out_msg = "Good luck on your journey!";
                    action = MenuAction::CLOSE_MENU;
                }
            }
            break;
        }

        case ShopMode::SPELL_ASSIGN_SELECT_HERO: {
            // Choose which hero to manage. CANCEL exits.
            if (key == InputKey::UP) {
                shop_cursor_ = (shop_cursor_ + 3) % 4;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::DOWN) {
                shop_cursor_ = (shop_cursor_ + 1) % 4;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::CONFIRM) {
                spell_assign_hero_ = shop_cursor_;
                shop_cursor_ = 0;
                shop_mode_ = ShopMode::SPELL_ASSIGN_SELECT_SLOT;
                const auto& hero = save_data.party[spell_assign_hero_];
                shop_dialogue_ = hero.name + ": select an empty slot to fill, or B to go back.";
                action = MenuAction::SOUND_SEL;
            } else if (key == InputKey::CANCEL) {
                close_shop();
                out_msg = "Good luck on your journey!";
                action = MenuAction::CLOSE_MENU;
            }
            break;
        }

        case ShopMode::SPELL_ASSIGN_SELECT_SLOT: {
            // Navigate a flat list of all 24 hero spell slots (8 tiers x 3 slots).
            // shop_cursor_ is the flat index 0..23: tier = cursor/3, slot = cursor%3.
            if (key == InputKey::UP) {
                shop_cursor_ = (shop_cursor_ + 23) % 24;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::DOWN) {
                shop_cursor_ = (shop_cursor_ + 1) % 24;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::CONFIRM) {
                uint8_t tier = shop_cursor_ / 3;
                uint8_t slot = shop_cursor_ % 3;
                spell_assign_tier_ = tier;
                spell_assign_slot_ = slot;
                const auto& hero = save_data.party[spell_assign_hero_];
                uint8_t cur_spell = hero.spells[tier][slot];
                if (cur_spell != 0xFF) {
                    // Occupied slot — offer to UNASSIGN it
                    shop_mode_ = ShopMode::SPELL_ASSIGN_SELECT_COPY;
                    spell_assign_copy_idx_ = -2; // sentinel: unassign mode
                    spell_assign_list_cursor_ = 0;
                    shop_dialogue_ = "Unassign spell from this slot? Or pick a new spell.";
                } else {
                    // Empty slot — go pick a copy
                    shop_mode_ = ShopMode::SPELL_ASSIGN_SELECT_COPY;
                    spell_assign_copy_idx_ = -1;
                    spell_assign_list_cursor_ = 0;
                    shop_dialogue_ = "Choose a spell copy to assign here.";
                }
                action = MenuAction::SOUND_SEL;
            } else if (key == InputKey::CANCEL) {
                shop_cursor_ = spell_assign_hero_;
                shop_mode_ = ShopMode::SPELL_ASSIGN_SELECT_HERO;
                shop_dialogue_ = "Whose spells do you want to manage? (B=Skip)";
                action = MenuAction::SOUND_CANCEL;
            }
            break;
        }

        case ShopMode::SPELL_ASSIGN_SELECT_COPY: {
            // Build the list of valid choices:
            // If spell_assign_copy_idx_ == -2 (unassign mode): first entry is "UNASSIGN", rest are unassigned copies for this tier
            // Otherwise: list unassigned copies compatible with this hero/tier
            auto unassigned = SpellInventory::get_unassigned_copies(save_data);
            // Filter to copies whose spell_id is in this tier and eligible for the hero
            std::vector<int> eligible;
            for (int ci : unassigned) {
                uint8_t sid = save_data.spell_inventory[ci].spell_id;
                if (sid == 0xFF) continue;
                if (sid / 8 != spell_assign_tier_) continue;
                if (!can_class_learn_spell(save_data.party[spell_assign_hero_].char_class, sid)) continue;
                eligible.push_back(ci);
            }
            // Also: if the current slot is occupied we offer an UNASSIGN option at index 0
            bool unassign_mode = (spell_assign_copy_idx_ == -2);
            int list_size = (int)eligible.size() + (unassign_mode ? 1 : 0);

            if (list_size == 0) {
                shop_dialogue_ = "No eligible spell copies available.";
                if (key == InputKey::CONFIRM || key == InputKey::CANCEL) {
                    shop_cursor_ = spell_assign_tier_ * 3 + spell_assign_slot_;
                    shop_mode_ = ShopMode::SPELL_ASSIGN_SELECT_SLOT;
                    action = MenuAction::SOUND_CANCEL;
                }
                break;
            }
            if (key == InputKey::UP) {
                spell_assign_list_cursor_ = (spell_assign_list_cursor_ + list_size - 1) % list_size;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::DOWN) {
                spell_assign_list_cursor_ = (spell_assign_list_cursor_ + 1) % list_size;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::CONFIRM) {
                if (unassign_mode && spell_assign_list_cursor_ == 0) {
                    // Unassign the current occupant
                    // Find the copy assigned to [spell_assign_hero_][spell_assign_tier_][spell_assign_slot_]
                    int uc = -1;
                    for (int i = 0; i < (int)GameSaveData::SPELL_INVENTORY_CAP; ++i) {
                        const auto& c = save_data.spell_inventory[i];
                        if (c.equipped_hero == spell_assign_hero_ &&
                            c.equipped_tier == spell_assign_tier_ &&
                            c.equipped_slot == spell_assign_slot_) {
                            uc = i; break;
                        }
                    }
                    if (uc >= 0) SpellInventory::unassign(save_data, uc);
                    shop_dialogue_ = "Spell returned to party pool.";
                } else {
                    int eligible_idx = spell_assign_list_cursor_ - (unassign_mode ? 1 : 0);
                    if (eligible_idx >= 0 && eligible_idx < (int)eligible.size()) {
                        int ci = eligible[eligible_idx];
                        // If slot was occupied, unassign it first
                        if (save_data.party[spell_assign_hero_].spells[spell_assign_tier_][spell_assign_slot_] != 0xFF) {
                            for (int i = 0; i < (int)GameSaveData::SPELL_INVENTORY_CAP; ++i) {
                                const auto& c = save_data.spell_inventory[i];
                                if (c.equipped_hero == spell_assign_hero_ &&
                                    c.equipped_tier == spell_assign_tier_ &&
                                    c.equipped_slot == spell_assign_slot_) {
                                    SpellInventory::unassign(save_data, i); break;
                                }
                            }
                        }
                        SpellInventory::assign(save_data, ci, spell_assign_hero_, spell_assign_tier_, spell_assign_slot_);
                        uint8_t sid = save_data.spell_inventory[ci].spell_id;
                        shop_dialogue_ = save_data.party[spell_assign_hero_].name + " prepared " + get_item_name(current_shop_.type == ShopType::WHITE_MAGIC ? ShopType::WHITE_MAGIC : ShopType::BLACK_MAGIC, sid) + "!";
                    }
                }
                // Return to slot selection
                shop_cursor_ = spell_assign_tier_ * 3 + spell_assign_slot_;
                shop_mode_ = ShopMode::SPELL_ASSIGN_SELECT_SLOT;
                action = MenuAction::SOUND_CAST;
            } else if (key == InputKey::CANCEL) {
                shop_cursor_ = spell_assign_tier_ * 3 + spell_assign_slot_;
                shop_mode_ = ShopMode::SPELL_ASSIGN_SELECT_SLOT;
                action = MenuAction::SOUND_CANCEL;
            }
            break;
        }

        case ShopMode::SPELL_ASSIGN_CONFIRM: {
            // Currently unused (confirm is inline in SELECT_COPY), kept for future use
            if (key == InputKey::CANCEL) {
                shop_mode_ = ShopMode::SPELL_ASSIGN_SELECT_COPY;
                action = MenuAction::SOUND_CANCEL;
            }
            break;
        }

        case ShopMode::CLINIC_SELECT_HERO: {
            // Find dead heroes
            std::vector<uint8_t> dead_indices;
            for (uint8_t i = 0; i < 4; ++i) {
                if (save_data.party[i].stats.hp == 0 || (save_data.party[i].status_ailments & (Status::DEATH | Status::STONE))) {
                    dead_indices.push_back(i);
                }
            }

            if (dead_indices.empty()) {
                shop_dialogue_ = "Nobody is dead! You don't need my services.";
                if (key == InputKey::CONFIRM || key == InputKey::CANCEL) {
                    close_shop();
                    action = MenuAction::CLOSE_MENU;
                }
            } else if (dead_indices.size() == 1) {
                shop_cursor_ = 0;
                if (key == InputKey::CONFIRM) {
                    clinic_revive_all_ = false;
                    shop_target_hero_ = dead_indices[0];
                    shop_mode_ = ShopMode::CLINIC_CONFIRM;
                    shop_sub_cursor_ = 0;
                    shop_dialogue_ = "Revive " + save_data.party[shop_target_hero_].name + " for " + std::to_string(shop_service_cost_) + " GP?";
                    action = MenuAction::SOUND_SEL;
                } else if (key == InputKey::CANCEL) {
                    close_shop();
                    out_msg = "May the Light protect you.";
                    action = MenuAction::CLOSE_MENU;
                }
            } else {
                size_t total_options = 1 + dead_indices.size();
                if (key == InputKey::UP) {
                    shop_cursor_ = (shop_cursor_ + total_options - 1) % total_options;
                    action = MenuAction::SOUND_MOVE;
                } else if (key == InputKey::DOWN) {
                    shop_cursor_ = (shop_cursor_ + 1) % total_options;
                    action = MenuAction::SOUND_MOVE;
                } else if (key == InputKey::CONFIRM) {
                    if (shop_cursor_ == 0) {
                        clinic_revive_all_ = true;
                        uint32_t total_cost = shop_service_cost_ * static_cast<uint32_t>(dead_indices.size());
                        shop_mode_ = ShopMode::CLINIC_CONFIRM;
                        shop_sub_cursor_ = 0;
                        shop_dialogue_ = "Revive ALL (" + std::to_string(dead_indices.size()) + ") for " + std::to_string(total_cost) + " GP?";
                        action = MenuAction::SOUND_SEL;
                    } else {
                        clinic_revive_all_ = false;
                        shop_target_hero_ = dead_indices[shop_cursor_ - 1];
                        shop_mode_ = ShopMode::CLINIC_CONFIRM;
                        shop_sub_cursor_ = 0;
                        shop_dialogue_ = "Revive " + save_data.party[shop_target_hero_].name + " for " + std::to_string(shop_service_cost_) + " GP?";
                        action = MenuAction::SOUND_SEL;
                    }
                } else if (key == InputKey::CANCEL) {
                    close_shop();
                    out_msg = "May the Light protect you.";
                    action = MenuAction::CLOSE_MENU;
                }
            }
            break;
        }

        case ShopMode::CLINIC_CONFIRM: {
            if (key == InputKey::LEFT || key == InputKey::RIGHT || key == InputKey::UP || key == InputKey::DOWN) {
                shop_sub_cursor_ ^= 1;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::CONFIRM) {
                if (shop_sub_cursor_ == 0) { // YES
                    if (clinic_revive_all_) {
                        uint32_t total_cost = 0;
                        size_t revived_count = 0;
                        if (!revive_all_at_clinic(save_data, shop_service_cost_, total_cost, revived_count)) {
                            shop_dialogue_ = "You cannot afford this revival!";
                            action = MenuAction::SOUND_CANCEL;
                        } else {
                            shop_dialogue_ = "Revived " + std::to_string(revived_count) + " heroes with 1 HP!";
                            shop_mode_ = ShopMode::CLINIC_SELECT_HERO;
                            shop_cursor_ = 0;
                            clinic_revive_all_ = false;
                            action = MenuAction::SOUND_CAST;
                        }
                    } else {
                        if (save_data.gold < shop_service_cost_) {
                            shop_dialogue_ = "You cannot afford this revival!";
                            action = MenuAction::SOUND_CANCEL;
                        } else {
                            auto& hero = save_data.party[shop_target_hero_];
                            revive_at_clinic(hero, save_data, shop_service_cost_);
                            shop_dialogue_ = hero.name + " revived with 1 HP! Who else?";
                            shop_mode_ = ShopMode::CLINIC_SELECT_HERO;
                            shop_cursor_ = 0;
                            clinic_revive_all_ = false;
                            action = MenuAction::SOUND_CAST;
                        }
                    }
                } else { // NO
                    shop_dialogue_ = "Who else shall be revived?";
                    shop_mode_ = ShopMode::CLINIC_SELECT_HERO;
                    shop_cursor_ = 0;
                    clinic_revive_all_ = false;
                    action = MenuAction::SOUND_CANCEL;
                }
            } else if (key == InputKey::CANCEL) {
                shop_mode_ = ShopMode::CLINIC_SELECT_HERO;
                shop_cursor_ = 0;
                clinic_revive_all_ = false;
                action = MenuAction::SOUND_CANCEL;
            }
            break;
        }

        default:
            break;
    }

    return action;
}


} // namespace ff1
