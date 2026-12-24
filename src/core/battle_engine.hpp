#ifndef BATTLE_ENGINE_HPP
#define BATTLE_ENGINE_HPP

#include "data/game_types.hpp"
#include "data/input_types.hpp"
#include "data/data_loader.hpp"
#include "engine/rng.hpp"
#include "state/save_system.hpp"
#include "combat_formulas.hpp"
#include "battle_turn_queue.hpp"
#include "engine/qol_settings.hpp"
#include <vector>
#include <string>
#include <array>
#include <cstdint>

namespace ff1 {

class AudioEngine;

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

class BattleEngine {
public:
    BattleEngine(const DataLoader& loader, RNG& rng, bool enable_bug_fixes = true);
    BattleEngine(const DataLoader& loader, RNG& rng, const QoLSettings* qol);
    ~BattleEngine() = default;

    BattleEngine(const BattleEngine&) = delete;
    BattleEngine& operator=(const BattleEngine&) = delete;
    BattleEngine(BattleEngine&&) = delete;
    BattleEngine& operator=(BattleEngine&&) = delete;

    void start_battle(GameSaveData& save_data, uint8_t formation_id, uint8_t last_ow_tile = 0x3D, MapType map_type = MapType::OVERWORLD);

    // Interactive Turn Input Dispatcher
    void handle_battle_input(InputKey key, GameSaveData& save_data, AudioEngine& audio);
    bool step_combat_turn(GameSaveData& save_data, AudioEngine& audio);
    bool update_animation(GameSaveData& save_data, AudioEngine& audio);

    // Authentic Target & Morale Helper Functions
    size_t select_random_player_target(const GameSaveData& save_data);
    bool check_enemy_morale_flee(size_t monster_idx, const GameSaveData& save_data);

    // State Accessors
    BattleState get_state() const { return state_; }
    void set_state(BattleState st) { state_ = st; }
    SurpriseType get_surprise() const { return surprise_; }
    uint8_t get_backdrop_id() const { return backdrop_id_; }
    uint8_t get_active_hero() const { return active_hero_; }
    uint8_t get_command_cursor() const { return command_cursor_; }
    uint8_t get_target_cursor() const { return target_cursor_; }
    uint8_t get_magic_tier_cursor() const { return magic_tier_cursor_; }
    uint8_t get_magic_slot_cursor() const { return magic_slot_cursor_; }
    uint8_t get_item_cursor() const { return item_cursor_; }

    std::vector<BattleItemEntry> get_available_battle_items(size_t hero_idx, const GameSaveData& save_data) const;
    bool is_targeting_party() const { return targeting_party_; }

    const BattleAnimationState& get_animation_state() const { return anim_state_; }
    HeroPose get_hero_pose(size_t hero_idx, const GameSaveData& save_data) const;
    const LevelUpStatGains& get_current_level_up() const { return current_level_up_; }
    uint32_t get_reward_exp() const { return reward_exp_; }
    uint32_t get_reward_gp() const { return reward_gp_; }
    const std::string& get_current_narrative() const { return current_narrative_; }

    const std::vector<std::string>& get_log() const { return log_; }
    void clear_log() { log_.clear(); }

    bool is_battle_over() const { return battle_over_; }
    bool is_victory() const { return victory_; }
    bool is_escaped() const { return escaped_; }

    const std::vector<ActiveMonster>& get_monsters() const { return monsters_; }
    std::vector<ActiveMonster>& get_monsters_mut() { return monsters_; }
    const BattleFormation& get_formation() const { return formation_; }

    const HeroBattleBuffs& get_hero_buffs(size_t hero_idx) const {
        static const HeroBattleBuffs kEmpty{};
        return (hero_idx < 4) ? party_buffs_[hero_idx] : kEmpty;
    }

    static bool is_hero_conscious(const PartyCharacter& c) {
        return c.stats.hp > 0 && !(c.status_ailments & (Status::DEATH | Status::STONE));
    }

    // Legacy full-round process for automated tests
    void process_turn(const std::array<BattleAction, 4>& party_actions, GameSaveData& save_data);

    // Level-Up Stat Calculation
    static LevelUpStatGains check_and_apply_level_up(PartyCharacter& hero, RNG& rng, uint8_t hero_idx = 0) {
        return combat_formulas::check_and_apply_level_up(hero, rng, hero_idx);
    }

    // QoL Auto-Battle Repeat & Retargeting Helpers
    bool repeat_last_round_actions(GameSaveData& save_data);
    size_t find_first_living_monster() const;
    bool has_last_round_actions() const { return has_last_round_actions_; }

    void set_qol_settings(const QoLSettings* qol) { qol_settings_ = qol; }
    const QoLSettings* get_qol_settings() const { return qol_settings_; }

    bool is_bug_fix_enabled() const {
        if (qol_settings_) return qol_settings_->fix_nes_spell_bugs;
        return bug_fixes_enabled_;
    }

    float get_spatial_pan(float pan) const {
        if (qol_settings_ && !qol_settings_->enable_spatial_stereo_audio) {
            return 0.0f;
        }
        return pan;
    }

private:
    const DataLoader& loader_;
    RNG& rng_;
    bool bug_fixes_enabled_ = true;
    const QoLSettings* qol_settings_ = nullptr;

    BattleState state_ = BattleState::HERO_COMMAND_SELECT;
    SurpriseType surprise_ = SurpriseType::NORMAL;

    std::vector<ActiveMonster> monsters_;
    BattleFormation formation_;
    std::vector<std::string> log_;
    std::string current_narrative_;

    bool battle_over_ = false;
    bool victory_ = false;
    bool escaped_ = false;
    uint8_t backdrop_id_ = 15;

    // Interactive input cursors
    uint8_t active_hero_ = 0;
    uint8_t command_cursor_ = 0;    // 0: FIGHT, 1: MAGIC, 2: DRINK, 3: ITEM, 4: RUN
    uint8_t target_cursor_ = 0;     // 0..monsters.size()-1
    uint8_t magic_tier_cursor_ = 0; // 0..7
    uint8_t magic_slot_cursor_ = 0; // 0..2
    uint8_t item_cursor_ = 0;       // 0..3

    std::array<BattleAction, 4> planned_party_actions_;
    std::array<BattleAction, 4> last_round_actions_{};
    bool has_last_round_actions_ = false;
    ActionType pending_action_type_ = ActionType::ATTACK;
    uint8_t pending_spell_id_ = 0;
    bool targeting_party_ = false;

    std::vector<TurnQueueEntry> turn_queue_;
    size_t current_queue_idx_ = 0;
    bool chaos_cur4_used_ = false;
    std::array<bool, 4> party_fast_buff_ = {false, false, false, false};
    std::array<bool, 4> party_defend_buff_ = {false, false, false, false};
    std::array<HeroBattleBuffs, 4> party_buffs_{};
    BattleAnimationState anim_state_;

    // Victory & Rewards
    uint32_t reward_exp_ = 0;
    uint32_t reward_gp_ = 0;
    std::vector<LevelUpStatGains> pending_level_ups_;
    LevelUpStatGains current_level_up_;

    void log_msg(const std::string& msg) {
        log_.push_back(msg);
        current_narrative_ = msg;
    }

    void build_initiative_queue(GameSaveData& save_data);
    void execute_queue_entry(const TurnQueueEntry& entry, GameSaveData& save_data, AudioEngine* audio = nullptr);

public:
    void execute_attack(size_t attacker_idx, bool attacker_is_party, size_t target_idx, GameSaveData& save_data, AudioEngine* audio = nullptr);
    void execute_magic(size_t caster_idx, bool caster_is_party, uint8_t spell_id, size_t target_idx, GameSaveData& save_data, AudioEngine* audio = nullptr, bool free_cast = false);
    void execute_monster_skill(size_t monster_idx, uint8_t raw_skill_id, size_t target_idx, GameSaveData& save_data, AudioEngine* audio = nullptr);
    void execute_item_use(size_t actor_idx, uint8_t item_id, size_t target_idx, GameSaveData& save_data, AudioEngine* audio = nullptr);
    void execute_run(size_t actor_idx, GameSaveData& save_data, AudioEngine* audio = nullptr);
    void execute_defend(size_t actor_idx, GameSaveData& save_data, AudioEngine* audio = nullptr);

    uint8_t get_hero_elemental_resistances(const PartyCharacter& hero) const;
    uint8_t get_hero_magic_defense(const PartyCharacter& hero) const;

private:
    void process_enemy_ai_turn(size_t monster_idx, GameSaveData& save_data, AudioEngine* audio = nullptr);
    void check_battle_end(GameSaveData& save_data, AudioEngine* audio = nullptr);
    void distribute_rewards(GameSaveData& save_data);
    void prepare_level_ups(GameSaveData& save_data);
};

} // namespace ff1

#endif // BATTLE_ENGINE_HPP
