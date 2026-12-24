#include "battle_engine.hpp"
#include "battle_ai.hpp"
#include "combat_formulas.hpp"
#include "data/game_data_utils.hpp"
#include "engine/audio_engine.hpp"
#include <algorithm>
#include <iostream>

namespace ff1 {

BattleEngine::BattleEngine(const DataLoader& loader, RNG& rng, bool enable_bug_fixes)
    : loader_(loader), rng_(rng), bug_fixes_enabled_(enable_bug_fixes) {}

BattleEngine::BattleEngine(const DataLoader& loader, RNG& rng, const QoLSettings* qol)
    : loader_(loader), rng_(rng), bug_fixes_enabled_(qol ? qol->fix_nes_spell_bugs : true), qol_settings_(qol) {}

void BattleEngine::start_battle(GameSaveData& save_data, uint8_t formation_id, uint8_t last_ow_tile, MapType map_type) {
    monsters_.clear();
    log_.clear();
    current_narrative_.clear();
    turn_queue_.clear();
    pending_level_ups_.clear();
    current_level_up_ = LevelUpStatGains{};
    current_queue_idx_ = 0;
    battle_over_ = false;
    victory_ = false;
    escaped_ = false;
    chaos_cur4_used_ = false;

    backdrop_id_ = loader_.get_battle_backdrop_id(last_ow_tile, save_data.cur_map, map_type);
    formation_ = loader_.get_formation(formation_id);
    if (formation_id >= 0x70) {
        formation_.no_run = true;
    }

    // Authentic NES Monster Generation based on formation type
    uint8_t btype = formation_.battle_type;

    if (btype == 3) {
        // Type 3: Fiend Boss (1 Fiend)
        uint8_t enemy_id = formation_.enemy_ids[0];
        const auto& edata = loader_.get_enemy(enemy_id);
        ActiveMonster m;
        m.enemy_id = enemy_id;
        m.name = edata.name;
        m.hp = edata.hp_max;
        m.max_hp = edata.hp_max;
        m.evade = edata.evade;
        m.absorb = edata.absorb;
        m.num_hits = edata.num_hits;
        m.hit_rate = edata.hit_rate;
        m.damage = edata.damage;
        m.crit_rate = edata.crit_rate;
        m.mag_def = edata.mag_def;
        m.morale = edata.morale;
        m.ai_id = edata.ai_id;
        m.category = edata.category;
        m.elem_weak = edata.elem_weak;
        m.elem_resist = edata.elem_resist;
        m.attack_ailment = edata.attack_ailment;
        m.alive = true;
        m.slot_index = 0;
        uint8_t fiend_idx = 0;
        if (enemy_id == 119 || enemy_id == 120) fiend_idx = 0; // Lich
        else if (enemy_id == 121 || enemy_id == 122) fiend_idx = 1; // Kary
        else if (enemy_id == 123 || enemy_id == 124) fiend_idx = 2; // Kraken
        else if (enemy_id == 125 || enemy_id == 126) fiend_idx = 3; // Tiamat
        else fiend_idx = formation_.pic_assign & 0x03;
        m.graphic_index = fiend_idx;
        m.palette_index = 0;
        m.size_type = 2; // Fiend 8x8
        m.screen_x = 32;
        m.screen_y = 64;
        monsters_.push_back(m);
    } else if (btype == 4) {
        // Type 4: Chaos (1 Chaos)
        uint8_t enemy_id = formation_.enemy_ids[0];
        const auto& edata = loader_.get_enemy(enemy_id);
        ActiveMonster m;
        m.enemy_id = enemy_id;
        m.name = edata.name;
        m.hp = edata.hp_max;
        m.max_hp = edata.hp_max;
        m.evade = edata.evade;
        m.absorb = edata.absorb;
        m.num_hits = edata.num_hits;
        m.hit_rate = edata.hit_rate;
        m.damage = edata.damage;
        m.crit_rate = edata.crit_rate;
        m.mag_def = edata.mag_def;
        m.morale = edata.morale;
        m.ai_id = edata.ai_id;
        m.category = edata.category;
        m.elem_weak = edata.elem_weak;
        m.elem_resist = edata.elem_resist;
        m.attack_ailment = edata.attack_ailment;
        m.alive = true;
        m.slot_index = 0;
        m.graphic_index = 0;
        m.palette_index = 0;
        m.size_type = 3; // Chaos 14x12
        m.screen_x = 16;
        m.screen_y = 48;
        monsters_.push_back(m);
    } else {
        // Type 0 (9Small), Type 1 (4Large), Type 2 (Mix)
        static const std::pair<int, int> coords_9small[9] = {
            {16, 80}, {16, 48}, {16, 112},
            {48, 80}, {48, 48}, {48, 112},
            {80, 80}, {80, 48}, {80, 112}
        };
        static const std::pair<int, int> coords_4large[4] = {
            {16, 48}, {16, 96},
            {80, 48}, {80, 96}
        };
        static const std::pair<int, int> coords_mix_large[2] = {
            {16, 48}, {16, 96}
        };
        static const std::pair<int, int> coords_mix_small[6] = {
            {64, 80}, {64, 48}, {64, 112},
            {96, 80}, {96, 48}, {96, 112}
        };

        int small_slots_avail = (btype == 0) ? 9 : ((btype == 2) ? 6 : 0);
        int large_slots_avail = (btype == 1) ? 4 : ((btype == 2) ? 2 : 0);
        int next_small_idx = 0;
        int next_large_idx = 0;

        for (int group = 0; group < 4; ++group) {
            uint8_t enemy_id = formation_.enemy_ids[group];
            uint8_t min_count = (formation_.min_max_a[group] >> 4) & 0x0F;
            uint8_t max_count = formation_.min_max_a[group] & 0x0F;

            if (enemy_id == 0xFF || max_count == 0) continue;

            uint8_t pic_bits = (formation_.pic_assign >> (group * 2)) & 0x03;
            bool is_large = (pic_bits & 0x01) != 0;       // Authentic NES: Bit 0 = 0:Small, 1:Large
            uint8_t img_idx = (pic_bits >> 1) & 0x01;     // Authentic NES: Bit 1 = Image 0 or 1
            uint8_t pal_idx = (formation_.palette_assign >> (3 - group)) & 0x01;

            int count = rng_.next_range(min_count, max_count);
            if (count == 0) continue;

            const auto& edata = loader_.get_enemy(enemy_id);

            for (int c = 0; c < count; ++c) {
                ActiveMonster m;
                m.enemy_id = enemy_id;
                m.name = edata.name;
                m.hp = edata.hp_max;
                m.max_hp = edata.hp_max;
                m.evade = edata.evade;
                m.absorb = edata.absorb;
                m.num_hits = edata.num_hits;
                m.hit_rate = edata.hit_rate;
                m.damage = edata.damage;
                m.crit_rate = edata.crit_rate;
                m.mag_def = edata.mag_def;
                m.morale = edata.morale;
                m.ai_id = edata.ai_id;
                m.category = edata.category;
                m.elem_weak = edata.elem_weak;
                m.elem_resist = edata.elem_resist;
                m.attack_ailment = edata.attack_ailment;
                m.alive = true;
                m.graphic_index = img_idx;
                m.palette_index = pal_idx;

                if (is_large) {
                    if (next_large_idx < large_slots_avail) {
                        m.size_type = 1;
                        m.slot_index = static_cast<uint8_t>(next_large_idx);
                        auto pt = (btype == 1) ? coords_4large[next_large_idx] : coords_mix_large[next_large_idx];
                        m.screen_x = pt.first;
                        m.screen_y = pt.second;
                        next_large_idx++;
                        monsters_.push_back(m);
                    }
                } else {
                    if (next_small_idx < small_slots_avail) {
                        m.size_type = 0;
                        m.slot_index = static_cast<uint8_t>(next_small_idx);
                        auto pt = (btype == 0) ? coords_9small[next_small_idx] : coords_mix_small[next_small_idx];
                        m.screen_x = pt.first;
                        m.screen_y = pt.second;
                        next_small_idx++;
                        monsters_.push_back(m);
                    }
                }
            }
        }
    }

    if (monsters_.empty()) {
        const auto& edata = loader_.get_enemy(formation_.enemy_ids[0] != 0xFF ? formation_.enemy_ids[0] : 0);
        ActiveMonster m;
        m.enemy_id = 0;
        m.name = edata.name.empty() ? "IMP" : edata.name;
        m.hp = edata.hp_max > 0 ? edata.hp_max : 8;
        m.max_hp = m.hp;
        m.damage = edata.damage > 0 ? edata.damage : 4;
        m.hit_rate = edata.hit_rate > 0 ? edata.hit_rate : 2;
        m.alive = true;
        m.screen_x = 48;
        m.screen_y = 80;
        monsters_.push_back(m);
    }

    // Surprise Calculation
    uint8_t roll = rng_.next_byte();
    if (roll < 10 && !formation_.no_run) {
        surprise_ = SurpriseType::AMBUSH;
        log_msg("Monsters strike first");
    } else if (roll < 30) {
        surprise_ = SurpriseType::PREEMPTIVE;
        log_msg("Chance to strike first");
    } else {
        surprise_ = SurpriseType::NORMAL;
        log_msg("Monsters attack!");
    }

    // Initialize Command State
    party_fast_buff_.fill(false);
    party_defend_buff_.fill(false);
    party_buffs_.fill(HeroBattleBuffs{});
    has_last_round_actions_ = false;
    active_hero_ = 0;
    while (active_hero_ < 4 && !is_hero_conscious(save_data.party[active_hero_])) {
        active_hero_++;
    }
    command_cursor_ = 0;
    target_cursor_ = 0;
    magic_tier_cursor_ = 0;
    magic_slot_cursor_ = 0;
    item_cursor_ = 0;
    pending_action_type_ = ActionType::ATTACK;
    pending_spell_id_ = 0;
    targeting_party_ = false;
    state_ = BattleState::HERO_COMMAND_SELECT;
    if (active_hero_ >= 4) {
        check_battle_end(save_data);
    }
}

size_t BattleEngine::find_first_living_monster() const {
    for (size_t i = 0; i < monsters_.size(); ++i) {
        if (monsters_[i].alive) return i;
    }
    return 0;
}

bool BattleEngine::repeat_last_round_actions(GameSaveData& save_data) {
    if (!has_last_round_actions_) return false;
    bool any_alive = false;
    for (size_t i = 0; i < 4; ++i) {
        if (save_data.party[i].stats.hp > 0) any_alive = true;
    }
    if (!any_alive) return false;

    planned_party_actions_ = last_round_actions_;
    // Sanitize any action for dead heroes or exhausted spell slots
    for (size_t i = 0; i < 4; ++i) {
        if (save_data.party[i].stats.hp == 0) {
            planned_party_actions_[i] = BattleAction{ActionType::ATTACK, i, true, 0, 0};
        } else if (planned_party_actions_[i].type == ActionType::MAGIC) {
            uint8_t sp_id = planned_party_actions_[i].spell_or_item_id;
            uint8_t tier = (sp_id / 8);
            if (tier >= 8 || save_data.party[i].stats.mp[tier] == 0) {
                // Fallback to basic physical attack if out of MP
                planned_party_actions_[i] = BattleAction{ActionType::ATTACK, i, true, 0, 0};
            }
        }
    }
    build_initiative_queue(save_data);
    state_ = BattleState::ROUND_EXECUTION;
    return true;
}

HeroPose BattleEngine::get_hero_pose(size_t hero_idx, const GameSaveData& save_data) const {
    if (hero_idx >= 4) return HeroPose::STANDING;
    const auto& hero = save_data.party[hero_idx];
    if (hero.stats.hp == 0 || (hero.status_ailments & Status::DEATH)) return HeroPose::DEAD;
    if (hero.status_ailments & (Status::STONE | Status::PARALYSIS | Status::SLEEP)) return HeroPose::CROUCH;

    // Victory celebration pose (cheer / raised arms)
    if (victory_ || state_ == BattleState::VICTORY_SUMMARY || state_ == BattleState::LEVEL_UP) {
        return HeroPose::CAST_SPELL;
    }

    if (state_ == BattleState::HERO_COMMAND_SELECT || state_ == BattleState::TARGET_SELECT ||
        state_ == BattleState::SUBMENU_MAGIC || state_ == BattleState::SUBMENU_ITEM) {
        if (hero_idx == active_hero_) return HeroPose::STEP_FORWARD;
    }

    if (anim_state_.active && anim_state_.is_party_actor && anim_state_.actor_idx == hero_idx) {
        if (anim_state_.action_type == ActionType::ATTACK) return HeroPose::ATTACK_SWING;
        if (anim_state_.action_type == ActionType::MAGIC) return HeroPose::CAST_SPELL;
    }

    if (hero.stats.hp <= hero.stats.max_hp / 4) return HeroPose::CROUCH;
    return HeroPose::STANDING;
}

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

void BattleEngine::build_initiative_queue(GameSaveData& save_data) {
    last_round_actions_ = planned_party_actions_;
    has_last_round_actions_ = true;

    party_defend_buff_.fill(false);
    turn_queue_.clear();
    current_queue_idx_ = 0;

    // Party initiative
    if (surprise_ != SurpriseType::AMBUSH) {
        for (size_t i = 0; i < 4; ++i) {
            if (save_data.party[i].stats.hp > 0 && !(save_data.party[i].status_ailments & (Status::DEATH | Status::STONE))) {
                int init = (planned_party_actions_[i].type == ActionType::DEFEND) ? 255 : combat_formulas::calculate_initiative(save_data.party[i].stats.agility, rng_);
                turn_queue_.push_back(TurnQueueEntry{true, i, init, planned_party_actions_[i]});
            }
        }
    }

    // Monsters initiative
    if (surprise_ != SurpriseType::PREEMPTIVE) {
        for (size_t m = 0; m < monsters_.size(); ++m) {
            if (monsters_[m].alive && !(monsters_[m].status_ailments & (Status::DEATH | Status::STONE))) {
                int init = combat_formulas::calculate_initiative(monsters_[m].evade, rng_);
                turn_queue_.push_back(TurnQueueEntry{false, m, init, BattleAction{ActionType::ATTACK, m, false, 0, 0}});
            }
        }
    }

    // Sort queue by initiative descending
    std::sort(turn_queue_.begin(), turn_queue_.end(), [](const TurnQueueEntry& a, const TurnQueueEntry& b) {
        return a.initiative > b.initiative;
    });
}

bool BattleEngine::step_combat_turn(GameSaveData& save_data, AudioEngine& audio) {
    if (battle_over_ || state_ == BattleState::VICTORY_SUMMARY || state_ == BattleState::LEVEL_UP || state_ == BattleState::COMPLETE) {
        return false;
    }

    if (current_queue_idx_ >= turn_queue_.size()) {
        // Round Complete -> Reset for Next Round
        check_battle_end(save_data, &audio);
        if (battle_over_) return false;

        // Reset surprise after round 1
        surprise_ = SurpriseType::NORMAL;

        active_hero_ = 0;
        while (active_hero_ < 4 && !is_hero_conscious(save_data.party[active_hero_])) {
            active_hero_++;
        }
        if (active_hero_ >= 4) {
            check_battle_end(save_data, &audio);
            return false;
        }
        command_cursor_ = 0;
        target_cursor_ = 0;
        state_ = BattleState::HERO_COMMAND_SELECT;
        return false;
    }

    const auto& entry = turn_queue_[current_queue_idx_++];
    execute_queue_entry(entry, save_data, &audio);
    check_battle_end(save_data, &audio);
    return true;
}

bool BattleEngine::update_animation(GameSaveData& save_data, AudioEngine& audio) {
    (void)save_data;
    (void)audio;
    if (!anim_state_.active) return false;

    anim_state_.timer++;
    if (anim_state_.screen_shake > 0) {
        anim_state_.screen_shake = (anim_state_.timer % 2 == 0) ? -anim_state_.screen_shake : anim_state_.screen_shake;
    }

    if (anim_state_.timer >= anim_state_.max_timer) {
        anim_state_.active = false;
        anim_state_.timer = 0;
        anim_state_.screen_shake = 0;
        anim_state_.screen_flash = false;
        anim_state_.defender_flash = false;
        return false;
    }
    return true;
}

void BattleEngine::execute_queue_entry(const TurnQueueEntry& entry, GameSaveData& save_data, AudioEngine* audio) {
    if (entry.is_party) {
        if (entry.actor_idx >= 4 || save_data.party[entry.actor_idx].stats.hp == 0) return;
        const auto& act = entry.action;
        if (act.type == ActionType::ATTACK) {
            execute_attack(entry.actor_idx, true, act.target_index, save_data, audio);
        } else if (act.type == ActionType::MAGIC) {
            execute_magic(entry.actor_idx, true, act.spell_or_item_id, act.target_index, save_data, audio);
        } else if (act.type == ActionType::ITEM || act.type == ActionType::DRINK) {
            execute_item_use(entry.actor_idx, act.spell_or_item_id, act.target_index, save_data, audio);
        } else if (act.type == ActionType::RUN) {
            execute_run(entry.actor_idx, save_data, audio);
        } else if (act.type == ActionType::DEFEND) {
            execute_defend(entry.actor_idx, save_data, audio);
        }
    } else {
        process_enemy_ai_turn(entry.actor_idx, save_data, audio);
    }
}

void BattleEngine::execute_defend(size_t actor_idx, GameSaveData& save_data, AudioEngine* audio) {
    (void)audio;
    if (actor_idx < 4) {
        party_defend_buff_[actor_idx] = true;
        log_msg(save_data.party[actor_idx].name + " defends!");
    }
}

void BattleEngine::execute_attack(size_t attacker_idx, bool attacker_is_party, size_t target_idx, GameSaveData& save_data, AudioEngine* audio) {
    if (attacker_is_party) {
        if (attacker_idx >= 4) return;
        auto& hero = save_data.party[attacker_idx];
        if (hero.stats.hp == 0 || (hero.status_ailments & (Status::DEATH | Status::STONE | Status::PARALYSIS | Status::SLEEP))) {
            return;
        }

        // Confused hero attacks a random living ally
        if (hero.status_ailments & Status::CONFUSE) {
            size_t ally_idx = combat_formulas::select_weighted_hero_target(save_data, rng_);
            auto& ally = save_data.party[ally_idx];
            const auto& abuff = party_buffs_[attacker_idx];
            const auto& dbuff = party_buffs_[ally_idx];
            PartyCharacter effective_hero = hero;
            effective_hero.stats.damage = static_cast<uint8_t>(std::clamp(static_cast<int>(hero.stats.damage) + abuff.damage, 0, 255));
            effective_hero.stats.hit_rate = static_cast<uint8_t>(std::clamp(static_cast<int>(hero.stats.hit_rate) + abuff.hit_rate, 0, 255));
            uint8_t target_evade = static_cast<uint8_t>(std::clamp(static_cast<int>(ally.stats.evade) + dbuff.evade, 0, 255));
            uint8_t target_absorb = static_cast<uint8_t>(std::clamp(static_cast<int>(ally.stats.absorb) + dbuff.absorb, 0, 255));
            PhysicalAttackResult res = combat_formulas::calculate_hero_attack(
                effective_hero, target_evade, target_absorb, party_fast_buff_[attacker_idx], rng_, is_bug_fix_enabled()
            );
            if (res.hits_landed > 0) {
                if (res.total_damage >= ally.stats.hp) {
                    ally.stats.hp = 0;
                    ally.status_ailments |= Status::DEATH;
                } else {
                    ally.stats.hp -= static_cast<uint16_t>(res.total_damage);
                }
                log_msg(hero.name + " is confused and hits " + ally.name + " for " + std::to_string(res.total_damage) + " dmg!");
            } else {
                log_msg(hero.name + " is confused and swings wildly!");
            }
            return;
        }

        // Check if target monster was already slain -> Smart Retarget or Ineffective
        bool retarget_enabled = (qol_settings_ != nullptr) ? (qol_settings_->retarget_mode == RetargetMode::SMART_RETARGET) : true;
        if (target_idx >= monsters_.size() || !monsters_[target_idx].alive) {
            if (retarget_enabled) {
                size_t living_idx = find_first_living_monster();
                if (living_idx < monsters_.size() && monsters_[living_idx].alive) {
                    target_idx = living_idx;
                } else {
                    log_msg(hero.name + " attacks... Ineffective!");
                    anim_state_.active = true;
                    anim_state_.timer = 0;
                    anim_state_.max_timer = 20;
                    anim_state_.action_type = ActionType::ATTACK;
                    anim_state_.is_party_actor = true;
                    anim_state_.actor_idx = attacker_idx;
                    anim_state_.target_idx = target_idx;
                    anim_state_.is_ineffective = true;
                    if (audio) audio->play_sfx(SoundEffect::ERROR_BUZZ);
                    return;
                }
            } else {
                log_msg(hero.name + " attacks... Ineffective!");
                anim_state_.active = true;
                anim_state_.timer = 0;
                anim_state_.max_timer = 20;
                anim_state_.action_type = ActionType::ATTACK;
                anim_state_.is_party_actor = true;
                anim_state_.actor_idx = attacker_idx;
                anim_state_.target_idx = target_idx;
                anim_state_.is_ineffective = true;
                if (audio) audio->play_sfx(SoundEffect::ERROR_BUZZ);
                return;
            }
        }

        auto& target = monsters_[target_idx];
        bool fast = (attacker_idx < 4) ? party_fast_buff_[attacker_idx] : false;

        uint8_t wep_category = 0;
        uint8_t wep_element = 0;
        if (hero.weapons[0] != 0 && hero.weapons[0] != 0xFF) {
            uint8_t wep_id = hero.weapons[0];
            if (wep_id < loader_.get_weapons().size()) {
                const auto& wdata = loader_.get_weapon(wep_id);
                wep_category = wdata.category;
                wep_element = wdata.element;
            }
        }

        const auto& hbuff = party_buffs_[attacker_idx];
        PartyCharacter effective_hero = hero;
        effective_hero.stats.damage = static_cast<uint8_t>(std::clamp(static_cast<int>(hero.stats.damage) + hbuff.damage, 0, 255));
        effective_hero.stats.hit_rate = static_cast<uint8_t>(std::clamp(static_cast<int>(hero.stats.hit_rate) + hbuff.hit_rate, 0, 255));

        PhysicalAttackResult res = combat_formulas::calculate_hero_attack(
            effective_hero,
            target.evade,
            static_cast<uint8_t>(std::clamp(static_cast<int>(target.absorb) + static_cast<int>(target.absorb_buff), 0, 255)),
            fast,
            rng_,
            is_bug_fix_enabled(),
            wep_category,
            wep_element,
            target.category,
            target.elem_weak
        );

        bool slain = false;
        if (res.hits_landed > 0) {
            if (res.total_damage >= target.hp) {
                target.hp = 0;
                target.alive = false;
                slain = true;
            } else {
                target.hp -= res.total_damage;
            }
            std::string crit_str = res.is_crit ? " Critical hit!! " : " ";
            log_msg(hero.name + " strikes " + target.name + "!" + crit_str + std::to_string(res.total_damage) + " dmg (" + std::to_string(res.hits_landed) + " Hits)");
            if (audio) audio->play_sfx(res.is_crit ? SoundEffect::CRITICAL_HIT : SoundEffect::ATTACK_HIT, get_spatial_pan(-0.5f));
        } else {
            log_msg(hero.name + " attacks " + target.name + "... Miss!");
            if (audio) audio->play_sfx(SoundEffect::PLAYER_ATTACK, get_spatial_pan(0.5f));
        }

        anim_state_.active = true;
        anim_state_.timer = 0;
        anim_state_.max_timer = 24;
        anim_state_.action_type = ActionType::ATTACK;
        anim_state_.is_party_actor = true;
        anim_state_.actor_idx = attacker_idx;
        anim_state_.target_idx = target_idx;
        anim_state_.damage = res.total_damage;
        anim_state_.hits = res.hits_landed;
        anim_state_.is_crit = res.is_crit;
        anim_state_.is_miss = res.is_miss;
        anim_state_.is_ineffective = false;
        anim_state_.target_slain = slain;
        anim_state_.screen_shake = res.is_crit ? 4 : 0;
    } else { // Monster physical attack
        if (attacker_idx >= monsters_.size() || !monsters_[attacker_idx].alive) return;
        auto& monster = monsters_[attacker_idx];
        if (monster.status_ailments & (Status::DEATH | Status::STONE)) return;

        if (monster.status_ailments & Status::PARALYSIS) {
            if (rng_.next_byte() < 64) {
                monster.status_ailments &= ~Status::PARALYSIS;
                log_msg(monster.name + " overcame paralysis!");
            } else {
                log_msg(monster.name + " is paralyzed!");
                return;
            }
        }

        if (monster.status_ailments & Status::SLEEP) {
            log_msg(monster.name + " is asleep!");
            return;
        }

        // Confused monster attacks a random living monster
        if (monster.status_ailments & Status::CONFUSE) {
            std::vector<size_t> living;
            for (size_t i = 0; i < monsters_.size(); ++i) {
                if (monsters_[i].alive) living.push_back(i);
            }
            if (!living.empty()) {
                size_t m_target_idx = living[rng_.next_byte() % living.size()];
                auto& m_target = monsters_[m_target_idx];
                int hits = monster.fast_buff ? static_cast<int>(monster.num_hits) * 2 : static_cast<int>(monster.num_hits);
                PhysicalAttackResult res = combat_formulas::calculate_monster_attack(
                    hits, monster.hit_rate, monster.damage, monster.crit_rate, monster.attack_ailment,
                    m_target.evade,
                    static_cast<uint8_t>(std::clamp(static_cast<int>(m_target.absorb) + static_cast<int>(m_target.absorb_buff), 0, 255)),
                    rng_, (monster.status_ailments & Status::BLIND) != 0
                );
                if (res.hits_landed > 0) {
                    if (res.total_damage >= m_target.hp) {
                        m_target.hp = 0;
                        m_target.alive = false;
                    } else {
                        m_target.hp -= static_cast<uint16_t>(res.total_damage);
                    }
                    log_msg(monster.name + " is confused and hits " + m_target.name + " for " + std::to_string(res.total_damage) + " dmg!");
                } else {
                    log_msg(monster.name + " is confused and misses!");
                }
            }
            return;
        }

        // Chaos CUR4 emergency recovery trigger
        if ((monster.name.find("CHAOS") != std::string::npos || monster.name.find("Chaos") != std::string::npos || monster.enemy_id == 0x7F) && monster.hp <= 500 && !chaos_cur4_used_) {
            monster.hp = 2000;
            chaos_cur4_used_ = true;
            log_msg("Chaos casts CUR4! HP fully restored!");
            if (audio) audio->play_sfx(SoundEffect::MAGIC_CAST, get_spatial_pan(-0.5f));
            return;
        }

        // Target active hero
        if (target_idx >= 4 || save_data.party[target_idx].stats.hp == 0) {
            target_idx = combat_formulas::select_weighted_hero_target(save_data, rng_);
        }

        auto& target = save_data.party[target_idx];
        if (target.stats.hp == 0) return;

        const auto& tbuff = party_buffs_[target_idx];
        int monster_hits = monster.fast_buff ? static_cast<int>(monster.num_hits) * 2 : static_cast<int>(monster.num_hits);
        uint8_t eff_evade = static_cast<uint8_t>(std::clamp(static_cast<int>(target.stats.evade) + tbuff.evade, 0, 255));
        uint8_t eff_absorb = static_cast<uint8_t>(std::clamp(static_cast<int>(target.stats.absorb) + tbuff.absorb, 0, 255));

        PhysicalAttackResult res = combat_formulas::calculate_monster_attack(
            monster_hits,
            monster.hit_rate,
            monster.damage,
            monster.crit_rate,
            monster.attack_ailment,
            eff_evade,
            eff_absorb,
            rng_,
            (monster.status_ailments & Status::BLIND) != 0
        );

        if (res.status_inflicted != 0) {
            target.status_ailments |= res.status_inflicted;
        }

        if (target_idx < 4 && party_defend_buff_[target_idx] && res.total_damage > 0) {
            res.total_damage = std::max(1, res.total_damage / 2);
        }

        bool slain = false;
        if (res.hits_landed > 0) {
            if (res.total_damage >= target.stats.hp) {
                target.stats.hp = 0;
                target.status_ailments |= Status::DEATH;
                slain = true;
            } else {
                target.stats.hp -= res.total_damage;
            }
            log_msg(monster.name + " hits " + target.name + " for " + std::to_string(res.total_damage) + " dmg!");
            if (audio) audio->play_sfx(res.is_crit ? SoundEffect::CRITICAL_HIT : SoundEffect::ENEMY_ATTACK, get_spatial_pan(0.5f));
        } else {
            log_msg(monster.name + " attacks " + target.name + "... Miss!");
            if (audio) audio->play_sfx(SoundEffect::ATTACK, get_spatial_pan(-0.5f));
        }

        anim_state_.active = true;
        anim_state_.timer = 0;
        anim_state_.max_timer = 24;
        anim_state_.action_type = ActionType::ATTACK;
        anim_state_.is_party_actor = false;
        anim_state_.actor_idx = attacker_idx;
        anim_state_.target_idx = target_idx;
        anim_state_.damage = res.total_damage;
        anim_state_.hits = res.hits_landed;
        anim_state_.is_miss = res.is_miss;
        anim_state_.is_crit = false;
        anim_state_.target_slain = slain;
        anim_state_.screen_shake = (res.total_damage > 20) ? 3 : 0;
    }
}

void BattleEngine::execute_magic(size_t caster_idx, bool caster_is_party, uint8_t spell_id, size_t target_idx, GameSaveData& save_data, AudioEngine* audio, bool free_cast) {
    if (spell_id >= 64) return;
    const auto& spell = loader_.get_spell(spell_id);

    // Trigger visual casting effect
    anim_state_.active = true;
    anim_state_.timer = 0;
    anim_state_.max_timer = 24;
    anim_state_.action_type = ActionType::MAGIC;
    anim_state_.is_party_actor = caster_is_party;
    anim_state_.actor_idx = caster_idx;
    anim_state_.target_idx = target_idx;
    anim_state_.spell_id = spell_id;
    anim_state_.flash_color = spell.palette;

    if (caster_is_party) {
        if (caster_idx >= 4) return;
        auto& hero = save_data.party[caster_idx];
        if (hero.stats.hp == 0 || (hero.status_ailments & (Status::DEATH | Status::STONE | Status::PARALYSIS | Status::SLEEP))) {
            return;
        }
        if (hero.status_ailments & Status::SILENCE) {
            log_msg(hero.name + " is muted and cannot cast spells!");
            return;
        }

        // Deduct Tier MP (unless it is an item-free cast)
        if (!free_cast) {
            uint8_t tier = spell_id / 8;
            if (tier >= 8 || hero.stats.mp[tier] == 0) {
                log_msg(hero.name + " lacks MP to cast " + data_utils::get_spell_name(spell_id) + "!");
                return;
            }
            hero.stats.mp[tier] -= 1;
        }

        // Play Magic Cast SFX
        if (audio) audio->play_sfx(SoundEffect::SPELL_CAST, get_spatial_pan(0.5f));

        // 1. Full HP Recovery & Status Restoration (CUR4, LIFE, LIF2, PURE, AMUT, LAMP, SOFT)
        if (spell_id == 48) { // CUR4 (Tier 7 White Magic)
            target_idx = std::min<size_t>(target_idx, 3);
            auto& t = save_data.party[target_idx];
            if (t.stats.hp > 0 && !(t.status_ailments & (Status::DEATH | Status::STONE))) {
                t.stats.hp = t.stats.max_hp;
                t.status_ailments = 0;
                log_msg(hero.name + " casts CUR4! " + t.name + " fully restored!");
            }
            return;
        } else if (spell_id == 33 || spell_id == 56) { // LIFE (Tier 5) / LIF2 (Tier 8)
            target_idx = std::min<size_t>(target_idx, 3);
            auto& t = save_data.party[target_idx];
            if (t.stats.hp == 0 || (t.status_ailments & Status::DEATH)) {
                t.stats.hp = (spell_id == 56) ? t.stats.max_hp : 1;
                t.status_ailments &= ~Status::DEATH;
                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "! " + t.name + " revived!");
            } else {
                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "... Ineffective!");
            }
            return;
        } else if (spell_id == 24) { // PURE (Cure Poison)
            target_idx = std::min<size_t>(target_idx, 3);
            save_data.party[target_idx].status_ailments &= ~Status::POISON;
            log_msg(hero.name + " casts PURE! Poison cured on " + save_data.party[target_idx].name + ".");
            return;
        } else if (spell_id == 27) { // AMUT (Cure Silence)
            target_idx = std::min<size_t>(target_idx, 3);
            save_data.party[target_idx].status_ailments &= ~Status::SILENCE;
            log_msg(hero.name + " casts AMUT! Voice restored to " + save_data.party[target_idx].name + ".");
            return;
        } else if (spell_id == 8) { // LAMP (Cure Darkness)
            target_idx = std::min<size_t>(target_idx, 3);
            save_data.party[target_idx].status_ailments &= ~Status::BLIND;
            log_msg(hero.name + " casts LAMP! Sight restored to " + save_data.party[target_idx].name + ".");
            return;
        } else if (spell_id == 40) { // SOFT (Cure Stone)
            target_idx = std::min<size_t>(target_idx, 3);
            save_data.party[target_idx].status_ailments &= ~Status::STONE;
            log_msg(hero.name + " casts SOFT! " + save_data.party[target_idx].name + " restored from stone.");
            return;
        }

        // 2. Standard HP Healing (CURE, CUR2, CUR3, HEAL, HEL2, HEL3)
        if (spell.effect == 0x07 || spell_id == 0 || spell_id == 16 || spell_id == 19 || spell_id == 32 || spell_id == 35 || spell_id == 51) {
            int heal = combat_formulas::calculate_healing_spell(spell, hero, rng_, is_bug_fix_enabled());

            if (spell.target == 0x08 || spell_id == 19 || spell_id == 35 || spell_id == 51) { // All Party
                for (auto& member : save_data.party) {
                    if (member.stats.hp > 0 && !(member.status_ailments & (Status::DEATH | Status::STONE))) {
                        member.stats.hp = std::min<uint16_t>(member.stats.max_hp, member.stats.hp + heal);
                    }
                }
                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "! Party recovered " + std::to_string(heal) + " HP!");
            } else { // Single Hero
                target_idx = std::min<size_t>(target_idx, 3);
                if (save_data.party[target_idx].stats.hp > 0 && !(save_data.party[target_idx].status_ailments & (Status::DEATH | Status::STONE))) {
                    auto& t = save_data.party[target_idx];
                    t.stats.hp = std::min<uint16_t>(t.stats.max_hp, t.stats.hp + heal);
                    log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "! " + t.name + " recovered " + std::to_string(heal) + " HP!");
                }
            }
            return;
        }

        // 3. Buffs & Enhancements (FAST, Elemental Shields, FOG/FOG2, RUSE/INVS/INV2, TMPR, SABR, LOCK/LOK2)
        if (spell.effect == 0x0C || spell_id == 29) { // FAST
            target_idx = std::min<size_t>(target_idx, 3);
            party_fast_buff_[target_idx] = true;
            log_msg(hero.name + " casts FAST! " + save_data.party[target_idx].name + "'s strikes doubled!");
            return;
        } else if (spell.effect == 0x0A || spell_id == 10 || spell_id == 18 || spell_id == 26 || spell_id == 50 || spell_id == 58) { // ALIT, AFIR, AICE, ARUB, WALL
            uint8_t res_mask = spell.effectivity;
            if (res_mask == 0) {
                if (spell_id == 10) res_mask = 0x40;
                else if (spell_id == 18) res_mask = 0x10;
                else if (spell_id == 26) res_mask = 0x20;
                else if (spell_id == 50) res_mask = 0x89;
                else if (spell_id == 58) res_mask = 0xFF;
            }
            if (spell.target == 0x08 || spell_id != 58) {
                for (size_t i = 0; i < 4; ++i) {
                    if (is_hero_conscious(save_data.party[i])) party_buffs_[i].elem_resist |= res_mask;
                }
                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "! Party resistance raised!");
            } else {
                target_idx = std::min<size_t>(target_idx, 3);
                party_buffs_[target_idx].elem_resist |= res_mask;
                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "! " + save_data.party[target_idx].name + " shielded!");
            }
            return;
        } else if (spell_id == 2 || spell_id == 42) { // FOG (+8 Absorb) / FOG2 (+12 Absorb)
            int bonus = (spell_id == 42) ? 12 : 8;
            if (spell_id == 42) {
                for (size_t i = 0; i < 4; ++i) {
                    if (is_hero_conscious(save_data.party[i])) party_buffs_[i].absorb += bonus;
                }
                log_msg(hero.name + " casts FOG2! Party Absorb increased (+12).");
            } else {
                party_buffs_[caster_idx].absorb += bonus;
                log_msg(hero.name + " casts FOG! Absorb increased (+8).");
            }
            return;
        } else if (spell_id == 3 || spell_id == 11 || spell_id == 43) { // RUSE (+80) / INVS (+40) / INV2 (+40 Party)
            if (spell_id == 43) {
                for (size_t i = 0; i < 4; ++i) {
                    if (is_hero_conscious(save_data.party[i])) party_buffs_[i].evade += 40;
                }
                log_msg(hero.name + " casts INV2! Party Evade boosted (+40).");
            } else if (spell_id == 11) {
                target_idx = std::min<size_t>(target_idx, 3);
                party_buffs_[target_idx].evade += 40;
                log_msg(hero.name + " casts INVS! " + save_data.party[target_idx].name + "'s Evade boosted (+40).");
            } else {
                party_buffs_[caster_idx].evade += 80;
                log_msg(hero.name + " casts RUSE! Evade sharply boosted (+80).");
            }
            return;
        } else if (spell_id == 14) { // TMPR
            if (is_bug_fix_enabled()) {
                target_idx = std::min<size_t>(target_idx, 3);
                party_buffs_[target_idx].damage += 14;
                log_msg(hero.name + " casts TMPR! " + save_data.party[target_idx].name + "'s attack power boosted (+14)!");
            } else {
                log_msg(hero.name + " casts TMPR!");
            }
            return;
        } else if (spell_id == 54) { // SABR
            if (is_bug_fix_enabled()) {
                party_buffs_[caster_idx].damage += 16;
                party_buffs_[caster_idx].hit_rate += 40;
                log_msg(hero.name + " casts SABR! Attack (+16) and Accuracy (+40) boosted!");
            } else {
                log_msg(hero.name + " casts SABR!");
            }
            return;
        } else if (spell_id == 6) { // LOCK
            if (target_idx < monsters_.size() && monsters_[target_idx].alive) {
                if (is_bug_fix_enabled()) {
                    monsters_[target_idx].evade = (monsters_[target_idx].evade > 20) ? (monsters_[target_idx].evade - 20) : 0;
                    log_msg(hero.name + " casts LOCK! " + monsters_[target_idx].name + "'s evade reduced (-20)!");
                } else {
                    party_buffs_[caster_idx].hit_rate -= 20;
                    log_msg(hero.name + " casts LOCK!");
                }
            } else {
                log_msg(hero.name + " casts LOCK... Ineffective!");
            }
            return;
        } else if (spell_id == 23) { // LOK2
            if (is_bug_fix_enabled()) {
                for (auto& m : monsters_) {
                    if (m.alive) m.evade = (m.evade > 20) ? (m.evade - 20) : 0;
                }
                log_msg(hero.name + " casts LOK2! All enemies' evade reduced (-20)!");
            } else {
                party_buffs_[caster_idx].hit_rate -= 20;
                log_msg(hero.name + " casts LOK2!");
            }
            return;
        }

        // 4. Status Ailments, Instant Death, Debuffs (SLEP, SLOW, SLP2, HOLD, STOP, MUTE, DARK, CONF, BRAK, RUB, BANE, QAKE, ZAP, STUN, BLND, XXXX, FEAR, XFER)
        bool is_status_spell = (spell_id == 5 || spell_id == 9 || spell_id == 13 || spell_id == 15 || spell_id == 21 || spell_id == 25 || spell_id == 28 ||
                                spell_id == 30 || spell_id == 37 || spell_id == 39 || spell_id == 45 || spell_id == 46 || spell_id == 47 ||
                                spell_id == 53 || spell_id == 55 || spell_id == 59 || spell_id == 61 || spell_id == 62 || spell_id == 63);

        if (is_status_spell) {
            bool all_targets = (spell.target == 0x01 || spell.target == 0x08 || spell_id == 5 || spell_id == 9 || spell_id == 13 || spell_id == 15 || spell_id == 25 ||
                                spell_id == 30 || spell_id == 37 || spell_id == 46 || spell_id == 61 || spell_id == 62);

            if (all_targets) {
                int affected_count = 0;
                for (auto& m : monsters_) {
                    if (!m.alive) continue;
                    if (spell_id == 25) { // FEAR (reduce morale)
                        m.morale = (m.morale > 40) ? (m.morale - 40) : 0;
                        affected_count++;
                    } else if (spell_id == 15) { // SLOW (halve hit count)
                        m.num_hits = std::max<uint8_t>(1, m.num_hits / 2);
                        affected_count++;
                    } else {
                        auto sres = combat_formulas::calculate_status_spell(spell, spell_id, m.mag_def, m.elem_resist, m.hp, rng_, is_bug_fix_enabled());
                        if (sres.is_hit) {
                            if (sres.status_inflicted == Status::DEATH) {
                                m.hp = 0;
                                m.alive = false;
                            } else if (sres.status_inflicted == Status::STONE) {
                                m.alive = false;
                            } else {
                                m.status_ailments |= sres.status_inflicted;
                            }
                            affected_count++;
                        }
                    }
                }
                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "! (" + std::to_string(affected_count) + " foes affected)");
            } else { // Single target status spell
                bool retarget_enabled = (qol_settings_ != nullptr) ? (qol_settings_->retarget_mode == RetargetMode::SMART_RETARGET) : true;
                if (target_idx >= monsters_.size() || !monsters_[target_idx].alive) {
                    if (retarget_enabled) {
                        size_t living_idx = find_first_living_monster();
                        if (living_idx < monsters_.size() && monsters_[living_idx].alive) {
                            target_idx = living_idx;
                        }
                    }
                }

                if (target_idx < monsters_.size() && monsters_[target_idx].alive) {
                    auto& m = monsters_[target_idx];
                    if (spell_id == 59) { // XFER (Strip resistances)
                        m.elem_resist = 0;
                        log_msg(hero.name + " casts XFER! " + m.name + "'s elemental barriers stripped!");
                    } else if (spell_id == 39) { // SLO2
                        m.num_hits = 1;
                        log_msg(hero.name + " casts SLO2! " + m.name + " slowed!");
                    } else {
                        auto sres = combat_formulas::calculate_status_spell(spell, spell_id, m.mag_def, m.elem_resist, m.hp, rng_, is_bug_fix_enabled());
                        if (sres.is_hit) {
                            if (sres.status_inflicted == Status::DEATH) {
                                m.hp = 0;
                                m.alive = false;
                                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "! " + m.name + " slain!");
                            } else if (sres.status_inflicted == Status::STONE) {
                                m.alive = false;
                                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "! " + m.name + " turned to stone!");
                            } else {
                                m.status_ailments |= sres.status_inflicted;
                                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + " on " + m.name + "!");
                            }
                        } else {
                            log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "... Ineffective!");
                        }
                    }
                } else {
                    log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "... Ineffective!");
                }
            }
            return;
        }

        // 5. Offensive Damage Spells (Single & Multi-Target AoE)
        bool is_aoe_damage = (spell.target == 0x01 || spell.target == 0x08 || spell_id == 1 || spell_id == 17 || spell_id == 20 ||
                              spell_id == 22 || spell_id == 31 || spell_id == 34 || spell_id == 36 || spell_id == 44 || spell_id == 49 ||
                              spell_id == 52 || spell_id == 57 || spell_id == 60);

        if (is_aoe_damage) {
            int total_inflicted = 0;
            int foes_hit = 0;
            for (auto& m : monsters_) {
                if (!m.alive) continue;
                MagicAttackResult res = combat_formulas::calculate_hero_offensive_spell(
                    spell, hero, m.mag_def, m.category, m.elem_weak, m.elem_resist, rng_, is_bug_fix_enabled()
                );
                if (res.is_ineffective) continue;

                if (res.total_damage >= m.hp) {
                    m.hp = 0;
                    m.alive = false;
                } else {
                    m.hp -= res.total_damage;
                }
                total_inflicted += res.total_damage;
                foes_hit++;
            }
            if (foes_hit > 0) {
                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "! (" + std::to_string(total_inflicted) + " dmg across " + std::to_string(foes_hit) + " foes)");
            } else {
                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "... Ineffective!");
            }
        } else { // Single Target Damage Spell (FIRE, LIT, ICE, etc.)
            bool retarget_enabled = (qol_settings_ != nullptr) ? (qol_settings_->retarget_mode == RetargetMode::SMART_RETARGET) : true;
            if (target_idx >= monsters_.size() || !monsters_[target_idx].alive) {
                if (retarget_enabled) {
                    size_t living_idx = find_first_living_monster();
                    if (living_idx < monsters_.size() && monsters_[living_idx].alive) {
                        target_idx = living_idx;
                    }
                }
            }

            if (target_idx < monsters_.size() && monsters_[target_idx].alive) {
                auto& target = monsters_[target_idx];
                MagicAttackResult res = combat_formulas::calculate_hero_offensive_spell(
                    spell, hero, target.mag_def, target.category, target.elem_weak, target.elem_resist, rng_, is_bug_fix_enabled()
                );

                if (res.is_ineffective) {
                    log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "... Ineffective!");
                    return;
                }

                if (res.total_damage >= target.hp) {
                    target.hp = 0;
                    target.alive = false;
                } else {
                    target.hp -= res.total_damage;
                }
                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + " on " + target.name + " for " + std::to_string(res.total_damage) + " dmg!");
            } else {
                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "... Ineffective!");
            }
        }
    } else { // Monster casting spell
        if (caster_idx >= monsters_.size() || !monsters_[caster_idx].alive) return;
        auto& monster = monsters_[caster_idx];
        if (monster.status_ailments & Status::SILENCE) {
            log_msg(monster.name + " is muted and cannot cast spells!");
            return;
        }

        // 1. Monster Healing & Full Restore (CUR4, CURE, CUR2, CUR3, HEAL, HEL2, HEL3)
        if (spell_id == 48) { // CUR4 (Chaos full heal)
            monster.hp = monster.max_hp;
            monster.status_ailments = 0;
            log_msg(monster.name + " casts CUR4! Restored all HP!");
            return;
        } else if (spell.effect == 0x07 || spell_id == 0 || spell_id == 16 || spell_id == 19 || spell_id == 32 || spell_id == 35 || spell_id == 51) {
            int heal = spell.effectivity + (rng_.next_byte() % (spell.effectivity + 1));
            if (spell.target == 0x08 || spell_id == 19 || spell_id == 35 || spell_id == 51) { // Heal All Monster Allies
                for (auto& m : monsters_) {
                    if (m.alive) m.hp = std::min(m.max_hp, static_cast<uint16_t>(m.hp + heal));
                }
                log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + "! Monsters recovered " + std::to_string(heal) + " HP!");
            } else { // Heal Caster
                monster.hp = std::min(monster.max_hp, static_cast<uint16_t>(monster.hp + heal));
                log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + "! Recovered " + std::to_string(heal) + " HP!");
            }
            return;
        }

        // 2. Monster Buffs (FAST, Elemental Shields, FOG/FOG2, RUSE/INVS/INV2, SABR, TMPR)
        if (spell.effect == 0x0C || spell_id == 29) { // FAST
            monster.fast_buff = true;
            log_msg(monster.name + " casts FAST! Attack count doubled!");
            return;
        } else if (spell.effect == 0x0A || spell_id == 10 || spell_id == 18 || spell_id == 26 || spell_id == 50 || spell_id == 58) {
            for (auto& m : monsters_) {
                if (m.alive) m.elem_resist |= spell.effectivity;
            }
            log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + "!");
            return;
        } else if (spell_id == 15) { // SLOW against party
            log_msg(monster.name + " casts SLOW!");
            return;
        } else if (spell_id == 2 || spell_id == 42 || spell.effect == 0x09) { // FOG (+8) / FOG2 (+12)
            uint8_t bonus = (spell_id == 42) ? 12 : 8;
            monster.absorb_buff = static_cast<uint8_t>(std::min(255, static_cast<int>(monster.absorb_buff) + bonus));
            log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + "! Absorb boosted.");
            return;
        } else if (spell_id == 3 || spell_id == 11 || spell_id == 43 || spell.effect == 0x10) { // RUSE (+80) / INVS (+40) / INV2 (+40)
            uint8_t bonus = (spell_id == 3) ? 80 : 40;
            monster.evade = static_cast<uint8_t>(std::min(255, static_cast<int>(monster.evade) + bonus));
            log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + "! Evade boosted.");
            return;
        }

        // 3. Monster Status Ailments, Instant Death & Debuffs against Party
        bool is_status_spell = (spell_id == 5 || spell_id == 9 || spell_id == 13 || spell_id == 21 || spell_id == 25 || spell_id == 28 ||
                                spell_id == 30 || spell_id == 37 || spell_id == 39 || spell_id == 45 || spell_id == 46 || spell_id == 47 ||
                                spell_id == 53 || spell_id == 55 || spell_id == 59 || spell_id == 61 || spell_id == 62 || spell_id == 63);

        if (is_status_spell) {
            bool all_targets = (spell.target == 0x01 || spell.target == 0x08 || spell_id == 5 || spell_id == 9 || spell_id == 13 || spell_id == 25 ||
                                spell_id == 30 || spell_id == 37 || spell_id == 46 || spell_id == 61 || spell_id == 62);

            if (all_targets) {
                for (size_t p = 0; p < 4; ++p) {
                    auto& hero = save_data.party[p];
                    if (hero.stats.hp == 0 || (hero.status_ailments & (Status::DEATH | Status::STONE))) continue;

                    uint8_t mag_def = get_hero_magic_defense(hero);
                    uint8_t elem_res = static_cast<uint8_t>(get_hero_elemental_resistances(hero) | party_buffs_[p].elem_resist);
                    auto sres = combat_formulas::calculate_status_spell(spell, spell_id, mag_def, elem_res, hero.stats.hp, rng_, is_bug_fix_enabled());
                    if (sres.is_hit) {
                        if (sres.status_inflicted == Status::DEATH) {
                            hero.stats.hp = 0;
                            hero.status_ailments |= Status::DEATH;
                        } else if (sres.status_inflicted == Status::STONE) {
                            hero.status_ailments |= Status::STONE;
                        } else {
                            hero.status_ailments |= sres.status_inflicted;
                        }
                    }
                }
                log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + " on Party!");
            } else { // Single Hero Target
                if (target_idx >= 4 || save_data.party[target_idx].stats.hp == 0 || (save_data.party[target_idx].status_ailments & (Status::DEATH | Status::STONE))) {
                    target_idx = select_random_player_target(save_data);
                }
                target_idx = std::min<size_t>(target_idx, 3);
                auto& hero = save_data.party[target_idx];

                uint8_t mag_def = get_hero_magic_defense(hero);
                uint8_t elem_res = static_cast<uint8_t>(get_hero_elemental_resistances(hero) | party_buffs_[target_idx].elem_resist);
                auto sres = combat_formulas::calculate_status_spell(spell, spell_id, mag_def, elem_res, hero.stats.hp, rng_, is_bug_fix_enabled());
                if (sres.is_hit) {
                    if (sres.status_inflicted == Status::DEATH) {
                        hero.stats.hp = 0;
                        hero.status_ailments |= Status::DEATH;
                        log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + "! " + hero.name + " slain!");
                    } else if (sres.status_inflicted == Status::STONE) {
                        hero.status_ailments |= Status::STONE;
                        log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + "! " + hero.name + " turned to stone!");
                    } else {
                        hero.status_ailments |= sres.status_inflicted;
                        log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + " on " + hero.name + "!");
                    }
                } else {
                    log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + "... Ineffective!");
                }
            }
            return;
        }

        // 4. Monster Direct Damage Spells against Party
        if (spell.target == 0x01 || spell.target == 0x08) { // All Party
            for (size_t p = 0; p < 4; ++p) {
                if (save_data.party[p].stats.hp > 0 && !(save_data.party[p].status_ailments & (Status::DEATH | Status::STONE))) {
                    auto& t = save_data.party[p];
                    uint8_t mag_def = get_hero_magic_defense(t);
                    uint8_t elem_res = static_cast<uint8_t>(get_hero_elemental_resistances(t) | party_buffs_[p].elem_resist);
                    int dmg = combat_formulas::calculate_monster_spell_damage(spell, mag_def, elem_res, rng_);
                    if (dmg >= t.stats.hp) {
                        t.stats.hp = 0;
                        t.status_ailments |= Status::DEATH;
                    } else {
                        t.stats.hp -= dmg;
                    }
                }
            }
            log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + " on Party!");
        } else { // Single Hero Target
            if (target_idx >= 4 || save_data.party[target_idx].stats.hp == 0 || (save_data.party[target_idx].status_ailments & (Status::DEATH | Status::STONE))) {
                target_idx = select_random_player_target(save_data);
            }
            target_idx = std::min<size_t>(target_idx, 3);
            auto& target = save_data.party[target_idx];
            uint8_t mag_def = get_hero_magic_defense(target);
            uint8_t elem_res = static_cast<uint8_t>(get_hero_elemental_resistances(target) | party_buffs_[target_idx].elem_resist);
            int dmg = combat_formulas::calculate_monster_spell_damage(spell, mag_def, elem_res, rng_);

            if (dmg >= target.stats.hp) {
                target.stats.hp = 0;
                target.status_ailments |= Status::DEATH;
            } else {
                target.stats.hp -= dmg;
            }
            log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + " on " + target.name + " for " + std::to_string(dmg) + " dmg!");
        }
    }
}

void BattleEngine::execute_monster_skill(size_t monster_idx, uint8_t raw_skill_id, size_t target_idx, GameSaveData& save_data, AudioEngine* audio) {
    if (monster_idx >= monsters_.size() || !monsters_[monster_idx].alive) return;
    auto& monster = monsters_[monster_idx];
    const auto& skill = loader_.get_skill(raw_skill_id);
    std::string skill_name = data_utils::get_monster_skill_name(raw_skill_id);

    // Animation & SFX
    anim_state_.active = true;
    anim_state_.timer = 0;
    anim_state_.max_timer = 24;
    anim_state_.action_type = ActionType::MAGIC;
    anim_state_.is_party_actor = false;
    anim_state_.actor_idx = monster_idx;
    anim_state_.target_idx = target_idx;
    anim_state_.spell_id = raw_skill_id + 66;
    anim_state_.flash_color = skill.palette;
    anim_state_.screen_flash = true;

    if (audio) audio->play_sfx(SoundEffect::SPELL_CAST, get_spatial_pan(-0.5f));

    // 1. Status / Gaze / Poison Skills
    bool is_status = (skill.effect == 3 || raw_skill_id == 2 || raw_skill_id == 3 || raw_skill_id == 4 || raw_skill_id == 6 ||
                      raw_skill_id == 7 || raw_skill_id == 9 || raw_skill_id == 13 || raw_skill_id == 14 || raw_skill_id == 15 ||
                      raw_skill_id == 16 || raw_skill_id == 18 || raw_skill_id == 19 || raw_skill_id == 21 || raw_skill_id == 22 || raw_skill_id == 23);

    if (is_status) {
        bool all_targets = (skill.target == 0x01 || skill.target == 0x08 || raw_skill_id == 4 || raw_skill_id == 6 || raw_skill_id == 13 ||
                            raw_skill_id == 14 || raw_skill_id == 15 || raw_skill_id == 16 || raw_skill_id == 18 || raw_skill_id == 21 || raw_skill_id == 22);

        if (all_targets) {
            for (size_t p = 0; p < 4; ++p) {
                auto& hero = save_data.party[p];
                if (hero.stats.hp == 0 || (hero.status_ailments & (Status::DEATH | Status::STONE))) continue;

                uint8_t mag_def = get_hero_magic_defense(hero);
                uint8_t elem_res = static_cast<uint8_t>(get_hero_elemental_resistances(hero) | party_buffs_[p].elem_resist);
                auto sres = combat_formulas::calculate_status_spell(skill, raw_skill_id + 66, mag_def, elem_res, hero.stats.hp, rng_, is_bug_fix_enabled());
                if (sres.is_hit) {
                    if (sres.status_inflicted == Status::DEATH) {
                        hero.stats.hp = 0;
                        hero.status_ailments |= Status::DEATH;
                    } else if (sres.status_inflicted == Status::STONE) {
                        hero.status_ailments |= Status::STONE;
                    } else {
                        hero.status_ailments |= sres.status_inflicted;
                    }
                }
            }
            log_msg(monster.name + " uses " + skill_name + " on Party!");
        } else { // Single Hero Target (GLANCE, GAZE, SQUIRT, STARE, STINGER, SWIRL)
            if (target_idx >= 4 || save_data.party[target_idx].stats.hp == 0 || (save_data.party[target_idx].status_ailments & (Status::DEATH | Status::STONE))) {
                target_idx = select_random_player_target(save_data);
            }
            target_idx = std::min<size_t>(target_idx, 3);
            auto& hero = save_data.party[target_idx];

            uint8_t mag_def = get_hero_magic_defense(hero);
            uint8_t elem_res = static_cast<uint8_t>(get_hero_elemental_resistances(hero) | party_buffs_[target_idx].elem_resist);
            auto sres = combat_formulas::calculate_status_spell(skill, raw_skill_id + 66, mag_def, elem_res, hero.stats.hp, rng_, is_bug_fix_enabled());
            if (sres.is_hit) {
                if (sres.status_inflicted == Status::DEATH) {
                    hero.stats.hp = 0;
                    hero.status_ailments |= Status::DEATH;
                    log_msg(monster.name + " uses " + skill_name + "! " + hero.name + " slain!");
                } else if (sres.status_inflicted == Status::STONE) {
                    hero.status_ailments |= Status::STONE;
                    log_msg(monster.name + " uses " + skill_name + "! " + hero.name + " turned to stone!");
                } else {
                    hero.status_ailments |= sres.status_inflicted;
                    log_msg(monster.name + " uses " + skill_name + " on " + hero.name + "!");
                }
            } else {
                log_msg(monster.name + " uses " + skill_name + "... Ineffective!");
            }
        }
        return;
    }

    // 2. Direct Damage / Breath Skills (FROST, HEAT, SCORCH, SNORT, BLAZE, CREMATION, INFERNO, THUNDER, CYCLONE, TSUNAMI, NUCLEAR)
    if (skill.target == 0x01 || skill.target == 0x08) { // All Party
        for (size_t p = 0; p < 4; ++p) {
            if (save_data.party[p].stats.hp > 0 && !(save_data.party[p].status_ailments & (Status::DEATH | Status::STONE))) {
                auto& t = save_data.party[p];
                uint8_t mag_def = get_hero_magic_defense(t);
                uint8_t elem_res = static_cast<uint8_t>(get_hero_elemental_resistances(t) | party_buffs_[p].elem_resist);
                int dmg = combat_formulas::calculate_monster_spell_damage(skill, mag_def, elem_res, rng_);
                if (dmg >= t.stats.hp) {
                    t.stats.hp = 0;
                    t.status_ailments |= Status::DEATH;
                } else {
                    t.stats.hp -= dmg;
                }
            }
        }
        log_msg(monster.name + " uses " + skill_name + " on Party!");
    } else { // Single Hero Target (e.g. SNORT)
        if (target_idx >= 4 || save_data.party[target_idx].stats.hp == 0 || (save_data.party[target_idx].status_ailments & (Status::DEATH | Status::STONE))) {
            target_idx = select_random_player_target(save_data);
        }
        target_idx = std::min<size_t>(target_idx, 3);
        auto& target = save_data.party[target_idx];
        uint8_t mag_def = get_hero_magic_defense(target);
        uint8_t elem_res = static_cast<uint8_t>(get_hero_elemental_resistances(target) | party_buffs_[target_idx].elem_resist);
        int dmg = combat_formulas::calculate_monster_spell_damage(skill, mag_def, elem_res, rng_);

        if (dmg >= target.stats.hp) {
            target.stats.hp = 0;
            target.status_ailments |= Status::DEATH;
        } else {
            target.stats.hp -= dmg;
        }
        log_msg(monster.name + " uses " + skill_name + " on " + target.name + " for " + std::to_string(dmg) + " dmg!");
    }
}

uint8_t BattleEngine::get_hero_elemental_resistances(const PartyCharacter& hero) const {
    uint8_t total_resist = 0;
    for (size_t i = 0; i < 4; ++i) {
        if (hero.is_armor_equipped(i)) {
            uint8_t a_id = hero.armors[i];
            if (a_id < loader_.get_armors().size()) {
                total_resist |= loader_.get_armor(a_id).element_def;
            }
        }
    }
    return total_resist;
}

uint8_t BattleEngine::get_hero_magic_defense(const PartyCharacter& hero) const {
    uint8_t base_mag_def = 15;
    if (hero.char_class == ClassType::WHITE_MAGE || hero.char_class == ClassType::WHITE_WIZARD ||
        hero.char_class == ClassType::BLACK_MAGE || hero.char_class == ClassType::BLACK_WIZARD) {
        base_mag_def = 27;
    } else if (hero.char_class == ClassType::RED_MAGE || hero.char_class == ClassType::RED_WIZARD) {
        base_mag_def = 20;
    } else if (hero.char_class == ClassType::BLACK_BELT || hero.char_class == ClassType::MASTER) {
        base_mag_def = 10;
    }
    return static_cast<uint8_t>(std::min(255, base_mag_def + (hero.level * 2)));
}

void BattleEngine::execute_item_use(size_t actor_idx, uint8_t item_id, size_t target_idx, GameSaveData& save_data, AudioEngine* audio) {
    if (actor_idx >= 4) return;
    auto& hero = save_data.party[actor_idx];
    if (hero.stats.hp == 0 || (hero.status_ailments & (Status::DEATH | Status::STONE | Status::PARALYSIS | Status::SLEEP))) return;

    // Silence Check (bank_0C.asm:7199): Silenced heroes cannot invoke magic items
    if ((hero.status_ailments & Status::SILENCE) && item_id >= 100) {
        log_msg(hero.name + " is Silenced! Cannot invoke magic.");
        return;
    }

    // 1. Standard Consumables
    if (item_id == 0) { // Heal Potion
        if (save_data.consumables.heal_potions > 0) {
            save_data.consumables.heal_potions--;
            int heal = 30;
            hero.stats.hp = std::min<uint16_t>(hero.stats.max_hp, hero.stats.hp + heal);
            log_msg(hero.name + " drank a Potion (+30 HP)!");
            if (audio) audio->play_sfx(SoundEffect::HEAL_JINGLE);
        }
        return;
    } else if (item_id == 1) { // Pure Potion
        if (save_data.consumables.pure_potions > 0) {
            save_data.consumables.pure_potions--;
            hero.status_ailments &= ~Status::POISON;
            log_msg(hero.name + " drank Pure Potion! Poison neutralized.");
            if (audio) audio->play_sfx(SoundEffect::HEAL_JINGLE);
        }
        return;
    } else if (item_id == 2) { // Soft Potion
        if (save_data.consumables.soft_potions > 0) {
            save_data.consumables.soft_potions--;
            hero.status_ailments &= ~Status::STONE;
            log_msg(hero.name + " used Soft Potion! Petrification cured.");
            if (audio) audio->play_sfx(SoundEffect::HEAL_JINGLE);
        }
        return;
    }

    // 2. Combat-Usable Equipment (Infinite Magic Item Casting)
    uint8_t cast_spell_id = 0xFF;
    std::string item_name = "";

    // Check weapons (item_id offset 100..199 or raw item_id < 100)
    uint8_t raw_weapon_id = (item_id >= 100 && item_id < 200) ? (item_id - 100) : item_id;
    uint8_t raw_armor_id = (item_id >= 200) ? (item_id - 200) : item_id;
    if (item_id < 200) {
        if (raw_weapon_id == 25) { cast_spell_id = 1;  item_name = "SUN SWORD"; }         // HARM
        else if (raw_weapon_id == 30) { cast_spell_id = 30; item_name = "WIZARD STAFF"; } // CONF
        else if (raw_weapon_id == 31) { cast_spell_id = 17; item_name = "LIGHT AXE"; }    // HRM2
        else if (raw_weapon_id == 32) { cast_spell_id = 19; item_name = "HEAL STAFF"; }   // HEAL
        else if (raw_weapon_id == 33) { cast_spell_id = 20; item_name = "MAGE STAFF"; }   // FIR2
        else if (raw_weapon_id == 34) { cast_spell_id = 3;  item_name = "DEFENSE"; }      // RUSE
        else if (raw_weapon_id == 37) { cast_spell_id = 22; item_name = "THOR HAMMER"; }  // LIT2
        else if (raw_weapon_id == 38) { cast_spell_id = 37; item_name = "BANE SWORD"; }   // BANE
    }

    // Check armors (item_id offset >= 200, or raw < 100 only if no weapon matched)
    if (item_id >= 200 || (item_id < 100 && cast_spell_id == 0xFF)) {
        if (raw_armor_id == 13) { cast_spell_id = 22; item_name = "ZEUS GAUNTLET"; }      // LIT2
        else if (raw_armor_id == 14) { cast_spell_id = 54; item_name = "POWER GAUNTLET"; } // SABR
        else if (raw_armor_id == 16) { cast_spell_id = 19; item_name = "HEAL GAUNTLET"; }  // HEAL
        else if (raw_armor_id == 32) { cast_spell_id = 19; item_name = "HEAL HELMET"; }    // HEAL
        else if (raw_armor_id == 34) { cast_spell_id = 43; item_name = "WHITE SHIRT"; }    // INV2
        else if (raw_armor_id == 35) { cast_spell_id = 31; item_name = "BLACK SHIRT"; }    // ICE2
    }

    if (cast_spell_id != 0xFF) {
        log_msg(hero.name + " invokes the " + item_name + "!");
        execute_magic(actor_idx, true, cast_spell_id, target_idx, save_data, audio, true /* free_cast */);
    } else {
        std::string name = (item_id >= 200) ? data_utils::get_armor_name(raw_armor_id)
                         : ((item_id >= 100) ? data_utils::get_weapon_name(raw_weapon_id) : "Item");
        log_msg(hero.name + " brandishes the " + name + "... Nothing happens.");
    }
}

void BattleEngine::execute_run(size_t actor_idx, GameSaveData& save_data, AudioEngine* audio) {
    if (actor_idx >= 4) return;
    if (formation_.no_run) {
        log_msg("Can't run from this encounter!");
        if (audio) audio->play_sfx(SoundEffect::ERROR_BUZZ);
        return;
    }

    uint8_t luck = save_data.party[actor_idx].stats.luck;
    uint8_t level = save_data.party[actor_idx].level;

    if (combat_formulas::calculate_run_success(luck, level, rng_)) {
        escaped_ = true;
        battle_over_ = true;
        state_ = BattleState::COMPLETE;
        log_msg("Close call..... Party fled!");
        if (audio) audio->play_sfx(SoundEffect::FLEE);
    } else {
        log_msg(save_data.party[actor_idx].name + " tried to flee... Can't run!");
        if (audio) audio->play_sfx(SoundEffect::ERROR_BUZZ);
    }
}

void BattleEngine::process_enemy_ai_turn(size_t monster_idx, GameSaveData& save_data, AudioEngine* audio) {
    if (monster_idx >= monsters_.size() || !monsters_[monster_idx].alive) return;
    auto& monster = monsters_[monster_idx];

    MonsterTurnDecision decision = BattleAI::decide_action(
        monster,
        monster_idx,
        save_data,
        loader_,
        rng_,
        chaos_cur4_used_,
        formation_.no_run
    );

    if (!decision.narrative.empty()) {
        log_msg(decision.narrative);
    }

    if (decision.action_type == MonsterActionType::RUN) {
        anim_state_.active = true;
        anim_state_.timer = 0;
        anim_state_.max_timer = 20;
        anim_state_.action_type = ActionType::RUN;
        anim_state_.is_party_actor = false;
        anim_state_.actor_idx = monster_idx;
        if (audio) audio->play_sfx(SoundEffect::FLEE);
        return;
    }

    if (decision.action_type == MonsterActionType::MAGIC) {
        if (decision.chaos_cur4_triggered) {
            anim_state_.active = true;
            anim_state_.timer = 0;
            anim_state_.max_timer = 24;
            anim_state_.action_type = ActionType::MAGIC;
            anim_state_.is_party_actor = false;
            anim_state_.actor_idx = monster_idx;
            anim_state_.target_idx = monster_idx;
            anim_state_.spell_id = 48; // CUR4
            anim_state_.flash_color = 0x29; // Green
            if (audio) audio->play_sfx(SoundEffect::MAGIC_CAST, get_spatial_pan(-0.5f));
            return;
        }
        execute_magic(monster_idx, false, decision.spell_or_skill_id, decision.target_index, save_data, audio);
        return;
    }

    if (decision.action_type == MonsterActionType::SKILL) {
        execute_monster_skill(monster_idx, decision.spell_or_skill_id, decision.target_index, save_data, audio);
        return;
    }

    if (decision.action_type == MonsterActionType::ATTACK) {
        execute_attack(monster_idx, false, decision.target_index, save_data, audio);
    }
}

size_t BattleEngine::select_random_player_target(const GameSaveData& save_data) {
    return combat_formulas::select_weighted_hero_target(save_data, rng_);
}

bool BattleEngine::check_enemy_morale_flee(size_t monster_idx, const GameSaveData& save_data) {
    if (formation_.no_run || monster_idx >= monsters_.size() || !monsters_[monster_idx].alive) return false;
    const auto& monster = monsters_[monster_idx];
    if (monster.enemy_id >= 119) return false; // Fiends & Chaos

    uint8_t leader_level = save_data.party.empty() ? 1 : save_data.party[0].level;
    return combat_formulas::check_morale_flee(monster.morale, leader_level, monster.hp, monster.max_hp, rng_);
}

void BattleEngine::check_battle_end(GameSaveData& save_data, AudioEngine* audio) {
    bool any_monster_alive = std::any_of(monsters_.begin(), monsters_.end(), [](const ActiveMonster& m) { return m.alive; });
    if (!any_monster_alive) {
        victory_ = true;
        battle_over_ = true;
        state_ = BattleState::VICTORY_SUMMARY;
        log_msg("Monsters perished! Victory!");
        distribute_rewards(save_data);
        prepare_level_ups(save_data);
        if (audio) {
            audio->play_music(MusicTrack::FANFARE);
        }
        return;
    }

    bool any_hero_alive = std::any_of(save_data.party.begin(), save_data.party.end(), [](const PartyCharacter& c) { return is_hero_conscious(c); });
    if (!any_hero_alive) {
        victory_ = false;
        battle_over_ = true;
        state_ = BattleState::GAME_OVER;
        log_msg("Party perished in battle...");
    }
}

void BattleEngine::distribute_rewards(GameSaveData& save_data) {
    reward_exp_ = 0;
    reward_gp_ = 0;
    for (const auto& m : monsters_) {
        if (!m.fled) {
            const auto& edata = loader_.get_enemy(m.enemy_id);
            reward_exp_ += edata.exp;
            reward_gp_ += edata.gp;
            if (m.enemy_id < 128) {
                if (save_data.bestiary_kill_counts[static_cast<size_t>(m.enemy_id)] < 65535) {
                    save_data.bestiary_kill_counts[static_cast<size_t>(m.enemy_id)]++;
                }
            }
        }
    }

    save_data.gold += reward_gp_;
    int alive_count = 0;
    for (const auto& c : save_data.party) {
        if (c.stats.hp > 0) alive_count++;
    }

    if (alive_count > 0) {
        uint32_t exp_per_hero = reward_exp_ / alive_count;
        for (auto& c : save_data.party) {
            if (c.stats.hp > 0) {
                c.exp += exp_per_hero;
            }
        }
    }
}

void BattleEngine::prepare_level_ups(GameSaveData& save_data) {
    pending_level_ups_.clear();
    for (size_t i = 0; i < 4; ++i) {
        if (save_data.party[i].stats.hp > 0) {
            LevelUpStatGains gains = combat_formulas::check_and_apply_level_up(save_data.party[i], rng_, static_cast<uint8_t>(i));
            if (gains.leveled_up) {
                pending_level_ups_.push_back(gains);
            }
        }
    }
}

void BattleEngine::process_turn(const std::array<BattleAction, 4>& party_actions, GameSaveData& save_data) {
    if (battle_over_) return;
    planned_party_actions_ = party_actions;
    build_initiative_queue(save_data);

    for (const auto& entry : turn_queue_) {
        execute_queue_entry(entry, save_data);
        check_battle_end(save_data);
        if (battle_over_) return;
    }
}

} // namespace ff1
