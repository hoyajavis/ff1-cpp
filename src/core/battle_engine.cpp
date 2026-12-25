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

void BattleEngine::build_initiative_queue(GameSaveData& save_data) {
    last_round_actions_ = planned_party_actions_;
    has_last_round_actions_ = true;

    party_defend_buff_.fill(false);
    turn_queue_.build_queue(planned_party_actions_, monsters_, save_data, loader_, rng_, surprise_);
}

bool BattleEngine::step_combat_turn(GameSaveData& save_data, AudioEngine& audio) {
    if (battle_over_ || state_ == BattleState::VICTORY_SUMMARY || state_ == BattleState::LEVEL_UP || state_ == BattleState::GAME_OVER || state_ == BattleState::COMPLETE) {
        return false;
    }

    // If a prior action eliminated the last monster/hero and a caller stepped
    // again without running update_animation(), finalize battle end now.
    bool any_monster_alive = std::any_of(monsters_.begin(), monsters_.end(), [](const ActiveMonster& m) { return m.alive; });
    bool any_hero_alive = std::any_of(save_data.party.begin(), save_data.party.end(), [](const PartyCharacter& c) { return is_hero_conscious(c); });
    if (!any_monster_alive || !any_hero_alive) {
        check_battle_end(save_data, &audio);
        return false;
    }

    const TurnQueueEntry* entry = turn_queue_.get_current_entry();
    if (!entry) {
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

    turn_queue_.advance();
    execute_queue_entry(*entry, save_data, &audio);

    // Defer battle-end transition until the active action animation completes
    // so VFX, floating damage numbers, and action narrative are actually shown.
    if (anim_state_.active && state_ != BattleState::COMPLETE) {
        bool post_monster_alive = std::any_of(monsters_.begin(), monsters_.end(), [](const ActiveMonster& m) { return m.alive; });
        bool post_hero_alive = std::any_of(save_data.party.begin(), save_data.party.end(), [](const PartyCharacter& c) { return is_hero_conscious(c); });
        if (!post_monster_alive || !post_hero_alive) {
            anim_state_.max_timer = std::max(anim_state_.max_timer, 36);
        }
    } else if (state_ != BattleState::COMPLETE) {
        check_battle_end(save_data, &audio);
    }
    return true;
}

bool BattleEngine::update_animation(GameSaveData& save_data, AudioEngine& audio) {
    if (!anim_state_.active) return false;

    anim_state_.timer++;
    if (anim_state_.screen_shake != 0) {
        anim_state_.screen_shake = (anim_state_.timer % 2 == 0) ? -anim_state_.screen_shake : anim_state_.screen_shake;
    }

    if (anim_state_.timer >= anim_state_.max_timer) {
        anim_state_.active = false;
        anim_state_.timer = 0;
        anim_state_.screen_shake = 0;
        anim_state_.screen_flash = false;
        anim_state_.defender_flash = false;
        anim_state_.target_hits.clear();
        if (!battle_over_ && state_ == BattleState::ROUND_EXECUTION) {
            check_battle_end(save_data, &audio);
        }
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

    for (const auto& entry : turn_queue_.get_entries()) {
        execute_queue_entry(entry, save_data);
        check_battle_end(save_data);
        if (battle_over_) return;
    }
}


} // namespace ff1
