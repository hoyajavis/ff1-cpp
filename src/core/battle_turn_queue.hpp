#ifndef BATTLE_TURN_QUEUE_HPP
#define BATTLE_TURN_QUEUE_HPP

#include "data/game_types.hpp"
#include "state/save_system.hpp"
#include "data/data_loader.hpp"
#include "engine/rng.hpp"
#include <vector>
#include <array>
#include <cstdint>

namespace ff1 {

enum class ActionType {
    ATTACK,
    MAGIC,
    DRINK,
    ITEM,
    RUN,
    DEFEND
};

struct BattleAction {
    ActionType type = ActionType::ATTACK;
    size_t actor_index = 0;   // 0-3 for party, 4+ for monsters
    bool is_party = true;
    size_t target_index = 0;
    uint8_t spell_or_item_id = 0;
};

struct TurnQueueEntry {
    bool is_party = true;
    size_t actor_idx = 0;
    int initiative = 0;
    BattleAction action;
};

struct ActiveMonster;

class BattleTurnQueue {
public:
    BattleTurnQueue() = default;
    ~BattleTurnQueue() = default;

    void build_queue(
        const std::array<BattleAction, 4>& party_actions,
        const std::vector<ActiveMonster>& monsters,
        const GameSaveData& save_data,
        const DataLoader& loader,
        RNG& rng
    );

    void clear() {
        entries_.clear();
        current_idx_ = 0;
    }

    bool is_round_complete() const {
        return current_idx_ >= entries_.size();
    }

    const TurnQueueEntry* get_current_entry() const {
        if (current_idx_ < entries_.size()) {
            return &entries_[current_idx_];
        }
        return nullptr;
    }

    bool advance() {
        current_idx_++;
        return !is_round_complete();
    }

    size_t get_current_index() const { return current_idx_; }
    size_t size() const { return entries_.size(); }
    const std::vector<TurnQueueEntry>& get_entries() const { return entries_; }

private:
    std::vector<TurnQueueEntry> entries_;
    size_t current_idx_ = 0;
};

} // namespace ff1

#endif // BATTLE_TURN_QUEUE_HPP
