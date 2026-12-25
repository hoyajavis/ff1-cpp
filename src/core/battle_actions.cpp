#include "battle_engine.hpp"
#include "battle_ai.hpp"
#include "combat_formulas.hpp"
#include "data/game_data_utils.hpp"
#include "engine/audio_engine.hpp"
#include <algorithm>
#include <iostream>

namespace ff1 {

void BattleEngine::execute_defend(size_t actor_idx, GameSaveData& save_data, AudioEngine* audio) {
    (void)audio;
    if (actor_idx < 4) {
        party_defend_buff_[actor_idx] = true;
        log_msg(save_data.party[actor_idx].name + " defends!");
    }
}

void BattleEngine::execute_attack(size_t attacker_idx, bool attacker_is_party, size_t target_idx, GameSaveData& save_data, AudioEngine* audio) {
    if (attacker_is_party) {
        if (attacker_idx >= 4) return;
        auto& hero = save_data.party[attacker_idx];
        if (hero.stats.hp == 0 || (hero.status_ailments & (Status::DEATH | Status::STONE | Status::PARALYSIS | Status::SLEEP))) {
            return;
        }

        // Confused hero attacks a random living ally
        if (hero.status_ailments & Status::CONFUSE) {
            size_t ally_idx = combat_formulas::select_weighted_hero_target(save_data, rng_);
            auto& ally = save_data.party[ally_idx];
            const auto& abuff = party_buffs_[attacker_idx];
            const auto& dbuff = party_buffs_[ally_idx];
            PartyCharacter effective_hero = hero;
            effective_hero.stats.damage = static_cast<uint8_t>(std::clamp(static_cast<int>(hero.stats.damage) + abuff.damage, 0, 255));
            effective_hero.stats.hit_rate = static_cast<uint8_t>(std::clamp(static_cast<int>(hero.stats.hit_rate) + abuff.hit_rate, 0, 255));
            uint8_t target_evade = static_cast<uint8_t>(std::clamp(static_cast<int>(ally.stats.evade) + dbuff.evade, 0, 255));
            uint8_t target_absorb = static_cast<uint8_t>(std::clamp(static_cast<int>(ally.stats.absorb) + dbuff.absorb, 0, 255));
            PhysicalAttackResult res = combat_formulas::calculate_hero_attack(
                effective_hero, target_evade, target_absorb, party_fast_buff_[attacker_idx], rng_, is_bug_fix_enabled()
            );
            if (res.hits_landed > 0) {
                if (res.total_damage >= ally.stats.hp) {
                    ally.stats.hp = 0;
                    ally.status_ailments |= Status::DEATH;
                } else {
                    ally.stats.hp -= static_cast<uint16_t>(res.total_damage);
                }
                log_msg(hero.name + " is confused and hits " + ally.name + " for " + std::to_string(res.total_damage) + " dmg!");
            } else {
                log_msg(hero.name + " is confused and swings wildly!");
            }
            return;
        }

        // Check if target monster was already slain -> Smart Retarget or Ineffective
        bool retarget_enabled = (qol_settings_ != nullptr) ? (qol_settings_->retarget_mode == RetargetMode::SMART_RETARGET) : true;
        if (target_idx >= monsters_.size() || !monsters_[target_idx].alive) {
            if (retarget_enabled) {
                size_t living_idx = find_first_living_monster();
                if (living_idx < monsters_.size() && monsters_[living_idx].alive) {
                    target_idx = living_idx;
                } else {
                    log_msg(hero.name + " attacks... Ineffective!");
                    anim_state_.active = true;
                    anim_state_.timer = 0;
                    anim_state_.max_timer = 20;
                    anim_state_.action_type = ActionType::ATTACK;
                    anim_state_.is_party_actor = true;
                    anim_state_.actor_idx = attacker_idx;
                    anim_state_.target_idx = target_idx;
                    anim_state_.is_ineffective = true;
                    if (audio) audio->play_sfx(SoundEffect::ERROR_BUZZ);
                    return;
                }
            } else {
                log_msg(hero.name + " attacks... Ineffective!");
                anim_state_.active = true;
                anim_state_.timer = 0;
                anim_state_.max_timer = 20;
                anim_state_.action_type = ActionType::ATTACK;
                anim_state_.is_party_actor = true;
                anim_state_.actor_idx = attacker_idx;
                anim_state_.target_idx = target_idx;
                anim_state_.is_ineffective = true;
                if (audio) audio->play_sfx(SoundEffect::ERROR_BUZZ);
                return;
            }
        }

        auto& target = monsters_[target_idx];
        bool fast = (attacker_idx < 4) ? party_fast_buff_[attacker_idx] : false;

        uint8_t wep_category = 0;
        uint8_t wep_element = 0;
        if (hero.weapons[0] != 0 && hero.weapons[0] != 0xFF) {
            uint8_t wep_id = hero.weapons[0];
            if (wep_id < loader_.get_weapons().size()) {
                const auto& wdata = loader_.get_weapon(wep_id);
                wep_category = wdata.category;
                wep_element = wdata.element;
            }
        }

        const auto& hbuff = party_buffs_[attacker_idx];
        PartyCharacter effective_hero = hero;
        effective_hero.stats.damage = static_cast<uint8_t>(std::clamp(static_cast<int>(hero.stats.damage) + hbuff.damage, 0, 255));
        effective_hero.stats.hit_rate = static_cast<uint8_t>(std::clamp(static_cast<int>(hero.stats.hit_rate) + hbuff.hit_rate, 0, 255));

        PhysicalAttackResult res = combat_formulas::calculate_hero_attack(
            effective_hero,
            target.evade,
            static_cast<uint8_t>(std::clamp(static_cast<int>(target.absorb) + static_cast<int>(target.absorb_buff), 0, 255)),
            fast,
            rng_,
            is_bug_fix_enabled(),
            wep_category,
            wep_element,
            target.category,
            target.elem_weak
        );

        bool slain = false;
        if (res.hits_landed > 0) {
            if (res.total_damage >= target.hp) {
                target.hp = 0;
                target.alive = false;
                slain = true;
            } else {
                target.hp -= res.total_damage;
            }
            std::string crit_str = res.is_crit ? " Critical hit!! " : " ";
            std::string hit_word = (res.hits_landed == 1) ? " Hit)" : " Hits)";
            log_msg(hero.name + " strikes " + target.name + "!" + crit_str + std::to_string(res.total_damage) + " dmg (" + std::to_string(res.hits_landed) + hit_word);
            if (audio) audio->play_sfx(res.is_crit ? SoundEffect::CRITICAL_HIT : SoundEffect::ATTACK_HIT, get_spatial_pan(-0.5f));
        } else {
            log_msg(hero.name + " attacks " + target.name + "... Miss!");
            if (audio) audio->play_sfx(SoundEffect::PLAYER_ATTACK, get_spatial_pan(0.5f));
        }

        anim_state_.active = true;
        anim_state_.timer = 0;
        anim_state_.max_timer = 24;
        anim_state_.action_type = ActionType::ATTACK;
        anim_state_.is_party_actor = true;
        anim_state_.actor_idx = attacker_idx;
        anim_state_.target_idx = target_idx;
        anim_state_.damage = res.total_damage;
        anim_state_.hits = res.hits_landed;
        anim_state_.is_crit = res.is_crit;
        anim_state_.is_miss = res.is_miss;
        anim_state_.is_ineffective = false;
        anim_state_.target_slain = slain;
        anim_state_.screen_shake = res.is_crit ? 4 : 0;
    } else { // Monster physical attack
        if (attacker_idx >= monsters_.size() || !monsters_[attacker_idx].alive) return;
        auto& monster = monsters_[attacker_idx];
        if (monster.status_ailments & (Status::DEATH | Status::STONE)) return;

        if (monster.status_ailments & Status::PARALYSIS) {
            if (rng_.next_byte() < 64) {
                monster.status_ailments &= ~Status::PARALYSIS;
                log_msg(monster.name + " overcame paralysis!");
            } else {
                log_msg(monster.name + " is paralyzed!");
                return;
            }
        }

        if (monster.status_ailments & Status::SLEEP) {
            log_msg(monster.name + " is asleep!");
            return;
        }

        // Confused monster attacks a random living monster
        if (monster.status_ailments & Status::CONFUSE) {
            std::vector<size_t> living;
            for (size_t i = 0; i < monsters_.size(); ++i) {
                if (monsters_[i].alive) living.push_back(i);
            }
            if (!living.empty()) {
                size_t m_target_idx = living[rng_.next_byte() % living.size()];
                auto& m_target = monsters_[m_target_idx];
                int hits = monster.fast_buff ? static_cast<int>(monster.num_hits) * 2 : static_cast<int>(monster.num_hits);
                PhysicalAttackResult res = combat_formulas::calculate_monster_attack(
                    hits, monster.hit_rate, monster.damage, monster.crit_rate, monster.attack_ailment,
                    m_target.evade,
                    static_cast<uint8_t>(std::clamp(static_cast<int>(m_target.absorb) + static_cast<int>(m_target.absorb_buff), 0, 255)),
                    rng_, (monster.status_ailments & Status::BLIND) != 0
                );
                if (res.hits_landed > 0) {
                    if (res.total_damage >= m_target.hp) {
                        m_target.hp = 0;
                        m_target.alive = false;
                    } else {
                        m_target.hp -= static_cast<uint16_t>(res.total_damage);
                    }
                    log_msg(monster.name + " is confused and hits " + m_target.name + " for " + std::to_string(res.total_damage) + " dmg!");
                } else {
                    log_msg(monster.name + " is confused and misses!");
                }
            }
            return;
        }

        // Chaos CUR4 emergency recovery trigger
        if ((monster.name.find("CHAOS") != std::string::npos || monster.name.find("Chaos") != std::string::npos || monster.enemy_id == 0x7F) && monster.hp <= 500 && !chaos_cur4_used_) {
            monster.hp = 2000;
            chaos_cur4_used_ = true;
            log_msg("Chaos casts CUR4! HP fully restored!");
            if (audio) audio->play_sfx(SoundEffect::MAGIC_CAST, get_spatial_pan(-0.5f));
            return;
        }

        // Target active hero
        if (target_idx >= 4 || save_data.party[target_idx].stats.hp == 0) {
            target_idx = combat_formulas::select_weighted_hero_target(save_data, rng_);
        }

        auto& target = save_data.party[target_idx];
        if (target.stats.hp == 0) return;

        const auto& tbuff = party_buffs_[target_idx];
        int monster_hits = monster.fast_buff ? static_cast<int>(monster.num_hits) * 2 : static_cast<int>(monster.num_hits);
        uint8_t eff_evade = static_cast<uint8_t>(std::clamp(static_cast<int>(target.stats.evade) + tbuff.evade, 0, 255));
        uint8_t eff_absorb = static_cast<uint8_t>(std::clamp(static_cast<int>(target.stats.absorb) + tbuff.absorb, 0, 255));

        PhysicalAttackResult res = combat_formulas::calculate_monster_attack(
            monster_hits,
            monster.hit_rate,
            monster.damage,
            monster.crit_rate,
            monster.attack_ailment,
            eff_evade,
            eff_absorb,
            rng_,
            (monster.status_ailments & Status::BLIND) != 0
        );

        if (res.status_inflicted != 0) {
            target.status_ailments |= res.status_inflicted;
        }

        if (target_idx < 4 && party_defend_buff_[target_idx] && res.total_damage > 0) {
            res.total_damage = std::max(1, res.total_damage / 2);
        }

        bool slain = false;
        if (res.hits_landed > 0) {
            if (res.total_damage >= target.stats.hp) {
                target.stats.hp = 0;
                target.status_ailments |= Status::DEATH;
                slain = true;
            } else {
                target.stats.hp -= res.total_damage;
            }
            log_msg(monster.name + " hits " + target.name + " for " + std::to_string(res.total_damage) + " dmg!");
            if (audio) audio->play_sfx(res.is_crit ? SoundEffect::CRITICAL_HIT : SoundEffect::ENEMY_ATTACK, get_spatial_pan(0.5f));
        } else {
            log_msg(monster.name + " attacks " + target.name + "... Miss!");
            if (audio) audio->play_sfx(SoundEffect::ATTACK, get_spatial_pan(-0.5f));
        }

        anim_state_.active = true;
        anim_state_.timer = 0;
        anim_state_.max_timer = 24;
        anim_state_.action_type = ActionType::ATTACK;
        anim_state_.is_party_actor = false;
        anim_state_.actor_idx = attacker_idx;
        anim_state_.target_idx = target_idx;
        anim_state_.damage = res.total_damage;
        anim_state_.hits = res.hits_landed;
        anim_state_.is_miss = res.is_miss;
        anim_state_.is_crit = false;
        anim_state_.target_slain = slain;
        anim_state_.screen_shake = (res.total_damage > 20) ? 3 : 0;
    }
}

uint8_t BattleEngine::get_hero_elemental_resistances(const PartyCharacter& hero) const {
    uint8_t total_resist = 0;
    for (size_t i = 0; i < 4; ++i) {
        if (hero.is_armor_equipped(i)) {
            uint8_t a_id = hero.armors[i];
            if (a_id < loader_.get_armors().size()) {
                total_resist |= loader_.get_armor(a_id).element_def;
            }
        }
    }
    return total_resist;
}

uint8_t BattleEngine::get_hero_magic_defense(const PartyCharacter& hero) const {
    uint8_t base_mag_def = 15;
    if (hero.char_class == ClassType::WHITE_MAGE || hero.char_class == ClassType::WHITE_WIZARD ||
        hero.char_class == ClassType::BLACK_MAGE || hero.char_class == ClassType::BLACK_WIZARD) {
        base_mag_def = 27;
    } else if (hero.char_class == ClassType::RED_MAGE || hero.char_class == ClassType::RED_WIZARD) {
        base_mag_def = 20;
    } else if (hero.char_class == ClassType::BLACK_BELT || hero.char_class == ClassType::MASTER) {
        base_mag_def = 10;
    }
    return static_cast<uint8_t>(std::min(255, base_mag_def + (hero.level * 2)));
}

void BattleEngine::execute_item_use(size_t actor_idx, uint8_t item_id, size_t target_idx, GameSaveData& save_data, AudioEngine* audio) {
    if (actor_idx >= 4) return;
    auto& hero = save_data.party[actor_idx];
    if (hero.stats.hp == 0 || (hero.status_ailments & (Status::DEATH | Status::STONE | Status::PARALYSIS | Status::SLEEP))) return;

    // Silence Check (bank_0C.asm:7199): Silenced heroes cannot invoke magic items
    if ((hero.status_ailments & Status::SILENCE) && item_id >= 100) {
        log_msg(hero.name + " is Silenced! Cannot invoke magic.");
        return;
    }

    // 1. Standard Consumables
    if (item_id == 0) { // Heal Potion
        if (save_data.consumables.heal_potions > 0) {
            save_data.consumables.heal_potions--;
            int heal = 30;
            hero.stats.hp = std::min<uint16_t>(hero.stats.max_hp, hero.stats.hp + heal);
            log_msg(hero.name + " drank a Potion (+30 HP)!");
            if (audio) audio->play_sfx(SoundEffect::HEAL_JINGLE);
        }
        return;
    } else if (item_id == 1) { // Pure Potion
        if (save_data.consumables.pure_potions > 0) {
            save_data.consumables.pure_potions--;
            hero.status_ailments &= ~Status::POISON;
            log_msg(hero.name + " drank Pure Potion! Poison neutralized.");
            if (audio) audio->play_sfx(SoundEffect::HEAL_JINGLE);
        }
        return;
    } else if (item_id == 2) { // Soft Potion
        if (save_data.consumables.soft_potions > 0) {
            save_data.consumables.soft_potions--;
            hero.status_ailments &= ~Status::STONE;
            log_msg(hero.name + " used Soft Potion! Petrification cured.");
            if (audio) audio->play_sfx(SoundEffect::HEAL_JINGLE);
        }
        return;
    }

    // 2. Combat-Usable Equipment (Infinite Magic Item Casting)
    uint8_t cast_spell_id = 0xFF;
    std::string item_name = "";

    // Check weapons (item_id offset 100..199 or raw item_id < 100)
    uint8_t raw_weapon_id = (item_id >= 100 && item_id < 200) ? (item_id - 100) : item_id;
    uint8_t raw_armor_id = (item_id >= 200) ? (item_id - 200) : item_id;
    if (item_id < 200) {
        if (raw_weapon_id == 25) { cast_spell_id = 1;  item_name = "SUN SWORD"; }         // HARM
        else if (raw_weapon_id == 30) { cast_spell_id = 30; item_name = "WIZARD STAFF"; } // CONF
        else if (raw_weapon_id == 31) { cast_spell_id = 17; item_name = "LIGHT AXE"; }    // HRM2
        else if (raw_weapon_id == 32) { cast_spell_id = 19; item_name = "HEAL STAFF"; }   // HEAL
        else if (raw_weapon_id == 33) { cast_spell_id = 20; item_name = "MAGE STAFF"; }   // FIR2
        else if (raw_weapon_id == 34) { cast_spell_id = 3;  item_name = "DEFENSE"; }      // RUSE
        else if (raw_weapon_id == 37) { cast_spell_id = 22; item_name = "THOR HAMMER"; }  // LIT2
        else if (raw_weapon_id == 38) { cast_spell_id = 37; item_name = "BANE SWORD"; }   // BANE
    }

    // Check armors (item_id offset >= 200, or raw < 100 only if no weapon matched)
    if (item_id >= 200 || (item_id < 100 && cast_spell_id == 0xFF)) {
        if (raw_armor_id == 13) { cast_spell_id = 22; item_name = "ZEUS GAUNTLET"; }      // LIT2
        else if (raw_armor_id == 14) { cast_spell_id = 54; item_name = "POWER GAUNTLET"; } // SABR
        else if (raw_armor_id == 16) { cast_spell_id = 19; item_name = "HEAL GAUNTLET"; }  // HEAL
        else if (raw_armor_id == 32) { cast_spell_id = 19; item_name = "HEAL HELMET"; }    // HEAL
        else if (raw_armor_id == 34) { cast_spell_id = 43; item_name = "WHITE SHIRT"; }    // INV2
        else if (raw_armor_id == 35) { cast_spell_id = 31; item_name = "BLACK SHIRT"; }    // ICE2
    }

    if (cast_spell_id != 0xFF) {
        log_msg(hero.name + " invokes the " + item_name + "!");
        execute_magic(actor_idx, true, cast_spell_id, target_idx, save_data, audio, true /* free_cast */);
    } else {
        std::string name = (item_id >= 200) ? data_utils::get_armor_name(raw_armor_id)
                         : ((item_id >= 100) ? data_utils::get_weapon_name(raw_weapon_id) : "Item");
        log_msg(hero.name + " brandishes the " + name + "... Nothing happens.");
    }
}

void BattleEngine::execute_run(size_t actor_idx, GameSaveData& save_data, AudioEngine* audio) {
    if (actor_idx >= 4) return;
    if (formation_.no_run) {
        log_msg("Can't run from this encounter!");
        if (audio) audio->play_sfx(SoundEffect::ERROR_BUZZ);
        return;
    }

    uint8_t luck = save_data.party[actor_idx].stats.luck;
    uint8_t level = save_data.party[actor_idx].level;

    if (combat_formulas::calculate_run_success(luck, level, rng_)) {
        escaped_ = true;
        battle_over_ = true;
        state_ = BattleState::COMPLETE;
        log_msg("Close call..... Party fled!");
        if (audio) audio->play_sfx(SoundEffect::FLEE);
    } else {
        log_msg(save_data.party[actor_idx].name + " tried to flee... Can't run!");
        if (audio) audio->play_sfx(SoundEffect::ERROR_BUZZ);
    }
}


} // namespace ff1
