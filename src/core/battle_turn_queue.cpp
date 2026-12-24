#include "battle_turn_queue.hpp"
#include "combat_formulas.hpp"
#include <algorithm>

namespace ff1 {

void BattleTurnQueue::build_queue(
    const std::array<BattleAction, 4>& party_actions,
    const std::vector<ActiveMonster>& monsters,
    const GameSaveData& save_data,
    const DataLoader& loader,
    RNG& rng,
    SurpriseType surprise
) {
    (void)loader;
    entries_.clear();
    current_idx_ = 0;

    // Party initiative (skipped on enemy AMBUSH)
    if (surprise != SurpriseType::AMBUSH) {
        for (size_t i = 0; i < 4; ++i) {
            if (save_data.party[i].stats.hp > 0 && !(save_data.party[i].status_ailments & (Status::DEATH | Status::STONE))) {
                int init = (party_actions[i].type == ActionType::DEFEND)
                    ? 255
                    : combat_formulas::calculate_initiative(save_data.party[i].stats.agility, rng);
                entries_.push_back(TurnQueueEntry{true, i, init, party_actions[i]});
            }
        }
    }

    // Monsters initiative (skipped on party PREEMPTIVE)
    if (surprise != SurpriseType::PREEMPTIVE) {
        for (size_t m = 0; m < monsters.size(); ++m) {
            if (monsters[m].alive && !(monsters[m].status_ailments & (Status::DEATH | Status::STONE))) {
                int init = combat_formulas::calculate_initiative(monsters[m].evade, rng);
                entries_.push_back(TurnQueueEntry{false, m, init, BattleAction{ActionType::ATTACK, m, false, 0, 0}});
            }
        }
    }

    // Sort queue by initiative descending
    std::sort(entries_.begin(), entries_.end(), [](const TurnQueueEntry& a, const TurnQueueEntry& b) {
        return a.initiative > b.initiative;
    });
}

} // namespace ff1
