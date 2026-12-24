#include "menu_engine.hpp"
#include "core/map_engine.hpp"
#include "engine/audio_engine.hpp"
#include "data/game_data_utils.hpp"
#include <algorithm>
#include <iostream>

namespace ff1 {

MenuEngine::MenuEngine(const DataLoader& loader) : loader_(loader) {}

void MenuEngine::open_main_menu() {
    current_state_ = MenuState::MAIN_MENU;
    main_cursor_ = 0;
    item_cursor_ = 0;
    item_scroll_offset_ = 0;
    trade_stage_ = 0;
    lineup_swap_stage_ = 0;
}

void MenuEngine::open_world_map() {
    current_state_ = MenuState::WORLD_MAP_SCREEN;
}

void MenuEngine::close_menu() {
    current_state_ = MenuState::CLOSED;
    trade_stage_ = 0;
    lineup_swap_stage_ = 0;
    shop_engine_.close_shop();
}

uint32_t MenuEngine::get_exp_for_level(uint8_t level) {
    return data_utils::get_exp_for_level(level);
}

uint32_t MenuEngine::get_exp_needed_for_next_level(uint8_t current_level, uint32_t current_exp) {
    return data_utils::get_exp_needed_for_next_level(current_level, current_exp);
}

std::string MenuEngine::get_weapon_name(uint8_t item_id) {
    return data_utils::get_weapon_name(item_id);
}

std::string MenuEngine::get_armor_name(uint8_t item_id) {
    return data_utils::get_armor_name(item_id);
}

std::string MenuEngine::get_spell_name(uint8_t item_id) {
    return data_utils::get_spell_name(item_id);
}

std::string MenuEngine::get_consumable_name(uint8_t item_id) {
    return data_utils::get_consumable_name(item_id);
}

MenuAction MenuEngine::handle_input(
    InputKey key,
    GameSaveData& save_data,
    MapEngine& map_engine,
    AudioEngine& audio,
    std::string& out_msg
) {
    (void)map_engine;
    (void)audio;
    MenuAction action = MenuAction::NONE;

    if (current_state_ == MenuState::SHOP) {
        action = handle_shop_input(key, save_data, audio, out_msg);
        if (action == MenuAction::CLOSE_MENU) {
            current_state_ = MenuState::CLOSED;
        }
        return action;
    }

    if (current_state_ == MenuState::WORLD_MAP_SCREEN) {
        if (key == InputKey::CANCEL || key == InputKey::START || key == InputKey::CONFIRM || key == InputKey::SELECT) {
            close_menu();
            action = MenuAction::CLOSE_MENU;
        }
        return action;
    }

    if (current_state_ == MenuState::MAIN_MENU) {
        if (key == InputKey::UP) {
            main_cursor_ = (main_cursor_ + 6) % 7;
            action = MenuAction::SOUND_MOVE;
        } else if (key == InputKey::DOWN) {
            main_cursor_ = (main_cursor_ + 1) % 7;
            action = MenuAction::SOUND_MOVE;
        } else if (key == InputKey::CONFIRM) {
            action = MenuAction::SOUND_SEL;
            switch (main_cursor_) {
                case 0: // ITEM
                    current_state_ = MenuState::ITEM_MENU;
                    item_cursor_ = 0;
                    item_scroll_offset_ = 0;
                    break;
                case 1: // MAGIC
                    current_state_ = MenuState::MAGIC_MENU;
                    char_cursor_ = 0;
                    magic_cursor_ = 0;
                    break;
                case 2: // EQUIP
                    current_state_ = MenuState::EQUIP_MENU;
                    char_cursor_ = 0;
                    equip_tab_ = EquipTab::EQUIP;
                    equip_slot_cursor_ = 0;
                    trade_stage_ = 0;
                    break;
                case 3: // STATUS
                    current_state_ = MenuState::STATUS_MENU;
                    char_cursor_ = 0;
                    break;
                case 4: // BESTIARY
                    current_state_ = MenuState::BESTIARY;
                    bestiary_cursor_ = 0;
                    bestiary_scroll_offset_ = 0;
                    break;
                case 5: // CONFIG
                    current_state_ = MenuState::CONFIG_MENU;
                    config_cursor_ = 0;
                    break;
                case 6: // SAVE
                    if (!qol_settings_ || qol_settings_->quicksave_mode == QuicksaveMode::OFF) {
                        out_msg = "Saves only at Inn or Tent.";
                        action = MenuAction::SOUND_CANCEL;
                    } else {
                        current_state_ = MenuState::QUICKSAVE_PROMPT;
                        quicksave_confirm_cursor_ = 0; // default to YES
                    }
                    break;
            }
        } else if (key == InputKey::CANCEL || key == InputKey::START) {
            close_menu();
            action = MenuAction::CLOSE_MENU;
        } else if (key == InputKey::SELECT) {
            current_state_ = MenuState::LINEUP_SELECT;
            char_cursor_ = 0;
            lineup_swap_stage_ = 0;
            action = MenuAction::SOUND_SEL;
        }
        return action;
    }

    if (current_state_ == MenuState::BESTIARY) {
        if (key == InputKey::UP) {
            if (bestiary_cursor_ > 0) {
                bestiary_cursor_--;
                if (bestiary_cursor_ < bestiary_scroll_offset_) {
                    bestiary_scroll_offset_ = bestiary_cursor_;
                }
                action = MenuAction::SOUND_MOVE;
            }
        } else if (key == InputKey::DOWN) {
            if (bestiary_cursor_ < 127) {
                bestiary_cursor_++;
                if (bestiary_cursor_ >= bestiary_scroll_offset_ + 10) {
                    bestiary_scroll_offset_ = bestiary_cursor_ - 9;
                }
                action = MenuAction::SOUND_MOVE;
            }
        } else if (key == InputKey::LEFT) { // Fast step -10
            if (bestiary_cursor_ >= 10) {
                bestiary_cursor_ -= 10;
            } else {
                bestiary_cursor_ = 0;
            }
            if (bestiary_cursor_ < bestiary_scroll_offset_) {
                bestiary_scroll_offset_ = bestiary_cursor_;
            }
            action = MenuAction::SOUND_MOVE;
        } else if (key == InputKey::RIGHT) { // Fast step +10
            if (bestiary_cursor_ + 10 < 128) {
                bestiary_cursor_ += 10;
            } else {
                bestiary_cursor_ = 127;
            }
            if (bestiary_cursor_ >= bestiary_scroll_offset_ + 10) {
                bestiary_scroll_offset_ = bestiary_cursor_ - 9;
            }
            action = MenuAction::SOUND_MOVE;
        } else if (key == InputKey::CANCEL || key == InputKey::START) {
            current_state_ = MenuState::MAIN_MENU;
            action = MenuAction::SOUND_CANCEL;
        }
        return action;
    }

    if (current_state_ == MenuState::CONFIG_MENU) {
        int max_items = 5;
        if (config_tab_ == ConfigTab::DISPLAY) max_items = 5;
        else if (config_tab_ == ConfigTab::AUDIO) max_items = 5;
        else if (config_tab_ == ConfigTab::GAMEPLAY) max_items = 6;
        else if (config_tab_ == ConfigTab::QOL_UI) max_items = 10; // 9 opts + Quicksave

        if (key == InputKey::SELECT) {
            // Cycle Tab
            int t = (static_cast<int>(config_tab_) + 1) % 4;
            config_tab_ = static_cast<ConfigTab>(t);
            config_cursor_ = 0;
            action = MenuAction::SOUND_MOVE;
            return action;
        }

        if (key == InputKey::UP) {
            config_cursor_ = (config_cursor_ + max_items - 1) % max_items;
            action = MenuAction::SOUND_MOVE;
        } else if (key == InputKey::DOWN) {
            config_cursor_ = (config_cursor_ + 1) % max_items;
            action = MenuAction::SOUND_MOVE;
        } else if (key == InputKey::LEFT || key == InputKey::RIGHT || key == InputKey::CONFIRM) {
            if (qol_settings_) {
                if (config_tab_ == ConfigTab::DISPLAY) {
                    switch (config_cursor_) {
                        case 0: { // CRT Preset
                            int cp = static_cast<int>(qol_settings_->crt_preset);
                            if (key == InputKey::LEFT) cp = (cp + 6) % 7;
                            else cp = (cp + 1) % 7;
                            qol_settings_->crt_preset = static_cast<CRTPreset>(cp);
                            qol_settings_->crt_params = CRTPipeline::get_preset_params(qol_settings_->crt_preset);
                            break;
                        }
                        case 1: qol_settings_->widescreen_canvas_426x240 ^= true; break;
                        case 2: qol_settings_->minimap_overlay_enabled ^= true; break;
                        case 3: qol_settings_->high_contrast_ui ^= true; break;
                        case 4: qol_settings_->screen_shake_enabled ^= true; break;
                    }
                } else if (config_tab_ == ConfigTab::AUDIO) {
                    switch (config_cursor_) {
                        case 0: // Audio Mode
                            qol_settings_->audio_mode = (qol_settings_->audio_mode == AudioMode::ENHANCED_VRC6)
                                ? AudioMode::AUTHENTIC_CHIPTUNE : AudioMode::ENHANCED_VRC6;
                            break;
                        case 1: // Channel Stealing
                            qol_settings_->authentic_channel_stealing ^= true;
                            break;
                        case 2: // Master Volume
                            if (key == InputKey::LEFT) qol_settings_->master_volume = (qol_settings_->master_volume >= 5) ? qol_settings_->master_volume - 5 : 0;
                            else qol_settings_->master_volume = std::min<uint8_t>(100, qol_settings_->master_volume + 5);
                            break;
                        case 3: // BGM Volume
                            if (key == InputKey::LEFT) qol_settings_->bgm_volume = (qol_settings_->bgm_volume >= 5) ? qol_settings_->bgm_volume - 5 : 0;
                            else qol_settings_->bgm_volume = std::min<uint8_t>(100, qol_settings_->bgm_volume + 5);
                            break;
                        case 4: // SFX Volume
                            if (key == InputKey::LEFT) qol_settings_->sfx_volume = (qol_settings_->sfx_volume >= 5) ? qol_settings_->sfx_volume - 5 : 0;
                            else qol_settings_->sfx_volume = std::min<uint8_t>(100, qol_settings_->sfx_volume + 5);
                            break;
                    }
                } else if (config_tab_ == ConfigTab::GAMEPLAY) {
                    if (config_cursor_ == 0) { // Preset
                        int p = static_cast<int>(qol_settings_->active_preset);
                        if (key == InputKey::LEFT) p = (p + 3) % 4;
                        else p = (p + 1) % 4;
                        qol_settings_->apply_preset(static_cast<GameplayPreset>(p));
                    } else {
                        qol_settings_->active_preset = GameplayPreset::CUSTOM;
                        switch (config_cursor_) {
                            case 1:
                                qol_settings_->retarget_mode = (qol_settings_->retarget_mode == RetargetMode::SMART_RETARGET)
                                    ? RetargetMode::AUTHENTIC_NES : RetargetMode::SMART_RETARGET;
                                break;
                            case 2: qol_settings_->turbo_fast_forward ^= true; break;
                            case 3: qol_settings_->auto_battle_repeat_turn ^= true; break;
                            case 4: qol_settings_->enable_dash_sprint ^= true; break;
                            case 5: qol_settings_->fix_nes_spell_bugs ^= true; break;
                        }
                    }
                } else if (config_tab_ == ConfigTab::QOL_UI) {
                    qol_settings_->active_preset = GameplayPreset::CUSTOM;
                    switch (config_cursor_) {
                        case 0: qol_settings_->bulk_shop_purchase ^= true; break;
                        case 1: qol_settings_->quick_restock_shortcut ^= true; break;
                        case 2: qol_settings_->one_touch_party_triage ^= true; break;
                        case 3: qol_settings_->show_active_buff_auras ^= true; break;
                        case 4: qol_settings_->inline_spell_mp_counters ^= true; break;
                        case 5: qol_settings_->shop_equip_preview ^= true; break;
                        case 6: qol_settings_->spike_tile_subtle_cues ^= true; break;
                        case 7: qol_settings_->dungeon_exit_prompt ^= true; break;
                        case 8: {
                            int s = static_cast<int>(qol_settings_->controller_prompt_style);
                            if (key == InputKey::LEFT) s = (s + 2) % 3;
                            else s = (s + 1) % 3;
                            qol_settings_->controller_prompt_style = static_cast<ControllerPromptStyle>(s);
                            break;
                        }
                        case 9: { // Quicksave mode cycling: SUSPEND -> PERSISTENT -> OFF
                            int q = static_cast<int>(qol_settings_->quicksave_mode);
                            if (key == InputKey::LEFT) q = (q + 2) % 3;
                            else q = (q + 1) % 3;
                            qol_settings_->quicksave_mode = static_cast<QuicksaveMode>(q);
                            break;
                        }
                    }
                }
            }
            action = MenuAction::SOUND_SEL;
        } else if (key == InputKey::CANCEL) {
            current_state_ = MenuState::MAIN_MENU;
            action = MenuAction::SOUND_MOVE;
        }
        return action;
    }

    if (current_state_ == MenuState::ITEM_MENU) {
        auto entries = build_item_menu_entries(save_data, item_tab_);
        int max_items = static_cast<int>(entries.size());
        if (max_items == 0) {
            item_cursor_ = 0;
            item_scroll_offset_ = 0;
        } else if (item_cursor_ >= max_items) {
            item_cursor_ = static_cast<uint8_t>(max_items - 1);
            if (item_cursor_ < item_scroll_offset_) item_scroll_offset_ = item_cursor_;
        }

        if (key == InputKey::LEFT) {
            int t = static_cast<int>(item_tab_);
            item_tab_ = static_cast<ItemTab>((t + 2) % 3);
            item_cursor_ = 0;
            item_scroll_offset_ = 0;
            action = MenuAction::SOUND_MOVE;
        } else if (key == InputKey::RIGHT) {
            int t = static_cast<int>(item_tab_);
            item_tab_ = static_cast<ItemTab>((t + 1) % 3);
            item_cursor_ = 0;
            item_scroll_offset_ = 0;
            action = MenuAction::SOUND_MOVE;
        } else if (key == InputKey::UP) {
            if (max_items > 0) {
                item_cursor_ = static_cast<uint8_t>((item_cursor_ + max_items - 1) % max_items);
                if (item_cursor_ < item_scroll_offset_) {
                    item_scroll_offset_ = item_cursor_;
                } else if (item_cursor_ >= item_scroll_offset_ + 8) {
                    item_scroll_offset_ = static_cast<uint8_t>(item_cursor_ - 7);
                }
                action = MenuAction::SOUND_MOVE;
            }
        } else if (key == InputKey::DOWN) {
            if (max_items > 0) {
                item_cursor_ = static_cast<uint8_t>((item_cursor_ + 1) % max_items);
                if (item_cursor_ >= item_scroll_offset_ + 8) {
                    item_scroll_offset_ = static_cast<uint8_t>(item_cursor_ - 7);
                } else if (item_cursor_ < item_scroll_offset_) {
                    item_scroll_offset_ = item_cursor_;
                }
                action = MenuAction::SOUND_MOVE;
            }
        } else if (key == InputKey::CONFIRM) {
            if (max_items > 0) {
                const auto& entry = entries[item_cursor_];
                if (entry.is_key) {
                    KeyItemInfo info = get_key_item_info(entry.key_item);
                    out_msg = info.name + ": " + info.description;
                    action = MenuAction::SOUND_SEL;
                } else if ((entry.consumable_id >= 0 && entry.consumable_id < 3) || entry.consumable_id == 6) {
                    selected_consumable_id_ = entry.consumable_id;
                    current_state_ = MenuState::ITEM_TARGET_SELECT;
                    target_char_cursor_ = 0;
                    action = MenuAction::SOUND_SEL;
                } else if (entry.consumable_id >= 3 && entry.consumable_id < 6) {
                    camping_type_ = static_cast<uint8_t>(entry.consumable_id - 3);
                    current_state_ = MenuState::CAMPING_SAVE_PROMPT;
                    camping_confirm_cursor_ = 0;
                    action = MenuAction::SOUND_SEL;
                }
            }
        } else if (key == InputKey::CANCEL) {
            current_state_ = MenuState::MAIN_MENU;
            action = MenuAction::SOUND_CANCEL;
        }
        return action;
    }

    if (current_state_ == MenuState::ITEM_TARGET_SELECT) {
        if (key == InputKey::UP) {
            target_char_cursor_ = (target_char_cursor_ + 3) % 4;
            action = MenuAction::SOUND_MOVE;
        } else if (key == InputKey::DOWN) {
            target_char_cursor_ = (target_char_cursor_ + 1) % 4;
            action = MenuAction::SOUND_MOVE;
        } else if (key == InputKey::CONFIRM) {
            bool used = false;
            if (selected_consumable_id_ == 6) {
                used = use_mana_crystal(save_data, target_char_cursor_, 0, out_msg);
            } else if (selected_consumable_id_ >= 0 && selected_consumable_id_ < 3) {
                used = use_consumable_potion(save_data, static_cast<uint8_t>(selected_consumable_id_), target_char_cursor_, out_msg);
            }
            if (used) {
                auto entries = build_item_menu_entries(save_data, item_tab_);
                if (entries.empty()) {
                    item_cursor_ = 0;
                    item_scroll_offset_ = 0;
                } else if (item_cursor_ >= entries.size()) {
                    item_cursor_ = static_cast<uint8_t>(entries.size() - 1);
                    if (item_cursor_ < item_scroll_offset_) item_scroll_offset_ = item_cursor_;
                }
                action = MenuAction::SOUND_CAST;
                current_state_ = MenuState::ITEM_MENU;
            } else {
                action = MenuAction::SOUND_CANCEL;
            }
        } else if (key == InputKey::CANCEL) {
            current_state_ = MenuState::ITEM_MENU;
            action = MenuAction::SOUND_CANCEL;
        }
        return action;
    }

    if (current_state_ == MenuState::CAMPING_SAVE_PROMPT) {
        if (key == InputKey::LEFT || key == InputKey::RIGHT || key == InputKey::UP || key == InputKey::DOWN) {
            camping_confirm_cursor_ ^= 1;
            action = MenuAction::SOUND_MOVE;
        } else if (key == InputKey::CONFIRM) {
            if (camping_confirm_cursor_ == 0) { // YES
                bool rested = execute_camping_rest(save_data, camping_type_, out_msg);
                if (rested) {
                    action = MenuAction::SAVE_GAME_TRIGGERED;
                    close_menu();
                } else {
                    action = MenuAction::SOUND_CANCEL;
                    current_state_ = MenuState::ITEM_MENU;
                }
            } else { // NO
                current_state_ = MenuState::ITEM_MENU;
                action = MenuAction::SOUND_CANCEL;
            }
        } else if (key == InputKey::CANCEL) {
            current_state_ = MenuState::ITEM_MENU;
            action = MenuAction::SOUND_CANCEL;
        }
        return action;
    }

    if (current_state_ == MenuState::QUICKSAVE_PROMPT) {
        if (key == InputKey::LEFT || key == InputKey::RIGHT || key == InputKey::UP || key == InputKey::DOWN) {
            quicksave_confirm_cursor_ ^= 1;
            action = MenuAction::SOUND_MOVE;
        } else if (key == InputKey::CONFIRM) {
            if (quicksave_confirm_cursor_ == 0) { // YES
                if (qol_settings_ && qol_settings_->quicksave_mode == QuicksaveMode::PERSISTENT) {
                    action = MenuAction::QUICKSAVE_PERSISTENT_TRIGGERED;
                    current_state_ = MenuState::MAIN_MENU;
                } else {
                    action = MenuAction::QUICKSAVE_SUSPEND_TRIGGERED;
                    close_menu();
                }
            } else { // NO
                current_state_ = MenuState::MAIN_MENU;
                action = MenuAction::SOUND_CANCEL;
            }
        } else if (key == InputKey::CANCEL) {
            current_state_ = MenuState::MAIN_MENU;
            action = MenuAction::SOUND_CANCEL;
        }
        return action;
    }

    if (current_state_ == MenuState::MAGIC_MENU) {
        if (key == InputKey::LEFT) {
            char_cursor_ = (char_cursor_ + 3) % 4;
            action = MenuAction::SOUND_MOVE;
        } else if (key == InputKey::RIGHT) {
            char_cursor_ = (char_cursor_ + 1) % 4;
            action = MenuAction::SOUND_MOVE;
        } else if (key == InputKey::UP) {
            magic_cursor_ = (magic_cursor_ + 23) % 24;
            action = MenuAction::SOUND_MOVE;
        } else if (key == InputKey::DOWN) {
            magic_cursor_ = (magic_cursor_ + 1) % 24;
            action = MenuAction::SOUND_MOVE;
        } else if (key == InputKey::CONFIRM) {
            uint8_t tier = magic_cursor_ / 3;
            uint8_t slot = magic_cursor_ % 3;
            uint8_t sp_id = save_data.party[char_cursor_].spells[tier][slot];
            if (sp_id != 0xFF && is_field_spell(sp_id)) {
                if (sp_id == 38 || sp_id == 28) { // WARP (Tier 5 Black Magic)
                    if (map_engine.get_map_type() == MapType::STANDARD_MAP && MapEngine::is_dungeon_map(map_engine.get_current_map_id())) {
                        if (save_data.party[char_cursor_].stats.mp[tier] > 0) {
                            save_data.party[char_cursor_].stats.mp[tier]--;
                            if (map_engine.get_teleport_resolver().has_warp_stack()) {
                                auto prev_warp = map_engine.get_teleport_resolver().pop_warp();
                                map_engine.load_map(prev_warp.map_id, MapType::STANDARD_MAP);
                                save_data.cur_map = prev_warp.map_id;
                                save_data.player_x = prev_warp.x;
                                save_data.player_y = prev_warp.y;
                                out_msg = "Warped up 1 floor!";
                            } else {
                                uint8_t ow_x = static_cast<uint8_t>(map_engine.get_teleport_resolver().get_last_overworld_x());
                                uint8_t ow_y = static_cast<uint8_t>(map_engine.get_teleport_resolver().get_last_overworld_y());
                                map_engine.load_map(0, MapType::OVERWORLD);
                                save_data.in_overworld = true;
                                save_data.cur_map = 0;
                                save_data.player_x = ow_x;
                                save_data.player_y = ow_y;
                                out_msg = "Warped out of the dungeon!";
                            }
                            current_state_ = MenuState::CLOSED;
                            action = MenuAction::SOUND_CAST;
                        } else {
                            out_msg = "Not enough Tier " + std::to_string(tier + 1) + " MP!";
                            action = MenuAction::SOUND_CANCEL;
                        }
                    } else {
                        out_msg = "Cannot WARP here!";
                        action = MenuAction::SOUND_CANCEL;
                    }
                } else if (sp_id == 41 || sp_id == 27) { // EXIT (Tier 6 White Magic)
                    if (map_engine.get_map_type() == MapType::STANDARD_MAP && MapEngine::is_dungeon_map(map_engine.get_current_map_id())) {
                        if (save_data.party[char_cursor_].stats.mp[tier] > 0) {
                            save_data.party[char_cursor_].stats.mp[tier]--;
                            map_engine.get_teleport_resolver().clear_warp_stack();
                            uint8_t ow_x = static_cast<uint8_t>(map_engine.get_teleport_resolver().get_last_overworld_x());
                            uint8_t ow_y = static_cast<uint8_t>(map_engine.get_teleport_resolver().get_last_overworld_y());
                            map_engine.load_map(0, MapType::OVERWORLD);
                            save_data.in_overworld = true;
                            save_data.cur_map = 0;
                            save_data.player_x = ow_x;
                            save_data.player_y = ow_y;
                            out_msg = "Exited the dungeon!";
                            current_state_ = MenuState::CLOSED;
                            action = MenuAction::SOUND_CAST;
                        } else {
                            out_msg = "Not enough Tier " + std::to_string(tier + 1) + " MP!";
                            action = MenuAction::SOUND_CANCEL;
                        }
                    } else {
                        out_msg = "Cannot EXIT here!";
                        action = MenuAction::SOUND_CANCEL;
                    }
                } else {
                    selected_spell_id_ = sp_id;
                    selected_spell_tier_ = tier;
                    current_state_ = MenuState::MAGIC_TARGET_SELECT;
                    target_char_cursor_ = 0;
                    action = MenuAction::SOUND_SEL;
                }
            } else {
                action = MenuAction::SOUND_CANCEL;
            }
        } else if (key == InputKey::CANCEL) {
            current_state_ = MenuState::MAIN_MENU;
            action = MenuAction::SOUND_CANCEL;
        }
        return action;
    }

    if (current_state_ == MenuState::MAGIC_TARGET_SELECT) {
        if (key == InputKey::UP) {
            target_char_cursor_ = (target_char_cursor_ + 3) % 4;
            action = MenuAction::SOUND_MOVE;
        } else if (key == InputKey::DOWN) {
            target_char_cursor_ = (target_char_cursor_ + 1) % 4;
            action = MenuAction::SOUND_MOVE;
        } else if (key == InputKey::CONFIRM) {
            bool casted = cast_field_spell(save_data.party[char_cursor_], selected_spell_id_, selected_spell_tier_, save_data, target_char_cursor_, out_msg);
            if (casted) {
                action = MenuAction::SOUND_CAST;
                current_state_ = MenuState::MAGIC_MENU;
            } else {
                action = MenuAction::SOUND_CANCEL;
            }
        } else if (key == InputKey::CANCEL) {
            current_state_ = MenuState::MAGIC_MENU;
            action = MenuAction::SOUND_CANCEL;
        }
        return action;
    }

    if (current_state_ == MenuState::EQUIP_MENU) {
        if (trade_stage_ == 0) {
            if (key == InputKey::LEFT) {
                char_cursor_ = (char_cursor_ + 3) % 4;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::RIGHT) {
                char_cursor_ = (char_cursor_ + 1) % 4;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::SELECT || key == InputKey::START) {
                equip_tab_ = static_cast<EquipTab>((static_cast<int>(equip_tab_) + 1) % 3);
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::UP) {
                equip_slot_cursor_ = (equip_slot_cursor_ + 7) % 8;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::DOWN) {
                equip_slot_cursor_ = (equip_slot_cursor_ + 1) % 8;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::CONFIRM) {
                if (equip_tab_ == EquipTab::EQUIP) {
                    bool toggled = toggle_equipment_slot(save_data.party[char_cursor_], equip_slot_cursor_);
                    action = toggled ? MenuAction::SOUND_SEL : MenuAction::SOUND_CANCEL;
                } else if (equip_tab_ == EquipTab::TRADE) {
                    trade_stage_ = 1;
                    trade_src_char_ = char_cursor_;
                    trade_src_slot_ = equip_slot_cursor_;
                    action = MenuAction::SOUND_SEL;
                } else if (equip_tab_ == EquipTab::DROP) {
                    drop_equipment_slot(save_data.party[char_cursor_], equip_slot_cursor_);
                    action = MenuAction::SOUND_SEL;
                }
            } else if (key == InputKey::CANCEL) {
                current_state_ = MenuState::MAIN_MENU;
                action = MenuAction::SOUND_CANCEL;
            }
        } else if (trade_stage_ == 1) { // Selecting destination hero & slot for TRADE
            if (key == InputKey::LEFT) {
                char_cursor_ = (char_cursor_ + 3) % 4;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::RIGHT) {
                char_cursor_ = (char_cursor_ + 1) % 4;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::UP) {
                equip_slot_cursor_ = (equip_slot_cursor_ + 7) % 8;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::DOWN) {
                equip_slot_cursor_ = (equip_slot_cursor_ + 1) % 8;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::CONFIRM) {
                trade_equipment_slots(save_data.party[trade_src_char_], trade_src_slot_, save_data.party[char_cursor_], equip_slot_cursor_);
                trade_stage_ = 0;
                action = MenuAction::SOUND_SEL;
            } else if (key == InputKey::CANCEL) {
                trade_stage_ = 0;
                char_cursor_ = trade_src_char_;
                equip_slot_cursor_ = trade_src_slot_;
                action = MenuAction::SOUND_CANCEL;
            }
        }
        return action;
    }

    if (current_state_ == MenuState::STATUS_MENU) {
        if (key == InputKey::LEFT) {
            char_cursor_ = (char_cursor_ + 3) % 4;
            action = MenuAction::SOUND_MOVE;
        } else if (key == InputKey::RIGHT) {
            char_cursor_ = (char_cursor_ + 1) % 4;
            action = MenuAction::SOUND_MOVE;
        } else if (key == InputKey::CANCEL || key == InputKey::CONFIRM) {
            current_state_ = MenuState::MAIN_MENU;
            action = MenuAction::SOUND_CANCEL;
        }
        return action;
    }

    if (current_state_ == MenuState::LINEUP_SELECT) {
        if (lineup_swap_stage_ == 0) {
            if (key == InputKey::UP) {
                char_cursor_ = (char_cursor_ + 3) % 4;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::DOWN) {
                char_cursor_ = (char_cursor_ + 1) % 4;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::CONFIRM) {
                lineup_src_char_ = char_cursor_;
                lineup_swap_stage_ = 1;
                action = MenuAction::SOUND_SEL;
            } else if (key == InputKey::CANCEL || key == InputKey::SELECT) {
                current_state_ = MenuState::MAIN_MENU;
                action = MenuAction::SOUND_CANCEL;
            }
        } else if (lineup_swap_stage_ == 1) {
            if (key == InputKey::UP) {
                char_cursor_ = (char_cursor_ + 3) % 4;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::DOWN) {
                char_cursor_ = (char_cursor_ + 1) % 4;
                action = MenuAction::SOUND_MOVE;
            } else if (key == InputKey::CONFIRM) {
                reorder_party_lineup(save_data, lineup_src_char_, char_cursor_);
                lineup_swap_stage_ = 0;
                action = MenuAction::SOUND_SEL;
            } else if (key == InputKey::CANCEL) {
                lineup_swap_stage_ = 0;
                char_cursor_ = lineup_src_char_;
                action = MenuAction::SOUND_CANCEL;
            }
        }
        return action;
    }

    return action;
}

MenuAction MenuEngine::handle_shop_input(InputKey key, GameSaveData& save_data, AudioEngine& audio, std::string& out_msg) {
    return shop_engine_.handle_shop_input(key, save_data, loader_, audio, out_msg);
}

MenuAction MenuEngine::handle_shop_input(InputKey key, GameSaveData& save_data, AudioEngine& audio) {
    std::string dummy;
    return handle_shop_input(key, save_data, audio, dummy);
}

bool MenuEngine::promote_party_classes(GameSaveData& save_data, std::string& out_message) {
    bool promoted_any = false;

    for (auto& hero : save_data.party) {
        switch (hero.char_class) {
            case ClassType::WARRIOR:
                hero.char_class = ClassType::KNIGHT;
                promoted_any = true;
                break;
            case ClassType::THIEF:
                hero.char_class = ClassType::NINJA;
                promoted_any = true;
                break;
            case ClassType::BLACK_BELT:
                hero.char_class = ClassType::MASTER;
                promoted_any = true;
                break;
            case ClassType::RED_MAGE:
                hero.char_class = ClassType::RED_WIZARD;
                promoted_any = true;
                break;
            case ClassType::WHITE_MAGE:
                hero.char_class = ClassType::WHITE_WIZARD;
                promoted_any = true;
                break;
            case ClassType::BLACK_MAGE:
                hero.char_class = ClassType::BLACK_WIZARD;
                promoted_any = true;
                break;
            default:
                break;
        }
        recalculate_hero_stats(hero);
    }

    if (promoted_any) {
        out_message = "King Bahamut granted class promotion to the Light Warriors!";
    } else {
        out_message = "The party has already been promoted!";
    }

    return promoted_any;
}

void MenuEngine::reorder_party_lineup(GameSaveData& save_data, size_t slot_a, size_t slot_b) {
    if (slot_a < 4 && slot_b < 4 && slot_a != slot_b) {
        std::swap(save_data.party[slot_a], save_data.party[slot_b]);
    }
}

std::vector<ItemMenuEntry> MenuEngine::build_item_menu_entries(const GameSaveData& save_data, ItemTab tab) {
    std::vector<ItemMenuEntry> item_entries;

    if (tab == ItemTab::ALL || tab == ItemTab::CONSUMABLES) {
        auto push_cons = [&](const std::string& label, uint8_t qty, int cons_id) {
            if (qty > 0 || tab == ItemTab::CONSUMABLES) {
                item_entries.push_back({label + " *" + std::to_string(qty), cons_id, KeyItem::COUNT, false});
            }
        };
        push_cons("HEAL",  save_data.consumables.heal_potions, 0);
        push_cons("PURE",  save_data.consumables.pure_potions, 1);
        push_cons("SOFT",  save_data.consumables.soft_potions, 2);
        push_cons("TENT",  save_data.consumables.tents,        3);
        push_cons("CABIN", save_data.consumables.cabins,       4);
        push_cons("HOUSE", save_data.consumables.houses,       5);
        if (save_data.consumables.mana_crystals > 0 || tab == ItemTab::CONSUMABLES) {
            item_entries.push_back({"MANA  *" + std::to_string(save_data.consumables.mana_crystals), 6, KeyItem::COUNT, false});
        }
    }
    if (tab == ItemTab::ALL || tab == ItemTab::KEY_ITEMS) {
        for (size_t k = 0; k < static_cast<size_t>(KeyItem::COUNT); ++k) {
            if (save_data.key_items_and_flags[k] > 0) {
                KeyItemInfo info = get_key_item_info(static_cast<KeyItem>(k));
                item_entries.push_back({info.name, -1, static_cast<KeyItem>(k), true});
            }
        }
    }

    return item_entries;
}

uint8_t MenuEngine::get_total_discovered_monsters(const GameSaveData& save_data) {
    uint8_t count = 0;
    for (int i = 0; i < 128; ++i) {
        if (save_data.bestiary_kill_counts[static_cast<size_t>(i)] > 0) {
            count++;
        }
    }
    return count;
}

} // namespace ff1
