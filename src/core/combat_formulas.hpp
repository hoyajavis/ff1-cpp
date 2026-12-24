#ifndef COMBAT_FORMULAS_HPP
#define COMBAT_FORMULAS_HPP

#include "data/game_types.hpp"
#include "state/save_system.hpp"
#include "engine/rng.hpp"
#include <vector>
#include <string>
#include <cstdint>

namespace ff1 {

struct PhysicalAttackResult {
    int hits_landed = 0;
    int total_damage = 0;
    bool is_crit = false;
    bool is_miss = false;
    uint8_t status_inflicted = 0;
};

struct MagicAttackResult {
    int total_damage = 0;
    bool is_saved = false;
    bool is_ineffective = false;
};

struct StatusSpellResult {
    bool is_hit = false;
    bool is_saved = false;
    bool is_ineffective = false;
    uint8_t status_inflicted = 0;
};

struct LevelUpStatGains {
    bool leveled_up = false;
    uint8_t hero_idx = 0;
    uint8_t new_level = 1;
    uint16_t hp_gain = 0;
    uint8_t str_gain = 0;
    uint8_t agi_gain = 0;
    uint8_t int_gain = 0;
    uint8_t vit_gain = 0;
    uint8_t luck_gain = 0;
    std::vector<std::string> messages;
};

namespace combat_formulas {

uint8_t calculate_physical_hit_count(uint8_t hit_rate);

PhysicalAttackResult calculate_hero_attack(
    const PartyCharacter& hero,
    uint8_t target_evade,
    uint8_t target_absorb,
    bool fast_buff,
    RNG& rng,
    bool bug_fixes_enabled,
    uint8_t weapon_category = 0,
    uint8_t weapon_element = 0,
    uint8_t target_category = 0,
    uint8_t target_elem_weak = 0
);

PhysicalAttackResult calculate_monster_attack(
    int num_hits,
    uint8_t hit_rate,
    uint8_t damage,
    uint8_t crit_rate,
    uint8_t attack_ailment,
    uint8_t target_evade,
    uint8_t target_absorb,
    RNG& rng,
    bool attacker_blind = false
);

MagicAttackResult calculate_hero_offensive_spell(
    const MagicData& spell,
    const PartyCharacter& hero,
    uint8_t target_mag_def,
    uint8_t target_category,
    uint8_t target_elem_weak,
    uint8_t target_elem_resist,
    RNG& rng,
    bool bug_fixes_enabled
);

StatusSpellResult calculate_status_spell(
    const MagicData& spell,
    uint8_t spell_id,
    uint8_t target_mag_def,
    uint8_t target_elem_resist,
    uint16_t target_current_hp,
    RNG& rng,
    bool bug_fixes_enabled
);

int calculate_healing_spell(
    const MagicData& spell,
    const PartyCharacter& hero,
    RNG& rng,
    bool bug_fixes_enabled
);

int calculate_monster_spell_damage(
    const MagicData& spell,
    uint8_t target_mag_def,
    uint8_t target_elem_resist,
    RNG& rng
);

int calculate_initiative(uint8_t agi, RNG& rng);

bool calculate_run_success(uint8_t luck, uint8_t level, RNG& rng);

bool check_morale_flee(uint8_t morale, uint8_t leader_level, uint16_t hp, uint16_t max_hp, RNG& rng);

size_t select_weighted_hero_target(const GameSaveData& save_data, RNG& rng);

LevelUpStatGains check_and_apply_level_up(PartyCharacter& hero, RNG& rng, uint8_t hero_idx = 0);

} // namespace combat_formulas

} // namespace ff1

#endif // COMBAT_FORMULAS_HPP
