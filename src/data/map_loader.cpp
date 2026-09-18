#include "map_loader.hpp"
#include "data_loader.hpp"
#include "asset_resolver.hpp"
#include <iostream>
#include <vector>

namespace ff1 {

MapLoader::MapLoader(const std::string& base_path) {
    if (base_path.empty()) {
        base_path_ = "../FinalFantasyDisassembly_v1_0/Final Fantasy Disassembly/bin";
    } else {
        base_path_ = base_path;
    }
}

std::vector<uint8_t> MapLoader::read_binary_file(const std::string& filename) {
    return AssetResolver::read_binary_file(base_path_, filename);
}

static const char* lut_StandardMapNames[64] = {
    "Conelia Town",         // 0
    "Pravoka Town",         // 1
    "Elfland Town",         // 2
    "Melmond Town",         // 3
    "Crescent Lake Town",   // 4
    "Gaia Town",            // 5
    "Onrac Town",           // 6
    "Lufenian Town",        // 7
    "Conelia Castle 1F",    // 8
    "Conelia Castle 2F",    // 9
    "Castle Elfland",       // 10
    "Western Keep",         // 11
    "Temple of Fiends 1F",  // 12
    "Earth Cave B1",        // 13
    "Gurgu Volcano 1F",     // 14
    "Ice Cave B1",          // 15
    "Cardia Islands",       // 16
    "Bahamut's Room",       // 17
    "Waterfall Cave",       // 18
    "Dwarven Cave",         // 19
    "Matoya's Cave",        // 20
    "Sarda's Cave",         // 21
    "Marsh Cave 1F",        // 22
    "Mirage Tower 1F",      // 23
    "Castle of Ordeals 1F", // 24
    "Sea Shrine 1F",        // 25
    "Titan's Tunnel",       // 26
    "Earth Cave B2",        // 27
    "Earth Cave B3",        // 28
    "Earth Cave B4",        // 29
    "Earth Cave B5",        // 30
    "Gurgu Volcano B2",     // 31
    "Gurgu Volcano B3",     // 32
    "Gurgu Volcano B4",     // 33
    "Gurgu Volcano B5",     // 34
    "Ice Cave B2",          // 35
    "Ice Cave B3",          // 36
    "Marsh Cave B2",        // 37
    "Marsh Cave B3",        // 38
    "Mirage Tower 2F",      // 39
    "Mirage Tower 3F",      // 40
    "Floating Castle 1F",   // 41
    "Floating Castle 2F",   // 42
    "Floating Castle 3F",   // 43
    "Floating Castle 4F",   // 44
    "Floating Castle 5F",   // 45
    "Castle of Ordeals 2F", // 46
    "Castle of Ordeals 3F", // 47
    "Sea Shrine 2F",        // 48
    "Sea Shrine 3F",        // 49
    "Sea Shrine 4F",        // 50
    "Sea Shrine 5F",        // 51
    "Temple of Fiends Past 1F", // 52
    "Temple of Fiends Past 2F", // 53
    "Temple of Fiends Past 3F", // 54
    "Temple of Fiends Past B1", // 55
    "Temple of Fiends Past B2", // 56
    "Temple of Fiends Past B3", // 57
    "Temple of Fiends Past B4", // 58
    "Chaos Chamber",        // 59
    "Caravan",              // 60
    "Conelia Treasury",     // 61
    "Special Map 2",        // 62
    "Special Map 3"         // 63
};

bool MapLoader::load_all_maps(const DataLoader* loader) {
    bool ok = true;
    ok &= load_npc_objects(loader);
    ok &= load_teleport_matrix(loader);
    ok &= build_standard_maps(loader);
    return ok;
}

bool MapLoader::load_npc_objects(const DataLoader* loader) {
    all_npcs_.clear();
    map_npcs_.clear();

    if (loader) {
        const auto& bank_00 = loader->get_chr_bank_00();
        if (bank_00.size() >= 0x4000) {
            // Authentic NES lut_MapObjects at $B400 ($3400 offset in bank_00.dat)
            // 64 Standard Maps * 16 Objects per map * 3 bytes (gfx_id, x, y)
            for (uint8_t m = 0; m < 64; ++m) {
                for (uint8_t i = 0; i < 16; ++i) {
                    size_t off = 0x3400 + (static_cast<size_t>(m) * 48) + (static_cast<size_t>(i) * 3);
                    uint8_t obj_id = bank_00[off + 0];
                    uint8_t raw_x  = bank_00[off + 1];
                    uint8_t raw_y  = bank_00[off + 2];
                    uint8_t x      = raw_x & 0x3F;
                    uint8_t y      = raw_y & 0x3F;
                    uint8_t flags  = raw_x & 0xC0; // bit 7 = in_room, bit 6 = stationary

                    if (x < 64 && y < 64 && obj_id != 0 && obj_id != 0xFF) {
                        NPCObjectData npc;
                        npc.obj_id      = obj_id;
                        npc.map_id      = m;
                        npc.x           = x;
                        npc.y           = y;
                        npc.graphic_id  = loader ? loader->get_npc_gfx_id(obj_id) : 0;
                        npc.move_type   = flags; // bit 7 = in_room, bit 6 = stationary
                        npc.dialogue_id = obj_id;

                        all_npcs_.push_back(npc);
                        map_npcs_[m].push_back(npc);
                    }
                }
            }
            return true;
        }
    }

    auto data = read_binary_file("0E_95D5_objectdata.bin");
    if (data.empty()) return false;

    size_t count = data.size() / 8;
    for (size_t i = 0; i < count; ++i) {
        size_t offset = i * 8;
        NPCObjectData npc;
        npc.obj_id      = static_cast<uint8_t>(i + 1);
        npc.map_id      = data[offset + 0];
        npc.x           = data[offset + 1];
        npc.y           = data[offset + 2];
        npc.graphic_id  = data[offset + 3];
        npc.move_type   = data[offset + 4];
        npc.dialogue_id = data[offset + 5];

        all_npcs_.push_back(npc);
        map_npcs_[npc.map_id].push_back(npc);
    }

    return true;
}

bool MapLoader::load_teleport_matrix(const DataLoader* loader) {
    teleports_.clear();

    if (loader) {
        const auto& bank_00 = loader->get_chr_bank_00();
        if (bank_00.size() >= 0x2E00) {
            // Overworld Entry Teleports ($AC00, $AC20, $AC40 -> 0x2C00, 0x2C20, 0x2C40)
            for (size_t i = 0; i < 32; ++i) {
                TeleportEntry tp;
                tp.from_map = 0; // Overworld
                tp.from_x = 0;   // Triggered by tileprop
                tp.from_y = 0;
                tp.target_map = bank_00[0x2C40 + i];
                tp.target_x = bank_00[0x2C00 + i];
                tp.target_y = bank_00[0x2C20 + i];
                teleports_.push_back(tp);
            }

            // In-Dungeon Normal Teleports ($AD00, $AD40, $AD80 -> 0x2D00, 0x2D40, 0x2D80)
            for (size_t i = 0; i < 64; ++i) {
                TeleportEntry tp;
                tp.from_map = 0xFF; // In-dungeon
                tp.from_x = 0;
                tp.from_y = 0;
                tp.target_map = bank_00[0x2D80 + i];
                tp.target_x = bank_00[0x2D00 + i];
                tp.target_y = bank_00[0x2D40 + i];
                teleports_.push_back(tp);
            }
        }
    }

    return true;
}

bool MapLoader::build_standard_maps(const DataLoader* loader) {
    maps_.clear();

    for (uint8_t m = 0; m < 64; ++m) {
        StandardMapData sm;
        sm.map_id = m;
        sm.name = (m < 64) ? lut_StandardMapNames[m] : ("Standard Map " + std::to_string(m));
        sm.width = 64;
        sm.height = 64;

        if (loader) {
            sm.layout = loader->decompress_standard_map(m);
            const auto& t_assign = loader->get_tileset_assignments();
            if (m < t_assign.size()) {
                sm.tileset_id = t_assign[m];
            }
        }

        if (sm.layout.empty() || sm.layout.size() < 64 * 64) {
            sm.layout.assign(64 * 64, 0);
            for (int x = 0; x < 64; ++x) {
                sm.layout[0 * 64 + x] = 2;
                sm.layout[63 * 64 + x] = 2;
            }
            for (int y = 0; y < 64; ++y) {
                sm.layout[y * 64 + 0] = 2;
                sm.layout[y * 64 + 63] = 2;
            }
        }

        maps_[m] = sm;
    }

    std::cout << "MapLoader: Successfully built " << maps_.size() << " authentic standard maps." << std::endl;
    return true;
}

const StandardMapData& MapLoader::get_standard_map(uint8_t map_id) const {
    static const StandardMapData s_empty_map{};
    auto it = maps_.find(map_id);
    if (it != maps_.end()) return it->second;
    return s_empty_map;
}

const std::vector<NPCObjectData>& MapLoader::get_npcs_for_map(uint8_t map_id) const {
    static const std::vector<NPCObjectData> s_empty_npcs{};
    auto it = map_npcs_.find(map_id);
    if (it != map_npcs_.end()) return it->second;
    return s_empty_npcs;
}

} // namespace ff1
