#ifndef TRIAGE_HELPER_HPP
#define TRIAGE_HELPER_HPP

#include "data/game_types.hpp"
#include "state/save_system.hpp"
#include <string>
#include <algorithm>

namespace ff1 {

struct TriageResult {
    bool executed = false;
    int hp_restored = 0;
    int heal_potions_used = 0;
    int pure_potions_used = 0;
    int spells_cast = 0;
    std::string message = "Party is already at full health.";
};

inline TriageResult perform_party_triage(GameSaveData& save_data) {
    TriageResult res;

    // 1. Poison Treatment
    for (size_t i = 0; i < 4; ++i) {
        auto& hero = save_data.party[i];
        if (hero.stats.hp > 0 && (hero.status_ailments & Status::POISON)) {
            if (save_data.consumables.pure_potions > 0) {
                save_data.consumables.pure_potions--;
                hero.status_ailments &= ~Status::POISON;
                res.pure_potions_used++;
                res.executed = true;
            } else {
                // Check if any White Magic user has PURE (Spell ID 24, Tier 4 White)
                for (size_t c = 0; c < 4; ++c) {
                    auto& caster = save_data.party[c];
                    if (caster.stats.hp > 0 && !(caster.status_ailments & (Status::DEATH | Status::STONE)) && caster.stats.mp[3] > 0) {
                        for (uint8_t sp : caster.spells[3]) {
                            if (sp == 24) { // PURE
                                caster.stats.mp[3]--;
                                hero.status_ailments &= ~Status::POISON;
                                res.spells_cast++;
                                res.executed = true;
                                break;
                            }
                        }
                    }
                    if (!(hero.status_ailments & Status::POISON)) break;
                }
            }
        }
    }

    // 2. HP Restoration
    // Iterate over living injured heroes
    for (size_t i = 0; i < 4; ++i) {
        auto& hero = save_data.party[i];
        if (hero.stats.hp == 0 || (hero.status_ailments & (Status::DEATH | Status::STONE))) continue;

        while (hero.stats.hp < hero.stats.max_hp) {
            uint16_t missing_hp = hero.stats.max_hp - hero.stats.hp;

            // Strategy A: Heal Potions (+30 HP each)
            if (save_data.consumables.heal_potions > 0) {
                save_data.consumables.heal_potions--;
                uint16_t heal_amt = std::min<uint16_t>(missing_hp, 30);
                hero.stats.hp += heal_amt;
                res.hp_restored += heal_amt;
                res.heal_potions_used++;
                res.executed = true;
                continue;
            }

            // Strategy B: White Magic Spells (Tier 1 CURE -> Tier 3 CUR2 -> Tier 5 CUR3)
            bool spell_healed = false;
            for (size_t c = 0; c < 4; ++c) {
                auto& caster = save_data.party[c];
                if (caster.stats.hp == 0 || (caster.status_ailments & (Status::DEATH | Status::STONE))) continue;

                // Check Tier 1 CURE (Spell ID 0, ~24 HP)
                if (caster.stats.mp[0] > 0) {
                    for (uint8_t sp : caster.spells[0]) {
                        if (sp == 0) {
                            caster.stats.mp[0]--;
                            uint16_t heal_amt = std::min<uint16_t>(missing_hp, 24);
                            hero.stats.hp += heal_amt;
                            res.hp_restored += heal_amt;
                            res.spells_cast++;
                            res.executed = true;
                            spell_healed = true;
                            break;
                        }
                    }
                }
                if (spell_healed || hero.stats.hp >= hero.stats.max_hp) break;

                // Check Tier 3 CUR2 (Spell ID 16, ~48 HP)
                if (caster.stats.mp[2] > 0) {
                    for (uint8_t sp : caster.spells[2]) {
                        if (sp == 16) {
                            caster.stats.mp[2]--;
                            uint16_t heal_amt = std::min<uint16_t>(missing_hp, 48);
                            hero.stats.hp += heal_amt;
                            res.hp_restored += heal_amt;
                            res.spells_cast++;
                            res.executed = true;
                            spell_healed = true;
                            break;
                        }
                    }
                }
                if (spell_healed || hero.stats.hp >= hero.stats.max_hp) break;

                // Check Tier 5 CUR3 (Spell ID 32, ~96 HP)
                if (caster.stats.mp[4] > 0) {
                    for (uint8_t sp : caster.spells[4]) {
                        if (sp == 32) {
                            caster.stats.mp[4]--;
                            uint16_t heal_amt = std::min<uint16_t>(missing_hp, 96);
                            hero.stats.hp += heal_amt;
                            res.hp_restored += heal_amt;
                            res.spells_cast++;
                            res.executed = true;
                            spell_healed = true;
                            break;
                        }
                    }
                }
                if (spell_healed || hero.stats.hp >= hero.stats.max_hp) break;
            }

            // If no potions and no spells available, cannot heal further
            if (!spell_healed && save_data.consumables.heal_potions == 0) {
                break;
            }
        }
    }

    if (res.executed) {
        std::string summary = "Triage: Restored " + std::to_string(res.hp_restored) + " HP";
        if (res.heal_potions_used > 0) {
            summary += " (" + std::to_string(res.heal_potions_used) + " Potions)";
        }
        if (res.spells_cast > 0) {
            summary += " (" + std::to_string(res.spells_cast) + " Spells)";
        }
        if (res.pure_potions_used > 0) {
            summary += " [Poison Cleansed]";
        }
        res.message = summary;
    }

    return res;
}

} // namespace ff1

#endif // TRIAGE_HELPER_HPP
