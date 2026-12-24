#include <iostream>
#include "test_harness.hpp"
#include <vector>
#include <array>
#include "engine/qol_settings.hpp"
#include "core/battle_engine.hpp"
#include "core/intro_engine.hpp"
#include "data/data_loader.hpp"
#include "engine/rng.hpp"
#include "engine/frame_timer.hpp"

using namespace ff1;

void test_smart_retargeting() {
    std::cout << "Running Test: Smart Retargeting vs Authentic Ineffective..." << std::endl;
    DataLoader loader;
    loader.load_all();
    RNG rng;

    std::array<ClassType, 4> classes = {ClassType::WARRIOR, ClassType::KNIGHT, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE};
    std::array<std::string, 4> names = {"WAR1", "KNT2", "WHM3", "BLM4"};
    GameSaveData save = IntroEngine::create_new_game_party(classes, names);

    // Give heroes strong stats so they easily slay monsters
    save.party[0].stats.damage = 100;
    save.party[0].stats.hit_rate = 100;
    save.party[1].stats.damage = 100;
    save.party[1].stats.hit_rate = 100;

    // --- TEST 1: Smart Retargeting ON ---
    {
        QoLSettings qol;
        qol.apply_preset(GameplayPreset::MODERN_ENHANCED);
        FF1_ASSERT(qol.retarget_mode == RetargetMode::SMART_RETARGET);

        BattleEngine battle(loader, rng);
        battle.set_qol_settings(&qol);
        battle.start_battle(save, 0); // Formation 0 (multiple Imps)

        // Ensure at least 2 monsters exist
        FF1_ASSERT(battle.get_monsters().size() >= 2);

        // Both Hero 0 and Hero 1 target Monster 0
        std::array<BattleAction, 4> actions = {
            BattleAction{ActionType::ATTACK, 0, true, 0, 0},
            BattleAction{ActionType::ATTACK, 1, true, 0, 0},
            BattleAction{ActionType::ATTACK, 2, true, 0, 0},
            BattleAction{ActionType::ATTACK, 3, true, 0, 0}
        };

        battle.process_turn(actions, save);

        // Monster 0 should be dead (slain by Hero 0), and Monster 1 should have taken damage from Hero 1's retargeted attack!
        FF1_ASSERT(!battle.get_monsters()[0].alive);
        // Under smart retarget, Hero 1 should have redirected to Monster 1 (which is now dead or damaged)
        FF1_ASSERT(!battle.get_monsters()[1].alive || battle.get_monsters()[1].hp < battle.get_monsters()[1].max_hp);
        std::cout << "  -> Smart Retargeting successfully redirected Hero 2 to living Monster 1!" << std::endl;
    }

    // --- TEST 2: Purist Authentic NES (Retargeting OFF -> Ineffective) ---
    {
        QoLSettings qol;
        qol.apply_preset(GameplayPreset::PURIST_1987);
        FF1_ASSERT(qol.retarget_mode == RetargetMode::AUTHENTIC_NES);

        BattleEngine battle(loader, rng);
        battle.set_qol_settings(&qol);
        battle.start_battle(save, 0);

        FF1_ASSERT(battle.get_monsters().size() >= 2);
        uint16_t m1_initial_hp = battle.get_monsters()[1].hp;

        // Both Hero 0 and Hero 1 target Monster 0
        std::array<BattleAction, 4> actions = {
            BattleAction{ActionType::ATTACK, 0, true, 0, 0},
            BattleAction{ActionType::ATTACK, 1, true, 0, 0},
            BattleAction{ActionType::ATTACK, 2, true, 0, 0},
            BattleAction{ActionType::ATTACK, 3, true, 0, 0}
        };

        battle.process_turn(actions, save);

        // Monster 0 slain by Hero 0
        FF1_ASSERT(!battle.get_monsters()[0].alive);
        // Under Purist NES, Monster 1 should NOT be hit by Hero 1 (remains untouched at initial HP)
        FF1_ASSERT(battle.get_monsters()[1].hp == m1_initial_hp);
        std::cout << "  -> Purist NES Mode preserved authentic Ineffective behavior on slain target!" << std::endl;
    }

    std::cout << "  -> SUCCESS: Smart Retargeting and Purist NES modes fully validated." << std::endl;
}

void test_auto_battle_repeat() {
    std::cout << "Running Test: Auto-Battle Repeat Turn..." << std::endl;
    DataLoader loader;
    loader.load_all();
    RNG rng;

    std::array<ClassType, 4> classes = {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE};
    std::array<std::string, 4> names = {"WAR", "THI", "WHM", "BLM"};
    GameSaveData save = IntroEngine::create_new_game_party(classes, names);

    BattleEngine battle(loader, rng);
    QoLSettings qol;
    qol.apply_preset(GameplayPreset::MODERN_ENHANCED);
    battle.set_qol_settings(&qol);

    battle.start_battle(save, 0);
    FF1_ASSERT(!battle.has_last_round_actions());

    // Round 1 Actions
    std::array<BattleAction, 4> actions = {
        BattleAction{ActionType::ATTACK, 0, true, 0, 0},
        BattleAction{ActionType::ATTACK, 1, true, 0, 0},
        BattleAction{ActionType::ATTACK, 2, true, 0, 0},
        BattleAction{ActionType::ATTACK, 3, true, 0, 0}
    };
    battle.process_turn(actions, save);

    FF1_ASSERT(battle.has_last_round_actions());

    // Test repeat_last_round_actions
    bool repeated = battle.repeat_last_round_actions(save);
    FF1_ASSERT(repeated);
    FF1_ASSERT(battle.get_state() == BattleState::ROUND_EXECUTION);

    std::cout << "  -> SUCCESS: Auto-Battle round repetition verified." << std::endl;
}

void test_frame_timer_fast_forward() {
    std::cout << "Running Test: FrameTimer Speed Multipliers..." << std::endl;
    FrameTimer timer(60.0);

    FF1_ASSERT(timer.get_speed_multiplier() == 1.0f);
    timer.set_speed_multiplier(3.0f);
    FF1_ASSERT(timer.get_speed_multiplier() == 3.0f);
    timer.set_speed_multiplier(1.0f);
    FF1_ASSERT(timer.get_speed_multiplier() == 1.0f);

    std::cout << "  -> SUCCESS: FrameTimer fast-forward scaling verified." << std::endl;
}

int main() {
    std::cout << "==========================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Phase 2 QoL Verification" << std::endl;
    std::cout << "==========================================" << std::endl;

    test_smart_retargeting();
    test_auto_battle_repeat();
    test_frame_timer_fast_forward();

    std::cout << "==========================================" << std::endl;
    std::cout << "ALL PHASE 2 QUALITY-OF-LIFE TESTS PASSED!" << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
