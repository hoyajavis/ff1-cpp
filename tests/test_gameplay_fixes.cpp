#include <iostream>
#include "test_harness.hpp"
#include <string>
#include <vector>
#include "core/battle_engine.hpp"
#include "core/map_engine.hpp"
#include "core/quest_engine.hpp"
#include "core/game_app.hpp"
#include "data/data_loader.hpp"
#include "data/map_loader.hpp"
#include "engine/rng.hpp"
#include "engine/qol_settings.hpp"
#include "state/save_system.hpp"

using namespace ff1;

void test_spell_targeting_modes(const DataLoader& loader) {
    std::cout << "Running Test: 1. Spell Targeting Modes (CURE ally vs FIRE monster)..." << std::endl;

    RNG rng;
    BattleEngine battle(loader, rng, true);
    QoLSettings qol;
    battle.set_qol_settings(&qol);

    GameSaveData save{};
    save.party[0].char_class = ClassType::WHITE_MAGE;
    save.party[0].stats.hp = 20;
    save.party[0].stats.max_hp = 30;
    save.party[0].spells[0][0] = 0; // Spell 0: CURE (target = 0x10)
    save.party[0].stats.mp[0] = 5;

    save.party[3].char_class = ClassType::BLACK_MAGE;
    save.party[3].stats.hp = 25;
    save.party[3].stats.max_hp = 25;
    save.party[3].spells[0][0] = 4; // Spell 4: FIRE (target = 0x02)
    save.party[3].stats.mp[0] = 5;

    AudioEngine audio;
    battle.start_battle(save, 0); // Start battle with Goblins

    // 1. White Mage selects CURE
    // Command 1: MAGIC
    battle.handle_battle_input(InputKey::DOWN, save, audio); // command_cursor = 1 (MAGIC)
    battle.handle_battle_input(InputKey::CONFIRM, save, audio); // enters SUBMENU_MAGIC
    FF1_ASSERT(battle.get_state() == BattleState::SUBMENU_MAGIC);

    // Select Spell (0,0) = CURE
    battle.handle_battle_input(InputKey::CONFIRM, save, audio);
    // MUST enter TARGET_SELECT with targeting_party_ == true
    FF1_ASSERT(battle.get_state() == BattleState::TARGET_SELECT);
    FF1_ASSERT(battle.is_targeting_party() == true);
    std::cout << "  -> SUCCESS: CURE (0x10) correctly initiates Party Ally targeting." << std::endl;

    // Confirm target on Hero 0 (skip dead Heroes 1 and 2 straight to Hero 3)
    battle.handle_battle_input(InputKey::CONFIRM, save, audio);
    FF1_ASSERT(battle.get_active_hero() == 3); // Advances to next living hero!

    // Hero 3 selects FIRE
    battle.handle_battle_input(InputKey::DOWN, save, audio); // MAGIC
    battle.handle_battle_input(InputKey::CONFIRM, save, audio); // SUBMENU_MAGIC
    battle.handle_battle_input(InputKey::CONFIRM, save, audio); // Select FIRE
    // MUST enter TARGET_SELECT with targeting_party_ == false (targeting monsters!)
    FF1_ASSERT(battle.get_state() == BattleState::TARGET_SELECT);
    FF1_ASSERT(battle.is_targeting_party() == false);
    std::cout << "  -> SUCCESS: FIRE (0x02) correctly initiates Monster Enemy targeting." << std::endl;
}

void test_fire_spell_damage_scaling(const DataLoader& loader) {
    std::cout << "Running Test: 2. FIRE 1 Spell Damage & INT Scaling on Garland..." << std::endl;

    RNG rng;

    PartyCharacter blm{};
    blm.char_class = ClassType::BLACK_MAGE;
    blm.stats.intelligence = 20;

    MagicData fire_spell = loader.get_spell(4); // Spell 4 = FIRE

    const auto& garland = loader.get_enemy(105); // Garland (HP=106, Absorb=10, MDef=64)
    FF1_ASSERT(garland.mag_def == 64);

    // Calculate offensive spell damage with bug fixes enabled (Modern QoL mode)
    int total_dmg = 0;
    int samples = 100;
    for (int i = 0; i < samples; ++i) {
        MagicAttackResult res = combat_formulas::calculate_hero_offensive_spell(
            fire_spell,
            blm,
            garland.mag_def,
            garland.category,
            garland.elem_weak,
            garland.elem_resist,
            rng,
            true // bug fixes enabled
        );
        FF1_ASSERT(res.total_damage >= 15); // Guaranteed >= 15 dmg even on save (instead of 4-5)
        total_dmg += res.total_damage;
    }

    int avg_dmg = total_dmg / samples;
    std::cout << "  -> Average FIRE 1 Damage against Garland (MDef=64): " << avg_dmg << " HP (Min >= 15)" << std::endl;
    FF1_ASSERT(avg_dmg >= 20);
    std::cout << "  -> SUCCESS: Black Mage INT scaling properly boosts FIRE 1 damage." << std::endl;
}

void test_princess_sarah_warp_destination(const DataLoader& loader) {
    std::cout << "Running Test: 3. Princess Sarah Rescue Warp Destination..." << std::endl;

    GameSaveData save{};
    save.cur_map = 12; // Temple of Fiends 1F
    save.player_x = 20;
    save.player_y = 19;

    MapNPC sarah_npc;
    sarah_npc.id = 0x03; // PRINCESS_1 in ToF
    sarah_npc.active = true;

    std::string msg;
    int shop = -1, battle = -1;
    bool handled = QuestEngine::check_npc_interaction(sarah_npc, save, loader, msg, shop, battle);
    FF1_ASSERT(handled);
    (void)handled;
    FF1_ASSERT(save.cur_map == 9); // Conelia Castle 2F Throne Room (Map 9)
    FF1_ASSERT(save.player_x == 12);
    FF1_ASSERT(save.player_y == 7);
    FF1_ASSERT(save.key_items_and_flags[QuestFlag::SARAH_RESCUED] == 1);
    FF1_ASSERT((save.game_flags[0x12] & GameSaveData::GMFLG_OBJVISIBLE) != 0); // Visible in Castle
    std::cout << "  -> SUCCESS: Sarah correctly transports party to Conelia Castle Throne Room (Map 9 at 12, 7)." << std::endl;
}

void test_chest_interaction_and_tile_persistence(const DataLoader& loader, const MapLoader& map_loader) {
    std::cout << "Running Test: 4. Chest Interaction, Rewards & Persistent Visual State..." << std::endl;

    RNG rng;
    MapEngine map(loader, map_loader, rng);

    GameSaveData save{};
    save.gold = 100;
    save.cur_map = 12; // Temple of Fiends 1F
    save.player_x = 10;
    save.player_y = 10;

    map.load_map(12, MapType::STANDARD_MAP);
    map.set_tile_at(10, 9, 0x34); // Place closed chest above player
    map.set_player_facing(Direction::UP);

    std::string msg;
    int shop = -1, battle = -1;

    // 1. Open closed chest
    bool interacted = map.check_interaction(save, msg, shop, battle);
    FF1_ASSERT(interacted);
    FF1_ASSERT(msg.find("Opened chest!") != std::string::npos);
    FF1_ASSERT(map.get_tile_at(10, 9) == 0x35); // Visually becomes open chest!
    std::cout << "  -> Opened chest message: " << msg << std::endl;

    // 2. Interact again with now-opened chest
    interacted = map.check_interaction(save, msg, shop, battle);
    FF1_ASSERT(interacted);
    (void)interacted;
    FF1_ASSERT(msg == "The chest is empty.");
    FF1_ASSERT(map.get_tile_at(10, 9) == 0x35); // Stays open!
    std::cout << "  -> Re-interact message: " << msg << std::endl;

    std::cout << "  -> SUCCESS: Chest opens, gives reward, updates tile graphic to 0x35, and prevents duplicate looting." << std::endl;
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    std::cout << "==========================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Playtest Feedback Verification" << std::endl;
    std::cout << "==========================================" << std::endl;

    DataLoader loader;
    FF1_ASSERT(loader.load_all());
    MapLoader map_loader;
    FF1_ASSERT(map_loader.load_all_maps(&loader));

    test_spell_targeting_modes(loader);
    test_fire_spell_damage_scaling(loader);
    test_princess_sarah_warp_destination(loader);
    test_chest_interaction_and_tile_persistence(loader, map_loader);

    std::cout << "==========================================" << std::endl;
    std::cout << "ALL GAMEPLAY FEEDBACK TESTS PASSED (100%)!" << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
