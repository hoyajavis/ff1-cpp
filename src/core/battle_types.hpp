#ifndef BATTLE_TYPES_HPP
#define BATTLE_TYPES_HPP

#include <cstdint>
#include <string>
#include <vector>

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

enum class BattleState {
    SURPRISE_CHECK,
    HERO_COMMAND_SELECT,
    TARGET_SELECT,
    SUBMENU_MAGIC,
    SUBMENU_ITEM,
    ROUND_EXECUTION,
    ACTION_ANIMATION,
    VICTORY_SUMMARY,
    LEVEL_UP,
    GAME_OVER,
    COMPLETE
};

enum class SurpriseType {
    NORMAL,
    PREEMPTIVE,
    AMBUSH
};

enum class HeroPose {
    STANDING,
    STEP_FORWARD,
    ATTACK_SWING,
    CAST_SPELL,
    CROUCH,
    DEAD
};

struct ActiveMonster {
    uint8_t enemy_id = 0;
    std::string name;
    uint16_t hp = 0;
    uint16_t max_hp = 0;
    uint8_t evade = 0;
    uint8_t absorb = 0;
    uint8_t num_hits = 1;
    uint8_t hit_rate = 0;
    uint8_t damage = 0;
    uint8_t crit_rate = 0;
    uint8_t mag_def = 0;
    uint8_t morale = 0;
    uint8_t ai_id = 0;
    uint8_t category = 0;
    uint8_t elem_weak = 0;
    uint8_t elem_resist = 0;
    uint8_t attack_ailment = 0;
    uint8_t status_ailments = 0;
    bool alive = true;
    bool fled = false;
    bool fast_buff = false;
    uint8_t absorb_buff = 0;
    uint8_t evade_buff = 0;
    uint8_t damage_buff = 0;
    uint8_t hit_buff = 0;
    uint8_t slot_index = 0;
    uint8_t graphic_index = 0;
    uint8_t palette_index = 0;
    uint8_t size_type = 0; // 0=Small (4x4), 1=Large (6x6), 2=Fiend (8x8), 3=Chaos (14x12)
    int screen_x = 0;
    int screen_y = 0;
    uint8_t ai_mag_pos = 0;
    uint8_t ai_atk_pos = 0;
};

struct AnimTargetResult {
    bool is_party = false;
    size_t idx = 0;
    int damage = 0;
    bool is_heal = false;
    bool is_miss = false;
    bool is_ineffective = false;
    bool slain = false;
};

struct BattleAnimationState {
    bool active = false;
    int timer = 0;              // Current animation tick
    int max_timer = 24;         // Total ticks per action animation
    ActionType action_type = ActionType::ATTACK;
    bool is_party_actor = true;
    size_t actor_idx = 0;
    size_t target_idx = 0;
    int damage = 0;
    int hits = 1;
    bool is_crit = false;
    bool is_miss = false;
    bool is_ineffective = false;
    bool target_slain = false;
    uint8_t spell_id = 0;
    int screen_shake = 0;       // Horizontal pixel shake offset
    bool defender_flash = false;// Defender sprite flashing
    bool screen_flash = false;  // Magic screen flash active
    uint8_t flash_color = 0x30; // NES color for screen flash
    std::vector<AnimTargetResult> target_hits;
};

struct BattleItemEntry {
    uint8_t item_id = 0; // 0=Heal, 1=Pure, 2=Soft, 100+w=Weapon, 200+a=Armor
    std::string name;
    std::string count_str;
    uint8_t cast_spell_id = 0xFF;
};

struct HeroBattleBuffs {
    int absorb = 0;
    int evade = 0;
    int damage = 0;
    int hit_rate = 0;
    uint8_t elem_resist = 0;
};

} // namespace ff1

#endif // BATTLE_TYPES_HPP
