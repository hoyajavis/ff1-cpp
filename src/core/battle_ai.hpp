#ifndef BATTLE_AI_HPP
#define BATTLE_AI_HPP

#include "data/game_types.hpp"
#include "state/save_system.hpp"
#include "data/data_loader.hpp"
#include "engine/rng.hpp"
#include <string>
#include <cstdint>

namespace ff1 {

struct ActiveMonster;

enum class MonsterActionType {
    ATTACK,
    MAGIC,
    SKILL,
    RUN,
    SKIP
};

struct MonsterTurnDecision {
    MonsterActionType action_type = MonsterActionType::ATTACK;
    uint8_t spell_or_skill_id = 0;
    size_t target_index = 0;
    bool is_all_party = false;
    bool chaos_cur4_triggered = false;
    std::string narrative;
};

class BattleAI {
public:
    static MonsterTurnDecision decide_action(
        ActiveMonster& monster,
        size_t monster_idx,
        const GameSaveData& save_data,
        const DataLoader& loader,
        RNG& rng,
        bool& chaos_cur4_used,
        bool no_run = false
    );
};

} // namespace ff1

#endif // BATTLE_AI_HPP
