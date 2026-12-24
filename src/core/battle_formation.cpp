#include "battle_engine.hpp"
#include "battle_ai.hpp"
#include "combat_formulas.hpp"
#include "data/game_data_utils.hpp"
#include "engine/audio_engine.hpp"
#include <algorithm>
#include <iostream>

namespace ff1 {

void BattleEngine::start_battle(GameSaveData& save_data, uint8_t formation_id, uint8_t last_ow_tile, MapType map_type) {
    monsters_.clear();
    log_.clear();
    current_narrative_.clear();
    turn_queue_.clear();
    visual_state_.reset();
    pending_level_ups_.clear();
    current_level_up_ = LevelUpStatGains{};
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


} // namespace ff1
