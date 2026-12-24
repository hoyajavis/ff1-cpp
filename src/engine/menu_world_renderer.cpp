#include "menu_renderer.hpp"
#include "ui_renderer.hpp"
#include "ui/font.hpp"
#include "ui/hud_widgets.hpp"
#include "ui/window_box.hpp"
#include "core/menu_engine.hpp"
#include "core/spell_inventory.hpp"
#include "data/data_loader.hpp"
#include "data/game_data_utils.hpp"
#include "engine/qol_settings.hpp"
#include "engine/input_manager.hpp"
#include "core/equipment_manager.hpp"
#include <algorithm>
#include <vector>
#include <string>

namespace ff1 {

namespace {

static const uint8_t lut_MinimapTileset[128] = {
    1,5,5,1,1,1,1,1,1,1,1,1,1,1,6,0,
    1,1,1,1,1,1,0,0,0,1,1,5,5,6,2,3,
    1,3,1,1,1,1,1,0,1,5,5,5,1,1,1,5,
    1,1,5,1,5,5,2,2,5,5,5,1,3,3,3,1,
    0,0,2,2,0,2,4,1,1,5,5,1,5,5,5,1,
    0,0,2,2,1,1,1,5,5,1,5,1,1,5,1,1,
    1,1,1,1,5,5,5,5,5,5,5,3,5,5,5,3,
    1,1,1,1,1,1,1,1,1,2,0,3,3,3,3,3
};

static void draw_2bpp_tile(PixelSurface& surface, const uint8_t* tile_data, int dest_x, int dest_y,
                           const std::array<uint32_t, 4>& pal, bool flip_h = false, bool flip_v = false, bool transparent_zero = true) {
    if (!tile_data) return;
    for (int r = 0; r < 8; ++r) {
        int src_r = flip_v ? (7 - r) : r;
        uint8_t bp0 = tile_data[src_r];
        uint8_t bp1 = tile_data[src_r + 8];
        for (int c = 0; c < 8; ++c) {
            int src_c = flip_h ? c : (7 - c);
            uint8_t col_idx = ((bp0 >> src_c) & 1) | (((bp1 >> src_c) & 1) << 1);
            if (transparent_zero && col_idx == 0) continue;
            int px = dest_x + c;
            int py = dest_y + r;
            if (px >= 0 && px < surface.width && py >= 0 && py < surface.height) {
                surface.set_pixel(px, py, pal[col_idx]);
            }
        }
    }
}

static void draw_dragon_decor(PixelSurface& surface, const uint8_t* decor_data, int dest_x, int dest_y,
                              const std::array<uint32_t, 4>& pal, bool flip_h, bool flip_v) {
    if (!decor_data) return;
    for (int dr = 0; dr < 8; ++dr) {
        int r_idx = flip_v ? (7 - dr) : dr;
        for (int dc = 0; dc < 6; ++dc) {
            int c_idx = flip_h ? (5 - dc) : dc;
            int tile_idx = r_idx * 6 + c_idx;
            const uint8_t* tdata = &decor_data[tile_idx * 16];
            draw_2bpp_tile(surface, tdata, dest_x + dc * 8, dest_y + dr * 8, pal, flip_h, flip_v, true);
        }
    }
}

} // namespace

void MenuRenderer::draw_title_banner(PixelSurface& surface, const DataLoader& loader, int x, int y) {
    const auto& title_chr = loader.get_minimap_title_chr();
    if (title_chr.size() < 640) {
        Font::draw_string(surface, x / 8 + 1, y / 8, "FINAL FANTASY", 0xFFF8D878);
        return;
    }

    std::array<uint32_t, 4> pal = {
        0x00000000, // 0: Transparent
        0xFF201040, // 1: Shadow
        0xFFF8D878, // 2: Pale Gold/Tan
        0xFF000000  // 3: Dark Outline
    };

    // Row 0: tiles 0..7 at x + 16, y + 0
    for (int t = 0; t < 8; ++t) {
        draw_2bpp_tile(surface, &title_chr[t * 16], x + 16 + t * 8, y + 0, pal, false, false, true);
    }
    // Row 1: tiles 8..15 at x + 16, y + 8
    for (int t = 0; t < 8; ++t) {
        draw_2bpp_tile(surface, &title_chr[(8 + t) * 16], x + 16 + t * 8, y + 8, pal, false, false, true);
    }
    // Row 2: tiles 16..27 at x + 0, y + 16
    for (int t = 0; t < 12; ++t) {
        draw_2bpp_tile(surface, &title_chr[(16 + t) * 16], x + t * 8, y + 16, pal, false, false, true);
    }
    // Row 3: tiles 28..39 at x + 0, y + 24
    for (int t = 0; t < 12; ++t) {
        draw_2bpp_tile(surface, &title_chr[(28 + t) * 16], x + t * 8, y + 24, pal, false, false, true);
    }
}

void MenuRenderer::draw_world_map_screen(PixelSurface& surface, uint64_t frame_counter, const DataLoader& loader, int player_x, int player_y) {
    GameSaveData dummy;
    dummy.player_x = player_x;
    dummy.player_y = player_y;
    draw_world_map_screen(surface, frame_counter, loader, dummy);
}

void MenuRenderer::draw_world_map_screen(PixelSurface& surface, uint64_t frame_counter, const DataLoader& loader, const GameSaveData& save_data) {
    // 1. Authentic NES Royal Ocean Blue Canvas (Palette $02)
    UIRenderer::clear(surface, 0xFF001888);

    // 2. Corner Dragon Crest Medallions (minimap_decor.chr)
    const auto& decor_chr = loader.get_minimap_decor_chr();
    if (decor_chr.size() >= 768) {
        std::array<uint32_t, 4> pal_decor = { 0xFF001888, 0xFF201040, 0xFFF8D878, 0xFF000000 };
        // Top-Left (normal)
        draw_dragon_decor(surface, decor_chr.data(), 16, 8, pal_decor, false, false);
        // Top-Right (flip H)
        draw_dragon_decor(surface, decor_chr.data(), 192, 8, pal_decor, true, false);
        // Bottom-Left (flip V)
        draw_dragon_decor(surface, decor_chr.data(), 16, 136, pal_decor, false, true);
        // Bottom-Right (flip H & V)
        draw_dragon_decor(surface, decor_chr.data(), 192, 136, pal_decor, true, true);
    }

    // 3. Authentic Gothic "FINAL FANTASY" Title Banner
    draw_title_banner(surface, loader, 80, 6);

    // 4. Center 128x128 Overworld Continent Map
    int map_origin_x = 64; // X: 64..191
    int map_origin_y = 40; // Y: 40..167

    // Decorative frame border around map
    UIRenderer::draw_rect(surface, map_origin_x - 1, map_origin_y - 1, 130, 130, 0xFF000000);
    UIRenderer::draw_rect(surface, map_origin_x - 2, map_origin_y - 2, 132, 1, 0xFFF8D878);
    UIRenderer::draw_rect(surface, map_origin_x - 2, map_origin_y + 129, 132, 1, 0xFFF8D878);
    UIRenderer::draw_rect(surface, map_origin_x - 2, map_origin_y - 2, 1, 132, 0xFFF8D878);
    UIRenderer::draw_rect(surface, map_origin_x + 129, map_origin_y - 2, 1, 132, 0xFFF8D878);

    const auto& ow_map = loader.get_overworld_map();
    bool town_blink = ((frame_counter / 12) % 2) == 0;

    if (ow_map.size() >= 256 * 256) {
        for (int my = 0; my < 128; ++my) {
            for (int mx = 0; mx < 128; ++mx) {
                uint8_t t0 = ow_map[(my * 2) * 256 + (mx * 2)];
                uint8_t t1 = ow_map[(my * 2) * 256 + (mx * 2 + 1)];
                uint8_t t2 = ow_map[(my * 2 + 1) * 256 + (mx * 2)];
                uint8_t t3 = ow_map[(my * 2 + 1) * 256 + (mx * 2 + 1)];

                uint8_t m0 = (t0 < 128) ? lut_MinimapTileset[t0] : 1;
                uint8_t m1 = (t1 < 128) ? lut_MinimapTileset[t1] : 1;
                uint8_t m2 = (t2 < 128) ? lut_MinimapTileset[t2] : 1;
                uint8_t m3 = (t3 < 128) ? lut_MinimapTileset[t3] : 1;

                uint8_t combined = m0 | m1 | m2 | m3;
                uint8_t col_code = combined & 0x03;
                bool has_marker = (combined & 0x04) != 0;

                uint32_t pcol = 0xFF001888; // Ocean
                if (col_code == 1) pcol = 0xFF008888; // Shallows/Coastlines
                else if (col_code == 2) pcol = 0xFFD8B060; // Desert/Mountains
                else if (col_code == 3) pcol = 0xFF209020; // Grassland/Forest

                if (has_marker && town_blink) {
                    pcol = 0xFFFFF0A0; // Blinking town/dungeon beacon
                }

                int sx = map_origin_x + mx;
                int sy = map_origin_y + my;
                if (sx >= 0 && sx < surface.width && sy >= 0 && sy < surface.height) {
                    surface.set_pixel(sx, sy, pcol);
                }
            }
        }
    } else {
        // Fallback procedural continent
        UIRenderer::draw_rect(surface, map_origin_x, map_origin_y, 128, 128, 0xFF001888);
        UIRenderer::draw_rect(surface, map_origin_x + 30, map_origin_y + 30, 68, 68, 0xFF209020);
    }

    // 5. Vehicle Markers (Ship & Airship)
    if (save_data.ship_visible) {
        int sx = map_origin_x + std::clamp(static_cast<int>(save_data.ship_x / 2), 0, 127);
        int sy = map_origin_y + std::clamp(static_cast<int>(save_data.ship_y / 2), 0, 127);
        UIRenderer::draw_rect(surface, sx - 1, sy - 1, 3, 3, 0xFF00FFFF);
        surface.set_pixel(sx, sy, 0xFFFFFFFF);
    }

    if (save_data.airship_visible) {
        int ax = map_origin_x + std::clamp(static_cast<int>(save_data.airship_x / 2), 0, 127);
        int ay = map_origin_y + std::clamp(static_cast<int>(save_data.airship_y / 2), 0, 127);
        UIRenderer::draw_rect(surface, ax - 2, ay, 5, 1, 0xFFFFD700);
        UIRenderer::draw_rect(surface, ax, ay - 2, 1, 5, 0xFFFFD700);
        surface.set_pixel(ax, ay, 0xFFFFFFFF);
    }

    // 6. Blinking Player Crosshair (+)
    if ((frame_counter / 8) % 2 == 0) {
        int px = map_origin_x + std::clamp(static_cast<int>(save_data.player_x / 2), 0, 127);
        int py = map_origin_y + std::clamp(static_cast<int>(save_data.player_y / 2), 0, 127);
        UIRenderer::draw_rect(surface, px - 2, py, 5, 1, 0xFFFFFFFF);
        UIRenderer::draw_rect(surface, px, py - 2, 1, 5, 0xFFFFFFFF);
        surface.set_pixel(px, py, 0xFFFF3030); // Red core
    }

    // 7. Status Telemetry & Controls Box (Bottom)
    WindowBox::draw_box(surface, 2, 22, 28, 7);

    std::string pos_str = "POS: X:" + std::to_string(save_data.player_x) + " Y:" + std::to_string(save_data.player_y);
    Font::draw_string(surface, 4, 23, pos_str, 0xFFF8D878);

    if (save_data.airship_visible) {
        Font::draw_string(surface, 19, 23, "AIRSHIP", 0xFFFFD700);
    } else if (save_data.ship_visible) {
        Font::draw_string(surface, 21, 23, "SHIP", 0xFF00E5FF);
    }

    // Elemental Orbs
    Font::draw_string(surface, 4, 25, "ORBS:");
    bool earth_lit = save_data.orbs_lit[0] || (save_data.key_items_and_flags[QuestFlag::EARTH_ORB_LIT] != 0);
    bool fire_lit  = save_data.orbs_lit[1] || (save_data.key_items_and_flags[QuestFlag::FIRE_ORB_LIT] != 0);
    bool water_lit = save_data.orbs_lit[2] || (save_data.key_items_and_flags[QuestFlag::WATER_ORB_LIT] != 0);
    bool air_lit   = save_data.orbs_lit[3] || (save_data.key_items_and_flags[QuestFlag::WIND_ORB_LIT] != 0);

    Font::draw_string(surface, 10, 25, "E", earth_lit ? 0xFFFFB020 : 0xFF505050);
    Font::draw_string(surface, 12, 25, earth_lit ? "*" : "-", earth_lit ? 0xFFFFB020 : 0xFF505050);

    Font::draw_string(surface, 15, 25, "F", fire_lit ? 0xFFFF4040 : 0xFF505050);
    Font::draw_string(surface, 17, 25, fire_lit ? "*" : "-", fire_lit ? 0xFFFF4040 : 0xFF505050);

    Font::draw_string(surface, 20, 25, "W", water_lit ? 0xFF30B0FF : 0xFF505050);
    Font::draw_string(surface, 22, 25, water_lit ? "*" : "-", water_lit ? 0xFF30B0FF : 0xFF505050);

    Font::draw_string(surface, 25, 25, "A", air_lit ? 0xFFFFFFFF : 0xFF505050);
    Font::draw_string(surface, 27, 25, air_lit ? "*" : "-", air_lit ? 0xFFFFFFFF : 0xFF505050);

    Font::draw_string(surface, 4, 27, "[B/SELECT/ESC] Return", 0xFFA0A0A0);
}


} // namespace ff1
