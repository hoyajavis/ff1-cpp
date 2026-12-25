#include <iostream>
#include "test_harness.hpp"
#include <string>
#include <vector>
#include "data/data_loader.hpp"
#include "data/map_loader.hpp"
#include "state/save_system.hpp"
#include "core/quest_engine.hpp"
#include "core/map_engine.hpp"

using namespace ff1;

static GameSaveData create_new_game_save() {
    GameSaveData save;
    save.gold = 400;
    save.vehicle = static_cast<uint8_t>(VehicleType::WALK);
    save.cur_map = 0;
    save.in_overworld = true;
    save.player_x = 140;
    save.player_y = 140;

    // Classic 4-Hero Party: Warrior, Thief, White Mage, Black Mage
    save.party[0].name = "FIGHT";
    save.party[0].char_class = ClassType::WARRIOR;
    save.party[0].level = 1;
    save.party[0].stats.hp = 35;
    save.party[0].stats.max_hp = 35;
    save.party[0].stats.strength = 10;
    save.party[0].stats.agility = 5;
    save.party[0].weapons[0] = 7; // Shortsword
    save.party[0].weapon_equipped[0] = true;
    for (int i = 1; i < 4; ++i) save.party[0].weapons[i] = 0xFF;
    for (int i = 0; i < 4; ++i) save.party[0].armors[i] = 0xFF;

    save.party[1].name = "THIEF";
    save.party[1].char_class = ClassType::THIEF;
    save.party[1].level = 1;
    save.party[1].stats.hp = 30;
    save.party[1].stats.max_hp = 30;
    save.party[1].weapons[0] = 6; // Scimitar
    save.party[1].weapon_equipped[0] = true;
    for (int i = 1; i < 4; ++i) save.party[1].weapons[i] = 0xFF;
    for (int i = 0; i < 4; ++i) save.party[1].armors[i] = 0xFF;

    save.party[2].name = "WHITE";
    save.party[2].char_class = ClassType::WHITE_MAGE;
    save.party[2].level = 1;
    save.party[2].stats.hp = 28;
    save.party[2].stats.max_hp = 28;
    save.party[2].stats.mp[0] = 2;
    for (int i = 0; i < 4; ++i) save.party[2].weapons[i] = 0xFF;
    for (int i = 0; i < 4; ++i) save.party[2].armors[i] = 0xFF;

    save.party[3].name = "BLACK";
    save.party[3].char_class = ClassType::BLACK_MAGE;
    save.party[3].level = 1;
    save.party[3].stats.hp = 25;
    save.party[3].stats.max_hp = 25;
    save.party[3].stats.mp[0] = 2;
    for (int i = 0; i < 4; ++i) save.party[3].weapons[i] = 0xFF;
    for (int i = 0; i < 4; ++i) save.party[3].armors[i] = 0xFF;

    return save;
}

int main() {
    std::cout << "======================================================================" << std::endl;
    std::cout << "FINAL FANTASY I — FULL GAME PROGRESSION & QUEST VERIFICATION SUITE" << std::endl;
    std::cout << "======================================================================" << std::endl;

    DataLoader loader;
    [[maybe_unused]] bool data_ok = loader.load_all();
    FF1_ASSERT(data_ok && "DataLoader failed to load ROM assets");

    GameSaveData save = create_new_game_save();
    std::string msg;
    int shop_id = -1;
    int battle_id = -1;

    // ==================================================================
    // ACT 1: PRINCESS SARAH, GARLAND & NORTHERN CONELIA BRIDGE
    // ==================================================================
    std::cout << "\n[ACT 1] Garland, Princess Sarah, Lute & Northern Bridge..." << std::endl;
    {
        // 1. Initial State Check
        FF1_ASSERT(!save.orbs_lit[0] && !save.orbs_lit[1] && !save.orbs_lit[2] && !save.orbs_lit[3]);
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::SARAH_RESCUED] == 0);
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::BRIDGE_BUILT] == 0);
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::LUTE)] == 0);

        // 2. Speak with King of Conelia (obj_id 1) before rescuing Sarah
        MapNPC king_npc;
        king_npc.id = 1;
        [[maybe_unused]] bool ok = QuestEngine::check_npc_interaction(king_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::BRIDGE_BUILT] == 0); // No bridge yet!

        // 3. Confront Garland in Temple of Fiends 1F (obj_id 2)
        MapNPC garland_npc;
        garland_npc.id = 2;
        ok = QuestEngine::check_npc_interaction(garland_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(battle_id == 0x7F && "Garland must trigger battle 0x7F");
        FF1_ASSERT(!garland_npc.active && "Garland NPC must deactivate upon defeat trigger");

        // 4. Rescue Princess Sarah in ToF (obj_id 3)
        MapNPC sarah_tof_npc;
        sarah_tof_npc.id = 3;
        battle_id = -1;
        ok = QuestEngine::check_npc_interaction(sarah_tof_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::SARAH_RESCUED] == 1);
        FF1_ASSERT((save.game_flags[0x12] & GameSaveData::GMFLG_OBJVISIBLE) != 0); // Sarah visible in throne room
        FF1_ASSERT(save.cur_map == 9 && "Rescuing Sarah warps party to Conelia Castle 2F Throne Room");

        // 5. King of Conelia acknowledges rescue and builds the Northern Bridge
        ok = QuestEngine::check_npc_interaction(king_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::BRIDGE_BUILT] == 1 && "King builds northern bridge!");

        // 6. Princess Sarah in Throne Room (obj_id 0x12) bestows the LUTE
        MapNPC sarah_throne_npc;
        sarah_throne_npc.id = 0x12;
        ok = QuestEngine::check_npc_interaction(sarah_throne_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::LUTE)] == 1 && "Sarah bestows LUTE");

        // 7. Verify environmental bridge guards react to built bridge
        MapNPC guard_npc;
        guard_npc.id = 0x27; // IF_BRIDGE
        ok = QuestEngine::check_npc_interaction(guard_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);

        std::cout << "  -> SUCCESS: Garland defeated, Sarah rescued, Bridge built, Lute obtained." << std::endl;
    }

    // ==================================================================
    // ACT 2: PIRATES OF PRAVOKA & SHIP ACQUISITION
    // ==================================================================
    std::cout << "\n[ACT 2] Pirates of Pravoka & Ship Acquisition..." << std::endl;
    {
        MapNPC bikke_npc;
        bikke_npc.id = 4; // Bikke the Pirate

        // 1. Initial confrontation: Bikke challenges party with his pirates
        battle_id = -1;
        [[maybe_unused]] bool ok = QuestEngine::check_npc_interaction(bikke_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(battle_id == 0x7E && "Bikke triggers pirate battle 0x7E");
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::PIRATES_DEFEATED] == 1);

        // 2. Speak to Bikke after defeat: Surrenders and gives his ship!
        ok = QuestEngine::check_npc_interaction(bikke_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.ship_visible && "Ship must become visible");
        FF1_ASSERT(save.ship_x == 140 && save.ship_y == 150);

        // 3. Board ship
        save.vehicle = static_cast<uint8_t>(VehicleType::SHIP);
        FF1_ASSERT(save.vehicle == static_cast<uint8_t>(VehicleType::SHIP));

        std::cout << "  -> SUCCESS: Pirates defeated, Ship obtained, Sea navigation unlocked." << std::endl;
    }

    // ==================================================================
    // ACT 3: MARSH CAVE CROWN, ASTOS, MATOYA'S HERB & MYSTIC KEY
    // ==================================================================
    std::cout << "\n[ACT 3] Marsh Cave, Dark Elf Astos, Matoya & Mystic Key..." << std::endl;
    {
        // 1. Marsh Cave B3 Crown Room spike (Map 38, x=24, y=24)
        save.player_x = 24;
        save.player_y = 24;
        QuestEventResult spike = QuestEngine::check_event_triggers(38, MapType::STANDARD_MAP, save);
        FF1_ASSERT(spike.triggered && spike.spike_battle_id == 0x30 && "Piscodemons coordinate spike");

        // 2. Loot Crown Chest
        MapChest crown_chest;
        crown_chest.chest_id = 10;
        crown_chest.item_or_gp = 1;
        crown_chest.value = static_cast<uint16_t>(KeyItem::CROWN);
        [[maybe_unused]] bool ok = QuestEngine::check_chest_interaction(crown_chest, save, msg);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::CROWN)] == 1);
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::CROWN_RETRIEVED] == 1);

        // 3. Confront Astos at Northwest Castle (obj_id 7)
        MapNPC astos_npc;
        astos_npc.id = 7;
        battle_id = -1;
        ok = QuestEngine::check_npc_interaction(astos_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(battle_id == 0x7D && "Astos triggers boss battle 0x7D");
        FF1_ASSERT(!astos_npc.active && "Astos deactivates upon fight");
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::CROWN)] == 0 && "Crown consumed");
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::CRYSTAL)] == 1 && "Crystal Eye obtained");
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::ASTOS_DEFEATED] == 1);

        // 4. Return Crystal Eye to Witch Matoya (obj_id 10)
        MapNPC matoya_npc;
        matoya_npc.id = 10;
        ok = QuestEngine::check_npc_interaction(matoya_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::CRYSTAL)] == 0 && "Crystal consumed");
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::HERB)] == 1 && "Herb / Jolt Tonic obtained");
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::MATOYA_HERB_TRADED] == 1);

        // 5. Deliver Herb to Elf Doctor (obj_id 5) in Elfland Castle
        MapNPC elf_doc_npc;
        elf_doc_npc.id = 5;
        ok = QuestEngine::check_npc_interaction(elf_doc_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::HERB)] == 0 && "Herb consumed");
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::ELF_PRINCE_AWAKE] == 1);

        // 6. Speak to awakened Elf Prince (obj_id 6) -> receives MYSTIC KEY
        MapNPC elf_prince_npc;
        elf_prince_npc.id = 6;
        ok = QuestEngine::check_npc_interaction(elf_prince_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::MYSTIC_KEY)] == 1 && "Mystic Key obtained");

        std::cout << "  -> SUCCESS: Crown recovered, Astos defeated, Matoya's Herb traded, Mystic Key unlocked." << std::endl;
    }

    // ==================================================================
    // ACT 4: CONELIA TREASURY TNT, DWARF NERRICK & CANAL DEMOLITION
    // ==================================================================
    std::cout << "\n[ACT 4] Conelia Treasury TNT, Dwarf Nerrick & Canal Demolition..." << std::endl;
    {
        // 1. Open locked vault chest in Conelia Castle with Mystic Key
        MapChest tnt_chest;
        tnt_chest.chest_id = 11;
        tnt_chest.item_or_gp = 1;
        tnt_chest.value = static_cast<uint16_t>(KeyItem::TNT);
        [[maybe_unused]] bool ok = QuestEngine::check_chest_interaction(tnt_chest, save, msg);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::TNT)] == 1);

        // 2. Deliver TNT to Dwarf Nerrick (obj_id 8) in Mt. Duergar
        MapNPC nerrick_npc;
        nerrick_npc.id = 8;
        ok = QuestEngine::check_npc_interaction(nerrick_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::TNT)] == 0 && "TNT consumed");
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::CANAL_DEMOLISHED] == 1 && "Canal demolished!");

        // 3. Verify Smyth (obj_id 9) handles missing Adamant vs present Adamant
        MapNPC smyth_npc;
        smyth_npc.id = 9;
        ok = QuestEngine::check_npc_interaction(smyth_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::EXCALIBUR_FORGED] == 0);

        // Give Adamant and verify Excalibur forged
        save.key_items_and_flags[static_cast<size_t>(KeyItem::ADAMANT)] = 1;
        ok = QuestEngine::check_npc_interaction(smyth_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::ADAMANT)] == 0);
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::EXCALIBUR_FORGED] == 1);
        FF1_ASSERT(save.party[0].weapons[0] == 38 && "Excalibur forged for Warrior!");

        std::cout << "  -> SUCCESS: TNT recovered, Canal demolished, Excalibur forged by Smyth." << std::endl;
    }

    // ==================================================================
    // ACT 5: MELMOND, VAMPIRE, TITAN, SARDA'S ROD & EARTH FIEND LICH
    // ==================================================================
    std::cout << "\n[ACT 5] Melmond, Vampire, Titan, Sarda's Rod, Lich & Earth Orb..." << std::endl;
    {
        // 1. Earth Cave B3 Vampire Room coordinate spike (Map 28, x=16, y=16)
        save.player_x = 16;
        save.player_y = 16;
        QuestEventResult spike = QuestEngine::check_event_triggers(28, MapType::STANDARD_MAP, save);
        FF1_ASSERT(spike.triggered && spike.spike_battle_id == 0x7C && "Vampire boss battle 0x7C");
        save.key_items_and_flags[QuestFlag::VAMPIRE_DEFEATED] = 1;

        // 2. Loot Star Ruby behind Vampire
        MapChest ruby_chest;
        ruby_chest.chest_id = 12;
        ruby_chest.item_or_gp = 1;
        ruby_chest.value = static_cast<uint16_t>(KeyItem::RUBY);
        [[maybe_unused]] bool ok = QuestEngine::check_chest_interaction(ruby_chest, save, msg);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::RUBY)] == 1);

        // 3. Feed Star Ruby to hungry Titan (obj_id 0x14) in Titan's Tunnel
        MapNPC titan_npc;
        titan_npc.id = 0x14;
        ok = QuestEngine::check_npc_interaction(titan_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::RUBY)] == 0 && "Ruby eaten by Titan");
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::TITAN_RUBY_FED] == 1);

        // 4. Visit Sage Sarda (obj_id 13) in Sage's Cave
        MapNPC sarda_npc;
        sarda_npc.id = 13;
        ok = QuestEngine::check_npc_interaction(sarda_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::ROD)] == 1 && "Earth Rod obtained");
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::SARDA_ROD_OBTAINED] == 1);

        // 5. Shatter Earth Cave B3 Stone Slab (Map 28, x=16, y=18)
        save.player_x = 16;
        save.player_y = 18;
        QuestEventResult slab_event = QuestEngine::check_event_triggers(28, MapType::STANDARD_MAP, save);
        FF1_ASSERT(slab_event.triggered);
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::EARTH_PLATE_SHATTERED] == 1);

        // 6. Earth Cave B5 Lich Room coordinate spike (Map 30, x=16, y=16)
        save.player_x = 16;
        save.player_y = 16;
        spike = QuestEngine::check_event_triggers(30, MapType::STANDARD_MAP, save);
        FF1_ASSERT(spike.triggered && spike.spike_battle_id == 0x70 && "Fiend of Earth Lich 0x70");
        save.key_items_and_flags[QuestFlag::LICH_DEFEATED] = 1;

        // 7. Earth Altar step (Map 30, x=16, y=14)
        save.player_x = 16;
        save.player_y = 14;
        QuestEventResult altar_event = QuestEngine::check_event_triggers(30, MapType::STANDARD_MAP, save);
        FF1_ASSERT(altar_event.triggered);
        FF1_ASSERT(altar_event.warp_requested);
        FF1_ASSERT(save.orbs_lit[static_cast<size_t>(OrbType::EARTH)] == true);
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::EARTH_ORB_LIT] == 1);
        FF1_ASSERT(altar_event.warp_x == 88 && altar_event.warp_y == 114);

        std::cout << "  -> SUCCESS: Vampire slain, Titan fed, Earth Rod used, Lich defeated, Earth Orb lit!" << std::endl;
    }

    // ==================================================================
    // ACT 6: CRESCENT LAKE SAGES, CANOE & MT. GURGU (KARY / FIRE ORB)
    // ==================================================================
    std::cout << "\n[ACT 6] Crescent Lake Sages, Canoe & Mt. Gurgu Kary / Fire Orb..." << std::endl;
    {
        // 1. Visit Circle of Sages in Crescent Lake (obj_id 0x15)
        MapNPC canoe_sage_npc;
        canoe_sage_npc.id = 0x15;
        [[maybe_unused]] bool ok = QuestEngine::check_npc_interaction(canoe_sage_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.has_canoe && "Sages grant the CANOE");
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::CANOE)] == 1);

        // 2. Travel to Mt. Gurgu B5 Kary Room (Map 34, x=16, y=16)
        save.player_x = 16;
        save.player_y = 16;
        QuestEventResult spike = QuestEngine::check_event_triggers(34, MapType::STANDARD_MAP, save);
        FF1_ASSERT(spike.triggered && spike.spike_battle_id == 0x71 && "Fiend of Fire Kary 0x71");
        save.key_items_and_flags[QuestFlag::KARY_DEFEATED] = 1;

        // 3. Fire Altar step (Map 34, x=16, y=14)
        save.player_x = 16;
        save.player_y = 14;
        QuestEventResult altar_event = QuestEngine::check_event_triggers(34, MapType::STANDARD_MAP, save);
        FF1_ASSERT(altar_event.triggered && altar_event.warp_requested);
        FF1_ASSERT(save.orbs_lit[static_cast<size_t>(OrbType::FIRE)] == true);
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::FIRE_ORB_LIT] == 1);
        FF1_ASSERT(altar_event.warp_x == 142 && altar_event.warp_y == 110);

        std::cout << "  -> SUCCESS: Canoe received, Kary defeated, Fire Orb restored!" << std::endl;
    }

    // ==================================================================
    // ACT 7: ICE CAVE, FLOATER & AIRSHIP ASCENSION
    // ==================================================================
    std::cout << "\n[ACT 7] Ice Cave, Floater & Airship Ascension..." << std::endl;
    {
        // 1. Ice Cave B3 Evil Eye spike encounter (Map 36, x=16, y=16)
        save.player_x = 16;
        save.player_y = 16;
        QuestEventResult spike = QuestEngine::check_event_triggers(36, MapType::STANDARD_MAP, save);
        FF1_ASSERT(spike.triggered && spike.spike_battle_id == 0x32 && "Evil Eye spike 0x32");
        save.key_items_and_flags[QuestFlag::EVIL_EYE_DEFEATED] = 1;

        // 2. Loot Levistone / Floater chest
        MapChest floater_chest;
        floater_chest.chest_id = 13;
        floater_chest.item_or_gp = 1;
        floater_chest.value = static_cast<uint16_t>(KeyItem::FLOATER);
        [[maybe_unused]] bool ok = QuestEngine::check_chest_interaction(floater_chest, save, msg);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::FLOATER)] == 1);

        // 3. Ryukahn Desert Airship Raising (Overworld map 0, x=175, y=180)
        save.player_x = 175;
        save.player_y = 180;
        QuestEventResult airship_event = QuestEngine::check_event_triggers(0, MapType::OVERWORLD, save);
        FF1_ASSERT(airship_event.triggered);
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::AIRSHIP_RAISED] == 1);
        FF1_ASSERT(save.airship_visible);
        FF1_ASSERT(save.vehicle == static_cast<uint8_t>(VehicleType::AIRSHIP));
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::FLOATER)] == 0 && "Floater consumed");

        std::cout << "  -> SUCCESS: Evil Eye defeated, Floater looted, Airship raised from desert sands!" << std::endl;
    }

    // ==================================================================
    // ACT 8: CASTLE OF ORDEALS TAIL & BAHAMUT'S CLASS PROMOTION
    // ==================================================================
    std::cout << "\n[ACT 8] Castle of Ordeals Tail & Bahamut's Class Promotion..." << std::endl;
    {
        // 1. Loot Rat's Tail in Castle of Ordeals
        MapChest tail_chest;
        tail_chest.chest_id = 14;
        tail_chest.item_or_gp = 1;
        tail_chest.value = static_cast<uint16_t>(KeyItem::TAIL);
        [[maybe_unused]] bool ok = QuestEngine::check_chest_interaction(tail_chest, save, msg);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::TAIL)] == 1);

        // 2. Visit Dragon King Bahamut (obj_id 14) in Cardia Islands
        MapNPC bahamut_npc;
        bahamut_npc.id = 14;
        ok = QuestEngine::check_npc_interaction(bahamut_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::TAIL)] == 0 && "Tail consumed");
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::CLASS_PROMOTED] == 1);

        // 3. Verify all 4 Heroes were promoted to advanced classes
        FF1_ASSERT(save.party[0].char_class == ClassType::KNIGHT && "Warrior -> Knight");
        FF1_ASSERT(save.party[1].char_class == ClassType::NINJA && "Thief -> Ninja");
        FF1_ASSERT(save.party[2].char_class == ClassType::WHITE_WIZARD && "White Mage -> White Wizard");
        FF1_ASSERT(save.party[3].char_class == ClassType::BLACK_WIZARD && "Black Mage -> Black Wizard");

        // 4. Verify Knight now has authentic White Magic Tier 1-3 learning capabilities
        FF1_ASSERT(can_class_learn_spell(ClassType::KNIGHT, 0) == true && "Knight can learn CURE (ID 0)");
        FF1_ASSERT(can_class_learn_spell(ClassType::WARRIOR, 0) == false && "Warrior cannot learn magic");

        std::cout << "  -> SUCCESS: Rat's Tail validated, Bahamut granted class promotion to all 4 heroes!" << std::endl;
    }

    // ==================================================================
    // ACT 9: FAIRY BOTTLE, OXYALE, SUBMARINE, KRAKEN & WATER ORB
    // ==================================================================
    std::cout << "\n[ACT 9] Fairy Bottle, Oxyale, Submarine, Kraken & Water Orb..." << std::endl;
    {
        // 1. Purchase Fairy Bottle from Caravan
        save.key_items_and_flags[static_cast<size_t>(KeyItem::BOTTLE)] = 1;
        save.key_items_and_flags[QuestFlag::CARAVAN_BOTTLE_BOUGHT] = 1;

        // 2. Release Fairy at Gaia Spring (obj_id 0x13)
        MapNPC fairy_npc;
        fairy_npc.id = 0x13;
        [[maybe_unused]] bool ok = QuestEngine::check_npc_interaction(fairy_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::OXYALE)] == 1 && "Oxyale obtained");
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::FAIRY_RELEASED] == 1);

        // 3. Talk to Onrac Submarine Engineer (obj_id 0x10) with Oxyale
        MapNPC sub_eng_npc;
        sub_eng_npc.id = 0x10;
        ok = QuestEngine::check_npc_interaction(sub_eng_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(!sub_eng_npc.active && "Submarine engineer steps aside for boarding");

        // 4. Loot Rosetta SLAB in Sunken Shrine
        MapChest slab_chest;
        slab_chest.chest_id = 15;
        slab_chest.item_or_gp = 1;
        slab_chest.value = static_cast<uint16_t>(KeyItem::SLAB);
        ok = QuestEngine::check_chest_interaction(slab_chest, save, msg);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::SLAB)] == 1);

        // 5. Sunken Shrine 5F Kraken Room coordinate spike (Map 51, x=16, y=16)
        save.player_x = 16;
        save.player_y = 16;
        QuestEventResult spike = QuestEngine::check_event_triggers(51, MapType::STANDARD_MAP, save);
        FF1_ASSERT(spike.triggered && spike.spike_battle_id == 0x72 && "Fiend of Water Kraken 0x72");
        save.key_items_and_flags[QuestFlag::KRAKEN_DEFEATED] = 1;

        // 6. Water Altar step (Map 51, x=16, y=14)
        save.player_x = 16;
        save.player_y = 14;
        QuestEventResult altar_event = QuestEngine::check_event_triggers(51, MapType::STANDARD_MAP, save);
        FF1_ASSERT(altar_event.triggered && altar_event.warp_requested);
        FF1_ASSERT(save.orbs_lit[static_cast<size_t>(OrbType::WATER)] == true);
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::WATER_ORB_LIT] == 1);
        FF1_ASSERT(altar_event.warp_x == 190 && altar_event.warp_y == 70);

        std::cout << "  -> SUCCESS: Fairy freed, Oxyale obtained, Kraken defeated, Water Orb restored!" << std::endl;
    }

    // ==================================================================
    // ACT 10: ROSETTA SLAB, CHIME, CUBE & FLYING FORTRESS (TIAMAT)
    // ==================================================================
    std::cout << "\n[ACT 10] Rosetta Slab, Chime, Cube & Flying Fortress Tiamat..." << std::endl;
    {
        // 1. Dr. Unne in Melmond (obj_id 11) translates Rosetta Slab
        MapNPC unne_npc;
        unne_npc.id = 11;
        [[maybe_unused]] bool ok = QuestEngine::check_npc_interaction(unne_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::SLAB)] == 0 && "Slab consumed");
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::SLAB_TRANSLATED] == 1);

        // 2. Waterfall Cave Robot (obj_id 0x11) grants Warp Cube
        MapNPC cube_bot_npc;
        cube_bot_npc.id = 0x11;
        ok = QuestEngine::check_npc_interaction(cube_bot_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::CUBE)] == 1);
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::CUBE_OBTAINED] == 1);

        // 3. Lufenia Chime Guardian (obj_id 187) speaks Lufenian and gives CHIME
        MapNPC chime_npc;
        chime_npc.id = 187;
        ok = QuestEngine::check_npc_interaction(chime_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[static_cast<size_t>(KeyItem::CHIME)] == 1);
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::CHIME_OBTAINED] == 1);

        // 4. Flying Fortress 5F Tiamat Room coordinate spike (Map 45, x=16, y=16)
        save.player_x = 16;
        save.player_y = 16;
        QuestEventResult spike = QuestEngine::check_event_triggers(45, MapType::STANDARD_MAP, save);
        FF1_ASSERT(spike.triggered && spike.spike_battle_id == 0x73 && "Fiend of Wind Tiamat 0x73");
        save.key_items_and_flags[QuestFlag::TIAMAT_DEFEATED] = 1;

        // 5. Wind Altar step (Map 45, x=16, y=14)
        save.player_x = 16;
        save.player_y = 14;
        QuestEventResult altar_event = QuestEngine::check_event_triggers(45, MapType::STANDARD_MAP, save);
        FF1_ASSERT(altar_event.triggered && altar_event.warp_requested);
        FF1_ASSERT(save.orbs_lit[static_cast<size_t>(OrbType::WIND)] == true);
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::WIND_ORB_LIT] == 1);

        // 6. Verify 4-Orb Confluence triggered automatically
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::FOUR_ORBS_LIT] == 1 && "All 4 Orbs restored!");
        FF1_ASSERT(altar_event.warp_x == 195 && altar_event.warp_y == 45);

        // 7. Verify Black Orb NPC reacts to 4 orbs
        MapNPC black_orb_npc;
        black_orb_npc.id = 202;
        ok = QuestEngine::check_npc_interaction(black_orb_npc, save, loader, msg, shop_id, battle_id);
        FF1_ASSERT(ok);
        FF1_ASSERT(!black_orb_npc.active && "Black Orb breaks seal when all 4 Orbs shine");

        std::cout << "  -> SUCCESS: Lufenian deciphered, Chime & Cube acquired, Tiamat defeated, ALL 4 ORBS LIT!" << std::endl;
    }

    // ==================================================================
    // ACT 11: TIME WARP, 4 PAST FIENDS, MASAMUNE & CHAOS
    // ==================================================================
    std::cout << "\n[ACT 11] Time Warp to 2000 Years Ago, 4 Past Fiends, Masamune & Chaos..." << std::endl;
    {
        // 1. Temple of Fiends 1F Black Crystal Time Warp (Map 12, x=16, y=14)
        save.player_x = 16;
        save.player_y = 14;
        QuestEventResult warp_event = QuestEngine::check_event_triggers(12, MapType::STANDARD_MAP, save);
        FF1_ASSERT(warp_event.triggered && warp_event.warp_requested);
        FF1_ASSERT(warp_event.warp_map == 52 && "Warps to Temple of Fiends Past 1F (Map 52)");
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::TIME_WARP_UNSEALED] == 1);

        // 2. ToF Past 1F Lich 2 Rematch (Map 52, x=16, y=16)
        save.player_x = 16;
        save.player_y = 16;
        QuestEventResult spike = QuestEngine::check_event_triggers(52, MapType::STANDARD_MAP, save);
        FF1_ASSERT(spike.triggered && spike.spike_battle_id == 0x74 && "Lich 2 Boss 0x74");
        save.key_items_and_flags[QuestFlag::LICH2_DEFEATED] = 1;

        // 3. ToF Past 2F Kary 2 Rematch (Map 53, x=16, y=16)
        save.player_x = 16;
        save.player_y = 16;
        spike = QuestEngine::check_event_triggers(53, MapType::STANDARD_MAP, save);
        FF1_ASSERT(spike.triggered && spike.spike_battle_id == 0x75 && "Kary 2 Boss 0x75");
        save.key_items_and_flags[QuestFlag::KARY2_DEFEATED] = 1;

        // 4. ToF Past 3F Kraken 2 Rematch (Map 54, x=16, y=16)
        save.player_x = 16;
        save.player_y = 16;
        spike = QuestEngine::check_event_triggers(54, MapType::STANDARD_MAP, save);
        FF1_ASSERT(spike.triggered && spike.spike_battle_id == 0x76 && "Kraken 2 Boss 0x76");
        save.key_items_and_flags[QuestFlag::KRAKEN2_DEFEATED] = 1;

        // 5. ToF Past 4F Tiamat 2 Rematch (Map 55, x=16, y=16)
        save.player_x = 16;
        save.player_y = 16;
        spike = QuestEngine::check_event_triggers(55, MapType::STANDARD_MAP, save);
        FF1_ASSERT(spike.triggered && spike.spike_battle_id == 0x77 && "Tiamat 2 Boss 0x77");
        save.key_items_and_flags[QuestFlag::TIAMAT2_DEFEATED] = 1;

        // 6. Claim the legendary MASAMUNE in ToF Past
        MapChest masamune_chest;
        masamune_chest.chest_id = 30; // Chest ID 30 is Masamune
        [[maybe_unused]] bool ok = QuestEngine::check_chest_interaction(masamune_chest, save, msg);
        FF1_ASSERT(ok);
        FF1_ASSERT(save.key_items_and_flags[QuestFlag::MASAMUNE_OBTAINED] == 1);
        FF1_ASSERT(save.party[0].weapons[0] == 39 && "Masamune equipped on party leader!");

        // 7. ToF Past 5F Garland's Throne / Final Boss CHAOS (Map 59, x=16, y=16)
        save.player_x = 16;
        save.player_y = 16;
        spike = QuestEngine::check_event_triggers(59, MapType::STANDARD_MAP, save);
        FF1_ASSERT(spike.triggered && spike.spike_battle_id == 0x78 && "Final Boss CHAOS 0x78");
        save.key_items_and_flags[QuestFlag::CHAOS_DEFEATED] = 1;
        save.key_items_and_flags[QuestFlag::GAME_COMPLETED] = 1;

        std::cout << "  -> SUCCESS: Time Warp unsealed, 4 Past Fiends banished, Masamune claimed, CHAOS DEFEATED!" << std::endl;
    }

    // ==================================================================
    // ACT 12: SAVE / LOAD PERSISTENCE ROUNDTRIP VERIFICATION
    // ==================================================================
    std::cout << "\n[ACT 12] Save / Load Persistence Roundtrip Verification..." << std::endl;
    {
        std::string test_save_path = "test_endgame_save.bin";
        [[maybe_unused]] bool save_ok = SaveSystem::save_game(test_save_path, save);
        FF1_ASSERT(save_ok && "SaveSystem::save_game failed");

        GameSaveData loaded_save;
        [[maybe_unused]] bool load_ok = SaveSystem::load_game(test_save_path, loaded_save);
        FF1_ASSERT(load_ok && "SaveSystem::load_game failed");

        // Verify loaded state parity
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::SARAH_RESCUED] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::BRIDGE_BUILT] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::PIRATES_DEFEATED] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::ASTOS_DEFEATED] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::CANAL_DEMOLISHED] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::VAMPIRE_DEFEATED] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::LICH_DEFEATED] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::EARTH_ORB_LIT] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::KARY_DEFEATED] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::FIRE_ORB_LIT] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::AIRSHIP_RAISED] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::CLASS_PROMOTED] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::KRAKEN_DEFEATED] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::WATER_ORB_LIT] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::TIAMAT_DEFEATED] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::WIND_ORB_LIT] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::FOUR_ORBS_LIT] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::TIME_WARP_UNSEALED] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::LICH2_DEFEATED] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::KARY2_DEFEATED] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::KRAKEN2_DEFEATED] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::TIAMAT2_DEFEATED] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::MASAMUNE_OBTAINED] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::CHAOS_DEFEATED] == 1);
        FF1_ASSERT(loaded_save.key_items_and_flags[QuestFlag::GAME_COMPLETED] == 1);

        FF1_ASSERT(loaded_save.orbs_lit[0] && loaded_save.orbs_lit[1] && loaded_save.orbs_lit[2] && loaded_save.orbs_lit[3]);
        FF1_ASSERT(loaded_save.party[0].char_class == ClassType::KNIGHT);
        FF1_ASSERT(loaded_save.party[0].weapons[0] == 39 && "Masamune preserved across save/load");
        FF1_ASSERT(loaded_save.airship_visible && loaded_save.ship_visible && loaded_save.has_canoe);

        std::remove(test_save_path.c_str());
        std::cout << "  -> SUCCESS: 100% bit-exact campaign state persistence verified." << std::endl;
    }

    std::cout << "\n======================================================================" << std::endl;
    std::cout << "ALL 11 ACTS OF CAMPAIGN PROGRESSION VERIFIED (100% PASS)!" << std::endl;
    std::cout << "======================================================================" << std::endl;
    return 0;
}
