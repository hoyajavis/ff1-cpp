#include "map_engine.hpp"
#include <algorithm>
#include <iostream>

namespace ff1 {

MapEngine::MapEngine(const DataLoader& loader, const MapLoader& map_loader, RNG& rng)
    : loader_(loader), map_loader_(map_loader), rng_(rng) {}

void MapEngine::load_map(uint8_t map_id, MapType type, const GameSaveData* save) {
    current_map_id_ = map_id;
    map_type_ = type;

    if (type == MapType::OVERWORLD) {
        width_ = 256;
        height_ = 256;
        current_map_name_ = "World Map";

        const auto& ow_data = loader_.get_overworld_map();
        if (ow_data.size() >= 256 * 256) {
            tile_data_ = ow_data;
        } else {
            tile_data_.assign(width_ * height_, 0); // 0 = Grass
            for (int y = 0; y < height_; ++y) {
                for (int x = 0; x < width_; ++x) {
                    size_t idx = static_cast<size_t>(y * width_ + x);
                    if (x == 152 && y == 144) tile_data_[idx] = 10; // Town
                    else if (x == 152 && y == 142) tile_data_[idx] = 11; // Castle
                    else if (x == 160 && y == 130) tile_data_[idx] = 12; // Temple of Fiends
                    else if (x == 140 && y == 150) tile_data_[idx] = 13; // Port
                    else if ((x >= 148 && x <= 156 && y >= 145 && y <= 150) ||
                             (x >= 155 && x <= 165 && y >= 135 && y <= 142)) {
                        tile_data_[idx] = 1; // Forest
                    } else if (x < 140 || x > 170 || y < 125 || y > 160) {
                        tile_data_[idx] = 2; // Mountain
                    } else if (x > 162) {
                        tile_data_[idx] = 3; // Ocean
                    } else {
                        tile_data_[idx] = 0; // Grass
                    }
                }
            }
        }
    } else { // Standard Map
        const auto& smap = map_loader_.get_standard_map(map_id);
        if (smap.layout.empty()) {
            width_ = 32;
            height_ = 32;
            current_map_name_ = "Standard Map " + std::to_string(map_id);
            tile_data_.assign(width_ * height_, 0);
        } else {
            width_ = smap.width;
            height_ = smap.height;
            current_map_name_ = smap.name;
            tile_data_ = smap.layout;
        }
    }

    setup_map_npcs(map_id, save);
    teleports_ = map_loader_.get_teleports();
    in_room_ = false;
    door_transition_timer_ = 0;
}

void MapEngine::setup_map_npcs(uint8_t map_id, const GameSaveData* save) {
    npcs_.clear();
    chests_.clear();
    if (map_type_ == MapType::OVERWORLD) {
        return;
    }

    const auto& npc_objs = map_loader_.get_npcs_for_map(map_id);
    for (const auto& obj : npc_objs) {
        MapNPC npc;
        npc.id = obj.obj_id;
        npc.x = obj.x;
        npc.y = obj.y;
        npc.facing = Direction::DOWN;
        npc.graphic_id = (obj.graphic_id != 0) ? obj.graphic_id : loader_.get_npc_gfx_id(obj.obj_id);
        npc.move_type = obj.move_type;
        npc.move_timer = (rng_.next_byte() % 45) + 30;
        auto talk = loader_.get_talk_data(obj.obj_id);
        std::string rom_dlg = loader_.get_dialogue(talk[1]);
        if (!rom_dlg.empty()) {
            npc.dialogue = rom_dlg;
        } else {
            npc.dialogue = "NPC Object #" + std::to_string(obj.obj_id);
        }
        if (save && save->game_flags[0] != 0) {
            npc.active = (save->game_flags[obj.obj_id] & GameSaveData::GMFLG_OBJVISIBLE) != 0;
        } else if (loader_.get_init_game_flags().size() > obj.obj_id) {
            npc.active = (loader_.get_init_game_flags()[obj.obj_id] & GameSaveData::GMFLG_OBJVISIBLE) != 0;
        } else {
            npc.active = true;
        }
        npc.quest_id = obj.obj_id;

        // Map authentic 1-based ROM shopkeeper NPC IDs (1..70) to shop transactions
        if (map_id == 0) { // Conelia Town
            if (npc.x == 11 && npc.y == 7) { npc.shop_id = 1; npc.dialogue = "Welcome to the Weapon Shop!"; }
            else if (npc.x == 19 && npc.y == 7) { npc.shop_id = 10; npc.dialogue = "Welcome to the Armor Shop!"; }
            else if (npc.x == 11 && npc.y == 15) { npc.shop_id = 21; npc.dialogue = "White Magic Shop Level 1."; }
            else if (npc.x == 19 && npc.y == 15) { npc.shop_id = 31; npc.dialogue = "Black Magic Shop Level 1."; }
            else if (npc.x == 7 && npc.y == 21) { npc.shop_id = 51; npc.dialogue = "Conelia Inn (30 GP)."; }
            else if (npc.x == 23 && npc.y == 21) { npc.shop_id = 41; npc.dialogue = "Conelia Clinic (40 GP)."; }
        } else if (map_id == 1) { // Pravoka Town
            if (npc.x == 15 && npc.y == 15) { npc.shop_id = 2; npc.dialogue = "Pravoka Weapon Shop."; }
            else if (npc.x == 23 && npc.y == 15) { npc.shop_id = 11; npc.dialogue = "Pravoka Armor Shop."; }
            else if (npc.x == 15 && npc.y == 23) { npc.shop_id = 22; npc.dialogue = "White Magic Shop Level 2."; }
            else if (npc.x == 23 && npc.y == 23) { npc.shop_id = 32; npc.dialogue = "Black Magic Shop Level 2."; }
            else if (npc.x == 7 && npc.y == 15) { npc.shop_id = 52; npc.dialogue = "Pravoka Inn (50 GP)."; }
            else if (npc.x == 7 && npc.y == 23) { npc.shop_id = 42; npc.dialogue = "Pravoka Clinic (80 GP)."; }
        } else if (map_id == 2) { // Elfland Town
            if (npc.x == 15 && npc.y == 15) { npc.shop_id = 3; npc.dialogue = "Elfland Weapon Shop."; }
            else if (npc.x == 23 && npc.y == 15) { npc.shop_id = 12; npc.dialogue = "Elfland Armor Shop."; }
            else if (npc.x == 15 && npc.y == 23) { npc.shop_id = 23; npc.dialogue = "White Magic Shop Level 3."; }
            else if (npc.x == 23 && npc.y == 23) { npc.shop_id = 33; npc.dialogue = "Black Magic Shop Level 3."; }
            else if (npc.x == 31 && npc.y == 23) { npc.shop_id = 24; npc.dialogue = "White Magic Shop Level 4."; }
            else if (npc.x == 39 && npc.y == 23) { npc.shop_id = 34; npc.dialogue = "Black Magic Shop Level 4."; }
            else if (npc.x == 7 && npc.y == 15) { npc.shop_id = 53; npc.dialogue = "Elfland Inn (100 GP)."; }
            else if (npc.x == 7 && npc.y == 23) { npc.shop_id = 43; npc.dialogue = "Elfland Clinic (200 GP)."; }
        } else if (map_id == 3) { // Melmond Town
            if (npc.x == 15 && npc.y == 15) { npc.shop_id = 4; npc.dialogue = "Melmond Weapon Shop."; }
            else if (npc.x == 23 && npc.y == 15) { npc.shop_id = 13; npc.dialogue = "Melmond Armor Shop."; }
            else if (npc.x == 15 && npc.y == 23) { npc.shop_id = 25; npc.dialogue = "White Magic Shop Level 5."; }
            else if (npc.x == 23 && npc.y == 23) { npc.shop_id = 35; npc.dialogue = "Black Magic Shop Level 5."; }
            else if (npc.x == 7 && npc.y == 15) { npc.shop_id = 54; npc.dialogue = "Melmond Inn (100 GP)."; }
            else if (npc.x == 7 && npc.y == 23) { npc.shop_id = 44; npc.dialogue = "Melmond Clinic (400 GP)."; }
        } else if (map_id == 4) { // Crescent Lake Town
            if (npc.x == 15 && npc.y == 15) { npc.shop_id = 5; npc.dialogue = "Crescent Lake Weapon Shop."; }
            else if (npc.x == 23 && npc.y == 15) { npc.shop_id = 14; npc.dialogue = "Crescent Lake Armor Shop."; }
            else if (npc.x == 15 && npc.y == 23) { npc.shop_id = 26; npc.dialogue = "White Magic Shop Level 6."; }
            else if (npc.x == 23 && npc.y == 23) { npc.shop_id = 36; npc.dialogue = "Black Magic Shop Level 6."; }
            else if (npc.x == 7 && npc.y == 15) { npc.shop_id = 55; npc.dialogue = "Crescent Lake Inn (200 GP)."; }
            else if (npc.x == 7 && npc.y == 23) { npc.shop_id = 45; npc.dialogue = "Crescent Lake Clinic (400 GP)."; }
        } else if (map_id == 5) { // Gaia Town
            if (npc.x == 15 && npc.y == 15) { npc.shop_id = 6; npc.dialogue = "Gaia Weapon Shop."; }
            else if (npc.x == 23 && npc.y == 15) { npc.shop_id = 15; npc.dialogue = "Gaia Armor Shop."; }
            else if (npc.x == 15 && npc.y == 23) { npc.shop_id = 27; npc.dialogue = "White Magic Shop Level 7."; }
            else if (npc.x == 23 && npc.y == 23) { npc.shop_id = 37; npc.dialogue = "Black Magic Shop Level 7."; }
            else if (npc.x == 31 && npc.y == 23) { npc.shop_id = 29; npc.dialogue = "White Magic Shop Level 8."; }
            else if (npc.x == 39 && npc.y == 23) { npc.shop_id = 39; npc.dialogue = "Black Magic Shop Level 8."; }
            else if (npc.x == 7 && npc.y == 15) { npc.shop_id = 56; npc.dialogue = "Gaia Inn (500 GP)."; }
            else if (npc.x == 7 && npc.y == 23) { npc.shop_id = 46; npc.dialogue = "Gaia Clinic (800 GP)."; }
        } else if (map_id == 6) { // Onrac Town
            if (npc.x == 15 && npc.y == 15) { npc.shop_id = 7; npc.dialogue = "Onrac Weapon Shop."; }
            else if (npc.x == 23 && npc.y == 15) { npc.shop_id = 16; npc.dialogue = "Onrac Armor Shop."; }
            else if (npc.x == 15 && npc.y == 23) { npc.shop_id = 28; npc.dialogue = "White Magic Shop Level 7."; }
            else if (npc.x == 23 && npc.y == 23) { npc.shop_id = 38; npc.dialogue = "Black Magic Shop Level 7."; }
            else if (npc.x == 7 && npc.y == 15) { npc.shop_id = 57; npc.dialogue = "Onrac Inn (300 GP)."; }
            else if (npc.x == 7 && npc.y == 23) { npc.shop_id = 47; npc.dialogue = "Onrac Clinic (750 GP)."; }
        } else if (map_id == 60) { // Caravan
            npc.shop_id = 70; // Authentic Caravan shop ID (Shop 70)
            npc.dialogue = "Welcome to the Desert Caravan! Look at this rare item.";
        }

        npcs_.push_back(npc);
    }

    // Default Town & Castle NPC and Chest Populators
    auto add_or_update_npc = [this](const MapNPC& n) {
        for (auto& existing : npcs_) {
            if (existing.x == n.x && existing.y == n.y) {
                existing.id = n.id;
                existing.quest_id = n.quest_id;
                existing.shop_id = n.shop_id;
                existing.battle_id = n.battle_id;
                existing.dialogue = n.dialogue;
                return;
            }
        }
        npcs_.push_back(n);
    };

    if (map_id == 8 || map_id == 9) { // Conelia Castle 1F/2F
        MapNPC king; king.id = 1; king.quest_id = 1; king.x = 16; king.y = 7; king.dialogue = "King Conelia: Please rescue Princess Sarah from Garland!"; add_or_update_npc(king);
        MapNPC sarah; sarah.id = 0x12; sarah.quest_id = 0x12; sarah.x = 18; sarah.y = 7; sarah.dialogue = "Princess Sarah: The 4 Light Warriors will save our world."; add_or_update_npc(sarah);
        MapChest c1; c1.x = 7; c1.y = 11; c1.chest_id = 1; c1.value = 500; chests_.push_back(c1);
    } else if (map_id == 0) { // Conelia Town
        MapNPC n1; n1.id = 101; n1.x = 14; n1.y = 15; n1.dialogue = "Welcome to the City of Conelia!"; add_or_update_npc(n1);
        MapNPC n2; n2.id = 102; n2.x = 18; n2.y = 12; n2.dialogue = "The King seeks the 4 Light Warriors."; add_or_update_npc(n2);
        MapChest c1; c1.x = 10; c1.y = 10; c1.chest_id = 2; c1.value = 300; chests_.push_back(c1);
    } else if (map_id == 1) { // Pravoka Town
        MapNPC bikke; bikke.id = 4; bikke.quest_id = 4; bikke.x = 16; bikke.y = 10; bikke.dialogue = "Yarr! Hand over your gold!"; add_or_update_npc(bikke);
    } else if (map_id == 10) { // Castle Elfland
        MapNPC elf_doc; elf_doc.id = 5; elf_doc.quest_id = 5; elf_doc.x = 15; elf_doc.y = 12; elf_doc.dialogue = "The Prince has slept for five years... Only the HERB can wake him!"; add_or_update_npc(elf_doc);
        MapNPC prince; prince.id = 6; prince.quest_id = 6; prince.x = 16; prince.y = 12; prince.dialogue = "The Elf Prince sleeps deeply..."; add_or_update_npc(prince);
    } else if (map_id == 12) { // Temple of Fiends 1F
        MapNPC garland; garland.id = 2; garland.quest_id = 2; garland.x = 16; garland.y = 16; garland.dialogue = "I, Garland, will knock you all down!"; add_or_update_npc(garland);
        MapNPC sarah1; sarah1.id = 3; sarah1.quest_id = 3; sarah1.x = 16; sarah1.y = 15; sarah1.dialogue = "Princess Sarah: Help me, brave warriors!"; add_or_update_npc(sarah1);
    } else if (map_id == 19) { // Dwarven Cave
        MapNPC nerrick; nerrick.id = 8; nerrick.quest_id = 8; nerrick.x = 12; nerrick.y = 14; nerrick.dialogue = "I'm digging a canal, but the rock is too hard!"; add_or_update_npc(nerrick);
        MapNPC smyth; smyth.id = 9; smyth.quest_id = 9; smyth.x = 24; smyth.y = 14; smyth.dialogue = "Bring me ADAMANT and I will forge Excalibur!"; add_or_update_npc(smyth);
    } else if (map_id == 20) { // Matoya's Cave
        MapNPC matoya; matoya.id = 0x0A; matoya.quest_id = 0x0A; matoya.x = 16; matoya.y = 12; matoya.dialogue = "I can't see anything without my CRYSTAL EYE!"; add_or_update_npc(matoya);
    } else if (map_id == 3) { // Melmond Town
        MapNPC unne; unne.id = 0x0B; unne.quest_id = 0x0B; unne.x = 16; unne.y = 8; unne.dialogue = "Dr. Unne: I study ancient civilizations. If only I had a decipherable SLAB..."; add_or_update_npc(unne);
    } else if (map_id == 5) { // Gaia Town
        MapNPC fairy; fairy.id = 0x13; fairy.quest_id = 0x13; fairy.x = 20; fairy.y = 10; fairy.dialogue = "The spring is peaceful and serene."; add_or_update_npc(fairy);
    } else if (map_id == 7) { // Lufenia Town
        MapNPC elder; elder.id = 0xBB; elder.quest_id = 0xBB; elder.x = 16; elder.y = 12; elder.dialogue = "Lu-pa-ga-to-mu..."; add_or_update_npc(elder);
        MapNPC envoy; envoy.id = 0x11; envoy.quest_id = 0x11; envoy.x = 20; envoy.y = 12; envoy.dialogue = "Ku-ri-si-ta-ru..."; add_or_update_npc(envoy);
    } else if (map_id == 21) { // Sarda's Cave
        MapNPC sarda; sarda.id = 0x0D; sarda.quest_id = 0x0D; sarda.x = 16; sarda.y = 16; sarda.dialogue = "I am Sarda. Defeat the Fiend of Earth!"; add_or_update_npc(sarda);
    } else if (map_id == 11) { // Western Keep
        MapNPC astos; astos.id = 7; astos.quest_id = 7; astos.x = 16; astos.y = 12; astos.dialogue = "Bring me the CROWN from the Marsh Cave."; add_or_update_npc(astos);
    } else if (map_id == 26) { // Titan's Tunnel
        MapNPC titan; titan.id = 0x14; titan.quest_id = 0x14; titan.x = 16; titan.y = 16; titan.dialogue = "Titan hungry... Want delicious gems..."; add_or_update_npc(titan);
    } else if (map_id == 17) { // Bahamut's Room
        MapNPC bahamut; bahamut.id = 0x0E; bahamut.quest_id = 0x0E; bahamut.x = 16; bahamut.y = 12; bahamut.dialogue = "I am Bahamut, King of Dragons. Bring me the TAIL of courage."; add_or_update_npc(bahamut);
    } else if (map_id == 38) { // Marsh Cave B3
        MapChest crown_chest; crown_chest.x = 24; crown_chest.y = 24; crown_chest.chest_id = 10; crown_chest.item_or_gp = 1; crown_chest.value = static_cast<uint16_t>(KeyItem::CROWN); chests_.push_back(crown_chest);
    } else if (map_id == 36) { // Ice Cave B3
        MapChest floater_chest; floater_chest.x = 16; floater_chest.y = 15; floater_chest.chest_id = 20; floater_chest.item_or_gp = 1; floater_chest.value = static_cast<uint16_t>(KeyItem::FLOATER); chests_.push_back(floater_chest);
    } else if (map_id == 51) { // Sunken Shrine 5F
        MapChest slab_chest; slab_chest.x = 24; slab_chest.y = 24; slab_chest.chest_id = 21; slab_chest.item_or_gp = 1; slab_chest.value = static_cast<uint16_t>(KeyItem::SLAB); chests_.push_back(slab_chest);
    } else if (map_id == 59) { // Chaos Chamber
        MapNPC garland_chaos;
        garland_chaos.id = 0x78; garland_chaos.quest_id = 0x78; garland_chaos.x = 16; garland_chaos.y = 16;
        garland_chaos.dialogue = "Garland: In 2000 years, I was defeated... But the 4 Fiends sent me to the past! The time loop is eternal! I am CHAOS!";
        add_or_update_npc(garland_chaos);

        MapChest masamune_chest;
        masamune_chest.x = 8; masamune_chest.y = 8; masamune_chest.chest_id = 30; masamune_chest.item_or_gp = 0; masamune_chest.value = 38; // Masamune
        chests_.push_back(masamune_chest);
    }

    // Auto-scan all standard map chests (tile 0x34)
    if (map_type_ == MapType::STANDARD_MAP) {
        uint8_t chest_idx = 0;
        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < width_; ++x) {
                uint8_t t = get_tile_at(x, y);
                if (t == 0x34) {
                    bool exists = false;
                    for (auto& c : chests_) {
                        if (c.x == x && c.y == y) {
                            exists = true;
                            if (c.opened) set_tile_at(x, y, 0x35);
                            break;
                        }
                    }
                    if (!exists) {
                        MapChest mc;
                        mc.x = x;
                        mc.y = y;
                        mc.chest_id = static_cast<uint8_t>((current_map_id_ * 4) + chest_idx);
                        chest_idx++;
                        chests_.push_back(mc);
                    }
                }
            }
        }
    }
}

void MapEngine::sync_npcs_with_save(const GameSaveData& save_data) {
    if (save_data.game_flags[0] == 0) return;
    for (auto& npc : npcs_) {
        if (npc.id < 255) {
            npc.active = (save_data.game_flags[npc.id] & GameSaveData::GMFLG_OBJVISIBLE) != 0;
        }
    }
}

uint8_t MapEngine::get_tile_at(int x, int y) const {
    if (map_type_ == MapType::OVERWORLD) {
        x = (x + width_) % width_;
        y = (y + height_) % height_;
    } else {
        if (x < 0 || x >= width_ || y < 0 || y >= height_) return 2; // Wall
    }
    return tile_data_[static_cast<size_t>(y * width_ + x)];
}

void MapEngine::set_tile_at(int x, int y, uint8_t tile) {
    if (map_type_ == MapType::OVERWORLD) {
        x = (x + width_) % width_;
        y = (y + height_) % height_;
    } else {
        if (x < 0 || x >= width_ || y < 0 || y >= height_) return;
    }
    tile_data_[static_cast<size_t>(y * width_ + x)] = tile;
}

bool MapEngine::is_port_tile(int x, int y) const {
    if (map_type_ != MapType::OVERWORLD) return false;
    uint8_t tile = get_tile_at(x, y);
    size_t tile_idx = static_cast<size_t>(tile & 0x7F);

    if (tile_idx == 13) return true; // Default mock port tile

    const auto& bank_00 = loader_.get_chr_bank_00();
    if (bank_00.size() >= 0x0100) {
        uint8_t prop0 = bank_00[tile_idx * 2];
        return (prop0 & 0x20) != 0; // bit 5 = OWTP_DOCKSHIP
    }
    return false;
}

bool MapEngine::can_land_airship(int x, int y) const {
    if (map_type_ != MapType::OVERWORLD) return false;
    uint8_t tile = get_tile_at(x, y);
    size_t tile_idx = static_cast<size_t>(tile & 0x7F);

    // In NES FF1, the Airship can only land on flat grasslands (Tile 0)
    if (tile_idx == 0) return true;

    const auto& bank_00 = loader_.get_chr_bank_00();
    if (bank_00.size() >= 0x0100) {
        uint8_t prop0 = bank_00[tile_idx * 2];
        return (prop0 == 0); // Flat grassland property
    }
    return false;
}

bool MapEngine::land_airship(GameSaveData& save_data, std::string& out_message) {
    if (save_data.vehicle != static_cast<uint8_t>(VehicleType::AIRSHIP)) {
        return false;
    }
    if (can_land_airship(save_data.player_x, save_data.player_y)) {
        save_data.airship_x = save_data.player_x;
        save_data.airship_y = save_data.player_y;
        save_data.vehicle = static_cast<uint8_t>(VehicleType::WALK);
        out_message = "Landed the Airship.";
        return true;
    } else {
        out_message = "Can only land on flat grasslands!";
        return false;
    }
}

bool MapEngine::can_move_to(int x, int y, VehicleType vehicle, const GameSaveData* save) const {
    const auto& bank_00 = loader_.get_chr_bank_00();

    if (map_type_ == MapType::OVERWORLD) {
        uint8_t tile = get_tile_at(x, y);
        size_t tile_idx = static_cast<size_t>(tile & 0x7F);

        // Northern Bridge gate check (x=152, y=138)
        if (x == 152 && y == 138) {
            if (save && save->key_items_and_flags[QuestFlag::BRIDGE_BUILT] == 0) {
                return false; // Northern bridge not yet built by King
            }
        }

        // Canal barrier check (x=144, y=152)
        if (x == 144 && y == 152) {
            if (save && save->key_items_and_flags[QuestFlag::CANAL_DEMOLISHED] != 0) {
                if (vehicle == VehicleType::SHIP) return true; // Canal opened to sea
            }
        }

        if (bank_00.size() >= 0x0100) {
            uint8_t prop0 = bank_00[tile_idx * 2 + 0];
            uint8_t prop1 = bank_00[tile_idx * 2 + 1];

            if (vehicle == VehicleType::WALK) {
                // If it's a teleport entrance on overworld, player CAN step on it to enter!
                if ((prop1 & 0x80) != 0) return true;
                return (prop0 & 0x01) == 0; // bit 0 = no walk
            } else if (vehicle == VehicleType::SHIP) {
                // bit 2 = no ship (0 means can sail), bit 5 = dock ship
                return ((prop0 & 0x04) == 0) || ((prop0 & 0x20) != 0);
            } else if (vehicle == VehicleType::CANOE) {
                // ROM OWTP_NOCANOE (bit 1 == 0) or walkable land tiles (bit 0 == 0)
                return ((prop0 & 0x02) == 0) || ((prop0 & 0x01) == 0);
            } else if (vehicle == VehicleType::AIRSHIP) {
                return true;
            }
        }
        if (vehicle == VehicleType::WALK && tile_idx == 3) return false;
        if (vehicle == VehicleType::SHIP && (tile_idx != 3 && tile_idx != 13)) return false;
    } else {
        // Standard Map collision
        if (x < 0 || x >= width_ || y < 0 || y >= height_) {
            return true; // Map edge exit
        }

        // NPC collision check: Active NPCs block player movement on standard maps
        for (const auto& npc : npcs_) {
            if (npc.active && npc.x == x && npc.y == y) {
                return false;
            }
        }

        uint8_t tile = get_tile_at(x, y);
        size_t tile_idx = static_cast<size_t>(tile & 0x7F);

        uint8_t tileset_id = 0;
        if (current_map_id_ < 64 && bank_00.size() >= 0x2D00) {
            tileset_id = bank_00[0x2CC0 + current_map_id_] & 0x07;
        }
        size_t prop_off = 0x0800 + (static_cast<size_t>(tileset_id) * 256) + (tile_idx * 2);
        if (prop_off + 1 < bank_00.size()) {
            uint8_t prop0 = bank_00[prop_off + 0];
            // If it is any teleport (EXIT 0xC0, NORM 0x80, WARP 0x40), allow stepping on it!
            if ((prop0 & 0xC0) != 0) return true;
            uint8_t spec = prop0 & 0x1E;
            // Locked door requires Mystic Key
            if (spec == 0x04) { // TP_SPEC_LOCKED
                if (save && save->key_items_and_flags[static_cast<size_t>(KeyItem::MYSTIC_KEY)] != 0) {
                    return true;
                }
                return false;
            }
            // Normal door or close room
            if (spec == 0x02 || spec == 0x06) return true;
            return (prop0 & 0x01) == 0; // bit 0 = no walk (solid wall)
        }
        if (tile == 2) return false;
    }
    return true;
}

bool MapEngine::can_move_to(int x, int y, VehicleType vehicle) const {
    return can_move_to(x, y, vehicle, nullptr);
}

bool MapEngine::check_door_unlock(int target_x, int target_y, GameSaveData& save_data, std::string& out_message) {
    if (map_type_ != MapType::STANDARD_MAP) return false;
    uint8_t tile = get_tile_at(target_x, target_y);
    size_t tile_idx = static_cast<size_t>(tile & 0x7F);

    const auto& bank_00 = loader_.get_chr_bank_00();
    uint8_t tileset_id = 0;
    if (current_map_id_ < 64 && bank_00.size() >= 0x2D00) {
        tileset_id = bank_00[0x2CC0 + current_map_id_] & 0x07;
    }
    size_t prop_off = 0x0800 + (static_cast<size_t>(tileset_id) * 256) + (tile_idx * 2);
    if (prop_off + 1 < bank_00.size()) {
        uint8_t prop0 = bank_00[prop_off + 0];
        uint8_t spec = prop0 & 0x1E;
        if (spec == 0x04) { // TP_SPEC_LOCKED
            bool has_key = (save_data.key_items_and_flags[static_cast<size_t>(KeyItem::MYSTIC_KEY)] != 0);
            if (has_key) {
                out_message = "Unlocked the door using the Mystic Key!";
                return true;
            } else {
                out_message = "The door is locked. Needs the Mystic Key!";
                return false;
            }
        }
    }
    return false;
}

bool MapEngine::check_event_trigger(GameSaveData& save_data, std::string& out_message, int& out_spike_battle) {
    QuestEventResult res = QuestEngine::check_event_triggers(current_map_id_, map_type_, save_data);
    if (!res.message.empty()) {
        out_message = res.message;
    }
    if (res.spike_battle_id >= 0) {
        out_spike_battle = res.spike_battle_id;
    }
    if (res.warp_requested) {
        load_map(res.warp_map, res.warp_map_type);
        save_data.cur_map = res.warp_map;
        save_data.in_overworld = (res.warp_map_type == MapType::OVERWORLD);
        save_data.player_x = res.warp_x;
        save_data.player_y = res.warp_y;
    }
    return res.triggered;
}

bool MapEngine::check_event_trigger(GameSaveData& save_data, std::string& out_message) {
    int dummy_battle = -1;
    return check_event_trigger(save_data, out_message, dummy_battle);
}

bool MapEngine::move_player(Direction dir, GameSaveData& save_data, std::string& out_message, int& out_spike_battle, int& out_shop_id) {
    player_facing_ = dir;
    out_message.clear();
    out_spike_battle = -1;
    out_shop_id = -1;

    int dx = 0, dy = 0;
    if (dir == Direction::UP) dy = -1;
    else if (dir == Direction::DOWN) dy = 1;
    else if (dir == Direction::LEFT) dx = -1;
    else if (dir == Direction::RIGHT) dx = 1;

    int target_x = save_data.player_x + dx;
    int target_y = save_data.player_y + dy;

    if (map_type_ == MapType::OVERWORLD) {
        target_x = (target_x + width_) % width_;
        target_y = (target_y + height_) % height_;

        // 1. Boarding the Airship
        if (save_data.vehicle != static_cast<uint8_t>(VehicleType::AIRSHIP)) {
            if (save_data.airship_visible && target_x == save_data.airship_x && target_y == save_data.airship_y) {
                save_data.vehicle = static_cast<uint8_t>(VehicleType::AIRSHIP);
                save_data.player_x = target_x;
                save_data.player_y = target_y;
                out_message = "Boarded the Airship!";
                return true;
            }
        }

        // 2. Boarding the Ship
        if (save_data.vehicle != static_cast<uint8_t>(VehicleType::SHIP) && save_data.vehicle != static_cast<uint8_t>(VehicleType::AIRSHIP)) {
            if (save_data.ship_visible && target_x == save_data.ship_x && target_y == save_data.ship_y) {
                save_data.vehicle = static_cast<uint8_t>(VehicleType::SHIP);
                save_data.player_x = target_x;
                save_data.player_y = target_y;
                out_message = "Boarded the Ship!";
                return true;
            }
        } else if (save_data.vehicle == static_cast<uint8_t>(VehicleType::SHIP)) {
            // 3. Disembarking from the Ship
            uint8_t dest_tile = get_tile_at(target_x, target_y);
            size_t dest_idx = static_cast<size_t>(dest_tile & 0x7F);
            const auto& bank_00 = loader_.get_chr_bank_00();
            bool is_sailable = (bank_00.size() >= 0x0100) ? ((bank_00[dest_idx * 2] & 0x04) == 0) : (dest_idx == 3);
            if (!is_sailable || is_port_tile(target_x, target_y)) { // Attempting to move onto land or port
                if (!is_port_tile(target_x, target_y)) {
                    out_message = "The Ship can only dock at a stone port!";
                    return false;
                } else {
                    // Dock ship at current water tile and step on land
                    save_data.ship_x = save_data.player_x;
                    save_data.ship_y = save_data.player_y;
                    save_data.vehicle = static_cast<uint8_t>(VehicleType::WALK);
                    save_data.player_x = target_x;
                    save_data.player_y = target_y;
                    out_message = "Disembarked at the port.";
                    return true;
                }
            }
        }
    }

    check_door_unlock(target_x, target_y, save_data, out_message);

    if (!can_move_to(target_x, target_y, static_cast<VehicleType>(save_data.vehicle), &save_data)) {
        return false;
    }

    save_data.player_x = target_x;
    save_data.player_y = target_y;

    check_event_trigger(save_data, out_message, out_spike_battle);

    uint8_t step_tile = get_tile_at(save_data.player_x, save_data.player_y);
    size_t tile_idx = static_cast<size_t>(step_tile & 0x7F);

    if (hazard_grace_steps_ > 0) {
        hazard_grace_steps_--;
    } else if (step_tile == 6) {
        for (auto& hero : save_data.party) {
            if (hero.stats.hp > 1) hero.stats.hp -= 1;
        }
        out_message = "Stepped on lava! -1 HP";
    }

    // Poison step damage on foot
    if (save_data.vehicle == static_cast<uint8_t>(VehicleType::WALK)) {
        bool poison_tick = false;
        for (auto& hero : save_data.party) {
            if (hero.stats.hp > 1 && (hero.status_ailments & Status::POISON)) {
                hero.stats.hp -= 1;
                poison_tick = true;
            }
        }
        if (poison_tick && out_message.empty()) {
            out_message = "Poison damage! -1 HP";
        }
    }

    const auto& bank_00 = loader_.get_chr_bank_00();

    // 1. Check Overworld ROM Teleport Triggers
    if (map_type_ == MapType::OVERWORLD) {
        int t_x = 0, t_y = 0;
        uint8_t target_map = 0;
        if (teleport_resolver_.resolve_overworld_entrance(static_cast<uint8_t>(tile_idx), loader_, t_x, t_y, target_map)) {
            teleport_resolver_.set_last_overworld_pos(save_data.player_x, save_data.player_y);
            load_map(target_map, MapType::STANDARD_MAP);
            save_data.cur_map = target_map;
            save_data.in_overworld = false;
            save_data.player_x = t_x;
            save_data.player_y = t_y;
            out_message = "Entered " + current_map_name_;
            return true;
        }
    } else {
        // 2. Check Standard Map ROM Teleports & Exits
        if (save_data.player_x <= 0 || save_data.player_x >= width_ - 1 ||
            save_data.player_y <= 0 || save_data.player_y >= height_ - 1) {
            teleport_resolver_.clear_warp_stack();
            load_map(0, MapType::OVERWORLD);
            save_data.cur_map = 0;
            save_data.in_overworld = true;
            save_data.player_x = teleport_resolver_.get_last_overworld_x();
            save_data.player_y = teleport_resolver_.get_last_overworld_y();
            out_message = "Exited to World Map";
            return true;
        }

        uint8_t tileset_id = 0;
        if (current_map_id_ < 64 && bank_00.size() >= 0x2D00) {
            tileset_id = bank_00[0x2CC0 + current_map_id_] & 0x07;
        }
        size_t prop_off = 0x0800 + (static_cast<size_t>(tileset_id) * 256) + (tile_idx * 2);
        if (prop_off + 1 < bank_00.size()) {
            uint8_t prop0 = bank_00[prop_off + 0];
            uint8_t prop1 = bank_00[prop_off + 1];
            uint8_t tele_type = prop0 & 0xC0;

            if (tele_type == 0xC0) {
                // Exit to Overworld ($AC60, $AC70)
                size_t exit_idx = prop1 & 0x0F;
                uint8_t exit_x = (0x2C60 + exit_idx < bank_00.size() && bank_00[0x2C60 + exit_idx] != 0) ? bank_00[0x2C60 + exit_idx] : static_cast<uint8_t>(teleport_resolver_.get_last_overworld_x());
                uint8_t exit_y = (0x2C70 + exit_idx < bank_00.size() && bank_00[0x2C70 + exit_idx] != 0) ? bank_00[0x2C70 + exit_idx] : static_cast<uint8_t>(teleport_resolver_.get_last_overworld_y());

                teleport_resolver_.clear_warp_stack();
                load_map(0, MapType::OVERWORLD);
                save_data.cur_map = 0;
                save_data.in_overworld = true;
                save_data.player_x = exit_x;
                save_data.player_y = exit_y;
                out_message = "Exited to World Map";
                return true;
            } else if (tele_type == 0x80) {
                // In-dungeon stairs/door teleport ($AD00, $AD40, $AD80)
                uint8_t tele_id = prop1 & 0x3F;
                if (0x2D80u + static_cast<size_t>(tele_id) >= bank_00.size()) {
                    return true;
                }
                uint8_t target_map = bank_00[0x2D80 + tele_id];
                uint8_t t_x        = bank_00[0x2D00 + tele_id];
                uint8_t t_y        = bank_00[0x2D40 + tele_id];

                teleport_resolver_.push_warp(current_map_id_, save_data.player_x, save_data.player_y);
                load_map(target_map, MapType::STANDARD_MAP);
                save_data.cur_map = target_map;
                save_data.in_overworld = false;
                save_data.player_x = t_x;
                save_data.player_y = t_y;
                out_message = "Entered " + current_map_name_;
                return true;
            } else if (tele_type == 0x40) {
                // Warp / Return / Town Exit
                if (teleport_resolver_.has_warp_stack()) {
                    auto prev = teleport_resolver_.pop_warp();
                    load_map(prev.map_id, MapType::STANDARD_MAP);
                    save_data.cur_map = prev.map_id;
                    save_data.in_overworld = false;
                    save_data.player_x = prev.x;
                    save_data.player_y = prev.y;
                    out_message = "Returned to " + current_map_name_;
                    return true;
                } else {
                    if (is_dungeon_map(current_map_id_)) {
                        bool prompt_enabled = (qol_settings_ != nullptr) ? qol_settings_->dungeon_exit_prompt : true;
                        if (prompt_enabled && !pending_exit_prompt_) {
                            pending_exit_prompt_ = true;
                            out_message = "Leave dungeon? (Step again to exit)";
                            return false;
                        }
                    }
                    pending_exit_prompt_ = false;

                    size_t exit_idx = prop1 & 0x0F;
                    uint8_t exit_x = (exit_idx > 0 && 0x2C60 + exit_idx < bank_00.size() && bank_00[0x2C60 + exit_idx] != 0) ? bank_00[0x2C60 + exit_idx] : static_cast<uint8_t>(teleport_resolver_.get_last_overworld_x());
                    uint8_t exit_y = (exit_idx > 0 && 0x2C70 + exit_idx < bank_00.size() && bank_00[0x2C70 + exit_idx] != 0) ? bank_00[0x2C70 + exit_idx] : static_cast<uint8_t>(teleport_resolver_.get_last_overworld_y());

                    teleport_resolver_.clear_warp_stack();
                    load_map(0, MapType::OVERWORLD);
                    save_data.cur_map = 0;
                    save_data.in_overworld = true;
                    save_data.player_x = exit_x;
                    save_data.player_y = exit_y;
                    out_message = "Exited to World Map";
                    return true;
                }
            }

            // 2d. Standard Map Doors, Shops, and Room Transitions
            uint8_t spec = prop0 & 0x1E;
            // Town Shop Entrance (Tileset 0, TP_SPEC_DOOR with prop1 != 0)
            if (spec == 0x02 && prop1 != 0) {
                out_shop_id = static_cast<int>(prop1);
                door_transition_timer_ = 6;
                out_message = "Welcome to the shop!";
                return true;
            }

            // Castle / Dungeon Interior Room Doorway
            if (spec == 0x04 || (spec == 0x02 && (prop1 == 0 || tileset_id != 0))) {
                if (!in_room_) {
                    in_room_ = true;
                    door_transition_timer_ = 6;
                    set_tile_at(save_data.player_x, save_data.player_y, 0x37); // MAPTILE_OPENDOOR
                    if (out_message.empty() || out_message == "Unlocked the door using the Mystic Key!") {
                        out_message = (spec == 0x04) ? "Unlocked the door using the Mystic Key!" : "Entered room";
                    }
                }
            }

            // Room Exit Tile (TP_SPEC_CLOSEROOM = 0x06)
            if (spec == 0x06) {
                if (in_room_) {
                    in_room_ = false;
                    door_transition_timer_ = 6;
                    // Revert door graphic 1 tile above
                    if (save_data.player_y > 0) {
                        uint8_t above_tile = get_tile_at(save_data.player_x, save_data.player_y - 1);
                        if (above_tile == 0x37) {
                            set_tile_at(save_data.player_x, save_data.player_y - 1, 0x36); // MAPTILE_CLOSEDDOOR
                        }
                    }
                    if (out_message.empty()) {
                        out_message = "Exited room";
                    }
                }
            }
        }
    }

    // 3. Check Custom Configured Teleports
    for (const auto& tp : teleports_) {
        if (tp.from_map == current_map_id_ && tp.from_x == save_data.player_x && tp.from_y == save_data.player_y) {
            load_map(tp.target_map, tp.target_map == 0 ? MapType::OVERWORLD : MapType::STANDARD_MAP);
            save_data.cur_map = tp.target_map;
            save_data.player_x = tp.target_x;
            save_data.player_y = tp.target_y;
            out_message = "Warped to " + current_map_name_;
            return true;
        }
    }

    return true;
}

bool MapEngine::move_player(Direction dir, GameSaveData& save_data, std::string& out_message, int& out_spike_battle) {
    int dummy_shop = -1;
    return move_player(dir, save_data, out_message, out_spike_battle, dummy_shop);
}

bool MapEngine::move_player(Direction dir, GameSaveData& save_data, std::string& out_message) {
    int dummy_battle = -1;
    int dummy_shop = -1;
    return move_player(dir, save_data, out_message, dummy_battle, dummy_shop);
}

bool MapEngine::check_interaction(GameSaveData& save_data, std::string& out_message, int& out_shop_id, int& out_battle_id) {
    out_shop_id = -1;
    out_battle_id = -1;

    // Ensure game_flags is initialized if needed
    if (save_data.game_flags[0] == 0 && loader_.get_init_game_flags().size() >= 256) {
        std::copy(loader_.get_init_game_flags().begin(), loader_.get_init_game_flags().begin() + 256, save_data.game_flags.begin());
    }

    int dx = 0, dy = 0;
    if (player_facing_ == Direction::UP) dy = -1;
    else if (player_facing_ == Direction::DOWN) dy = 1;
    else if (player_facing_ == Direction::LEFT) dx = -1;
    else if (player_facing_ == Direction::RIGHT) dx = 1;

    int facing_x = save_data.player_x + dx;
    int facing_y = save_data.player_y + dy;

    for (auto& npc : npcs_) {
        if (npc.active && npc.x == facing_x && npc.y == facing_y) {
            // On standard maps, cannot interact through closed room walls
            if (map_type_ == MapType::STANDARD_MAP) {
                bool npc_in_room = (npc.move_type & 0x80) != 0;
                if (npc_in_room != in_room_) continue;
            }

            // NPC turns to face the player upon interaction
            if (player_facing_ == Direction::UP) npc.facing = Direction::DOWN;
            else if (player_facing_ == Direction::DOWN) npc.facing = Direction::UP;
            else if (player_facing_ == Direction::LEFT) npc.facing = Direction::RIGHT;
            else if (player_facing_ == Direction::RIGHT) npc.facing = Direction::LEFT;

            bool handled = QuestEngine::check_npc_interaction(npc, save_data, loader_, out_message, out_shop_id, out_battle_id);
            if (save_data.cur_map != current_map_id_) {
                load_map(save_data.cur_map, MapType::STANDARD_MAP);
            }
            return handled;
        }
    }

    for (auto& chest : chests_) {
        if (chest.x == facing_x && chest.y == facing_y) {
            bool ok = QuestEngine::check_chest_interaction(chest, save_data, loader_, out_message);
            if (chest.opened) {
                set_tile_at(facing_x, facing_y, 0x35);
            }
            return ok;
        }
    }

    if (map_type_ == MapType::STANDARD_MAP) {
        uint8_t facing_tile = get_tile_at(facing_x, facing_y);
        size_t tile_idx = static_cast<size_t>(facing_tile & 0x7F);

        const auto& bank_00 = loader_.get_chr_bank_00();
        uint8_t tileset_id = 0;
        if (current_map_id_ < 64 && bank_00.size() >= 0x2D00) {
            tileset_id = bank_00[0x2CC0 + current_map_id_] & 0x07;
        }
        size_t prop_off = 0x0800 + (static_cast<size_t>(tileset_id) * 256) + (tile_idx * 2);
        if (prop_off + 1 < bank_00.size()) {
            uint8_t prop0 = bank_00[prop_off + 0];
            uint8_t prop1 = bank_00[prop_off + 1];
            uint8_t spec = prop0 & 0x1E;

            if (spec == 0x08) { // TP_SPEC_TREASURE
                MapChest new_chest;
                new_chest.x = facing_x;
                new_chest.y = facing_y;
                new_chest.chest_id = prop1;
                bool ok = QuestEngine::check_chest_interaction(new_chest, save_data, loader_, out_message);
                if (new_chest.opened) {
                    set_tile_at(facing_x, facing_y, 0x35);
                }
                chests_.push_back(new_chest);
                return ok;
            }
        }
    }

    uint8_t facing_tile = get_tile_at(facing_x, facing_y);
    if (facing_tile == 0x34 || facing_tile == 0x35) {
        MapChest new_chest;
        new_chest.x = facing_x;
        new_chest.y = facing_y;
        new_chest.chest_id = static_cast<uint8_t>((current_map_id_ * 4) + (facing_y * 8 + facing_x) % 16);
        if (facing_tile == 0x35) new_chest.opened = true;
        bool ok = QuestEngine::check_chest_interaction(new_chest, save_data, loader_, out_message);
        if (new_chest.opened) {
            set_tile_at(facing_x, facing_y, 0x35);
        }
        chests_.push_back(new_chest);
        return ok;
    }

    return false;
}

bool MapEngine::check_interaction(GameSaveData& save_data, std::string& out_message) {
    int dummy_shop = -1;
    int dummy_battle = -1;
    return check_interaction(save_data, out_message, dummy_shop, dummy_battle);
}

bool MapEngine::check_encounter(VehicleType vehicle) {
    if (hazard_grace_steps_ > 0) return false;
    if (vehicle == VehicleType::AIRSHIP) return false;

    uint8_t chance = 10;
    if (map_type_ == MapType::OVERWORLD) {
        if (vehicle == VehicleType::SHIP) {
            chance = 3; // 3/256 for sea
        } else {
            chance = 10; // 10/256 for foot / canoe
        }
    } else { // Standard Map / Dungeon
        // Towns (0..7), Castles (8..10), Bahamut's Room (17), and Caravan (60) are peaceful
        if (current_map_id_ <= 10 || current_map_id_ == 17 || current_map_id_ == 60) {
            return false;
        }
        const auto& rates = loader_.get_map_encounter_rates();
        if (current_map_id_ < rates.size() && rates[current_map_id_] > 0) {
            chance = rates[current_map_id_];
        } else {
            chance = 8; // fallback 8/256
        }
    }

    uint8_t roll = rng_.next_byte();
    return (roll < chance);
}

void MapEngine::update_npcs(const GameSaveData& save_data) {
    if (map_type_ != MapType::STANDARD_MAP) return;
    if (dialogue_.is_active()) return; // Pause NPC movement while talking

    for (auto& npc : npcs_) {
        if (!npc.active) continue;
        bool stationary = (npc.move_type & 0x40) != 0;
        if (stationary) continue; // Stationary NPCs do not wander

        bool npc_in_room = (npc.move_type & 0x80) != 0;
        if (in_room_ != npc_in_room) continue; // Freeze/isolate NPCs not in current room partition

        // Decrement individual movement countdown timer
        if (npc.move_timer > 0) {
            npc.move_timer--;
            continue;
        }

        // Timer expired: reset with randomized interval (45..105 frames)
        npc.move_timer = 45 + (rng_.next_byte() % 60);

        // Pick random direction (bank_0F.asm:8940 parity)
        uint8_t dir_val = rng_.next_byte() & 0x03;
        Direction new_dir = Direction::DOWN;
        if (dir_val == 0) new_dir = Direction::LEFT;
        else if (dir_val == 1) new_dir = Direction::RIGHT;
        else if (dir_val == 2) new_dir = Direction::UP;
        else new_dir = Direction::DOWN;

        int dx = 0, dy = 0;
        if (new_dir == Direction::UP) dy = -1;
        else if (new_dir == Direction::DOWN) dy = 1;
        else if (new_dir == Direction::LEFT) dx = -1;
        else if (new_dir == Direction::RIGHT) dx = 1;

        int target_x = npc.x + dx;
        int target_y = npc.y + dy;

        // 1. Check map boundaries
        if (target_x < 0 || target_x >= width_ || target_y < 0 || target_y >= height_) continue;

        // 2. Check collision with player
        if (target_x == save_data.player_x && target_y == save_data.player_y) continue;

        // 3. Check collision with other NPCs
        bool occupied = false;
        for (const auto& other : npcs_) {
            if (other.active && &other != &npc && other.x == target_x && other.y == target_y) {
                occupied = true;
                break;
            }
        }
        if (occupied) continue;

        // 4. Check tile collision (solid wall / door / water / damage / teleports)
        uint8_t tile = get_tile_at(target_x, target_y);
        size_t tile_idx = static_cast<size_t>(tile & 0x7F);

        const auto& bank_00 = loader_.get_chr_bank_00();
        uint8_t tileset_id = 0;
        if (current_map_id_ < 64 && bank_00.size() >= 0x2D00) {
            tileset_id = bank_00[0x2CC0 + current_map_id_] & 0x07;
        }
        size_t prop_off = 0x0800 + (static_cast<size_t>(tileset_id) * 256) + (tile_idx * 2);
        if (prop_off + 1 < bank_00.size()) {
            uint8_t prop0 = bank_00[prop_off + 0];
            if ((prop0 & 0xC0) != 0) continue; // Do not step onto teleports / exit tiles
            if ((prop0 & 0x01) != 0) continue; // Solid tile
            uint8_t spec = prop0 & 0x1E;
            if (spec != 0) continue; // Special tiles (doors, chests, locked doors, damage)
        }

        // Valid movement: update NPC position & facing
        npc.x = target_x;
        npc.y = target_y;
        npc.facing = new_dir;
    }
}

} // namespace ff1
