#include "test_harness.hpp"
#include "core/battle_ai.hpp"
#include "core/battle_engine.hpp"
#include "core/camping_system.hpp"
#include "core/combat_formulas.hpp"
#include "core/equipment_manager.hpp"
#include "core/intro_engine.hpp"
#include "core/map_engine.hpp"
#include "core/menu_engine.hpp"
#include "core/minigame_engine.hpp"
#include "core/quest_engine.hpp"
#include "core/shop_engine.hpp"
#include "core/spell_inventory.hpp"
#include "data/data_loader.hpp"
#include "data/map_loader.hpp"
#include "engine/audio_engine.hpp"
#include "engine/automap.hpp"
#include "engine/battle_fx.hpp"
#include "engine/crt_pipeline.hpp"
#include "engine/renderer.hpp"
#include "ui/font.hpp"
#include "ui/pixel_surface.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

using namespace ff1;

namespace {

static int count_inversions(const std::array<uint8_t, 16>& board) {
    int inv = 0;
    for (int i = 0; i < 16; ++i) {
        if (board[i] == 0) continue;
        for (int j = i + 1; j < 16; ++j) {
            if (board[j] != 0 && board[i] > board[j]) {
                inv++;
            }
        }
    }
    return inv;
}

static bool is_15_puzzle_solvable(const std::array<uint8_t, 16>& board) {
    int empty_row_from_bottom = 0;
    for (int i = 0; i < 16; ++i) {
        if (board[i] == 0) {
            empty_row_from_bottom = 4 - (i / 4);
            break;
        }
    }
    int inv = count_inversions(board);
    // For even width (4): solvable iff (empty_row_from_bottom is odd && inv is even)
    // or (empty_row_from_bottom is even && inv is odd).
    return ((empty_row_from_bottom % 2) == 1) ? ((inv % 2) == 0) : ((inv % 2) == 1);
}

static void test_combat_formulas_and_buffs(const DataLoader& loader) {
    std::cout << "[Phase 2 Test 1] Combat formulas, buffs, AI & spell integrity..." << std::endl;

    RNG rng;
    // 1A: Monster blind reduces hit chance by 40
    int blind_hits = 0;
    int clear_hits = 0;
    for (int i = 0; i < 200; ++i) {
        RNG r1;
        RNG r2;
        for (int k = 0; k < i; ++k) { r1.next_byte(); r2.next_byte(); }
        auto clear_res = combat_formulas::calculate_monster_attack(1, 100, 10, 0, 0, 50, 0, r1, false);
        auto blind_res = combat_formulas::calculate_monster_attack(1, 100, 10, 0, 0, 50, 0, r2, true);
        if (!clear_res.is_miss) clear_hits++;
        if (!blind_res.is_miss) blind_hits++;
    }
    FF1_ASSERT(blind_hits < clear_hits);

    // 1B: Purist unarmed crit_rate (0xFF -> 0) never triggers forced crit
    PartyCharacter monk;
    monk.char_class = ClassType::BLACK_BELT;
    monk.level = 5;
    monk.stats.hit_rate = 80;
    monk.stats.damage = 10;
    monk.weapons = {0xFF, 0xFF, 0xFF, 0xFF};
    monk.weapon_equipped = {false, false, false, false};
    int purist_crits = 0;
    for (int i = 0; i < 64; ++i) {
        RNG r;
        for (int k = 0; k < i; ++k) r.next_byte();
        auto res = combat_formulas::calculate_hero_attack(
            monk, 0, 0, false, r, false
        );
        if (res.is_crit) purist_crits++;
    }
    FF1_ASSERT(purist_crits == 0);

    // 1C: HARM (effect 0x02) hits UNDEAD (0x08), ineffective on non-undead
    MagicData harm;
    harm.effect = 0x02;
    harm.effectivity = 20;
    harm.hit_rate = 255;
    harm.element = 0;
    RNG r_harm;
    auto undead_res = combat_formulas::calculate_hero_offensive_spell(
        harm, monk, 0, static_cast<uint8_t>(Category::UNDEAD), 0, 0, r_harm, true
    );
    auto non_undead_res = combat_formulas::calculate_hero_offensive_spell(
        harm, monk, 0, 0x01, 0, 0, r_harm, true
    );
    FF1_ASSERT(!undead_res.is_ineffective && undead_res.total_damage > 0);
    FF1_ASSERT(non_undead_res.is_ineffective);

    // 1D: Monster status skill fallback (effect 0x03 uses effectivity when spell_id not hardcoded)
    MagicData mskill;
    mskill.effect = 0x03;
    mskill.effectivity = Status::POISON;
    mskill.hit_rate = 255;
    mskill.element = 0;
    RNG r_skill;
    auto sres = combat_formulas::calculate_status_spell(mskill, 70, 0, 0, 100, r_skill, true);
    FF1_ASSERT(sres.status_inflicted == Status::POISON);

    // 1E: Boss flee immunity (enemy_id >= 119) & Silence suppresses monster magic
    GameSaveData save = IntroEngine::create_new_game_party(
        {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE},
        {"WAR", "THI", "WHM", "BLM"}
    );
    ActiveMonster boss;
    boss.enemy_id = 120;
    boss.hp = 1;
    boss.max_hp = 500;
    boss.morale = 0;
    boss.ai_id = 0;
    bool cur4_used = false;
    for (int i = 0; i < 64; ++i) {
        auto d = BattleAI::decide_action(boss, 0, save, loader, rng, cur4_used, false);
        FF1_ASSERT(d.action_type != MonsterActionType::RUN);
    }

    ActiveMonster caster;
    caster.enemy_id = 10;
    caster.hp = 100;
    caster.max_hp = 100;
    caster.morale = 200;
    caster.ai_id = 1; // Has magic script
    caster.status_ailments = Status::SILENCE;
    for (int i = 0; i < 64; ++i) {
        auto d = BattleAI::decide_action(caster, 0, save, loader, rng, cur4_used, true);
        FF1_ASSERT(d.action_type != MonsterActionType::MAGIC);
    }

    // 1F: SpellInventory enforces tier matching on assign & move
    save.party[2].spells = {};
    for (auto& tier : save.party[2].spells) tier.fill(0xFF);
    int copy_idx = SpellInventory::add_copy(save, 0); // CURE (tier 0)
    FF1_ASSERT(copy_idx >= 0);
    FF1_ASSERT(!SpellInventory::assign(save, copy_idx, 2, 1, 0)); // wrong tier
    FF1_ASSERT(SpellInventory::assign(save, copy_idx, 2, 0, 0));  // right tier
    FF1_ASSERT(!SpellInventory::move(save, copy_idx, 2, 2, 0));   // wrong target tier

    // 1G: Battle buff isolation, 0-MP rejection, LIFE targeting on dead hero
    QoLSettings qol;
    qol.fix_nes_spell_bugs = true;
    BattleEngine battle(loader, rng, &qol);
    save.party[1].stats.mp.fill(0);
    battle.start_battle(save, 0, 0x01, MapType::OVERWORLD);
    uint8_t base_dmg = save.party[0].stats.damage;
    battle.execute_magic(1, true, 14 /* TMPR */, 0, save); // 0 MP -> rejected
    FF1_ASSERT(battle.get_hero_buffs(0).damage == 0);
    FF1_ASSERT(save.party[0].stats.damage == base_dmg);

    save.party[1].stats.mp[1] = 2;
    battle.execute_magic(1, true, 14 /* TMPR */, 0, save);
    FF1_ASSERT(battle.get_hero_buffs(0).damage == 14);
    FF1_ASSERT(save.party[0].stats.damage == base_dmg); // never mutates save

    // Starting a new battle clears battle buffs
    battle.start_battle(save, 0, 0x01, MapType::OVERWORLD);
    FF1_ASSERT(battle.get_hero_buffs(0).damage == 0);

    // 1H: CampingSystem rejects dead/stoned caster
    save.party[2].stats.mp[0] = 3;
    save.party[2].status_ailments = Status::STONE;
    std::string msg;
    FF1_ASSERT(!CampingSystem::cast_field_spell(save.party[2], 0, 0, save, 0, msg));
    FF1_ASSERT(save.party[2].stats.mp[0] == 3);
}

static void test_world_shop_equip_menu_minigame(const DataLoader& loader) {
    std::cout << "[Phase 2 Test 2] Shop, Equipment, Minigame, Menu & Item entries..." << std::endl;

    AudioEngine audio;
    GameSaveData save = IntroEngine::create_new_game_party(
        {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE},
        {"WAR", "THI", "WHM", "BLM"}
    );

    // 2A: ShopEngine rejects invalid shop_id == 0 when ROM shops are loaded
    ShopEngine shop;
    shop.open_shop(0, loader, save);
    FF1_ASSERT(shop.get_shop_mode() == ShopMode::NONE);
    FF1_ASSERT(shop.get_shop_dialogue().find("closed") != std::string::npos);

    // Rejects quantity == 0 and uint32 overflow
    shop.open_shop(1, loader, save);
    FF1_ASSERT(!ShopEngine::buy_item(0, save, 60, 0));
    FF1_ASSERT(!ShopEngine::buy_item(0, save, 0x80000000u, 3));

    // 2B: trade_equipment_slots clears both equipped flags (prevents dual-equip)
    save.party[0].weapons = {1, 2, 0xFF, 0xFF};
    save.party[0].weapon_equipped = {true, false, false, false};
    save.party[1].weapons = {3, 0xFF, 0xFF, 0xFF};
    save.party[1].weapon_equipped = {true, false, false, false};
    EquipmentManager::trade_equipment_slots(save.party[0], 0, save.party[1], 0, loader);
    FF1_ASSERT(!save.party[0].weapon_equipped[0]);
    FF1_ASSERT(!save.party[1].weapon_equipped[0]);
    FF1_ASSERT(save.party[0].weapons[0] == 3);
    FF1_ASSERT(save.party[1].weapons[0] == 1);

    // 2C: 15-puzzle start_game() produces a solvable even-parity board with 0 moves
    MiniGameEngine minigame;
    minigame.start_game();
    FF1_ASSERT(minigame.get_move_count() == 0);
    FF1_ASSERT(is_15_puzzle_solvable(minigame.get_board()));

    // 2D: Unified MenuEngine::build_item_menu_entries includes Mana Crystals (id 6)
    save.consumables = {};
    save.consumables.heal_potions = 2;
    save.consumables.mana_crystals = 3;
    auto all_entries = MenuEngine::build_item_menu_entries(save, ItemTab::ALL);
    FF1_ASSERT(all_entries.size() == 2);
    FF1_ASSERT(all_entries[0].consumable_id == 0);
    FF1_ASSERT(all_entries[1].consumable_id == 6);

    // 2E: Encounter formation check uses real VehicleType bitmasks (SHIP=4, CANOE=2)
    auto ship_fmt = loader.get_random_encounter_formation(MapType::OVERWORLD, 0, 0, 0, static_cast<uint8_t>(VehicleType::SHIP), 42);
    auto canoe_fmt = loader.get_random_encounter_formation(MapType::OVERWORLD, 0, 0, 0, static_cast<uint8_t>(VehicleType::CANOE), 42);
    (void)ship_fmt;
    (void)canoe_fmt;

    // 2F: MapEngine loads without crashing with save pointer sync
    MapLoader map_loader;
    map_loader.load_all_maps(&loader);
    RNG map_rng;
    MapEngine map(loader, map_loader, map_rng);
    map.load_map(1, MapType::STANDARD_MAP, &save);
    map.sync_npcs_with_save(save);
}

static void test_ui_font_fx_renderer_intro_crt(const DataLoader& loader) {
    std::cout << "[Phase 2 Test 3] Font glyphs, BattleFX elements, Renderer 480x270, IntroEngine & CRT..." << std::endl;

    // 3A: Font renders ASCII 96 (`), 123 ({), 124 (|), 125 (}), 126 (~)
    std::vector<uint32_t> fbuf(80 * 16, 0xFF000000);
    PixelSurface fsurf(fbuf.data(), fbuf.size(), 80, 16, 80, 0, 0);
    const std::string symbols = "`{|}~";
    for (size_t i = 0; i < symbols.size(); ++i) {
        std::fill(fbuf.begin(), fbuf.end(), 0xFF000000);
        Font::draw_string_px(fsurf, 0, 0, std::string(1, symbols[i]), 0xFFFFFFFF);
        bool drew_pixel = false;
        for (uint32_t px : fbuf) {
            if (px == 0xFFFFFFFF) { drew_pixel = true; break; }
        }
        FF1_ASSERT(drew_pixel);
    }

    // 3B: BattleFX element colors: 0x10 = Fire orange (0xFFFFA657), 0x40 = Lightning yellow (0xFFFFDF5D)
    BattleFXManager fx;
    fx.spawn_spell_particles(50.0f, 50.0f, 0x10, 8);
    bool saw_fire = false;
    for (const auto& p : fx.get_particles()) {
        if (p.color == 0xFFFFA657) { saw_fire = true; break; }
    }
    FF1_ASSERT(saw_fire);

    fx.clear();
    fx.spawn_spell_particles(50.0f, 50.0f, 0x40, 8);
    bool saw_lit = false;
    for (const auto& p : fx.get_particles()) {
        if (p.color == 0xFFFFDF5D) { saw_lit = true; break; }
    }
    FF1_ASSERT(saw_lit);

    // 3C: Renderer 480x270 right sidebar is anchored at width_ - 84 = 396 (not 342)
    Renderer renderer(480, 270);
    renderer.clear(0xFF123456);
    GameSaveData save = IntroEngine::create_new_game_party(
        {ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE},
        {"WAR", "THI", "WHM", "BLM"}
    );
    MapLoader map_loader;
    map_loader.load_all_maps(&loader);
    RNG map_rng;
    MapEngine map(loader, map_loader, map_rng);
    map.load_map(0, MapType::OVERWORLD, &save);
    AutoMap automap;
    QoLSettings qol;
    qol.ambient_party_vitals_hud = true;
    qol.ambient_dungeon_automap = true;
    renderer.render_widescreen_sidebars(save, map, automap, &qol);
    const uint32_t* buf = renderer.get_buffer();
    // x = 350 is inside the old buggy sidebar (342..425) -> must remain untouched at 480x270
    FF1_ASSERT(buf[100 * 480 + 350] == 0xFF123456);
    // x = 395 is the new divider (right_x - 1), x = 396 is panel bg, down to row 269
    FF1_ASSERT(buf[269 * 480 + 395] == 0xFF30363D);
    FF1_ASSERT(buf[269 * 480 + 396] == 0xFF0D1117);

    // 3D: IntroEngine CRT preset wraps across all 7 presets, START completes CUSTOM_CONFIG,
    //     and QOL_UI includes controller_prompt_style at index 8 (quicksave at 9, DONE at 10).
    IntroEngine intro;
    intro.set_qol_settings(&qol);
    intro.set_state(IntroState::CUSTOM_CONFIG);
    qol.crt_preset = CRTPreset::CRISP_PIXELS_OFF;
    intro.handle_input(InputKey::LEFT, false);
    FF1_ASSERT(qol.crt_preset == CRTPreset::CRT_LOTTES_CURVED);
    intro.handle_input(InputKey::RIGHT, false);
    FF1_ASSERT(qol.crt_preset == CRTPreset::CRISP_PIXELS_OFF);

    // Switch tab to QOL_UI (3 SELECT presses from DISPLAY)
    intro.handle_input(InputKey::SELECT, false); // AUDIO
    intro.handle_input(InputKey::SELECT, false); // GAMEPLAY
    intro.handle_input(InputKey::SELECT, false); // QOL_UI
    for (int i = 0; i < 8; ++i) intro.handle_input(InputKey::DOWN, false);
    qol.controller_prompt_style = ControllerPromptStyle::XBOX;
    intro.handle_input(InputKey::RIGHT, false);
    FF1_ASSERT(qol.controller_prompt_style == ControllerPromptStyle::PLAYSTATION);

    intro.handle_input(InputKey::DOWN, false); // index 9: quicksave_mode
    qol.quicksave_mode = QuicksaveMode::SUSPEND;
    intro.handle_input(InputKey::RIGHT, false);
    FF1_ASSERT(qol.quicksave_mode == QuicksaveMode::PERSISTENT);

    // START exits CUSTOM_CONFIG immediately
    intro.handle_input(InputKey::START, false);
    FF1_ASSERT(intro.get_state() == IntroState::PARTY_CREATION_CLASS);

    // 3E: CRTPipeline processes all presets cleanly with cached LUTs & triad counters
    constexpr int W = 32, H = 24;
    std::vector<uint32_t> src(W * H, 0xFFC0C0C0);
    std::vector<uint32_t> dst(W * H, 0x00000000);
    for (int p = 0; p <= static_cast<int>(CRTPreset::CRT_LOTTES_CURVED); ++p) {
        auto preset = static_cast<CRTPreset>(p);
        auto params = CRTPipeline::get_preset_params(preset);
        std::fill(dst.begin(), dst.end(), 0);
        CRTPipeline::process_frame(src.data(), dst.data(), W, H, preset, params);
        // Center pixel must be populated (non-zero alpha)
        FF1_ASSERT((dst[(H / 2) * W + (W / 2)] & 0xFF000000) == 0xFF000000);
    }
}

} // namespace

int main() {
    DataLoader loader;
    FF1_ASSERT(loader.load_all());

    test_combat_formulas_and_buffs(loader);
    test_world_shop_equip_menu_minigame(loader);
    test_ui_font_fx_renderer_intro_crt(loader);

    std::cout << "ALL PHASE 2 GAMEPLAY INTEGRITY TESTS PASSED!" << std::endl;
    return 0;
}
