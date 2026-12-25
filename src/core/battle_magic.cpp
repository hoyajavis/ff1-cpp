#include "battle_engine.hpp"
#include "battle_ai.hpp"
#include "combat_formulas.hpp"
#include "data/game_data_utils.hpp"
#include "engine/audio_engine.hpp"
#include <algorithm>
#include <iostream>

namespace ff1 {

void BattleEngine::execute_magic(size_t caster_idx, bool caster_is_party, uint8_t spell_id, size_t target_idx, GameSaveData& save_data, AudioEngine* audio, bool free_cast) {
    if (spell_id >= 64) return;
    const auto& spell = loader_.get_spell(spell_id);

    auto init_magic_anim = [&]() {
        anim_state_ = BattleAnimationState{};
        anim_state_.active = true;
        anim_state_.timer = 0;
        anim_state_.max_timer = 30;
        anim_state_.action_type = ActionType::MAGIC;
        anim_state_.is_party_actor = caster_is_party;
        anim_state_.actor_idx = caster_idx;
        anim_state_.target_idx = target_idx;
        anim_state_.spell_id = spell_id;
        anim_state_.flash_color = spell.palette;
    };

    if (caster_is_party) {
        if (caster_idx >= 4) return;
        auto& hero = save_data.party[caster_idx];
        if (hero.stats.hp == 0 || (hero.status_ailments & (Status::DEATH | Status::STONE | Status::PARALYSIS | Status::SLEEP))) {
            return;
        }
        if (hero.status_ailments & Status::SILENCE) {
            log_msg(hero.name + " is muted and cannot cast spells!");
            return;
        }

        // Deduct Tier MP (unless it is an item-free cast)
        if (!free_cast) {
            uint8_t tier = spell_id / 8;
            if (tier >= 8 || hero.stats.mp[tier] == 0) {
                log_msg(hero.name + " lacks MP to cast " + data_utils::get_spell_name(spell_id) + "!");
                return;
            }
            hero.stats.mp[tier] -= 1;
        }

        init_magic_anim();

        // Play Magic Cast SFX
        if (audio) audio->play_sfx(SoundEffect::SPELL_CAST, get_spatial_pan(0.5f));

        // 1. Full HP Recovery & Status Restoration (CUR4, LIFE, LIF2, PURE, AMUT, LAMP, SOFT)
        if (spell_id == 48) { // CUR4 (Tier 7 White Magic)
            target_idx = std::min<size_t>(target_idx, 3);
            auto& t = save_data.party[target_idx];
            if (t.stats.hp > 0 && !(t.status_ailments & (Status::DEATH | Status::STONE))) {
                t.stats.hp = t.stats.max_hp;
                t.status_ailments = 0;
                log_msg(hero.name + " casts CUR4! " + t.name + " fully restored!");
            }
            return;
        } else if (spell_id == 33 || spell_id == 56) { // LIFE (Tier 5) / LIF2 (Tier 8)
            target_idx = std::min<size_t>(target_idx, 3);
            auto& t = save_data.party[target_idx];
            if (t.stats.hp == 0 || (t.status_ailments & Status::DEATH)) {
                t.stats.hp = (spell_id == 56) ? t.stats.max_hp : 1;
                t.status_ailments &= ~Status::DEATH;
                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "! " + t.name + " revived!");
            } else {
                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "... Ineffective!");
            }
            return;
        } else if (spell_id == 24) { // PURE (Cure Poison)
            target_idx = std::min<size_t>(target_idx, 3);
            save_data.party[target_idx].status_ailments &= ~Status::POISON;
            log_msg(hero.name + " casts PURE! Poison cured on " + save_data.party[target_idx].name + ".");
            return;
        } else if (spell_id == 27) { // AMUT (Cure Silence)
            target_idx = std::min<size_t>(target_idx, 3);
            save_data.party[target_idx].status_ailments &= ~Status::SILENCE;
            log_msg(hero.name + " casts AMUT! Voice restored to " + save_data.party[target_idx].name + ".");
            return;
        } else if (spell_id == 8) { // LAMP (Cure Darkness)
            target_idx = std::min<size_t>(target_idx, 3);
            save_data.party[target_idx].status_ailments &= ~Status::BLIND;
            log_msg(hero.name + " casts LAMP! Sight restored to " + save_data.party[target_idx].name + ".");
            return;
        } else if (spell_id == 40) { // SOFT (Cure Stone)
            target_idx = std::min<size_t>(target_idx, 3);
            save_data.party[target_idx].status_ailments &= ~Status::STONE;
            log_msg(hero.name + " casts SOFT! " + save_data.party[target_idx].name + " restored from stone.");
            return;
        }

        // 2. Standard HP Healing (CURE, CUR2, CUR3, HEAL, HEL2, HEL3)
        if (spell.effect == 0x07 || spell_id == 0 || spell_id == 16 || spell_id == 19 || spell_id == 32 || spell_id == 35 || spell_id == 51) {
            int heal = combat_formulas::calculate_healing_spell(spell, hero, rng_, is_bug_fix_enabled());

            if (spell.target == 0x08 || spell_id == 19 || spell_id == 35 || spell_id == 51) { // All Party
                for (size_t p = 0; p < 4; ++p) {
                    auto& member = save_data.party[p];
                    if (member.stats.hp > 0 && !(member.status_ailments & (Status::DEATH | Status::STONE))) {
                        member.stats.hp = std::min<uint16_t>(member.stats.max_hp, member.stats.hp + heal);
                        anim_state_.target_hits.push_back(AnimTargetResult{true, p, heal, true, false, false, false});
                    }
                }
                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "! Party recovered " + std::to_string(heal) + " HP!");
            } else { // Single Hero
                target_idx = std::min<size_t>(target_idx, 3);
                anim_state_.target_idx = target_idx;
                if (save_data.party[target_idx].stats.hp > 0 && !(save_data.party[target_idx].status_ailments & (Status::DEATH | Status::STONE))) {
                    auto& t = save_data.party[target_idx];
                    t.stats.hp = std::min<uint16_t>(t.stats.max_hp, t.stats.hp + heal);
                    anim_state_.target_hits.push_back(AnimTargetResult{true, target_idx, heal, true, false, false, false});
                    log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "! " + t.name + " recovered " + std::to_string(heal) + " HP!");
                }
            }
            return;
        }

        // 3. Buffs & Enhancements (FAST, Elemental Shields, FOG/FOG2, RUSE/INVS/INV2, TMPR, SABR, LOCK/LOK2)
        if (spell.effect == 0x0C || spell_id == 29) { // FAST
            target_idx = std::min<size_t>(target_idx, 3);
            party_fast_buff_[target_idx] = true;
            log_msg(hero.name + " casts FAST! " + save_data.party[target_idx].name + "'s strikes doubled!");
            return;
        } else if (spell.effect == 0x0A || spell_id == 10 || spell_id == 18 || spell_id == 26 || spell_id == 50 || spell_id == 58) { // ALIT, AFIR, AICE, ARUB, WALL
            uint8_t res_mask = spell.effectivity;
            if (res_mask == 0) {
                if (spell_id == 10) res_mask = 0x40;
                else if (spell_id == 18) res_mask = 0x10;
                else if (spell_id == 26) res_mask = 0x20;
                else if (spell_id == 50) res_mask = 0x89;
                else if (spell_id == 58) res_mask = 0xFF;
            }
            if (spell.target == 0x08 || spell_id != 58) {
                for (size_t i = 0; i < 4; ++i) {
                    if (is_hero_conscious(save_data.party[i])) party_buffs_[i].elem_resist |= res_mask;
                }
                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "! Party resistance raised!");
            } else {
                target_idx = std::min<size_t>(target_idx, 3);
                party_buffs_[target_idx].elem_resist |= res_mask;
                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "! " + save_data.party[target_idx].name + " shielded!");
            }
            return;
        } else if (spell_id == 2 || spell_id == 42) { // FOG (+8 Absorb) / FOG2 (+12 Absorb)
            int bonus = (spell_id == 42) ? 12 : 8;
            if (spell_id == 42) {
                for (size_t i = 0; i < 4; ++i) {
                    if (is_hero_conscious(save_data.party[i])) party_buffs_[i].absorb += bonus;
                }
                log_msg(hero.name + " casts FOG2! Party Absorb increased (+12).");
            } else {
                party_buffs_[caster_idx].absorb += bonus;
                log_msg(hero.name + " casts FOG! Absorb increased (+8).");
            }
            return;
        } else if (spell_id == 3 || spell_id == 11 || spell_id == 43) { // RUSE (+80) / INVS (+40) / INV2 (+40 Party)
            if (spell_id == 43) {
                for (size_t i = 0; i < 4; ++i) {
                    if (is_hero_conscious(save_data.party[i])) party_buffs_[i].evade += 40;
                }
                log_msg(hero.name + " casts INV2! Party Evade boosted (+40).");
            } else if (spell_id == 11) {
                target_idx = std::min<size_t>(target_idx, 3);
                party_buffs_[target_idx].evade += 40;
                log_msg(hero.name + " casts INVS! " + save_data.party[target_idx].name + "'s Evade boosted (+40).");
            } else {
                party_buffs_[caster_idx].evade += 80;
                log_msg(hero.name + " casts RUSE! Evade sharply boosted (+80).");
            }
            return;
        } else if (spell_id == 14) { // TMPR
            if (is_bug_fix_enabled()) {
                target_idx = std::min<size_t>(target_idx, 3);
                party_buffs_[target_idx].damage += 14;
                log_msg(hero.name + " casts TMPR! " + save_data.party[target_idx].name + "'s attack power boosted (+14)!");
            } else {
                log_msg(hero.name + " casts TMPR!");
            }
            return;
        } else if (spell_id == 54) { // SABR
            if (is_bug_fix_enabled()) {
                party_buffs_[caster_idx].damage += 16;
                party_buffs_[caster_idx].hit_rate += 40;
                log_msg(hero.name + " casts SABR! Attack (+16) and Accuracy (+40) boosted!");
            } else {
                log_msg(hero.name + " casts SABR!");
            }
            return;
        } else if (spell_id == 6) { // LOCK
            if (target_idx < monsters_.size() && monsters_[target_idx].alive) {
                if (is_bug_fix_enabled()) {
                    monsters_[target_idx].evade = (monsters_[target_idx].evade > 20) ? (monsters_[target_idx].evade - 20) : 0;
                    log_msg(hero.name + " casts LOCK! " + monsters_[target_idx].name + "'s evade reduced (-20)!");
                } else {
                    party_buffs_[caster_idx].hit_rate -= 20;
                    log_msg(hero.name + " casts LOCK!");
                }
            } else {
                log_msg(hero.name + " casts LOCK... Ineffective!");
            }
            return;
        } else if (spell_id == 23) { // LOK2
            if (is_bug_fix_enabled()) {
                for (auto& m : monsters_) {
                    if (m.alive) m.evade = (m.evade > 20) ? (m.evade - 20) : 0;
                }
                log_msg(hero.name + " casts LOK2! All enemies' evade reduced (-20)!");
            } else {
                party_buffs_[caster_idx].hit_rate -= 20;
                log_msg(hero.name + " casts LOK2!");
            }
            return;
        }

        // 4. Status Ailments, Instant Death, Debuffs (SLEP, SLOW, SLP2, HOLD, STOP, MUTE, DARK, CONF, BRAK, RUB, BANE, QAKE, ZAP, STUN, BLND, XXXX, FEAR, XFER)
        bool is_status_spell = (spell_id == 5 || spell_id == 9 || spell_id == 13 || spell_id == 15 || spell_id == 21 || spell_id == 25 || spell_id == 28 ||
                                spell_id == 30 || spell_id == 37 || spell_id == 39 || spell_id == 45 || spell_id == 46 || spell_id == 47 ||
                                spell_id == 53 || spell_id == 55 || spell_id == 59 || spell_id == 61 || spell_id == 62 || spell_id == 63);

        if (is_status_spell) {
            bool all_targets = (spell.target == 0x01 || spell.target == 0x08 || spell_id == 5 || spell_id == 9 || spell_id == 13 || spell_id == 15 || spell_id == 25 ||
                                spell_id == 30 || spell_id == 37 || spell_id == 46 || spell_id == 61 || spell_id == 62);

            if (all_targets) {
                int affected_count = 0;
                for (size_t m_idx = 0; m_idx < monsters_.size(); ++m_idx) {
                    auto& m = monsters_[m_idx];
                    if (!m.alive) continue;
                    bool slain = false;
                    bool hit = false;
                    if (spell_id == 25) { // FEAR (reduce morale)
                        m.morale = (m.morale > 40) ? (m.morale - 40) : 0;
                        affected_count++;
                        hit = true;
                    } else if (spell_id == 15) { // SLOW (halve hit count)
                        m.num_hits = std::max<uint8_t>(1, m.num_hits / 2);
                        affected_count++;
                        hit = true;
                    } else {
                        auto sres = combat_formulas::calculate_status_spell(spell, spell_id, m.mag_def, m.elem_resist, m.hp, rng_, is_bug_fix_enabled());
                        if (sres.is_hit) {
                            if (sres.status_inflicted == Status::DEATH) {
                                m.hp = 0;
                                m.alive = false;
                                slain = true;
                            } else if (sres.status_inflicted == Status::STONE) {
                                m.alive = false;
                                slain = true;
                            } else {
                                m.status_ailments |= sres.status_inflicted;
                            }
                            affected_count++;
                            hit = true;
                        }
                    }
                    anim_state_.target_slain |= slain;
                    anim_state_.target_hits.push_back(AnimTargetResult{false, m_idx, 0, false, !hit, false, slain});
                }
                anim_state_.screen_flash = (affected_count > 0);
                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "! (" + std::to_string(affected_count) + " foes affected)");
            } else { // Single target status spell
                bool retarget_enabled = (qol_settings_ != nullptr) ? (qol_settings_->retarget_mode == RetargetMode::SMART_RETARGET) : true;
                if (target_idx >= monsters_.size() || !monsters_[target_idx].alive) {
                    if (retarget_enabled) {
                        size_t living_idx = find_first_living_monster();
                        if (living_idx < monsters_.size() && monsters_[living_idx].alive) {
                            target_idx = living_idx;
                        }
                    }
                }
                anim_state_.target_idx = target_idx;

                if (target_idx < monsters_.size() && monsters_[target_idx].alive) {
                    auto& m = monsters_[target_idx];
                    bool slain = false;
                    bool hit = false;
                    if (spell_id == 59) { // XFER (Strip resistances)
                        m.elem_resist = 0;
                        hit = true;
                        log_msg(hero.name + " casts XFER! " + m.name + "'s elemental barriers stripped!");
                    } else if (spell_id == 39) { // SLO2
                        m.num_hits = 1;
                        hit = true;
                        log_msg(hero.name + " casts SLO2! " + m.name + " slowed!");
                    } else {
                        auto sres = combat_formulas::calculate_status_spell(spell, spell_id, m.mag_def, m.elem_resist, m.hp, rng_, is_bug_fix_enabled());
                        if (sres.is_hit) {
                            hit = true;
                            if (sres.status_inflicted == Status::DEATH) {
                                m.hp = 0;
                                m.alive = false;
                                slain = true;
                                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "! " + m.name + " slain!");
                            } else if (sres.status_inflicted == Status::STONE) {
                                m.alive = false;
                                slain = true;
                                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "! " + m.name + " turned to stone!");
                            } else {
                                m.status_ailments |= sres.status_inflicted;
                                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + " on " + m.name + "!");
                            }
                        } else {
                            log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "... Ineffective!");
                        }
                    }
                    anim_state_.target_slain = slain;
                    anim_state_.is_ineffective = !hit;
                    anim_state_.target_hits.push_back(AnimTargetResult{false, target_idx, 0, false, false, !hit, slain});
                } else {
                    anim_state_.is_ineffective = true;
                    log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "... Ineffective!");
                }
            }
            return;
        }

        // 5. Offensive Damage Spells (Single & Multi-Target AoE)
        bool is_aoe_damage = (spell.target == 0x01 || spell.target == 0x08 || spell_id == 1 || spell_id == 17 || spell_id == 20 ||
                              spell_id == 22 || spell_id == 31 || spell_id == 34 || spell_id == 36 || spell_id == 44 || spell_id == 49 ||
                              spell_id == 52 || spell_id == 57 || spell_id == 60);

        if (is_aoe_damage) {
            int total_inflicted = 0;
            int foes_hit = 0;
            anim_state_.screen_flash = true;
            for (size_t m_idx = 0; m_idx < monsters_.size(); ++m_idx) {
                auto& m = monsters_[m_idx];
                if (!m.alive) continue;
                MagicAttackResult res = combat_formulas::calculate_hero_offensive_spell(
                    spell, hero, m.mag_def, m.category, m.elem_weak, m.elem_resist, rng_, is_bug_fix_enabled()
                );
                if (res.is_ineffective) {
                    anim_state_.target_hits.push_back(AnimTargetResult{false, m_idx, 0, false, false, true, false});
                    continue;
                }

                bool slain = false;
                if (res.total_damage >= m.hp) {
                    m.hp = 0;
                    m.alive = false;
                    slain = true;
                } else {
                    m.hp -= res.total_damage;
                }
                total_inflicted += res.total_damage;
                foes_hit++;
                anim_state_.target_slain |= slain;
                anim_state_.target_hits.push_back(AnimTargetResult{false, m_idx, res.total_damage, false, false, false, slain});
            }
            anim_state_.damage = total_inflicted;
            anim_state_.is_ineffective = (foes_hit == 0);
            if (foes_hit > 0) {
                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "! (" + std::to_string(total_inflicted) + " dmg across " + std::to_string(foes_hit) + " foes)");
            } else {
                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "... Ineffective!");
            }
        } else { // Single Target Damage Spell (FIRE, LIT, ICE, etc.)
            bool retarget_enabled = (qol_settings_ != nullptr) ? (qol_settings_->retarget_mode == RetargetMode::SMART_RETARGET) : true;
            if (target_idx >= monsters_.size() || !monsters_[target_idx].alive) {
                if (retarget_enabled) {
                    size_t living_idx = find_first_living_monster();
                    if (living_idx < monsters_.size() && monsters_[living_idx].alive) {
                        target_idx = living_idx;
                    }
                }
            }
            anim_state_.target_idx = target_idx;

            if (target_idx < monsters_.size() && monsters_[target_idx].alive) {
                auto& target = monsters_[target_idx];
                MagicAttackResult res = combat_formulas::calculate_hero_offensive_spell(
                    spell, hero, target.mag_def, target.category, target.elem_weak, target.elem_resist, rng_, is_bug_fix_enabled()
                );

                if (res.is_ineffective) {
                    anim_state_.is_ineffective = true;
                    anim_state_.target_hits.push_back(AnimTargetResult{false, target_idx, 0, false, false, true, false});
                    log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "... Ineffective!");
                    return;
                }

                bool slain = false;
                if (res.total_damage >= target.hp) {
                    target.hp = 0;
                    target.alive = false;
                    slain = true;
                } else {
                    target.hp -= res.total_damage;
                }
                anim_state_.screen_flash = true;
                anim_state_.damage = res.total_damage;
                anim_state_.target_slain = slain;
                anim_state_.target_hits.push_back(AnimTargetResult{false, target_idx, res.total_damage, false, false, false, slain});
                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + " on " + target.name + " for " + std::to_string(res.total_damage) + " dmg!");
            } else {
                anim_state_.is_ineffective = true;
                log_msg(hero.name + " casts " + data_utils::get_spell_name(spell_id) + "... Ineffective!");
            }
        }
    } else { // Monster casting spell
        if (caster_idx >= monsters_.size() || !monsters_[caster_idx].alive) return;
        auto& monster = monsters_[caster_idx];
        if (monster.status_ailments & Status::SILENCE) {
            log_msg(monster.name + " is muted and cannot cast spells!");
            return;
        }
        init_magic_anim();

        // 1. Monster Healing & Full Restore (CUR4, CURE, CUR2, CUR3, HEAL, HEL2, HEL3)
        if (spell_id == 48) { // CUR4 (Chaos full heal)
            monster.hp = monster.max_hp;
            monster.status_ailments = 0;
            log_msg(monster.name + " casts CUR4! Restored all HP!");
            return;
        } else if (spell.effect == 0x07 || spell_id == 0 || spell_id == 16 || spell_id == 19 || spell_id == 32 || spell_id == 35 || spell_id == 51) {
            int heal = spell.effectivity + (rng_.next_byte() % (spell.effectivity + 1));
            if (spell.target == 0x08 || spell_id == 19 || spell_id == 35 || spell_id == 51) { // Heal All Monster Allies
                for (auto& m : monsters_) {
                    if (m.alive) m.hp = std::min(m.max_hp, static_cast<uint16_t>(m.hp + heal));
                }
                log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + "! Monsters recovered " + std::to_string(heal) + " HP!");
            } else { // Heal Caster
                monster.hp = std::min(monster.max_hp, static_cast<uint16_t>(monster.hp + heal));
                log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + "! Recovered " + std::to_string(heal) + " HP!");
            }
            return;
        }

        // 2. Monster Buffs (FAST, Elemental Shields, FOG/FOG2, RUSE/INVS/INV2, SABR, TMPR)
        if (spell.effect == 0x0C || spell_id == 29) { // FAST
            monster.fast_buff = true;
            log_msg(monster.name + " casts FAST! Attack count doubled!");
            return;
        } else if (spell.effect == 0x0A || spell_id == 10 || spell_id == 18 || spell_id == 26 || spell_id == 50 || spell_id == 58) {
            for (auto& m : monsters_) {
                if (m.alive) m.elem_resist |= spell.effectivity;
            }
            log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + "!");
            return;
        } else if (spell_id == 15) { // SLOW against party
            log_msg(monster.name + " casts SLOW!");
            return;
        } else if (spell_id == 2 || spell_id == 42 || spell.effect == 0x09) { // FOG (+8) / FOG2 (+12)
            uint8_t bonus = (spell_id == 42) ? 12 : 8;
            monster.absorb_buff = static_cast<uint8_t>(std::min(255, static_cast<int>(monster.absorb_buff) + bonus));
            log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + "! Absorb boosted.");
            return;
        } else if (spell_id == 3 || spell_id == 11 || spell_id == 43 || spell.effect == 0x10) { // RUSE (+80) / INVS (+40) / INV2 (+40)
            uint8_t bonus = (spell_id == 3) ? 80 : 40;
            monster.evade = static_cast<uint8_t>(std::min(255, static_cast<int>(monster.evade) + bonus));
            log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + "! Evade boosted.");
            return;
        }

        // 3. Monster Status Ailments, Instant Death & Debuffs against Party
        bool is_status_spell = (spell_id == 5 || spell_id == 9 || spell_id == 13 || spell_id == 21 || spell_id == 25 || spell_id == 28 ||
                                spell_id == 30 || spell_id == 37 || spell_id == 39 || spell_id == 45 || spell_id == 46 || spell_id == 47 ||
                                spell_id == 53 || spell_id == 55 || spell_id == 59 || spell_id == 61 || spell_id == 62 || spell_id == 63);

        if (is_status_spell) {
            bool all_targets = (spell.target == 0x01 || spell.target == 0x08 || spell_id == 5 || spell_id == 9 || spell_id == 13 || spell_id == 25 ||
                                spell_id == 30 || spell_id == 37 || spell_id == 46 || spell_id == 61 || spell_id == 62);

            if (all_targets) {
                for (size_t p = 0; p < 4; ++p) {
                    auto& hero = save_data.party[p];
                    if (hero.stats.hp == 0 || (hero.status_ailments & (Status::DEATH | Status::STONE))) continue;

                    uint8_t mag_def = get_hero_magic_defense(hero);
                    uint8_t elem_res = static_cast<uint8_t>(get_hero_elemental_resistances(hero) | party_buffs_[p].elem_resist);
                    auto sres = combat_formulas::calculate_status_spell(spell, spell_id, mag_def, elem_res, hero.stats.hp, rng_, is_bug_fix_enabled());
                    if (sres.is_hit) {
                        if (sres.status_inflicted == Status::DEATH) {
                            hero.stats.hp = 0;
                            hero.status_ailments |= Status::DEATH;
                        } else if (sres.status_inflicted == Status::STONE) {
                            hero.status_ailments |= Status::STONE;
                        } else {
                            hero.status_ailments |= sres.status_inflicted;
                        }
                    }
                }
                log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + " on Party!");
            } else { // Single Hero Target
                if (target_idx >= 4 || save_data.party[target_idx].stats.hp == 0 || (save_data.party[target_idx].status_ailments & (Status::DEATH | Status::STONE))) {
                    target_idx = select_random_player_target(save_data);
                }
                target_idx = std::min<size_t>(target_idx, 3);
                auto& hero = save_data.party[target_idx];

                uint8_t mag_def = get_hero_magic_defense(hero);
                uint8_t elem_res = static_cast<uint8_t>(get_hero_elemental_resistances(hero) | party_buffs_[target_idx].elem_resist);
                auto sres = combat_formulas::calculate_status_spell(spell, spell_id, mag_def, elem_res, hero.stats.hp, rng_, is_bug_fix_enabled());
                if (sres.is_hit) {
                    if (sres.status_inflicted == Status::DEATH) {
                        hero.stats.hp = 0;
                        hero.status_ailments |= Status::DEATH;
                        log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + "! " + hero.name + " slain!");
                    } else if (sres.status_inflicted == Status::STONE) {
                        hero.status_ailments |= Status::STONE;
                        log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + "! " + hero.name + " turned to stone!");
                    } else {
                        hero.status_ailments |= sres.status_inflicted;
                        log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + " on " + hero.name + "!");
                    }
                } else {
                    log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + "... Ineffective!");
                }
            }
            return;
        }

        // 4. Monster Direct Damage Spells against Party
        if (spell.target == 0x01 || spell.target == 0x08) { // All Party
            anim_state_.screen_flash = true;
            for (size_t p = 0; p < 4; ++p) {
                if (save_data.party[p].stats.hp > 0 && !(save_data.party[p].status_ailments & (Status::DEATH | Status::STONE))) {
                    auto& t = save_data.party[p];
                    uint8_t mag_def = get_hero_magic_defense(t);
                    uint8_t elem_res = static_cast<uint8_t>(get_hero_elemental_resistances(t) | party_buffs_[p].elem_resist);
                    int dmg = combat_formulas::calculate_monster_spell_damage(spell, mag_def, elem_res, rng_);
                    bool slain = false;
                    if (dmg >= t.stats.hp) {
                        t.stats.hp = 0;
                        t.status_ailments |= Status::DEATH;
                        slain = true;
                    } else {
                        t.stats.hp -= dmg;
                    }
                    anim_state_.target_slain |= slain;
                    anim_state_.target_hits.push_back(AnimTargetResult{true, p, dmg, false, false, false, slain});
                }
            }
            log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + " on Party!");
        } else { // Single Hero Target
            if (target_idx >= 4 || save_data.party[target_idx].stats.hp == 0 || (save_data.party[target_idx].status_ailments & (Status::DEATH | Status::STONE))) {
                target_idx = select_random_player_target(save_data);
            }
            target_idx = std::min<size_t>(target_idx, 3);
            anim_state_.target_idx = target_idx;
            auto& target = save_data.party[target_idx];
            uint8_t mag_def = get_hero_magic_defense(target);
            uint8_t elem_res = static_cast<uint8_t>(get_hero_elemental_resistances(target) | party_buffs_[target_idx].elem_resist);
            int dmg = combat_formulas::calculate_monster_spell_damage(spell, mag_def, elem_res, rng_);

            bool slain = false;
            if (dmg >= target.stats.hp) {
                target.stats.hp = 0;
                target.status_ailments |= Status::DEATH;
                slain = true;
            } else {
                target.stats.hp -= dmg;
            }
            anim_state_.screen_flash = true;
            anim_state_.damage = dmg;
            anim_state_.target_slain = slain;
            anim_state_.target_hits.push_back(AnimTargetResult{true, target_idx, dmg, false, false, false, slain});
            log_msg(monster.name + " casts " + data_utils::get_spell_name(spell_id) + " on " + target.name + " for " + std::to_string(dmg) + " dmg!");
        }
    }
}

void BattleEngine::execute_monster_skill(size_t monster_idx, uint8_t raw_skill_id, size_t target_idx, GameSaveData& save_data, AudioEngine* audio) {
    if (monster_idx >= monsters_.size() || !monsters_[monster_idx].alive) return;
    auto& monster = monsters_[monster_idx];
    const auto& skill = loader_.get_skill(raw_skill_id);
    std::string skill_name = data_utils::get_monster_skill_name(raw_skill_id);

    // Animation & SFX
    anim_state_ = BattleAnimationState{};
    anim_state_.active = true;
    anim_state_.timer = 0;
    anim_state_.max_timer = 30;
    anim_state_.action_type = ActionType::MAGIC;
    anim_state_.is_party_actor = false;
    anim_state_.actor_idx = monster_idx;
    anim_state_.target_idx = target_idx;
    anim_state_.spell_id = raw_skill_id + 66;
    anim_state_.flash_color = skill.palette;
    anim_state_.screen_flash = true;

    if (audio) audio->play_sfx(SoundEffect::SPELL_CAST, get_spatial_pan(-0.5f));

    // 1. Status / Gaze / Poison Skills
    bool is_status = (skill.effect == 3 || raw_skill_id == 2 || raw_skill_id == 3 || raw_skill_id == 4 || raw_skill_id == 6 ||
                      raw_skill_id == 7 || raw_skill_id == 9 || raw_skill_id == 13 || raw_skill_id == 14 || raw_skill_id == 15 ||
                      raw_skill_id == 16 || raw_skill_id == 18 || raw_skill_id == 19 || raw_skill_id == 21 || raw_skill_id == 22 || raw_skill_id == 23);

    if (is_status) {
        bool all_targets = (skill.target == 0x01 || skill.target == 0x08 || raw_skill_id == 4 || raw_skill_id == 6 || raw_skill_id == 13 ||
                            raw_skill_id == 14 || raw_skill_id == 15 || raw_skill_id == 16 || raw_skill_id == 18 || raw_skill_id == 21 || raw_skill_id == 22);

        if (all_targets) {
            for (size_t p = 0; p < 4; ++p) {
                auto& hero = save_data.party[p];
                if (hero.stats.hp == 0 || (hero.status_ailments & (Status::DEATH | Status::STONE))) continue;

                uint8_t mag_def = get_hero_magic_defense(hero);
                uint8_t elem_res = static_cast<uint8_t>(get_hero_elemental_resistances(hero) | party_buffs_[p].elem_resist);
                auto sres = combat_formulas::calculate_status_spell(skill, raw_skill_id + 66, mag_def, elem_res, hero.stats.hp, rng_, is_bug_fix_enabled());
                if (sres.is_hit) {
                    if (sres.status_inflicted == Status::DEATH) {
                        hero.stats.hp = 0;
                        hero.status_ailments |= Status::DEATH;
                    } else if (sres.status_inflicted == Status::STONE) {
                        hero.status_ailments |= Status::STONE;
                    } else {
                        hero.status_ailments |= sres.status_inflicted;
                    }
                }
            }
            log_msg(monster.name + " uses " + skill_name + " on Party!");
        } else { // Single Hero Target (GLANCE, GAZE, SQUIRT, STARE, STINGER, SWIRL)
            if (target_idx >= 4 || save_data.party[target_idx].stats.hp == 0 || (save_data.party[target_idx].status_ailments & (Status::DEATH | Status::STONE))) {
                target_idx = select_random_player_target(save_data);
            }
            target_idx = std::min<size_t>(target_idx, 3);
            auto& hero = save_data.party[target_idx];

            uint8_t mag_def = get_hero_magic_defense(hero);
            uint8_t elem_res = static_cast<uint8_t>(get_hero_elemental_resistances(hero) | party_buffs_[target_idx].elem_resist);
            auto sres = combat_formulas::calculate_status_spell(skill, raw_skill_id + 66, mag_def, elem_res, hero.stats.hp, rng_, is_bug_fix_enabled());
            if (sres.is_hit) {
                if (sres.status_inflicted == Status::DEATH) {
                    hero.stats.hp = 0;
                    hero.status_ailments |= Status::DEATH;
                    log_msg(monster.name + " uses " + skill_name + "! " + hero.name + " slain!");
                } else if (sres.status_inflicted == Status::STONE) {
                    hero.status_ailments |= Status::STONE;
                    log_msg(monster.name + " uses " + skill_name + "! " + hero.name + " turned to stone!");
                } else {
                    hero.status_ailments |= sres.status_inflicted;
                    log_msg(monster.name + " uses " + skill_name + " on " + hero.name + "!");
                }
            } else {
                log_msg(monster.name + " uses " + skill_name + "... Ineffective!");
            }
        }
        return;
    }

    // 2. Direct Damage / Breath Skills (FROST, HEAT, SCORCH, SNORT, BLAZE, CREMATION, INFERNO, THUNDER, CYCLONE, TSUNAMI, NUCLEAR)
    if (skill.target == 0x01 || skill.target == 0x08) { // All Party
        for (size_t p = 0; p < 4; ++p) {
            if (save_data.party[p].stats.hp > 0 && !(save_data.party[p].status_ailments & (Status::DEATH | Status::STONE))) {
                auto& t = save_data.party[p];
                uint8_t mag_def = get_hero_magic_defense(t);
                uint8_t elem_res = static_cast<uint8_t>(get_hero_elemental_resistances(t) | party_buffs_[p].elem_resist);
                int dmg = combat_formulas::calculate_monster_spell_damage(skill, mag_def, elem_res, rng_);
                bool slain = false;
                if (dmg >= t.stats.hp) {
                    t.stats.hp = 0;
                    t.status_ailments |= Status::DEATH;
                    slain = true;
                } else {
                    t.stats.hp -= dmg;
                }
                anim_state_.target_slain |= slain;
                anim_state_.target_hits.push_back(AnimTargetResult{true, p, dmg, false, false, false, slain});
            }
        }
        log_msg(monster.name + " uses " + skill_name + " on Party!");
    } else { // Single Hero Target (e.g. SNORT)
        if (target_idx >= 4 || save_data.party[target_idx].stats.hp == 0 || (save_data.party[target_idx].status_ailments & (Status::DEATH | Status::STONE))) {
            target_idx = select_random_player_target(save_data);
        }
        target_idx = std::min<size_t>(target_idx, 3);
        anim_state_.target_idx = target_idx;
        auto& target = save_data.party[target_idx];
        uint8_t mag_def = get_hero_magic_defense(target);
        uint8_t elem_res = static_cast<uint8_t>(get_hero_elemental_resistances(target) | party_buffs_[target_idx].elem_resist);
        int dmg = combat_formulas::calculate_monster_spell_damage(skill, mag_def, elem_res, rng_);

        bool slain = false;
        if (dmg >= target.stats.hp) {
            target.stats.hp = 0;
            target.status_ailments |= Status::DEATH;
            slain = true;
        } else {
            target.stats.hp -= dmg;
        }
        anim_state_.damage = dmg;
        anim_state_.target_slain = slain;
        anim_state_.target_hits.push_back(AnimTargetResult{true, target_idx, dmg, false, false, false, slain});
        log_msg(monster.name + " uses " + skill_name + " on " + target.name + " for " + std::to_string(dmg) + " dmg!");
    }
}


} // namespace ff1
