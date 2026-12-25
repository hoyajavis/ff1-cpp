#include "renderer.hpp"
#include "ui/pixel_surface.hpp"
#include "ui_renderer.hpp"
#include "map_renderer.hpp"
#include "battle_renderer.hpp"
#include "menu_renderer.hpp"
#include "intro_renderer.hpp"
#include "cutscene_renderer.hpp"
#include "core/map_engine.hpp"
#include "ui/font.hpp"
#include <algorithm>

namespace ff1 {

Renderer::Renderer(int width, int height)
    : width_(width), height_(height), buffer_(width * height, 0xFF000000), frame_counter_(0) {}

void Renderer::clear(uint32_t color) {
    PixelSurface surface(buffer_.data(), buffer_.size(), width_, height_, width_, 0, 0);
    UIRenderer::clear(surface, color);
    frame_counter_++;
}

void Renderer::draw_rect(int px, int py, int pw, int ph, uint32_t color) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    UIRenderer::draw_rect(surface, px, py, pw, ph, color);
}

void Renderer::draw_chr_tile(int px, int py, const PixelBuffer8x8& tile) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    UIRenderer::draw_chr_tile(surface, px, py, tile);
}

void Renderer::draw_map(const MapEngine& map, const DataLoader& loader, int center_x, int center_y) {
    PixelSurface surface(buffer_.data(), buffer_.size(), width_, height_, width_, 0, 0);
    MapRenderer::draw_map(surface, frame_counter_, map, loader, center_x, center_y);
}

void Renderer::draw_player(const PartyCharacter& lead_char, const DataLoader& loader, Direction facing, VehicleType vehicle, uint8_t map_id, bool is_overworld) {
    PixelSurface surface(buffer_.data(), buffer_.size(), width_, height_, width_, 0, 0);
    MapRenderer::draw_player(surface, frame_counter_, lead_char, loader, facing, vehicle, map_id, is_overworld);
}

void Renderer::draw_npc(const MapNPC& npc, int camera_x, int camera_y, const DataLoader& loader, uint8_t map_id, bool is_overworld) {
    PixelSurface surface(buffer_.data(), buffer_.size(), width_, height_, width_, 0, 0);
    MapRenderer::draw_npc(surface, frame_counter_, npc, camera_x, camera_y, loader, map_id, is_overworld);
}

void Renderer::draw_npc(int tile_x, int tile_y, int camera_x, int camera_y, const DataLoader& loader, uint32_t color) {
    PixelSurface surface(buffer_.data(), buffer_.size(), width_, height_, width_, 0, 0);
    MapRenderer::draw_npc(surface, tile_x, tile_y, camera_x, camera_y, loader, color);
}

void Renderer::draw_battle(const BattleEngine& battle, const GameSaveData& save_data, const DataLoader& loader) {
    PixelSurface surface(buffer_.data(), buffer_.size(), width_, height_, width_, 0, 0);
    BattleRenderer::draw_battle(surface, frame_counter_, battle, save_data, loader);
}

void Renderer::draw_intro_story(const IntroEngine& intro, const DataLoader* loader) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    IntroRenderer::draw_intro_story(surface, frame_counter_, intro, loader);
}

void Renderer::draw_title_screen(const IntroEngine& intro, bool has_save_file, bool has_suspend_save, const DataLoader* loader) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    IntroRenderer::draw_title_screen(surface, intro, has_save_file, has_suspend_save, loader);
}

void Renderer::draw_preset_selection(const IntroEngine& intro) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    IntroRenderer::draw_preset_selection(surface, intro);
}

void Renderer::draw_custom_config(const IntroEngine& intro, const QoLSettings* qol) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    IntroRenderer::draw_custom_config(surface, intro, qol);
}

void Renderer::draw_party_creation(const IntroEngine& intro, const DataLoader& loader) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    IntroRenderer::draw_party_creation(surface, frame_counter_, intro, loader);
}

void Renderer::draw_name_input_screen(const IntroEngine& intro) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    IntroRenderer::draw_name_input_screen(surface, intro);
}

void Renderer::draw_cutscene(const CutsceneEngine& cutscene, const DataLoader& loader) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    CutsceneRenderer::draw_cutscene(surface, cutscene, loader);
}

void Renderer::draw_puzzle(const MiniGameEngine& minigame, const DataLoader& loader) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    CutsceneRenderer::draw_puzzle(surface, minigame, loader);
}

void Renderer::draw_main_menu(const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    MenuRenderer::draw_main_menu(surface, menu, save_data, loader);
}

void Renderer::draw_item_menu(const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    MenuRenderer::draw_item_menu(surface, menu, save_data, loader);
}

void Renderer::draw_equip_menu(const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    MenuRenderer::draw_equip_menu(surface, menu, save_data, loader);
}

void Renderer::draw_magic_menu(const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    MenuRenderer::draw_magic_menu(surface, menu, save_data, loader);
}

void Renderer::draw_status_menu(const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    MenuRenderer::draw_status_menu(surface, menu, save_data, loader);
}

void Renderer::draw_config_menu(const MenuEngine& menu, const QoLSettings* qol, const InputManager* input) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    MenuRenderer::draw_config_menu(surface, menu, qol, input);
}

void Renderer::draw_bestiary_screen(const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    MenuRenderer::draw_bestiary_screen(surface, menu, save_data, loader);
}

void Renderer::draw_world_map_screen(const DataLoader& loader, int player_x, int player_y) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    MenuRenderer::draw_world_map_screen(surface, frame_counter_, loader, player_x, player_y);
}

void Renderer::draw_world_map_screen(const DataLoader& loader, const GameSaveData& save_data) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    MenuRenderer::draw_world_map_screen(surface, frame_counter_, loader, save_data);
}

void Renderer::draw_shop(const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    MenuRenderer::draw_shop(surface, menu, save_data, loader);
}

void Renderer::draw_dialogue_box(const std::string& page_text, bool has_more_pages, int page, int total_pages) {
    PixelSurface surface(buffer_.data(), buffer_.size(), 256, 240, width_, get_canvas_offset_x(), get_canvas_offset_y());
    UIRenderer::draw_dialogue_box(surface, frame_counter_, page_text, has_more_pages, page, total_pages);
}

void Renderer::render_minimap_overlay(
    const GameSaveData& save_data,
    const MapEngine& map,
    const AutoMap& automap,
    const QoLSettings* qol
) {
    if (qol && !qol->minimap_overlay_enabled) return;

    PixelSurface full_surface(buffer_.data(), buffer_.size(), width_, height_, width_, 0, 0);

    // Clean translucent top-right HUD overlay:
    // Widescreen: placed in right sidebar gutter (width_ - 76, 8)
    // Standard 4:3: placed in top-right of active playfield
    int ox = (width_ >= 320) ? (width_ - 76) : (get_canvas_offset_x() + 256 - 72);
    int oy = (width_ >= 320) ? 8 : (get_canvas_offset_y() + 6);

    UIRenderer::draw_rect(full_surface, ox - 2, oy - 2, 70, 70, 0xCC161B22);
    UIRenderer::draw_rect(full_surface, ox - 3, oy - 3, 72, 1, 0xFF30363D);
    UIRenderer::draw_rect(full_surface, ox - 3, oy + 68, 72, 1, 0xFF30363D);
    UIRenderer::draw_rect(full_surface, ox - 3, oy - 3, 1, 72, 0xFF30363D);
    UIRenderer::draw_rect(full_surface, ox + 68, oy - 3, 1, 72, 0xFF30363D);

    uint8_t cur_map = map.get_current_map_id();
    bool blink = ((frame_counter_ / 8) % 2) == 0;
    if (map.get_map_type() == MapType::STANDARD_MAP && cur_map < 64) {
        for (int ty = 0; ty < 64; ++ty) {
            for (int tx = 0; tx < 64; ++tx) {
                if (automap.is_visited(cur_map, tx, ty)) {
                    uint8_t tile = map.get_tile_at(tx, ty);
                    uint32_t col = (tile == 0) ? 0xFF388BFD : 0xFF8B949E;
                    full_surface.set_pixel(ox + tx, oy + ty, col);
                }
            }
        }
        int px = std::min(63, std::max(0, static_cast<int>(save_data.player_x)));
        int py = std::min(63, std::max(0, static_cast<int>(save_data.player_y)));
        full_surface.set_pixel(ox + px, oy + py, blink ? 0xFFFFD700 : 0xFFFF4500);
    } else if (map.get_map_type() == MapType::OVERWORLD) {
        // Downsample 256x256 overworld to 64x64 (4:1)
        for (int ty = 0; ty < 64; ++ty) {
            for (int tx = 0; tx < 64; ++tx) {
                uint8_t tile = map.get_tile_at(tx * 4, ty * 4);
                uint32_t col = 0xFF1B4D3E; // Default grass
                if (tile == 0 || tile == 1) col = 0xFF1565C0; // Ocean/Sea
                else if (tile == 2) col = 0xFF4E342E; // Mountain
                else if (tile == 3) col = 0xFF2E7D32; // Forest
                else if (tile == 4) col = 0xFFF9A825; // Desert
                else if (tile == 5) col = 0xFF00897B; // River
                full_surface.set_pixel(ox + tx, oy + ty, col);
            }
        }

        // Ship marker (Cyan)
        if (save_data.ship_visible) {
            int sx = std::min(63, std::max(0, static_cast<int>(save_data.ship_x / 4)));
            int sy = std::min(63, std::max(0, static_cast<int>(save_data.ship_y / 4)));
            full_surface.set_pixel(ox + sx, oy + sy, 0xFF00E5FF);
        }

        // Airship marker (Gold/Yellow)
        if (save_data.airship_visible) {
            int ax = std::min(63, std::max(0, static_cast<int>(save_data.airship_x / 4)));
            int ay = std::min(63, std::max(0, static_cast<int>(save_data.airship_y / 4)));
            full_surface.set_pixel(ox + ax, oy + ay, 0xFFFFD700);
        }

        // Player marker (Blinking Red/Gold)
        int px = std::min(63, std::max(0, static_cast<int>(save_data.player_x / 4)));
        int py = std::min(63, std::max(0, static_cast<int>(save_data.player_y / 4)));
        full_surface.set_pixel(ox + px, oy + py, blink ? 0xFFFF0000 : 0xFFFFFFFF);
    }
}

void Renderer::render_widescreen_sidebars(
    const GameSaveData& save_data,
    const MapEngine& map,
    const AutoMap& automap,
    const QoLSettings* qol
) {
    if (width_ < 426) return;

    PixelSurface full_surface(buffer_.data(), buffer_.size(), width_, height_, width_, 0, 0);

    // --- LEFT SIDEBAR: Ambient Party Vitals HUD (FEAT-503) ---
    bool vitals_enabled = (qol != nullptr) ? qol->ambient_party_vitals_hud : true;
    if (vitals_enabled) {
        // Deep modern dark slate panel
        UIRenderer::draw_rect(full_surface, 0, 0, 84, height_, 0xFF0D1117);
        UIRenderer::draw_rect(full_surface, 84, 0, 1, height_, 0xFF30363D);

        // Header
        Font::draw_string_px(full_surface, 22, 6, "PARTY", 0xFFE5C07B);

        // 4 Spaced Hero Cards
        for (size_t h = 0; h < 4; ++h) {
            const auto& hero = save_data.party[h];
            int by = 20 + static_cast<int>(h) * 38;

            // Card background container
            UIRenderer::draw_rect(full_surface, 4, by, 76, 34, 0xFF161B22);
            UIRenderer::draw_rect(full_surface, 4, by, 76, 1, 0xFF21262D);
            UIRenderer::draw_rect(full_surface, 4, by + 33, 76, 1, 0xFF21262D);

            // Name color & status badge
            uint32_t name_color = 0xFFF0F6FC;
            std::string status_badge = "";
            uint32_t badge_color = 0xFF8B949E;

            if (hero.stats.hp == 0 || (hero.status_ailments & Status::DEATH)) {
                name_color = 0xFFFF6B6B;
                status_badge = "DTH";
                badge_color = 0xFFFF6B6B;
            } else if (hero.status_ailments & Status::STONE) {
                name_color = 0xFFA0A0A0;
                status_badge = "STN";
                badge_color = 0xFFA0A0A0;
            } else if (hero.status_ailments & Status::POISON) {
                name_color = 0xFF51CF66;
                status_badge = "PSN";
                badge_color = 0xFF51CF66;
            } else if (hero.status_ailments & Status::PARALYSIS) {
                name_color = 0xFFFCC419;
                status_badge = "PRL";
                badge_color = 0xFFFCC419;
            }

            // Name (up to 4 chars cleanly)
            Font::draw_string_px(full_surface, 8, by + 4, hero.name.substr(0, 4), name_color);

            // Afflicted Status Badge (only drawn if afflicted, preventing clutter!)
            if (!status_badge.empty()) {
                Font::draw_string_px(full_surface, 48, by + 4, status_badge, badge_color);
            }

            // HP Text
            std::string hp_str = std::to_string(hero.stats.hp) + "/" + std::to_string(hero.stats.max_hp);
            Font::draw_string_px(full_surface, 8, by + 14, "HP " + hp_str, 0xFF8B949E);

            // HP Bar Gauge
            int hp_bar_w = (hero.stats.max_hp > 0) ? (static_cast<int>(hero.stats.hp) * 68 / static_cast<int>(hero.stats.max_hp)) : 0;
            hp_bar_w = std::min(68, std::max(0, hp_bar_w));
            UIRenderer::draw_rect(full_surface, 8, by + 25, 68, 3, 0xFF21262D);

            uint32_t bar_col = 0xFF2EA043; // Green
            if (hero.stats.max_hp > 0) {
                float pct = static_cast<float>(hero.stats.hp) / static_cast<float>(hero.stats.max_hp);
                if (pct <= 0.20f) bar_col = 0xFFDA3633; // Red
                else if (pct <= 0.50f) bar_col = 0xFFD29922; // Yellow
            }
            if (hp_bar_w > 0) {
                UIRenderer::draw_rect(full_surface, 8, by + 25, hp_bar_w, 3, bar_col);
            }
        }

        // Bottom Info Divider
        UIRenderer::draw_rect(full_surface, 6, 176, 72, 1, 0xFF30363D);

        // Gold Display
        Font::draw_string_px(full_surface, 8, 182, "GOLD", 0xFFE5C07B);
        std::string gold_str = std::to_string(save_data.gold) + " G";
        Font::draw_string_px(full_surface, 8, 194, gold_str.substr(0, 9), 0xFFF0F6FC);

        // Consumables Quick Count
        UIRenderer::draw_rect(full_surface, 6, 208, 72, 1, 0xFF21262D);
        Font::draw_string_px(full_surface, 8, 214, "POTIONS", 0xFF58A6FF);
        std::string pot_str = "H:" + std::to_string(save_data.consumables.heal_potions) + " P:" + std::to_string(save_data.consumables.pure_potions);
        Font::draw_string_px(full_surface, 8, 226, pot_str.substr(0, 9), 0xFFC9D1D9);
    }

    // --- RIGHT SIDEBAR: Real-Time Visited-Tile Auto-Map & Clean Area Info (FEAT-502) ---
    bool map_enabled = (qol != nullptr) ? qol->ambient_dungeon_automap : true;
    if (map_enabled) {
        int right_x = width_ - 84;
        int dx = right_x - 342;

        // Deep modern dark slate panel
        UIRenderer::draw_rect(full_surface, right_x, 0, 84, height_, 0xFF0D1117);
        UIRenderer::draw_rect(full_surface, right_x - 1, 0, 1, height_, 0xFF30363D);

        // Header
        Font::draw_string_px(full_surface, 372 + dx, 6, "MAP", 0xFF58A6FF);

        // 64x64 Mini-map viewport
        UIRenderer::draw_rect(full_surface, 350 + dx, 18, 68, 68, 0xFF30363D);
        UIRenderer::draw_rect(full_surface, 351 + dx, 19, 66, 66, 0xFF161B22);
        UIRenderer::draw_rect(full_surface, 352 + dx, 20, 64, 64, 0xFF05080E);

        uint8_t cur_map = map.get_current_map_id();
        int visited_count = 0;
        if (map.get_map_type() == MapType::STANDARD_MAP && cur_map < 64) {
            for (int ty = 0; ty < 64; ++ty) {
                for (int tx = 0; tx < 64; ++tx) {
                    if (automap.is_visited(cur_map, tx, ty)) {
                        visited_count++;
                        uint8_t tile = map.get_tile_at(tx, ty);
                        uint32_t col = (tile == 0) ? 0xFF388BFD : 0xFF21262D;
                        full_surface.set_pixel(352 + dx + tx, 20 + ty, col);
                    }
                }
            }

            // Blinking player position dot
            int px = std::min(63, std::max(0, static_cast<int>(save_data.player_x)));
            int py = std::min(63, std::max(0, static_cast<int>(save_data.player_y)));
            uint32_t pcol = ((frame_counter_ / 15) % 2 == 0) ? 0xFFE5C07B : 0xFFF0883E;
            full_surface.set_pixel(352 + dx + px, 20 + py, pcol);
        }

        // Section Divider
        UIRenderer::draw_rect(full_surface, 348 + dx, 92, 72, 1, 0xFF30363D);

        // Location Name (cleanly formatted, wrapping if necessary)
        Font::draw_string_px(full_surface, 348 + dx, 98, "LOCATION", 0xFF58A6FF);
        std::string mname = map.get_map_name();
        if (mname.size() > 9) {
            Font::draw_string_px(full_surface, 348 + dx, 110, mname.substr(0, 9), 0xFFF0F6FC);
            Font::draw_string_px(full_surface, 348 + dx, 120, mname.substr(9, 9), 0xFFF0F6FC);
        } else {
            Font::draw_string_px(full_surface, 348 + dx, 110, mname, 0xFFF0F6FC);
        }

        // Coordinates & Zone Information
        UIRenderer::draw_rect(full_surface, 348 + dx, 136, 72, 1, 0xFF21262D);
        std::string pos_str = "X:" + std::to_string(save_data.player_x) + " Y:" + std::to_string(save_data.player_y);
        Font::draw_string_px(full_surface, 348 + dx, 142, pos_str, 0xFF8B949E);

        // Zone Status Badge
        Font::draw_string_px(full_surface, 348 + dx, 158, "ZONE", 0xFF8B949E);
        if (map.get_map_type() == MapType::STANDARD_MAP && (cur_map <= 10 || cur_map == 17 || cur_map == 60)) {
            Font::draw_string_px(full_surface, 348 + dx, 170, "TOWN", 0xFF3FB950);
        } else if (map.get_map_type() == MapType::OVERWORLD) {
            Font::draw_string_px(full_surface, 348 + dx, 170, "FIELD", 0xFFD29922);
        } else {
            Font::draw_string_px(full_surface, 348 + dx, 170, "DUNGEON", 0xFFF85149);
        }

        // Explored Progress
        UIRenderer::draw_rect(full_surface, 348 + dx, 186, 72, 1, 0xFF21262D);
        Font::draw_string_px(full_surface, 348 + dx, 192, "EXPLORED", 0xFF8B949E);
        int explored_pct = std::min(100, (visited_count * 100) / 512);
        std::string exp_str = std::to_string(explored_pct) + " %";
        Font::draw_string_px(full_surface, 348 + dx, 204, exp_str, 0xFFF0F6FC);

        // Explored Progress Mini-Bar
        UIRenderer::draw_rect(full_surface, 348 + dx, 218, 68, 3, 0xFF21262D);
        int exp_w = (explored_pct * 68) / 100;
        if (exp_w > 0) {
            UIRenderer::draw_rect(full_surface, 348 + dx, 218, exp_w, 3, 0xFF238636);
        }
    }
}

} // namespace ff1
