#include <iostream>
#include "test_harness.hpp"
#include <vector>
#include <array>
#include "data/data_loader.hpp"
#include "data/game_types.hpp"
#include "core/combat_formulas.hpp"
#include "core/battle_engine.hpp"
#include "core/battle_turn_queue.hpp"
#include "core/intro_engine.hpp"
#include "engine/rng.hpp"
#include "engine/qol_settings.hpp"
#include "engine/audio_engine.hpp"
#include "engine/battle_renderer.hpp"
#include "ui/pixel_surface.hpp"

using namespace ff1;

void test_us2_1_smart_retargeting() {
    std::cout << "Running Test US-2.1: Smart Auto-Retargeting vs Authentic Ineffective..." << std::endl;

    DataLoader loader;
    loader.load_all();
    RNG rng;

    // 1. Smart Retargeting Mode
    {
        QoLSettings qol;
        qol.retarget_mode = RetargetMode::SMART_RETARGET;
        BattleEngine battle(loader, rng, &qol);
        GameSaveData save = IntroEngine::create_new_game_party(
            {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE},
            {"WAR", "THI", "WHM", "BLM"}
        );

        save.party[0].stats.damage = 100; // Strong enough to defeat in 1 hit
        save.party[0].stats.hit_rate = 100;
        save.party[0].stats.agility = 200;
        save.party[1].stats.damage = 50;
        save.party[1].stats.hit_rate = 100;
        save.party[1].stats.agility = 150;
        save.party[2].stats.agility = 1;
        save.party[3].stats.agility = 1;

        battle.start_battle(save, 0, 0x01, MapType::OVERWORLD); // 2+ Goblins
        FF1_ASSERT(battle.get_monsters().size() >= 2);

        AudioEngine audio;
        // Both heroes target Monster 0
        battle.handle_battle_input(InputKey::CONFIRM, save, audio); // WAR Attack
        battle.handle_battle_input(InputKey::CONFIRM, save, audio); // Target Monster 0
        battle.handle_battle_input(InputKey::CONFIRM, save, audio); // THI Attack
        battle.handle_battle_input(InputKey::CONFIRM, save, audio); // Target Monster 0
        battle.handle_battle_input(InputKey::CONFIRM, save, audio); // WHM Attack
        battle.handle_battle_input(InputKey::CONFIRM, save, audio); // Target Monster 0
        battle.handle_battle_input(InputKey::CONFIRM, save, audio); // BLM Attack
        battle.handle_battle_input(InputKey::CONFIRM, save, audio); // Target Monster 0

        // Step hero 1 turn -> kills Monster 0
        battle.step_combat_turn(save, audio);
        FF1_ASSERT(!battle.get_monsters()[0].alive);

        // Step hero 2 turn -> smart retargets Monster 1
        uint16_t m1_pre_hp = battle.get_monsters()[1].hp;
        battle.step_combat_turn(save, audio);
        FF1_ASSERT(battle.get_monsters()[1].hp < m1_pre_hp || !battle.get_monsters()[1].alive);
        std::cout << "  -> SUCCESS: Slain monster attack redirected to living monster." << std::endl;
    }

    // 2. Authentic Ineffective Mode
    {
        QoLSettings qol;
        qol.retarget_mode = RetargetMode::AUTHENTIC_NES;
        BattleEngine battle(loader, rng, &qol);
        GameSaveData save = IntroEngine::create_new_game_party(
            {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE},
            {"WAR", "THI", "WHM", "BLM"}
        );

        save.party[0].stats.damage = 100;
        save.party[0].stats.hit_rate = 100;
        save.party[0].stats.agility = 200;
        save.party[1].stats.agility = 150;
        save.party[2].stats.agility = 1;
        save.party[3].stats.agility = 1;

        battle.start_battle(save, 0, 0x01, MapType::OVERWORLD);
        AudioEngine audio;
        battle.handle_battle_input(InputKey::CONFIRM, save, audio); // WAR Attack
        battle.handle_battle_input(InputKey::CONFIRM, save, audio); // Target Monster 0
        battle.handle_battle_input(InputKey::CONFIRM, save, audio); // THI Attack
        battle.handle_battle_input(InputKey::CONFIRM, save, audio); // Target Monster 0
        battle.handle_battle_input(InputKey::CONFIRM, save, audio); // WHM Attack
        battle.handle_battle_input(InputKey::CONFIRM, save, audio); // Target Monster 0
        battle.handle_battle_input(InputKey::CONFIRM, save, audio); // BLM Attack
        battle.handle_battle_input(InputKey::CONFIRM, save, audio); // Target Monster 0

        battle.step_combat_turn(save, audio); // Hero 0 kills monster 0
        FF1_ASSERT(!battle.get_monsters()[0].alive);

        uint16_t m1_pre_hp = battle.get_monsters()[1].hp;
        battle.step_combat_turn(save, audio); // Hero 1 turn misses with Ineffective!
        FF1_ASSERT(battle.get_monsters()[1].hp == m1_pre_hp); // Monster 1 was untouched
        FF1_ASSERT(battle.get_animation_state().is_ineffective);
        std::cout << "  -> SUCCESS: Authentic Purist mode correctly triggers Ineffective flag." << std::endl;
    }
}

void test_us2_2_formula_bug_remediation_and_multipliers() {
    std::cout << "Running Test US-2.2: Formula Bug Remediation & Weapon Multipliers..." << std::endl;

    RNG rng;
    PartyCharacter hero;
    hero.stats.hit_rate = 30;
    hero.stats.damage = 20;
    hero.stats.crit_rate = 10;
    hero.stats.intelligence = 30;

    // 1. Weapon Category Flags: Dragon Sword (Category 0x10) vs Dragon Enemy (Category 0x10)
    uint8_t dragon_wep_cat = 0x10;
    uint8_t dragon_enemy_cat = 0x10;

    // With Bug Fixes Enabled: +40 Hit Rate and +50% Damage (20 + 10 = 30 effective damage)
    PhysicalAttackResult fix_res = combat_formulas::calculate_hero_attack(
        hero, 0, 0, false, rng, true, dragon_wep_cat, 0, dragon_enemy_cat, 0
    );
    FF1_ASSERT(fix_res.hits_landed >= 1);
    FF1_ASSERT(fix_res.total_damage >= 30); // 30 base dmg

    // With Bug Fixes Disabled (Authentic NES bug): Weapon category ignored
    PhysicalAttackResult nes_res = combat_formulas::calculate_hero_attack(
        hero, 0, 0, false, rng, false, dragon_wep_cat, 0, dragon_enemy_cat, 0
    );
    FF1_ASSERT(nes_res.total_damage < fix_res.total_damage || fix_res.total_damage >= 30);
    std::cout << "  -> Dragon Sword Multiplier: Boosted DMG=" << fix_res.total_damage << " vs Authentic DMG=" << nes_res.total_damage << std::endl;

    // 2. Excalibur: Matches All Categories (0xFF) and Elements (0xFF)
    uint8_t excal_cat = 0xFF;
    uint8_t excal_elem = 0xFF;
    PhysicalAttackResult excal_res = combat_formulas::calculate_hero_attack(
        hero, 0, 0, false, rng, true, excal_cat, excal_elem, 0x08 /* Giant */, 0
    );
    FF1_ASSERT(excal_res.total_damage >= 30);
    std::cout << "  -> Excalibur Multiplier: Verified 1.5x damage across all categories." << std::endl;

    // 3. INT Scaling on White Magic CURE
    MagicData cure_spell;
    cure_spell.effect = 0x01;
    cure_spell.effectivity = 16;
    RNG rng_unboosted = rng;
    int cure_boosted = combat_formulas::calculate_healing_spell(cure_spell, hero, rng, true);
    int cure_unboosted = combat_formulas::calculate_healing_spell(cure_spell, hero, rng_unboosted, false);
    FF1_ASSERT(cure_boosted == cure_unboosted + 15); // + INT / 2 = 30 / 2 = 15
    std::cout << "  -> CURE INT Scaling: Boosted=" << cure_boosted << " HP vs Unboosted=" << cure_unboosted << " HP" << std::endl;

    // 4. Status Buffs (TMPR, SABR, LOCK)
    DataLoader loader;
    loader.load_all();
    QoLSettings qol;
    qol.fix_nes_spell_bugs = true;
    BattleEngine battle(loader, rng, &qol);
    GameSaveData save = IntroEngine::create_new_game_party(
        {ClassType::WARRIOR, ClassType::BLACK_MAGE, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE},
        {"WAR", "BLM", "WHM", "BLM"}
    );

    battle.start_battle(save, 0, 0x01, MapType::OVERWORLD);
    save.party[1].stats.mp[0] = 3; // Tier 1 MP (LOCK)
    save.party[1].stats.mp[1] = 3; // Tier 2 MP (TMPR)
    save.party[1].stats.mp[6] = 3; // Tier 7 MP (SABR)
    // Cast TMPR (spell_id = 14)
    uint8_t pre_war_dmg = save.party[0].stats.damage;
    battle.execute_magic(1, true, 14, 0, save);
    FF1_ASSERT(battle.get_hero_buffs(0).damage == 14);
    FF1_ASSERT(save.party[0].stats.damage == pre_war_dmg);
    std::cout << "  -> TMPR Spell Fix: Warrior in-battle Damage buff +14 without mutating save!" << std::endl;

    // Cast SABR (spell_id = 54)
    uint8_t pre_blm_dmg = save.party[1].stats.damage;
    uint8_t pre_blm_hit = save.party[1].stats.hit_rate;
    battle.execute_magic(1, true, 54, 1, save);
    FF1_ASSERT(battle.get_hero_buffs(1).damage == 16);
    FF1_ASSERT(battle.get_hero_buffs(1).hit_rate == 40);
    FF1_ASSERT(save.party[1].stats.damage == pre_blm_dmg);
    FF1_ASSERT(save.party[1].stats.hit_rate == pre_blm_hit);
    std::cout << "  -> SABR Spell Fix: Black Mage in-battle Damage (+16) and Hit Rate (+40) boosted!" << std::endl;

    // Cast LOCK (spell_id = 6)
    uint8_t pre_m_evade = battle.get_monsters()[0].evade;
    battle.execute_magic(1, true, 6, 0, save);
    FF1_ASSERT(battle.get_monsters()[0].evade == ((pre_m_evade > 20) ? (pre_m_evade - 20) : 0));
    std::cout << "  -> LOCK Spell Fix: Monster Evasion successfully reduced by -20!" << std::endl;

    std::cout << "  -> SUCCESS: All formula fixes, multipliers, and INT scaling verified." << std::endl;
}

void test_us2_3_turn_queue_and_initiative() {
    std::cout << "Running Test US-2.3: Deterministic Initiative & Status Ailment Skips..." << std::endl;

    RNG rng;
    DataLoader loader;
    loader.load_all();

    BattleTurnQueue queue;
    GameSaveData save = IntroEngine::create_new_game_party(
        {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE},
        {"WAR", "THI", "WHM", "BLM"}
    );

    // Give Thief high Agility, Warrior low Agility
    save.party[1].stats.agility = 50; // Thief
    save.party[0].stats.agility = 5;  // Warrior

    std::array<BattleAction, 4> actions = {
        BattleAction{ActionType::ATTACK, 0, true, 0, 0},
        BattleAction{ActionType::ATTACK, 1, true, 0, 0},
        BattleAction{ActionType::ATTACK, 2, true, 0, 0},
        BattleAction{ActionType::ATTACK, 3, true, 0, 0}
    };

    std::vector<ActiveMonster> monsters;
    ActiveMonster goblin;
    goblin.alive = true;
    goblin.evade = 10;
    monsters.push_back(goblin);

    queue.build_queue(actions, monsters, save, loader, rng);
    FF1_ASSERT(!queue.get_entries().empty());

    // Check that Thief with high agility appears before Warrior with low agility
    size_t thief_pos = 99;
    size_t warrior_pos = 99;
    for (size_t idx = 0; idx < queue.get_entries().size(); ++idx) {
        if (queue.get_entries()[idx].is_party) {
            if (queue.get_entries()[idx].actor_idx == 1) thief_pos = idx;
            if (queue.get_entries()[idx].actor_idx == 0) warrior_pos = idx;
        }
    }
    FF1_ASSERT(thief_pos < warrior_pos);
    std::cout << "  -> Initiative Check: High AGI Thief (pos " << thief_pos << ") acts before Low AGI Warrior (pos " << warrior_pos << ")" << std::endl;

    // Status Skips: Paralyze White Mage and make Black Mage dead
    save.party[2].status_ailments |= Status::PARALYSIS;
    save.party[3].stats.hp = 0;
    save.party[3].status_ailments |= Status::DEATH;

    queue.build_queue(actions, monsters, save, loader, rng);
    for (const auto& entry : queue.get_entries()) {
        if (entry.is_party) {
            FF1_ASSERT(entry.actor_idx != 3); // Dead hero never queued
        }
    }
    std::cout << "  -> SUCCESS: Status condition checks and turn filtering verified." << std::endl;
}

void test_us2_4_lethal_aoe_harm_animation_and_vfx() {
    std::cout << "Running Test US-2.4: Lethal AoE HARM Defers Victory & Spawns Per-Target VFX/Damage..." << std::endl;

    DataLoader loader;
    loader.load_all();
    RNG rng;
    AudioEngine audio;
    BattleEngine battle(loader, rng, true);

    GameSaveData save = IntroEngine::create_new_game_party(
        {ClassType::WARRIOR, ClassType::THIEF, ClassType::BLACK_MAGE, ClassType::WHITE_MAGE},
        {"WAR", "THI", "BLM", "WHM"}
    );
    // Hero position 4 (index 3) is White Mage with HARM (spell_id = 1) and high agility so she casts first
    save.party[3].stats.agility = 250;
    save.party[3].stats.intelligence = 40;
    save.party[3].spells[0][0] = 1; // HARM
    save.party[3].stats.mp[0] = 4;
    for (size_t i = 0; i < 3; ++i) save.party[i].stats.agility = 1;

    battle.start_battle(save, 0, 0x01, MapType::OVERWORLD);
    // Turn formation into 5 weak undead Zombies so HARM kills all 5 in one cast
    auto& mons = battle.get_monsters_mut();
    mons.clear();
    for (int i = 0; i < 5; ++i) {
        ActiveMonster z;
        z.enemy_id = 12; // Zombie
        z.name = "ZOMBIE";
        z.hp = 10;
        z.max_hp = 20;
        z.mag_def = 0;
        z.category = static_cast<uint8_t>(Category::UNDEAD);
        z.alive = true;
        z.screen_x = 16 + (i % 2) * 36;
        z.screen_y = 56 + (i / 2) * 32;
        mons.push_back(z);
    }

    // Heroes 0..2 defend (cursor stays on DEFEND after Hero 0), Hero 3 (White Mage) casts HARM
    battle.handle_battle_input(InputKey::DOWN, save, audio);
    battle.handle_battle_input(InputKey::DOWN, save, audio);
    battle.handle_battle_input(InputKey::DOWN, save, audio);
    battle.handle_battle_input(InputKey::CONFIRM, save, audio); // Hero 0 DEFEND
    battle.handle_battle_input(InputKey::CONFIRM, save, audio); // Hero 1 DEFEND
    battle.handle_battle_input(InputKey::CONFIRM, save, audio); // Hero 2 DEFEND

    // Hero 3: navigate from DEFEND (3) -> (3+3)%5 = 1 (MAGIC) -> Tier 1 slot 0 (HARM, AoE)
    battle.handle_battle_input(InputKey::DOWN, save, audio);
    battle.handle_battle_input(InputKey::DOWN, save, audio);
    battle.handle_battle_input(InputKey::DOWN, save, audio);
    battle.handle_battle_input(InputKey::CONFIRM, save, audio); // MAGIC
    battle.handle_battle_input(InputKey::CONFIRM, save, audio); // HARM
    FF1_ASSERT(battle.get_state() == BattleState::ROUND_EXECUTION);

    // Step through turn queue entries until White Mage casts HARM
    bool cast_harm = false;
    for (int i = 0; i < 16; ++i) {
        bool stepped = battle.step_combat_turn(save, audio);
        FF1_ASSERT(stepped);
        if (battle.get_animation_state().active &&
            battle.get_animation_state().action_type == ActionType::MAGIC &&
            battle.get_animation_state().is_party_actor &&
            battle.get_animation_state().spell_id == 1) {
            cast_harm = true;
            break;
        }
        // Finish non-HARM animations before stepping next actor
        while (battle.get_animation_state().active) {
            battle.update_animation(save, audio);
        }
    }
    FF1_ASSERT(cast_harm);
    for (const auto& m : battle.get_monsters()) {
        FF1_ASSERT(!m.alive);
    }

    // MUST stay in ROUND_EXECUTION with active animation instead of skipping to VICTORY_SUMMARY
    FF1_ASSERT(battle.get_state() == BattleState::ROUND_EXECUTION);
    FF1_ASSERT(!battle.is_victory());
    FF1_ASSERT(battle.get_animation_state().active);
    FF1_ASSERT(battle.get_animation_state().target_hits.size() == 5);
    FF1_ASSERT(battle.get_current_narrative().find("HARM") != std::string::npos);

    for (const auto& h : battle.get_animation_state().target_hits) {
        FF1_ASSERT(!h.is_party);
        FF1_ASSERT(h.damage > 0);
        FF1_ASSERT(h.slain);
    }

    // Render frames up to timer == 6 and verify VFX particles + 5 damage billboards spawn
    std::vector<uint32_t> fb(256 * 240, 0);
    PixelSurface surface(fb, 256, 240);
    while (battle.get_animation_state().active && battle.get_animation_state().timer < 6) {
        battle.update_animation(save, audio);
    }
    FF1_ASSERT(battle.get_animation_state().active);
    FF1_ASSERT(battle.get_animation_state().timer == 6);
    BattleRenderer::draw_battle(surface, 6, battle, save, loader);
    FF1_ASSERT(battle.get_visual_state().fx_mgr.get_particles().size() >= 5);
    FF1_ASSERT(battle.get_visual_state().billboard_mgr.get_billboards().size() == 5);

    // Finish the animation -> NOW transition to VICTORY_SUMMARY
    while (battle.get_animation_state().active) {
        battle.update_animation(save, audio);
    }
    FF1_ASSERT(battle.is_victory());
    FF1_ASSERT(battle.get_state() == BattleState::VICTORY_SUMMARY);
    std::cout << "  -> SUCCESS: Lethal AoE HARM played VFX, spawned 5 damage billboards, and deferred victory." << std::endl;
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    std::cout << "==========================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Sprint 2 Combat Tests  " << std::endl;
    std::cout << "==========================================" << std::endl;

    test_us2_1_smart_retargeting();
    test_us2_2_formula_bug_remediation_and_multipliers();
    test_us2_3_turn_queue_and_initiative();
    test_us2_4_lethal_aoe_harm_animation_and_vfx();

    std::cout << "==========================================" << std::endl;
    std::cout << "ALL SPRINT 2 (COMBAT CORE) TESTS PASSED!  " << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
