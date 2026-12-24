#include "combat_formulas.hpp"
#include "data/game_data_utils.hpp"
#include <algorithm>

namespace ff1 {
namespace combat_formulas {

uint8_t calculate_physical_hit_count(uint8_t hit_rate) {
    return static_cast<uint8_t>(std::max(1, 1 + (hit_rate / 32)));
}

PhysicalAttackResult calculate_hero_attack(
    const PartyCharacter& hero,
    uint8_t target_evade,
    uint8_t target_absorb,
    bool fast_buff,
    RNG& rng,
    bool bug_fixes_enabled,
    uint8_t weapon_category,
    uint8_t weapon_element,
    uint8_t target_category,
    uint8_t target_elem_weak
) {
    PhysicalAttackResult result;
    int num_hits = calculate_physical_hit_count(hero.stats.hit_rate);
    if (fast_buff) num_hits *= 2;

    bool is_weakness_match = false;
    if (bug_fixes_enabled) {
        if ((weapon_category & target_category) != 0 || (weapon_element & target_elem_weak) != 0) {
            is_weakness_match = true;
        }
    }

    for (int h = 0; h < num_hits; ++h) {
        int hit_chance = 168 + hero.stats.hit_rate - target_evade;
        if (hero.status_ailments & Status::BLIND) hit_chance -= 40;
        if (is_weakness_match) hit_chance += 40;

        if (rng.next_byte() <= hit_chance) {
            result.hits_landed++;
            int effective_dmg = hero.stats.damage;
            if (is_weakness_match) {
                effective_dmg += (hero.stats.damage / 2);
            }
            int base_dmg = std::max(1, effective_dmg - target_absorb);
            int hit_dmg = base_dmg + (rng.next_byte() % (base_dmg + 1));

            uint8_t crit_rate = bug_fixes_enabled ? hero.stats.crit_rate : (hero.weapons[0] == 0xFF ? 0 : hero.weapons[0]);
            if (rng.next_byte() < crit_rate) {
                hit_dmg += effective_dmg;
                result.is_crit = true;
            }
            result.total_damage += hit_dmg;
        }
    }
    result.is_miss = (result.hits_landed == 0);
    return result;
}

PhysicalAttackResult calculate_monster_attack(
    int num_hits,
    uint8_t hit_rate,
    uint8_t damage,
    uint8_t crit_rate,
    uint8_t attack_ailment,
    uint8_t target_evade,
    uint8_t target_absorb,
    RNG& rng,
    bool attacker_blind
) {
    PhysicalAttackResult result;
    for (int h = 0; h < num_hits; ++h) {
        int hit_chance = 168 + hit_rate - target_evade;
        if (attacker_blind) hit_chance -= 40;
        if (rng.next_byte() <= hit_chance) {
            result.hits_landed++;
            int base_dmg = std::max(1, damage - target_absorb);
            int hit_dmg = base_dmg + (rng.next_byte() % (base_dmg + 1));
            if (rng.next_byte() < crit_rate) {
                hit_dmg += damage;
                result.is_crit = true;
            }
            result.total_damage += hit_dmg;

            if (attack_ailment != 0 && (rng.next_byte() < 30)) {
                result.status_inflicted |= attack_ailment;
            }
        }
    }
    result.is_miss = (result.hits_landed == 0);
    return result;
}

MagicAttackResult calculate_hero_offensive_spell(
    const MagicData& spell,
    const PartyCharacter& hero,
    uint8_t target_mag_def,
    uint8_t target_category,
    uint8_t target_elem_weak,
    uint8_t target_elem_resist,
    RNG& rng,
    bool bug_fixes_enabled
) {
    MagicAttackResult res;

    // Check Undead Vulnerability for HARM (effect == 0x02)
    if (spell.effect == 0x02) { // Dia/Harm series
        if (!(target_category & Category::UNDEAD)) { // Not undead (0x08)
            res.is_ineffective = true;
            return res;
        }
    }

    int hit_chance = 148 + spell.hit_rate + (bug_fixes_enabled ? (hero.stats.intelligence / 2) : 0) - target_mag_def;
    res.is_saved = (rng.next_byte() > hit_chance);

    int dmg = spell.effectivity + (rng.next_byte() % (spell.effectivity + 1));
    if (bug_fixes_enabled) dmg += hero.stats.intelligence;

    // Element weakness amplify (1.5x)
    if (target_elem_weak & spell.element) dmg = (dmg * 3) / 2;
    if (target_elem_resist & spell.element) dmg /= 2;

    if (res.is_saved) dmg /= 2;
    res.total_damage = std::max(1, dmg);

    return res;
}

StatusSpellResult calculate_status_spell(
    const MagicData& spell,
    uint8_t spell_id,
    uint8_t target_mag_def,
    uint8_t target_elem_resist,
    uint16_t target_current_hp,
    RNG& rng,
    bool bug_fixes_enabled
) {
    (void)bug_fixes_enabled;
    StatusSpellResult res;

    // 1. HP threshold spells (<= 300 HP check)
    if (spell_id == 47) { // STUN (Paralysis <= 300 HP)
        if (target_current_hp <= 300) {
            res.is_hit = true;
            res.status_inflicted = Status::PARALYSIS;
        } else {
            res.is_ineffective = true;
        }
        return res;
    }
    if (spell_id == 55) { // BLND (Darkness <= 300 HP)
        if (target_current_hp <= 300) {
            res.is_hit = true;
            res.status_inflicted = Status::BLIND;
        } else {
            res.is_ineffective = true;
        }
        return res;
    }
    if (spell_id == 63) { // XXXX (Instant Death <= 300 HP)
        if (target_current_hp <= 300) {
            res.is_hit = true;
            res.status_inflicted = Status::DEATH;
        } else {
            res.is_ineffective = true;
        }
        return res;
    }

    // 2. Identify Status to Inflict
    uint8_t status_to_apply = 0;
    if (spell_id == 5 || spell_id == 28) {
        status_to_apply = Status::SLEEP;
    } else if (spell_id == 21 || spell_id == 61) {
        status_to_apply = Status::PARALYSIS;
    } else if (spell_id == 9) {
        status_to_apply = Status::SILENCE;
    } else if (spell_id == 13) {
        status_to_apply = Status::BLIND;
    } else if (spell_id == 30) {
        status_to_apply = Status::CONFUSE;
    } else if (spell_id == 53) {
        status_to_apply = Status::STONE;
    } else if (spell_id == 37 || spell_id == 45 || spell_id == 46 || spell_id == 62) {
        status_to_apply = Status::DEATH;
    }
    if (status_to_apply == 0 && spell.effect == 0x03) {
        status_to_apply = spell.effectivity; // Monster status skills 66..91 store exact Status::* bitmask
    }

    // 3. Roll Hit vs Target Magic Defense & Resistances
    int hit_chance = 148 + spell.hit_rate - target_mag_def;
    if (target_elem_resist & spell.element) {
        hit_chance -= 40;
    }

    if (rng.next_byte() <= hit_chance) {
        res.is_hit = true;
        res.status_inflicted = status_to_apply;
    } else {
        res.is_saved = true;
    }

    return res;
}

int calculate_healing_spell(
    const MagicData& spell,
    const PartyCharacter& hero,
    RNG& rng,
    bool bug_fixes_enabled
) {
    int heal = spell.effectivity + (rng.next_byte() % (spell.effectivity + 1));
    if (bug_fixes_enabled) heal += (hero.stats.intelligence / 2);
    return heal;
}

int calculate_monster_spell_damage(
    const MagicData& spell,
    uint8_t target_mag_def,
    uint8_t target_elem_resist,
    RNG& rng
) {
    int hit_chance = 148 + spell.hit_rate - target_mag_def;
    if (target_elem_resist & spell.element) {
        hit_chance -= 40;
    }
    bool is_saved = (rng.next_byte() > hit_chance);

    int dmg = spell.effectivity + (rng.next_byte() % (spell.effectivity + 1));
    if (target_elem_resist & spell.element) dmg /= 2;
    if (is_saved) dmg /= 2;

    return std::max(1, dmg);
}

int calculate_initiative(uint8_t agi, RNG& rng) {
    return static_cast<int>(agi) - static_cast<int>(rng.next_range(0, 50));
}

bool calculate_run_success(uint8_t luck, uint8_t level, RNG& rng) {
    uint8_t run_val = rng.next_byte();
    return luck > (run_val % (level + 15 + 1));
}

bool check_morale_flee(uint8_t morale, uint8_t leader_level, uint16_t hp, uint16_t max_hp, RNG& rng) {
    (void)hp;
    (void)max_hp;
    int leader_threat = 2 * static_cast<int>(leader_level);
    if (static_cast<int>(morale) < leader_threat) {
        return true;
    }
    int rand_val = static_cast<int>(rng.next_range(0, 50)); // [0..50] ($00..$32)
    int v = rand_val + static_cast<int>(morale) - leader_threat;
    return (v < 80); // $50 = 80 threshold
}

size_t select_weighted_hero_target(const GameSaveData& save_data, RNG& rng) {
    uint8_t roll = rng.next_byte();
    size_t target_idx = 0;
    if (roll < 128) target_idx = 0;      // 50% chance slot 0
    else if (roll < 192) target_idx = 1; // 25% chance slot 1
    else if (roll < 224) target_idx = 2; // 12.5% chance slot 2
    else target_idx = 3;                 // 12.5% chance slot 3

    // Fallback to living hero if chosen target is dead/stoned
    if (target_idx >= 4 || save_data.party[target_idx].stats.hp == 0 ||
        (save_data.party[target_idx].status_ailments & (Status::DEATH | Status::STONE))) {
        for (size_t p = 0; p < 4; ++p) {
            if (save_data.party[p].stats.hp > 0 &&
                !(save_data.party[p].status_ailments & (Status::DEATH | Status::STONE))) {
                return p;
            }
        }
    }
    return target_idx;
}

LevelUpStatGains check_and_apply_level_up(PartyCharacter& hero, RNG& rng, uint8_t hero_idx) {
    LevelUpStatGains gains;
    gains.hero_idx = hero_idx;

    uint32_t next_req = data_utils::get_exp_for_level(hero.level + 1);
    if (hero.exp >= next_req && hero.level < 50) {
        gains.leveled_up = true;
        hero.level++;
        gains.new_level = hero.level;
        gains.messages.push_back("Lev. up! " + hero.name + " L" + std::to_string(hero.level));

        // HP Gain Calculation
        uint16_t hp_boost = 0;
        if (hero.char_class == ClassType::WARRIOR || hero.char_class == ClassType::KNIGHT ||
            hero.char_class == ClassType::BLACK_BELT || hero.char_class == ClassType::MASTER) {
            hp_boost = 20 + (rng.next_byte() % 7); // 20-26 HP
        } else {
            hp_boost = 10 + (rng.next_byte() % 6); // 10-15 HP
        }
        hero.stats.max_hp += hp_boost;
        hero.stats.hp += hp_boost;
        gains.hp_gain = hp_boost;
        gains.messages.push_back("HP max +" + std::to_string(hp_boost) + "pts.");

        // Stat Growth
        if (rng.next_byte() < 180) { hero.stats.strength += 1; gains.str_gain = 1; gains.messages.push_back("Str. up"); }
        if (rng.next_byte() < 180) { hero.stats.agility += 1; gains.agi_gain = 1; gains.messages.push_back("Agi. up"); }
        if (rng.next_byte() < 180) { hero.stats.intelligence += 1; gains.int_gain = 1; gains.messages.push_back("Int. up"); }
        if (rng.next_byte() < 180) { hero.stats.vitality += 1; gains.vit_gain = 1; gains.messages.push_back("Vit. up"); }
        if (rng.next_byte() < 180) { hero.stats.luck += 1; gains.luck_gain = 1; gains.messages.push_back("Luck up"); }

        // MP Tier Growth for Mages
        if (hero.char_class == ClassType::WHITE_MAGE || hero.char_class == ClassType::WHITE_WIZARD ||
            hero.char_class == ClassType::BLACK_MAGE || hero.char_class == ClassType::BLACK_WIZARD ||
            hero.char_class == ClassType::RED_MAGE || hero.char_class == ClassType::RED_WIZARD) {
            size_t tier = (hero.level - 1) / 3;
            if (tier < 8 && hero.stats.max_mp[tier] < 9) {
                hero.stats.max_mp[tier] += 1;
                hero.stats.mp[tier] += 1;
            }
        }
    }
    return gains;
}

} // namespace combat_formulas
} // namespace ff1
