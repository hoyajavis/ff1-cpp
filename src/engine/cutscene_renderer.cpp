#include "cutscene_renderer.hpp"
#include "ui_renderer.hpp"
#include "map_renderer.hpp"
#include "ui/font.hpp"
#include "ui/window_box.hpp"
#include "chr_decoder.hpp"
#include "core/cutscene_engine.hpp"
#include "core/minigame_engine.hpp"
#include "data/data_loader.hpp"
#include <algorithm>
#include <string>

namespace ff1 {

void CutsceneRenderer::draw_cutscene(PixelSurface& surface, const CutsceneEngine& cutscene, const DataLoader& loader) {
    CutsceneType type = cutscene.get_active_type();

    // 1. Upper Scene Visuals (Y=0..160)
    if (type == CutsceneType::OPENING_BRIDGE) {
        // Sky / Horizon gradient
        for (int y = 0; y < 160; ++y) {
            uint32_t sky = (y < 90) ? 0xFF081830 : 0xFF183850;
            for (int x = 0; x < surface.width; ++x) {
                surface.set_pixel(x, y, sky);
            }
        }
        // Castle Conelia Silhouette in distance
        UIRenderer::draw_rect(surface, 100, 50, 56, 40, 0xFF102030);
        UIRenderer::draw_rect(surface, 112, 35, 32, 20, 0xFF102030);
        UIRenderer::draw_rect(surface, 122, 20, 12, 20, 0xFF102030);

        // Stone Bridge across the water
        UIRenderer::draw_rect(surface, 0, 120, surface.width, 40, 0xFF505050);
        UIRenderer::draw_rect(surface, 0, 116, surface.width, 4, 0xFF707070);

        // 4 Light Warriors standing on the bridge looking towards the castle (facing UP)
        const auto& bank_02 = loader.get_chr_bank_02();
        const uint8_t* spr_tbl = MapRenderer::get_player_mapman_spr_tbl(4); // Facing UP

        for (int h = 0; h < 4; ++h) {
            int hx = 76 + h * 28;
            int hy = 104;
            std::array<uint8_t, 4> hpal = loader.get_player_palette(static_cast<ClassType>(h));
            size_t hero_offset = 0x1000 + (h * 0x100);

            size_t o_ul = hero_offset + (static_cast<size_t>(spr_tbl[0]) * 16);
            size_t o_dl = hero_offset + (static_cast<size_t>(spr_tbl[2]) * 16);
            size_t o_ur = hero_offset + (static_cast<size_t>(spr_tbl[4]) * 16);
            size_t o_dr = hero_offset + (static_cast<size_t>(spr_tbl[6]) * 16);

            if (o_ul + 16 <= bank_02.size() && o_dl + 16 <= bank_02.size() &&
                o_ur + 16 <= bank_02.size() && o_dr + 16 <= bank_02.size()) {
                PixelBuffer8x8 subtile_ul = CHRDecoder::decode_chr_tile(&bank_02[o_ul], hpal, false, false, true);
                PixelBuffer8x8 subtile_dl = CHRDecoder::decode_chr_tile(&bank_02[o_dl], hpal, false, false, true);
                PixelBuffer8x8 subtile_ur = CHRDecoder::decode_chr_tile(&bank_02[o_ur], hpal, false, false, true);
                PixelBuffer8x8 subtile_dr = CHRDecoder::decode_chr_tile(&bank_02[o_dr], hpal, false, false, true);

                UIRenderer::draw_chr_tile(surface, hx, hy, subtile_ul);
                UIRenderer::draw_chr_tile(surface, hx, hy + 8, subtile_dl);
                UIRenderer::draw_chr_tile(surface, hx + 8, hy, subtile_ur);
                UIRenderer::draw_chr_tile(surface, hx + 8, hy + 8, subtile_dr);
            }
        }
    } else if (type == CutsceneType::ENDING_CREDITS) {
        // Grand Epilogue Cliff Horizon
        for (int y = 0; y < 160; ++y) {
            uint32_t sky = (y < 60) ? 0xFF001030 : ((y < 110) ? 0xFF102850 : 0xFF204870);
            for (int x = 0; x < surface.width; ++x) {
                surface.set_pixel(x, y, sky);
            }
        }
        // Golden sunrise glow
        UIRenderer::draw_rect(surface, 100, 70, 56, 30, 0xFF706030);

        // Grassy Cliff on left
        for (int cy = 110; cy < 160; ++cy) {
            int cx_width = 160 - (cy - 110) * 2;
            UIRenderer::draw_rect(surface, 0, cy, std::max(0, cx_width), 1, 0xFF185018);
        }

        // 4 Light Warriors standing in profile on the cliff
        const auto& bank_02 = loader.get_chr_bank_02();
        const uint8_t* spr_tbl = MapRenderer::get_player_mapman_spr_tbl(0); // Facing RIGHT in profile

        for (int h = 0; h < 4; ++h) {
            int hx = 24 + h * 20;
            int hy = 96;
            std::array<uint8_t, 4> hpal = loader.get_player_palette(static_cast<ClassType>(h));
            size_t hero_offset = 0x1000 + (h * 0x100);

            size_t o_ul = hero_offset + (static_cast<size_t>(spr_tbl[0]) * 16);
            size_t o_dl = hero_offset + (static_cast<size_t>(spr_tbl[2]) * 16);
            size_t o_ur = hero_offset + (static_cast<size_t>(spr_tbl[4]) * 16);
            size_t o_dr = hero_offset + (static_cast<size_t>(spr_tbl[6]) * 16);

            if (o_ul + 16 <= bank_02.size() && o_dl + 16 <= bank_02.size() &&
                o_ur + 16 <= bank_02.size() && o_dr + 16 <= bank_02.size()) {
                PixelBuffer8x8 subtile_ul = CHRDecoder::decode_chr_tile(&bank_02[o_ul], hpal, false, false, true);
                PixelBuffer8x8 subtile_dl = CHRDecoder::decode_chr_tile(&bank_02[o_dl], hpal, false, false, true);
                PixelBuffer8x8 subtile_ur = CHRDecoder::decode_chr_tile(&bank_02[o_ur], hpal, false, false, true);
                PixelBuffer8x8 subtile_dr = CHRDecoder::decode_chr_tile(&bank_02[o_dr], hpal, false, false, true);

                UIRenderer::draw_chr_tile(surface, hx, hy, subtile_ul);
                UIRenderer::draw_chr_tile(surface, hx, hy + 8, subtile_dl);
                UIRenderer::draw_chr_tile(surface, hx + 8, hy, subtile_ur);
                UIRenderer::draw_chr_tile(surface, hx + 8, hy + 8, subtile_dr);
            }
        }

        std::string sub = cutscene.get_current_subtitle();
        if (sub == "THE END") {
            WindowBox::draw_box(surface, 10, 6, 12, 5);
            Font::draw_string(surface, 13, 8, "THE END");
        }
    } else {
        // Generic starry scene
        for (int y = 0; y < 160; ++y) {
            for (int x = 0; x < surface.width; ++x) {
                surface.set_pixel(x, y, 0xFF000000);
            }
        }
    }

    // 2. Lower Narrative Subtitle Window (Y=160..240)
    WindowBox::draw_box(surface, 1, 20, 30, 9);
    Font::draw_string(surface, 2, 22, cutscene.get_current_subtitle());
    Font::draw_string(surface, 2, 26, "Press SPACE to continue...");
}

void CutsceneRenderer::draw_puzzle(PixelSurface& surface, const MiniGameEngine& minigame, const DataLoader& loader) {
    UIRenderer::clear(surface, 0xFF000000);

    // Frame the 15-Puzzle board in center
    WindowBox::draw_box(surface, 4, 2, 24, 26);
    Font::draw_string(surface, 6, 4, "15-PUZZLE EASTER EGG");

    std::string move_str = "MOVES: " + std::to_string(minigame.get_move_count());
    Font::draw_string(surface, 6, 6, move_str);

    const auto& board = minigame.get_board();
    const auto& puzzle_chr = loader.get_puzzle_chr();

    // 4x4 Grid
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            int slot = r * 4 + c;
            uint8_t tile_num = board[slot];
            int px = 56 + c * 36;
            int py = 72 + r * 32;

            if (tile_num == 0) {
                // Empty slot
                UIRenderer::draw_rect(surface, px, py, 32, 28, 0xFF181818);
            } else {
                // Tile block
                UIRenderer::draw_rect(surface, px, py, 32, 28, 0xFF284878);
                UIRenderer::draw_rect(surface, px + 1, py + 1, 30, 26, 0xFF3868A8);

                // Decode 1bpp number tile if puzzle_chr is available
                size_t num_offset = static_cast<size_t>(tile_num) * 8;
                if (num_offset + 8 <= puzzle_chr.size()) {
                    PixelBuffer8x8 num_tile = CHRDecoder::decode_1bpp_tile(
                        &puzzle_chr[num_offset], 0xFFFFFFFF, 0x00000000
                    );
                    UIRenderer::draw_chr_tile(surface, px + 12, py + 10, num_tile);
                } else {
                    std::string tstr = std::to_string(tile_num);
                    Font::draw_string(surface, (px + 12) / 8, (py + 10) / 8, tstr);
                }
            }
        }
    }

    Font::draw_string(surface, 6, 24, "SPACE to Slide, [P] Exit");
}

} // namespace ff1
