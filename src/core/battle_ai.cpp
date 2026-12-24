#include "battle_ai.hpp"
#include "battle_engine.hpp"
#include "combat_formulas.hpp"
#include "data/game_data_utils.hpp"

namespace ff1 {

MonsterTurnDecision BattleAI::decide_action(
    ActiveMonster& monster,
    size_t monster_idx,
    const GameSaveData& save_data,
    const DataLoader& loader,
    RNG& rng,
    bool& chaos_cur4_used,
    bool no_run
) {
    (void)monster_idx;
    MonsterTurnDecision decision;

    if (!monster.alive || (monster.status_ailments & (Status::DEATH | Status::STONE))) {
        decision.action_type = MonsterActionType::SKIP;
        return decision;
    }

    // 1. Status Ailment Checks
    if (monster.status_ailments & Status::PARALYSIS) {
        if (rng.next_byte() < 25) { // ~10% chance
            monster.status_ailments &= ~Status::PARALYSIS;
            decision.narrative = monster.name + " overcame paralysis!";
        } else {
            decision.action_type = MonsterActionType::SKIP;
            decision.narrative = monster.name + " is paralyzed!";
            return decision;
        }
    }

    if (monster.status_ailments & Status::SLEEP) {
        if (rng.next_byte() < 64) {
            monster.status_ailments &= ~Status::SLEEP;
            decision.narrative = monster.name + " woke up!";
        } else {
            decision.action_type = MonsterActionType::SKIP;
            decision.narrative = monster.name + " is sleeping!";
            return decision;
        }
    }

    // 2. Morale Flee Check (Authentic NES 1987; Fiends & Chaos id >= 119 cannot flee)
    uint8_t leader_level = save_data.party.empty() ? 1 : save_data.party[0].level;
    if (!no_run && monster.enemy_id < 119 && combat_formulas::check_morale_flee(monster.morale, leader_level, monster.hp, monster.max_hp, rng)) {
        monster.alive = false;
        monster.fled = true;
        monster.hp = 0;
        decision.action_type = MonsterActionType::RUN;
        decision.narrative = monster.name + " ran away!";
        return decision;
    }

    // 3. Chaos CUR4 Emergency Recovery Trigger
    if ((monster.name.find("CHAOS") != std::string::npos || monster.name.find("Chaos") != std::string::npos || monster.enemy_id == 0x7F) && monster.hp <= 500 && !chaos_cur4_used) {
        monster.hp = 2000;
        chaos_cur4_used = true;
        decision.action_type = MonsterActionType::MAGIC;
        decision.spell_or_skill_id = 48; // CUR4
        decision.target_index = monster_idx;
        decision.chaos_cur4_triggered = true;
        decision.narrative = "Chaos casts CUR4! HP fully restored!";
        return decision;
    }

    // 4. Select Target Hero using authentic weighted probabilities
    size_t target_idx = combat_formulas::select_weighted_hero_target(save_data, rng);
    decision.target_index = target_idx;

    // 5. Enemy AI Scripts (Spells & Special Skills)
    if (monster.ai_id != 0xFF) {
        const auto& ai = loader.get_ai_script(monster.ai_id);

        // AI Magic Spell Roll (0..128) — suppressed if monster is silenced
        if (!(monster.status_ailments & Status::SILENCE)) {
            uint8_t roll_mag = rng.next_byte() % 128;
            if (roll_mag < ai.spell_chance && ai.spell_list[0] != 0xFF) {
                // Cycle sequentially through spell list
                for (int s = 0; s < 8; ++s) {
                    uint8_t slot = (monster.ai_mag_pos + s) % 8;
                    uint8_t sp_id = ai.spell_list[slot];
                    if (sp_id != 0xFF) {
                        monster.ai_mag_pos = (slot + 1) % 8;
                        const auto& sp_data = loader.get_spell(sp_id);
                        decision.action_type = MonsterActionType::MAGIC;
                        decision.spell_or_skill_id = sp_id;
                        decision.is_all_party = (sp_data.target == 0x01 || sp_data.target == 0x08);
                        return decision;
                    }
                }
            }
        }

        // AI Special Attack Skill Roll (0..128)
        uint8_t roll_atk = rng.next_byte() % 128;
        if (roll_atk < ai.skill_chance && ai.skill_list[0] != 0xFF) {
            // Cycle sequentially through special attack list
            for (int s = 0; s < 4; ++s) {
                uint8_t slot = (monster.ai_atk_pos + s) % 4;
                uint8_t skill_id = ai.skill_list[slot];
                if (skill_id != 0xFF) {
                    monster.ai_atk_pos = (slot + 1) % 4;
                    const auto& sk_data = loader.get_skill(skill_id);
                    decision.action_type = MonsterActionType::SKILL;
                    decision.spell_or_skill_id = skill_id;
                    decision.is_all_party = (sk_data.target == 0x01 || sk_data.target == 0x08);
                    return decision;
                }
            }
        }
    }

    // 6. Default: Physical Attack
    decision.action_type = MonsterActionType::ATTACK;
    return decision;
}

} // namespace ff1
