#include "test_harness.hpp"
#include "core/battle_engine.hpp"
#include "core/battle_turn_queue.hpp"
#include "core/cutscene_engine.hpp"
#include "core/intro_engine.hpp"
#include "core/map_engine.hpp"
#include "core/shop_engine.hpp"
#include "core/triage_helper.hpp"
#include "data/data_loader.hpp"
#include "data/game_data_utils.hpp"
#include "data/map_loader.hpp"
#include "engine/audio_engine.hpp"
#include "engine/audio_synth.hpp"
#include "ui/hud_widgets.hpp"

#include <array>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

using namespace ff1;

static void test_battle_visual_state_and_turn_queue(const DataLoader& loader) {
    std::cout << "[Phase 3 Test 1] BattleVisualState reset & BattleTurnQueue wiring..." << std::endl;

    RNG rng;
    BattleEngine battle(loader, rng, true);
    GameSaveData save = IntroEngine::create_new_game_party(
        {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE},
        {"WAR", "THI", "WHM", "BLM"}
    );

    battle.start_battle(save, 0, 0x01, MapType::OVERWORLD);
    battle.get_visual_state().fx_mgr.spawn_slash(40.0f, 40.0f);
    battle.get_visual_state().billboard_mgr.spawn_damage(40.0f, 40.0f, 12, 1, false);
    battle.get_visual_state().last_anim_timer = 7;
    FF1_ASSERT(!battle.get_visual_state().fx_mgr.get_particles().empty());
    FF1_ASSERT(!battle.get_visual_state().billboard_mgr.get_billboards().empty());

    // Starting a new battle must clear visual state cleanly
    battle.start_battle(save, 0, 0x01, MapType::OVERWORLD);
    FF1_ASSERT(battle.get_visual_state().fx_mgr.get_particles().empty());
    FF1_ASSERT(battle.get_visual_state().billboard_mgr.get_billboards().empty());
    FF1_ASSERT(battle.get_visual_state().last_anim_timer == -1);

    // BattleTurnQueue surprise filtering and DEFEND priority 255
    BattleTurnQueue queue;
    std::array<BattleAction, 4> actions = {
        BattleAction{ActionType::DEFEND, 0, true, 0, 0},
        BattleAction{ActionType::ATTACK, 1, true, 0, 0},
        BattleAction{ActionType::ATTACK, 2, true, 0, 0},
        BattleAction{ActionType::ATTACK, 3, true, 0, 0}
    };
    ActiveMonster m;
    m.enemy_id = 1;
    m.hp = 10;
    m.alive = true;
    m.evade = 10;
    std::vector<ActiveMonster> monsters = {m};

    queue.build_queue(actions, monsters, save, loader, rng, SurpriseType::PREEMPTIVE);
    FF1_ASSERT(queue.size() == 4);
    FF1_ASSERT(queue.get_entries()[0].is_party && queue.get_entries()[0].actor_idx == 0);
    FF1_ASSERT(queue.get_entries()[0].initiative == 255);
    for (const auto& e : queue.get_entries()) {
        FF1_ASSERT(e.is_party);
    }

    queue.build_queue(actions, monsters, save, loader, rng, SurpriseType::AMBUSH);
    FF1_ASSERT(queue.size() == 1);
    FF1_ASSERT(!queue.get_entries()[0].is_party);
}

static void test_audio_fade_restart_and_synth() {
    std::cout << "[Phase 3 Test 2] AudioSynth stop_track lock, replay after fade-out & fixed noise array..." << std::endl;

    AudioSynth synth;
    // Empty track safe check
    synth.stop_track();
    FF1_ASSERT(!synth.is_track_playing());

    // Triggering multi-stage noise SFX must not allocate or crash
    synth.trigger_sfx(SoundEffect::PLAYER_ATTACK, 0.0f);
    std::vector<int16_t> pcm(735 * 2 * 20, 0);
    synth.generate_samples(pcm.data(), 735 * 20, 1.0f, 1.0f, 1.0f, AudioMode::ENHANCED_VRC6);

    // Fade-out terminates playback and clears is_track_playing()
    synth.start_bgm_fade_out(2);
    synth.generate_samples(pcm.data(), 735 * 5, 1.0f, 1.0f, 1.0f, AudioMode::ENHANCED_VRC6);
    FF1_ASSERT(!synth.is_track_playing());
}

static void test_core_edge_cases(const DataLoader& loader) {
    std::cout << "[Phase 3 Test 3] Triage STONE guard, Cutscene clamp, RED_MAGE MP & canonical tables..." << std::endl;

    // 3A: RED_MAGE starts with 2 Tier-1 MP
    GameSaveData save = IntroEngine::create_new_game_party(
        {ClassType::RED_MAGE, ClassType::WARRIOR, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE},
        {"RED", "WAR", "WHM", "BLM"}
    );
    FF1_ASSERT(save.party[0].stats.max_mp[0] == 2 && save.party[0].stats.mp[0] == 2);

    // 3B: triage_helper refuses stoned caster and skips stoned target
    save.consumables = {};
    save.party[2].stats.hp = save.party[2].stats.max_hp;
    save.party[2].status_ailments = Status::STONE;
    save.party[2].spells[0][0] = 0; // CURE
    save.party[2].stats.mp[0] = 3;
    save.party[1].stats.hp = 1;
    auto tres = perform_party_triage(save);
    FF1_ASSERT(!tres.executed);
    FF1_ASSERT(save.party[2].stats.mp[0] == 3);
    FF1_ASSERT(save.party[1].stats.hp == 1);

    // 3C: CutsceneEngine ends cleanly at max_frames without wrapping subtitle to 0
    CutsceneEngine cutscene;
    cutscene.start_cutscene(CutsceneType::OPENING_BRIDGE);
    for (int i = 0; i < 299; ++i) cutscene.update();
    FF1_ASSERT(cutscene.is_playing());
    FF1_ASSERT(cutscene.get_current_subtitle() == "Restoring peace to the world.");
    cutscene.update(); // frame 300 == max_frames
    FF1_ASSERT(!cutscene.is_playing());

    // 3D: MapLoader names match canonical data_utils::get_standard_map_name for all 64 maps
    MapLoader map_loader;
    map_loader.load_all_maps(&loader);
    for (uint8_t m = 0; m < 64; ++m) {
        FF1_ASSERT(map_loader.get_standard_map(m).name == data_utils::get_standard_map_name(m));
    }

    // 3E: Authentic ROM battle backdrop IDs (Gurgu 14 = 13, Ice 15 = 11, Floating 41 = 7, Sea 25 = 10)
    FF1_ASSERT(loader.get_battle_backdrop_id(0, 14, MapType::STANDARD_MAP) == 13);
    FF1_ASSERT(loader.get_battle_backdrop_id(0, 15, MapType::STANDARD_MAP) == 11);
    FF1_ASSERT(loader.get_battle_backdrop_id(0, 41, MapType::STANDARD_MAP) == 7);
    FF1_ASSERT(loader.get_battle_backdrop_id(0, 25, MapType::STANDARD_MAP) == 10);

    // 3F: Peaceful maps with ROM encounter rate == 0 return false (never 8/256 fallback)
    RNG rng;
    MapEngine map(loader, map_loader, rng);
    const auto& rates = loader.get_map_encounter_rates();
    if (rates.size() > 19 && rates[19] == 0) {
        map.load_map(19, MapType::STANDARD_MAP, &save); // Dwarven Cave
        for (int i = 0; i < 256; ++i) {
            FF1_ASSERT(!map.check_encounter(VehicleType::WALK));
        }
    }

    // 3G: Shared spell tier prices & Caravan BOTTLE price (50000)
    FF1_ASSERT(data_utils::get_spell_tier_price(0) == 100);
    FF1_ASSERT(data_utils::get_spell_tier_price(7) == 60000);
    ShopEngine shop;
    FF1_ASSERT(shop.get_item_price(ShopType::CARAVAN, 0, loader) == 50000);
    FF1_ASSERT(shop.get_item_price(ShopType::ITEM, 6, loader) == 50000);

    // 3H: Shared hud_widgets config entry builder & volume slider
    QoLSettings qol;
    auto disp = hud_widgets::build_config_entries(ConfigTab::DISPLAY, &qol, true);
    auto qol_ui = hud_widgets::build_config_entries(ConfigTab::QOL_UI, &qol, false);
    FF1_ASSERT(disp.size() == 5);
    FF1_ASSERT(qol_ui.size() == 10);
    FF1_ASSERT(hud_widgets::format_volume_slider(100, 5) == "[|||||] 100%");
}

int main() {
    DataLoader loader;
    FF1_ASSERT(loader.load_all());

    test_battle_visual_state_and_turn_queue(loader);
    test_audio_fade_restart_and_synth();
    test_core_edge_cases(loader);

    std::cout << "ALL PHASE 3 ARCHITECTURE & HYGIENE TESTS PASSED!" << std::endl;
    return 0;
}
