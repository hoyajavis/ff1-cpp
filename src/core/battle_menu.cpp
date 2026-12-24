#include "battle_engine.hpp"
#include "battle_ai.hpp"
#include "combat_formulas.hpp"
#include "data/game_data_utils.hpp"
#include "engine/audio_engine.hpp"
#include <algorithm>
#include <iostream>

namespace ff1 {

void BattleEngine::handle_battle_input(InputKey key, GameSaveData& save_data, AudioEngine& audio) {
    if (battle_over_) {
        if (state_ == BattleState::VICTORY_SUMMARY) {
            if (key == InputKey::CONFIRM || key == InputKey::START) {
                if (!pending_level_ups_.empty()) {
                    current_level_up_ = pending_level_ups_.back();
                    pending_level_ups_.pop_back();
                    state_ = BattleState::LEVEL_UP;
                    audio.play_sfx(SoundEffect::LEVEL_UP);
                } else {
                    state_ = BattleState::COMPLETE;
                }
            }
        } else if (state_ == BattleState::LEVEL_UP) {
            if (key == InputKey::CONFIRM || key == InputKey::START) {
                if (!pending_level_ups_.empty()) {
                    current_level_up_ = pending_level_ups_.back();
                    pending_level_ups_.pop_back();
                    state_ = BattleState::LEVEL_UP;
                    audio.play_sfx(SoundEffect::LEVEL_UP);
                } else {
                    state_ = BattleState::COMPLETE;
                }
            }
        }
        return;
    }

    if (active_hero_ >= 4) {
        check_battle_end(save_data, &audio);
        return;
    }

    if (state_ == BattleState::HERO_COMMAND_SELECT) {
        if (key == InputKey::AUTO_REPEAT) {
            bool auto_repeat_enabled = (qol_settings_ != nullptr) ? qol_settings_->auto_battle_repeat_turn : true;
            if (auto_repeat_enabled && has_last_round_actions_) {
                if (repeat_last_round_actions(save_data)) {
                    audio.play_sfx(SoundEffect::SELECT);
                    return;
                }
            }
        }

        if (key == InputKey::UP) {
            command_cursor_ = (command_cursor_ + 4) % 5;
            audio.play_sfx(SoundEffect::CURSOR_MOVE);
        } else if (key == InputKey::DOWN) {
            command_cursor_ = (command_cursor_ + 1) % 5;
            audio.play_sfx(SoundEffect::CURSOR_MOVE);
        } else if (key == InputKey::RIGHT) {
            if (command_cursor_ == 0) command_cursor_ = 3;      // ATTACK -> DEFEND
            else if (command_cursor_ == 1) command_cursor_ = 4; // MAGIC -> FLEE
            else if (command_cursor_ == 2) command_cursor_ = 4; // ITEM -> FLEE
            else if (command_cursor_ == 3) command_cursor_ = 0; // DEFEND -> ATTACK
            else if (command_cursor_ == 4) command_cursor_ = 1; // FLEE -> MAGIC
            audio.play_sfx(SoundEffect::CURSOR_MOVE);
        } else if (key == InputKey::LEFT) {
            if (command_cursor_ == 3) command_cursor_ = 0;      // DEFEND -> ATTACK
            else if (command_cursor_ == 4) command_cursor_ = 1; // FLEE -> MAGIC
            else if (command_cursor_ == 0) command_cursor_ = 3; // ATTACK -> DEFEND
            else if (command_cursor_ == 1) command_cursor_ = 4; // MAGIC -> FLEE
            else if (command_cursor_ == 2) command_cursor_ = 4; // ITEM -> FLEE
            audio.play_sfx(SoundEffect::CURSOR_MOVE);
        } else if (key == InputKey::CONFIRM) {
            audio.play_sfx(SoundEffect::CURSOR_MOVE);
            if (command_cursor_ == 0) { // ATTACK -> Select Monster Target
                pending_action_type_ = ActionType::ATTACK;
                pending_spell_id_ = 0;
                targeting_party_ = false;
                state_ = BattleState::TARGET_SELECT;
                target_cursor_ = 0;
                while (target_cursor_ < monsters_.size() && !monsters_[target_cursor_].alive) {
                    target_cursor_++;
                }
            } else if (command_cursor_ == 1) { // MAGIC
                state_ = BattleState::SUBMENU_MAGIC;
                magic_tier_cursor_ = 0;
                magic_slot_cursor_ = 0;
            } else if (command_cursor_ == 2) { // ITEM
                state_ = BattleState::SUBMENU_ITEM;
                item_cursor_ = 0;
            } else if (command_cursor_ == 3) { // DEFEND
                planned_party_actions_[active_hero_] = BattleAction{ActionType::DEFEND, active_hero_, true, active_hero_, 0};
                // Advance hero
                active_hero_++;
                while (active_hero_ < 4 && !is_hero_conscious(save_data.party[active_hero_])) {
                    active_hero_++;
                }
                if (active_hero_ >= 4) {
                    build_initiative_queue(save_data);
                    state_ = BattleState::ROUND_EXECUTION;
                }
            } else if (command_cursor_ == 4) { // FLEE
                planned_party_actions_[active_hero_] = BattleAction{ActionType::RUN, active_hero_, true, 0, 0};
                // Advance hero
                active_hero_++;
                while (active_hero_ < 4 && !is_hero_conscious(save_data.party[active_hero_])) {
                    active_hero_++;
                }
                if (active_hero_ >= 4) {
                    build_initiative_queue(save_data);
                    state_ = BattleState::ROUND_EXECUTION;
                }
            }
        } else if (key == InputKey::CANCEL) { // Back to previous hero
            if (active_hero_ > 0) {
                size_t prev = active_hero_ - 1;
                while (prev > 0 && !is_hero_conscious(save_data.party[prev])) {
                    prev--;
                }
                if (is_hero_conscious(save_data.party[prev])) {
                    active_hero_ = static_cast<uint8_t>(prev);
                    command_cursor_ = 0;
                    audio.play_sfx(SoundEffect::CURSOR_MOVE);
                }
            }
        }
    } else if (state_ == BattleState::TARGET_SELECT) {
        if (targeting_party_) {
            bool allow_dead = (pending_action_type_ == ActionType::MAGIC && (pending_spell_id_ == 33 || pending_spell_id_ == 56));
            if (key == InputKey::UP || key == InputKey::LEFT) {
                for (size_t step = 0; step < 4; ++step) {
                    target_cursor_ = (target_cursor_ + 3) % 4;
                    if (allow_dead || save_data.party[target_cursor_].stats.hp > 0) break;
                }
                audio.play_sfx(SoundEffect::CURSOR_MOVE);
            } else if (key == InputKey::DOWN || key == InputKey::RIGHT) {
                for (size_t step = 0; step < 4; ++step) {
                    target_cursor_ = (target_cursor_ + 1) % 4;
                    if (allow_dead || save_data.party[target_cursor_].stats.hp > 0) break;
                }
                audio.play_sfx(SoundEffect::CURSOR_MOVE);
            }
        } else {
            size_t m_count = monsters_.size();
            if (m_count > 0) {
                if (key == InputKey::UP || key == InputKey::LEFT) {
                    for (size_t step = 0; step < m_count; ++step) {
                        target_cursor_ = static_cast<uint8_t>((target_cursor_ + m_count - 1) % m_count);
                        if (monsters_[target_cursor_].alive) break;
                    }
                    audio.play_sfx(SoundEffect::CURSOR_MOVE);
                } else if (key == InputKey::DOWN || key == InputKey::RIGHT) {
                    for (size_t step = 0; step < m_count; ++step) {
                        target_cursor_ = static_cast<uint8_t>((target_cursor_ + 1) % m_count);
                        if (monsters_[target_cursor_].alive) break;
                    }
                    audio.play_sfx(SoundEffect::CURSOR_MOVE);
                }
            }
        }

        if (key == InputKey::CONFIRM) {
            audio.play_sfx(SoundEffect::CURSOR_MOVE);
            planned_party_actions_[active_hero_] = BattleAction{pending_action_type_, active_hero_, true, target_cursor_, pending_spell_id_};
            active_hero_++;
            while (active_hero_ < 4 && !is_hero_conscious(save_data.party[active_hero_])) {
                active_hero_++;
            }
            if (active_hero_ >= 4) {
                build_initiative_queue(save_data);
                state_ = BattleState::ROUND_EXECUTION;
            } else {
                command_cursor_ = 0;
                state_ = BattleState::HERO_COMMAND_SELECT;
            }
        } else if (key == InputKey::CANCEL) {
            audio.play_sfx(SoundEffect::CURSOR_MOVE);
            state_ = (pending_action_type_ == ActionType::MAGIC) ? BattleState::SUBMENU_MAGIC : BattleState::HERO_COMMAND_SELECT;
        }
    } else if (state_ == BattleState::SUBMENU_MAGIC) {
        if (key == InputKey::UP) {
            if (magic_tier_cursor_ > 0) magic_tier_cursor_--;
            audio.play_sfx(SoundEffect::CURSOR_MOVE);
        } else if (key == InputKey::DOWN) {
            if (magic_tier_cursor_ < 7) magic_tier_cursor_++;
            audio.play_sfx(SoundEffect::CURSOR_MOVE);
        } else if (key == InputKey::LEFT) {
            if (magic_slot_cursor_ > 0) magic_slot_cursor_--;
            audio.play_sfx(SoundEffect::CURSOR_MOVE);
        } else if (key == InputKey::RIGHT) {
            if (magic_slot_cursor_ < 2) magic_slot_cursor_++;
            audio.play_sfx(SoundEffect::CURSOR_MOVE);
        } else if (key == InputKey::CONFIRM) {
            uint8_t spell_id = save_data.party[active_hero_].spells[magic_tier_cursor_][magic_slot_cursor_];
            if (spell_id != 0xFF && save_data.party[active_hero_].stats.mp[magic_tier_cursor_] > 0) {
                audio.play_sfx(SoundEffect::CURSOR_MOVE);
                const auto& sp = loader_.get_spell(spell_id);
                if (sp.target == 0x08 || sp.target == 0x01) { // Target All (0x08 = All Allies, 0x01 = All Enemies)
                    planned_party_actions_[active_hero_] = BattleAction{ActionType::MAGIC, active_hero_, true, 0, spell_id};
                    active_hero_++;
                    while (active_hero_ < 4 && !is_hero_conscious(save_data.party[active_hero_])) active_hero_++;
                    if (active_hero_ >= 4) {
                        build_initiative_queue(save_data);
                        state_ = BattleState::ROUND_EXECUTION;
                    } else {
                        command_cursor_ = 0;
                        state_ = BattleState::HERO_COMMAND_SELECT;
                    }
                } else if (sp.target == 0x04) { // Self / Caster (RUSE, SABR, etc.)
                    planned_party_actions_[active_hero_] = BattleAction{ActionType::MAGIC, active_hero_, true, active_hero_, spell_id};
                    active_hero_++;
                    while (active_hero_ < 4 && !is_hero_conscious(save_data.party[active_hero_])) active_hero_++;
                    if (active_hero_ >= 4) {
                        build_initiative_queue(save_data);
                        state_ = BattleState::ROUND_EXECUTION;
                    } else {
                        command_cursor_ = 0;
                        state_ = BattleState::HERO_COMMAND_SELECT;
                    }
                } else if (sp.target == 0x10) { // Single Ally (CURE, CUR2, LIFE, PURE, SOFT, FAST, etc.)
                    pending_action_type_ = ActionType::MAGIC;
                    pending_spell_id_ = spell_id;
                    targeting_party_ = true;
                    target_cursor_ = active_hero_;
                    if (spell_id == 33 || spell_id == 56) {
                        for (uint8_t i = 0; i < 4; ++i) {
                            if (save_data.party[i].stats.hp == 0 || (save_data.party[i].status_ailments & Status::DEATH)) {
                                target_cursor_ = i;
                                break;
                            }
                        }
                    }
                    state_ = BattleState::TARGET_SELECT;
                } else { // Single Monster Target (0x02: FIRE, LIT, ICE, HARM, etc.)
                    pending_action_type_ = ActionType::MAGIC;
                    pending_spell_id_ = spell_id;
                    targeting_party_ = false;
                    target_cursor_ = 0;
                    while (target_cursor_ < monsters_.size() && !monsters_[target_cursor_].alive) {
                        target_cursor_++;
                    }
                    state_ = BattleState::TARGET_SELECT;
                }
            }
        } else if (key == InputKey::CANCEL) {
            audio.play_sfx(SoundEffect::CURSOR_MOVE);
            state_ = BattleState::HERO_COMMAND_SELECT;
        }
    } else if (state_ == BattleState::SUBMENU_ITEM) {
        auto avail_items = get_available_battle_items(active_hero_, save_data);
        int max_items = static_cast<int>(avail_items.size());
        if (max_items == 0) {
            if (key == InputKey::CANCEL || key == InputKey::CONFIRM) {
                audio.play_sfx(SoundEffect::CURSOR_MOVE);
                state_ = BattleState::HERO_COMMAND_SELECT;
            }
            return;
        }

        if (key == InputKey::UP) {
            if (item_cursor_ > 0) item_cursor_--;
            else item_cursor_ = static_cast<uint8_t>(max_items - 1);
            audio.play_sfx(SoundEffect::CURSOR_MOVE);
        } else if (key == InputKey::DOWN) {
            if (item_cursor_ < max_items - 1) item_cursor_++;
            else item_cursor_ = 0;
            audio.play_sfx(SoundEffect::CURSOR_MOVE);
        } else if (key == InputKey::CONFIRM) {
            audio.play_sfx(SoundEffect::CURSOR_MOVE);
            uint8_t selected_item_id = avail_items[item_cursor_].item_id;
            planned_party_actions_[active_hero_] = BattleAction{ActionType::ITEM, active_hero_, true, active_hero_, selected_item_id};
            active_hero_++;
            while (active_hero_ < 4 && !is_hero_conscious(save_data.party[active_hero_])) active_hero_++;
            if (active_hero_ >= 4) {
                build_initiative_queue(save_data);
                state_ = BattleState::ROUND_EXECUTION;
            } else {
                command_cursor_ = 0;
                state_ = BattleState::HERO_COMMAND_SELECT;
            }
        } else if (key == InputKey::CANCEL) {
            audio.play_sfx(SoundEffect::CURSOR_MOVE);
            state_ = BattleState::HERO_COMMAND_SELECT;
        }
    }
}

std::vector<BattleItemEntry> BattleEngine::get_available_battle_items(size_t hero_idx, const GameSaveData& save_data) const {
    std::vector<BattleItemEntry> items;
    if (hero_idx >= 4) return items;
    const auto& hero = save_data.party[hero_idx];

    // 1. Party Consumables
    if (save_data.consumables.heal_potions > 0) {
        items.push_back({0, "HEAL", "x" + std::to_string(save_data.consumables.heal_potions), 0xFF});
    }
    if (save_data.consumables.pure_potions > 0) {
        items.push_back({1, "PURE", "x" + std::to_string(save_data.consumables.pure_potions), 0xFF});
    }
    if (save_data.consumables.soft_potions > 0) {
        items.push_back({2, "SOFT", "x" + std::to_string(save_data.consumables.soft_potions), 0xFF});
    }

    // 2. Hero Carried Weapons
    for (int i = 0; i < 4; ++i) {
        uint8_t w = hero.weapons[i];
        if (w != 0xFF && w < 40) {
            uint8_t sp = data_utils::get_weapon_cast_spell(w);
            items.push_back({static_cast<uint8_t>(100 + w), data_utils::get_weapon_name(w), sp != 0xFF ? data_utils::get_spell_name(sp) : "", sp});
        }
    }

    // 3. Hero Carried Armors
    for (int i = 0; i < 4; ++i) {
        uint8_t a = hero.armors[i];
        if (a != 0xFF && a < 40) {
            uint8_t sp = data_utils::get_armor_cast_spell(a);
            items.push_back({static_cast<uint8_t>(200 + a), data_utils::get_armor_name(a), sp != 0xFF ? data_utils::get_spell_name(sp) : "", sp});
        }
    }

    return items;
}


} // namespace ff1
