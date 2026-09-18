#include "map_renderer.hpp"
#include "ui_renderer.hpp"
#include "chr_decoder.hpp"
#include "core/map_engine.hpp"
#include "data/data_loader.hpp"
#include <algorithm>
#include <array>

namespace ff1 {

// Exact NES Disassembly Table: lut_PlayerMapmanSprTbl (bank_0F.asm line 8751)
// 8 entries (4 directions x 2 animation frames)
// Each entry has 8 bytes: {UL_tile, UL_attr, DL_tile, DL_attr, UR_tile, UR_attr, DR_tile, DR_attr}
static const uint8_t lut_PlayerMapmanSprTbl[8][8] = {
    {0x09, 0x40, 0x0B, 0x41, 0x08, 0x40, 0x0A, 0x41}, // Right, frame 0
    {0x0D, 0x40, 0x0F, 0x41, 0x0C, 0x40, 0x0E, 0x41}, // Right, frame 1
    {0x08, 0x00, 0x0A, 0x01, 0x09, 0x00, 0x0B, 0x01}, // Left,  frame 0
    {0x0C, 0x00, 0x0E, 0x01, 0x0D, 0x00, 0x0F, 0x01}, // Left,  frame 1
    {0x04, 0x00, 0x06, 0x01, 0x05, 0x00, 0x07, 0x01}, // Up,    frame 0
    {0x04, 0x00, 0x07, 0x41, 0x05, 0x00, 0x06, 0x41}, // Up,    frame 1
    {0x00, 0x00, 0x02, 0x01, 0x01, 0x00, 0x03, 0x01}, // Down,  frame 0
    {0x00, 0x00, 0x03, 0x41, 0x01, 0x00, 0x02, 0x41}  // Down,  frame 1
};

const uint8_t* MapRenderer::get_player_mapman_spr_tbl(size_t index) {
    if (index < 8) return lut_PlayerMapmanSprTbl[index];
    return lut_PlayerMapmanSprTbl[0];
}

// Exact NES Disassembly Tables: lut_2x2MapObj_* (bank_0F.asm lines 9406-9421)
// 4 directions x 2 animation frames (standing, walking)
// Each entry has 8 bytes: {UL_tile, UL_attr, DL_tile, DL_attr, UR_tile, UR_attr, DR_tile, DR_attr}
static const uint8_t lut_2x2MapObj_Right[2][8] = {
    {0x09, 0x42, 0x0B, 0x43, 0x08, 0x42, 0x0A, 0x43}, // Standing
    {0x0D, 0x42, 0x0F, 0x43, 0x0C, 0x42, 0x0E, 0x43}  // Walking
};
static const uint8_t lut_2x2MapObj_Left[2][8] = {
    {0x08, 0x02, 0x0A, 0x03, 0x09, 0x02, 0x0B, 0x03}, // Standing
    {0x0C, 0x02, 0x0E, 0x03, 0x0D, 0x02, 0x0F, 0x03}  // Walking
};
static const uint8_t lut_2x2MapObj_Up[2][8] = {
    {0x04, 0x02, 0x06, 0x03, 0x05, 0x02, 0x07, 0x03}, // Standing
    {0x04, 0x02, 0x07, 0x43, 0x05, 0x02, 0x06, 0x43}  // Walking
};
static const uint8_t lut_2x2MapObj_Down[2][8] = {
    {0x00, 0x02, 0x02, 0x03, 0x01, 0x02, 0x03, 0x03}, // Standing
    {0x00, 0x02, 0x03, 0x43, 0x01, 0x02, 0x02, 0x43}  // Walking
};

void MapRenderer::draw_map(PixelSurface& surface, uint64_t frame_counter, const MapEngine& map, const DataLoader& loader, int center_x, int center_y) {
    int num_tiles_x = (surface.width + 15) / 16;
    int num_tiles_y = (surface.height + 15) / 16;
    int center_tile_x = num_tiles_x / 2;
    int center_tile_y = num_tiles_y / 2;

    int start_tile_x = center_x - center_tile_x;
    int start_tile_y = center_y - center_tile_y;

    bool is_overworld = (map.get_map_type() == MapType::OVERWORLD);
    uint8_t map_id = map.get_current_map_id();

    const auto& bank_00 = loader.get_chr_bank_00();
    const auto& bank_02 = loader.get_chr_bank_02();
    const auto& bank_03 = loader.get_chr_bank_03();
    const auto& bank_09 = loader.get_chr_bank_09();

    if (bank_00.size() < 0x3000) {
        UIRenderer::clear(surface, is_overworld ? 0xFF145214 : 0xFF303030);
        return;
    }

    uint8_t tileset_id = 0;
    if (!is_overworld && loader.get_tileset_assignments().size() > map_id) {
        tileset_id = loader.get_tileset_assignments()[map_id] & 0x07;
    }

    auto decode_subtile = [&](uint8_t sub_idx, const std::array<uint8_t, 4>& pal) -> PixelBuffer8x8 {
        if (is_overworld) {
            size_t o = static_cast<size_t>(sub_idx) * 16;
            if (o + 16 <= bank_02.size()) {
                return CHRDecoder::decode_chr_tile(&bank_02[o], pal, false, false, false);
            }
        } else {
            if (sub_idx < 128) {
                size_t o = static_cast<size_t>(tileset_id) * 2048 + static_cast<size_t>(sub_idx) * 16;
                if (o + 16 <= bank_03.size()) {
                    return CHRDecoder::decode_chr_tile(&bank_03[o], pal, false, false, false);
                }
            } else {
                size_t o = 0x0800 + static_cast<size_t>(sub_idx - 128) * 16;
                if (o + 16 <= bank_09.size()) {
                    return CHRDecoder::decode_chr_tile(&bank_09[o], pal, false, false, false);
                }
            }
        }
        PixelBuffer8x8 empty{};
        empty.fill(lut_NESPalette[pal[0] % 64]);
        return empty;
    };

    for (int ty = 0; ty < num_tiles_y; ++ty) {
        for (int tx = 0; tx < num_tiles_x; ++tx) {
            int world_x = start_tile_x + tx;
            int world_y = start_tile_y + ty;

            uint8_t tile = 0;
            if (is_overworld) {
                int ox = (world_x % 256 + 256) % 256;
                int oy = (world_y % 256 + 256) % 256;
                tile = map.get_tile_at(ox, oy);
            } else {
                if (world_x < 0 || world_x >= 64 || world_y < 0 || world_y >= 64) {
                    UIRenderer::draw_rect(surface, tx * 16, ty * 16, 16, 16, 0xFF000000);
                    continue;
                }
                tile = map.get_tile_at(world_x, world_y);
            }

            size_t tile_idx = static_cast<size_t>(tile & 0x7F);

            uint8_t tl_idx = 0;
            uint8_t tr_idx = 0;
            uint8_t bl_idx = 0;
            uint8_t br_idx = 0;
            uint8_t pal_attr = 0;

            if (is_overworld) {
                tl_idx = bank_00[0x0100 + tile_idx];
                tr_idx = bank_00[0x0180 + tile_idx];
                bl_idx = bank_00[0x0200 + tile_idx];
                br_idx = bank_00[0x0280 + tile_idx];
                pal_attr = bank_00[0x0300 + tile_idx] & 0x03;
            } else {
                size_t tsa_base = 0x1000 + (tileset_id * 512);
                tl_idx = bank_00[tsa_base + tile_idx];
                tr_idx = bank_00[tsa_base + 0x80 + tile_idx];
                bl_idx = bank_00[tsa_base + 0x100 + tile_idx];
                br_idx = bank_00[tsa_base + 0x180 + tile_idx];
                pal_attr = bank_00[0x0400 + (tileset_id * 128) + tile_idx] & 0x03;
            }

            auto palette = is_overworld ? loader.get_overworld_palette(pal_attr)
                                        : loader.get_standard_map_palette(map_id, pal_attr, map.is_in_room());

            // Smooth palette shimmer animation EXCLUSIVELY for authentic ocean, rivers, and coastline transitions
            if (is_overworld && pal_attr == 2) {
                bool is_water_or_coast = (tile_idx >= 0x06 && tile_idx <= 0x08) ||
                                         (tile_idx >= 0x16 && tile_idx <= 0x18) ||
                                         (tile_idx >= 0x26 && tile_idx <= 0x28) ||
                                         (tile_idx >= 0x40 && tile_idx <= 0x41) ||
                                         (tile_idx == 0x44 || tile_idx == 0x46) ||
                                         (tile_idx >= 0x50 && tile_idx <= 0x51);
                if (is_water_or_coast) {
                    static const uint8_t wave_shimmer[4] = {0x21, 0x31, 0x22, 0x32};
                    uint8_t step = static_cast<uint8_t>((frame_counter / 16) % 4);
                    palette[2] = wave_shimmer[step];
                    palette[3] = wave_shimmer[(step + 1) % 4];
                }
            }

            PixelBuffer8x8 subtile_tl = decode_subtile(tl_idx, palette);
            PixelBuffer8x8 subtile_tr = decode_subtile(tr_idx, palette);
            PixelBuffer8x8 subtile_bl = decode_subtile(bl_idx, palette);
            PixelBuffer8x8 subtile_br = decode_subtile(br_idx, palette);

            UIRenderer::draw_chr_tile(surface, tx * 16, ty * 16, subtile_tl);
            UIRenderer::draw_chr_tile(surface, tx * 16 + 8, ty * 16, subtile_tr);
            UIRenderer::draw_chr_tile(surface, tx * 16, ty * 16 + 8, subtile_bl);
            UIRenderer::draw_chr_tile(surface, tx * 16 + 8, ty * 16 + 8, subtile_br);
        }
    }

    // Door transition screen flash effect
    if (map.get_door_transition_timer() > 0) {
        int timer = map.get_door_transition_timer();
        if (timer >= 4) {
            UIRenderer::draw_rect(surface, 0, 0, surface.width, surface.height, 0xFF000000);
        } else if (timer >= 2) {
            UIRenderer::draw_rect(surface, 0, 0, surface.width, surface.height, 0xFF202020);
        }
    }
}

void MapRenderer::draw_player(PixelSurface& surface, uint64_t frame_counter, const PartyCharacter& lead_char, const DataLoader& loader, Direction facing, VehicleType vehicle, uint8_t map_id, bool is_overworld) {
    int px = ((surface.width + 15) / 16 / 2) * 16;
    int py = ((surface.height + 15) / 16 / 2) * 16;

    std::array<uint8_t, 4> pal0 = loader.get_player_palette(lead_char.char_class, 0, map_id, is_overworld);
    std::array<uint8_t, 4> pal1 = loader.get_player_palette(lead_char.char_class, 1, map_id, is_overworld);

    // Map Direction + 2-Frame Walk Animation Cycle
    int dir_offset = 6; // Default Down
    if (facing == Direction::RIGHT) dir_offset = 0;
    else if (facing == Direction::LEFT) dir_offset = 2;
    else if (facing == Direction::UP) dir_offset = 4;
    else if (facing == Direction::DOWN) dir_offset = 6;

    int anim_frame = static_cast<int>((frame_counter / 16) % 2);
    int tbl_idx = dir_offset + anim_frame;

    const uint8_t* spr_tbl = lut_PlayerMapmanSprTbl[tbl_idx];
    const auto& bank_02 = loader.get_chr_bank_02();

    // Vehicle overrides: Ship = 0x1C00, Airship = 0x1D00, Player = 0x1000 + class * 0x100
    size_t hero_class_offset = 0x1000 + (static_cast<size_t>(lead_char.char_class) % 12) * 0x100;
    if (vehicle == VehicleType::SHIP) {
        hero_class_offset = 0x1C00;
        pal0 = {0x0F, 0x16, 0x30, 0x27};
        pal1 = {0x0F, 0x16, 0x30, 0x27};
    } else if (vehicle == VehicleType::AIRSHIP) {
        hero_class_offset = 0x1D00;
        pal0 = {0x0F, 0x28, 0x30, 0x12};
        pal1 = {0x0F, 0x28, 0x30, 0x12};
        // Draw airship ground shadow
        for (int sy = 0; sy < 4; ++sy) {
            for (int sx = 2; sx < 14; ++sx) {
                int spx = px + sx;
                int spy = py + 12 + sy;
                if (spx < surface.width && spy < surface.height) {
                    surface.set_pixel(spx, spy, 0xFF080810);
                }
            }
        }
        py -= 4; // Elevate in the air
    }

    size_t o_ul = hero_class_offset + (static_cast<size_t>(spr_tbl[0]) * 16);
    size_t o_dl = hero_class_offset + (static_cast<size_t>(spr_tbl[2]) * 16);
    size_t o_ur = hero_class_offset + (static_cast<size_t>(spr_tbl[4]) * 16);
    size_t o_dr = hero_class_offset + (static_cast<size_t>(spr_tbl[6]) * 16);

    bool flip_h_ul = (spr_tbl[1] & 0x40) != 0;
    bool flip_h_dl = (spr_tbl[3] & 0x40) != 0;
    bool flip_h_ur = (spr_tbl[5] & 0x40) != 0;
    bool flip_h_dr = (spr_tbl[7] & 0x40) != 0;

    const auto& pal_ul = ((spr_tbl[1] & 0x03) == 0) ? pal0 : pal1;
    const auto& pal_dl = ((spr_tbl[3] & 0x03) == 0) ? pal0 : pal1;
    const auto& pal_ur = ((spr_tbl[5] & 0x03) == 0) ? pal0 : pal1;
    const auto& pal_dr = ((spr_tbl[7] & 0x03) == 0) ? pal0 : pal1;

    if (o_ul + 16 <= bank_02.size() && o_dl + 16 <= bank_02.size() &&
        o_ur + 16 <= bank_02.size() && o_dr + 16 <= bank_02.size()) {
        PixelBuffer8x8 subtile_ul = CHRDecoder::decode_chr_tile(&bank_02[o_ul], pal_ul, flip_h_ul, false, true);
        PixelBuffer8x8 subtile_dl = CHRDecoder::decode_chr_tile(&bank_02[o_dl], pal_dl, flip_h_dl, false, true);
        PixelBuffer8x8 subtile_ur = CHRDecoder::decode_chr_tile(&bank_02[o_ur], pal_ur, flip_h_ur, false, true);
        PixelBuffer8x8 subtile_dr = CHRDecoder::decode_chr_tile(&bank_02[o_dr], pal_dr, flip_h_dr, false, true);

        UIRenderer::draw_chr_tile(surface, px, py, subtile_ul);
        UIRenderer::draw_chr_tile(surface, px, py + 8, subtile_dl);
        UIRenderer::draw_chr_tile(surface, px + 8, py, subtile_ur);
        UIRenderer::draw_chr_tile(surface, px + 8, py + 8, subtile_dr);
    }
}

void MapRenderer::draw_npc(PixelSurface& surface, uint64_t frame_counter, const MapNPC& npc, int camera_x, int camera_y, const DataLoader& loader, uint8_t map_id, bool is_overworld) {
    if (!npc.active) return;

    int num_tiles_x = (surface.width + 15) / 16;
    int num_tiles_y = (surface.height + 15) / 16;
    int start_tile_x = camera_x - num_tiles_x / 2;
    int start_tile_y = camera_y - num_tiles_y / 2;

    int screen_tile_x = npc.x - start_tile_x;
    int screen_tile_y = npc.y - start_tile_y;

    if (screen_tile_x < -1 || screen_tile_x > num_tiles_x || screen_tile_y < -1 || screen_tile_y > num_tiles_y) {
        return;
    }

    int px = screen_tile_x * 16;
    int py = screen_tile_y * 16;

    uint8_t graphic_id = npc.graphic_id;
    if (graphic_id >= 30) {
        UIRenderer::draw_rect(surface, px + 3, py + 2, 10, 12, 0xFF40E0D0);
        return;
    }

    const uint8_t* npc_chr = loader.get_npc_chr_data(graphic_id);
    if (!npc_chr) {
        UIRenderer::draw_rect(surface, px + 3, py + 2, 10, 12, 0xFF40E0D0);
        return;
    }

    // Authentic NES Map Object Sprites:
    // Upper half uses Sprite Palette 2, Lower half uses Sprite Palette 3
    std::array<uint8_t, 4> pal_top = loader.get_npc_sprite_palette(0, map_id, is_overworld);
    std::array<uint8_t, 4> pal_bottom = loader.get_npc_sprite_palette(1, map_id, is_overworld);

    int anim_frame = static_cast<int>((frame_counter / 16) % 2);
    const uint8_t* spr_tbl = nullptr;
    switch (npc.facing) {
        case Direction::RIGHT: spr_tbl = lut_2x2MapObj_Right[anim_frame]; break;
        case Direction::LEFT:  spr_tbl = lut_2x2MapObj_Left[anim_frame];  break;
        case Direction::UP:    spr_tbl = lut_2x2MapObj_Up[anim_frame];    break;
        case Direction::DOWN:
        default:               spr_tbl = lut_2x2MapObj_Down[anim_frame];  break;
    }

    size_t o_ul = static_cast<size_t>(spr_tbl[0]) * 16;
    size_t o_dl = static_cast<size_t>(spr_tbl[2]) * 16;
    size_t o_ur = static_cast<size_t>(spr_tbl[4]) * 16;
    size_t o_dr = static_cast<size_t>(spr_tbl[6]) * 16;

    bool flip_h_ul = (spr_tbl[1] & 0x40) != 0;
    bool flip_h_dl = (spr_tbl[3] & 0x40) != 0;
    bool flip_h_ur = (spr_tbl[5] & 0x40) != 0;
    bool flip_h_dr = (spr_tbl[7] & 0x40) != 0;

    PixelBuffer8x8 subtile_ul = CHRDecoder::decode_chr_tile(&npc_chr[o_ul], pal_top, flip_h_ul, false, true);
    PixelBuffer8x8 subtile_dl = CHRDecoder::decode_chr_tile(&npc_chr[o_dl], pal_bottom, flip_h_dl, false, true);
    PixelBuffer8x8 subtile_ur = CHRDecoder::decode_chr_tile(&npc_chr[o_ur], pal_top, flip_h_ur, false, true);
    PixelBuffer8x8 subtile_dr = CHRDecoder::decode_chr_tile(&npc_chr[o_dr], pal_bottom, flip_h_dr, false, true);

    UIRenderer::draw_chr_tile(surface, px, py, subtile_ul);
    UIRenderer::draw_chr_tile(surface, px, py + 8, subtile_dl);
    UIRenderer::draw_chr_tile(surface, px + 8, py, subtile_ur);
    UIRenderer::draw_chr_tile(surface, px + 8, py + 8, subtile_dr);
}

void MapRenderer::draw_npc(PixelSurface& surface, int tile_x, int tile_y, int camera_x, int camera_y, const DataLoader& loader, uint32_t color) {
    int num_tiles_x = (surface.width + 15) / 16;
    int num_tiles_y = (surface.height + 15) / 16;
    int start_tile_x = camera_x - num_tiles_x / 2;
    int start_tile_y = camera_y - num_tiles_y / 2;

    int screen_tile_x = tile_x - start_tile_x;
    int screen_tile_y = tile_y - start_tile_y;

    if (screen_tile_x < -1 || screen_tile_x > num_tiles_x || screen_tile_y < -1 || screen_tile_y > num_tiles_y) {
        return;
    }

    int px = screen_tile_x * 16;
    int py = screen_tile_y * 16;

    if (color == 0xFF6080D0) { // Docked Ship
        const auto& bank_02 = loader.get_chr_bank_02();
        size_t ship_offset = 0x1C00;
        std::array<uint8_t, 4> pal = {0x0F, 0x16, 0x30, 0x27};
        const uint8_t* spr_tbl = lut_PlayerMapmanSprTbl[6]; // Down facing ship

        size_t o_ul = ship_offset + (static_cast<size_t>(spr_tbl[0]) * 16);
        size_t o_dl = ship_offset + (static_cast<size_t>(spr_tbl[2]) * 16);
        size_t o_ur = ship_offset + (static_cast<size_t>(spr_tbl[4]) * 16);
        size_t o_dr = ship_offset + (static_cast<size_t>(spr_tbl[6]) * 16);

        if (o_ul + 16 <= bank_02.size() && o_dl + 16 <= bank_02.size() &&
            o_ur + 16 <= bank_02.size() && o_dr + 16 <= bank_02.size()) {
            PixelBuffer8x8 subtile_ul = CHRDecoder::decode_chr_tile(&bank_02[o_ul], pal, false, false, true);
            PixelBuffer8x8 subtile_dl = CHRDecoder::decode_chr_tile(&bank_02[o_dl], pal, false, false, true);
            PixelBuffer8x8 subtile_ur = CHRDecoder::decode_chr_tile(&bank_02[o_ur], pal, false, false, true);
            PixelBuffer8x8 subtile_dr = CHRDecoder::decode_chr_tile(&bank_02[o_dr], pal, false, false, true);

            UIRenderer::draw_chr_tile(surface, px, py, subtile_ul);
            UIRenderer::draw_chr_tile(surface, px, py + 8, subtile_dl);
            UIRenderer::draw_chr_tile(surface, px + 8, py, subtile_ur);
            UIRenderer::draw_chr_tile(surface, px + 8, py + 8, subtile_dr);
        } else {
            UIRenderer::draw_rect(surface, px + 3, py + 2, 10, 12, color);
        }
    } else {
        UIRenderer::draw_rect(surface, px + 3, py + 2, 10, 12, color);
    }
}

} // namespace ff1
