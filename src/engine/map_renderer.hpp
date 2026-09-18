#ifndef MAP_RENDERER_HPP
#define MAP_RENDERER_HPP

#include "ui/pixel_surface.hpp"
#include "data/game_types.hpp"
#include "data/input_types.hpp"
#include <cstdint>

namespace ff1 {

class MapEngine;
class DataLoader;
struct MapNPC;

class MapRenderer {
public:
    static void draw_map(PixelSurface& surface, uint64_t frame_counter, const MapEngine& map, const DataLoader& loader, int center_x, int center_y);
    static void draw_player(PixelSurface& surface, uint64_t frame_counter, const PartyCharacter& lead_char, const DataLoader& loader, Direction facing, VehicleType vehicle = VehicleType::WALK, uint8_t map_id = 0, bool is_overworld = false);
    static void draw_npc(PixelSurface& surface, uint64_t frame_counter, const MapNPC& npc, int camera_x, int camera_y, const DataLoader& loader, uint8_t map_id = 0, bool is_overworld = false);
    static void draw_npc(PixelSurface& surface, int tile_x, int tile_y, int camera_x, int camera_y, const DataLoader& loader, uint32_t color = 0xFF40E0D0);

    // Exact NES Disassembly Table: lut_PlayerMapmanSprTbl (bank_0F.asm line 8751)
    // 8 entries (4 directions x 2 animation frames)
    static const uint8_t* get_player_mapman_spr_tbl(size_t index);
};

} // namespace ff1

#endif // MAP_RENDERER_HPP
