#include "intro_renderer.hpp"
#include "ui_renderer.hpp"
#include "menu_renderer.hpp"
#include "ui/font.hpp"
#include "ui/hud_widgets.hpp"
#include "ui/window_box.hpp"
#include "chr_decoder.hpp"
#include "core/intro_engine.hpp"
#include "data/data_loader.hpp"
#include "data/game_data_utils.hpp"
#include <algorithm>
#include <string>

namespace ff1 {

void IntroRenderer::draw_intro_story(PixelSurface& surface, uint64_t frame_counter, const IntroEngine& intro, const DataLoader* loader) {
    (void)intro;
    UIRenderer::clear(surface, 0xFF000000);

    int start_y = 4;
    if (loader && !loader->get_intro_story_lines().empty()) {
        const auto& story_lines = loader->get_intro_story_lines();
        for (size_t i = 0; i < story_lines.size() && (start_y + static_cast<int>(i)) < 21; ++i) {
            if (!story_lines[i].empty()) {
                Font::draw_string(surface, 0, start_y + static_cast<int>(i), story_lines[i]);
            }
        }
    } else {
        Font::draw_string(surface, 3, 10, "OPENING STORY UNAVAILABLE");
    }

    // Flashing prompt at bottom
    if ((frame_counter / 30) % 2 == 0) {
        Font::draw_string(surface, 6, 22, "PRESS ENTER / SPACE");
    }
}

void IntroRenderer::draw_title_screen(PixelSurface& surface, const IntroEngine& intro, bool has_save_file, bool has_suspend_save, const DataLoader* loader) {
    UIRenderer::clear(surface, 0xFF000000);

    // Gothic "FINAL FANTASY" Title Banner from minimap_title.chr
    if (loader) {
        MenuRenderer::draw_title_banner(surface, *loader, 80, 16);
    }

    // Box 1: CONTINUE (X=11, Y=8, W=10, H=4 in 8x8 tile coords)
    WindowBox::draw_box(surface, 11, 8, 10, 4);
    uint32_t cont_col = 0xFF505050; // Dimmed if no save exists
    if (has_suspend_save) {
        cont_col = 0xFFFFD700; // Gold for suspend bookmark
    } else if (has_save_file) {
        cont_col = 0xFFFFFFFF; // White for normal save
    }
    Font::draw_string(surface, 12, 9, "CONTINUE", cont_col);

    // Box 2: NEW GAME (X=11, Y=13, W=10, H=4 in 8x8 tile coords)
    WindowBox::draw_box(surface, 11, 13, 10, 4);
    Font::draw_string(surface, 12, 14, "NEW GAME");

    // Box 3: RESPOND RATE (X=8, Y=18, W=16, H=4 in 8x8 tile coords)
    WindowBox::draw_box(surface, 8, 18, 16, 4);
    std::string rate_str = "RESPOND RATE " + std::to_string(intro.get_respond_rate());
    Font::draw_string(surface, 9, 19, rate_str);

    // Cursor indicator
    uint8_t cursor = intro.get_title_cursor();
    if (cursor == 0) {
        Font::draw_string(surface, 9, 9, ">");
    } else {
        Font::draw_string(surface, 9, 14, ">");
    }
}

void IntroRenderer::draw_preset_selection(PixelSurface& surface, const IntroEngine& intro) {
    UIRenderer::clear(surface, 0xFF000000);

    WindowBox::draw_box(surface, 2, 2, 28, 26);
    if (intro.is_startup_wizard()) {
        Font::draw_string(surface, 4, 3, "FIRST-TIME SETUP WIZARD");
    } else {
        Font::draw_string(surface, 4, 3, "GAMEPLAY PRESET MODE");
    }

    uint8_t cur = intro.get_preset_cursor();

    // 0: Modern Enhanced
    Font::draw_string(surface, 3, 5, (cur == 0 ? "> MODERN ENHANCED" : "  MODERN ENHANCED"));
    Font::draw_string(surface, 5, 6, "Pacing, bulk buy, dash,");
    Font::draw_string(surface, 5, 7, "retarget, spell fixes");

    // 1: Purist 1987 NES
    Font::draw_string(surface, 3, 9, (cur == 1 ? "> PURIST 1987 NES" : "  PURIST 1987 NES"));
    Font::draw_string(surface, 5, 10, "Authentic NES mechanics");
    Font::draw_string(surface, 5, 11, "Ineffective, 1x, bugs");

    // 2: Fast-Forward
    Font::draw_string(surface, 3, 13, (cur == 2 ? "> FAST-FORWARD / ACCEL" : "  FAST-FORWARD / ACCEL"));
    Font::draw_string(surface, 5, 14, "Faster grinding & runs");
    Font::draw_string(surface, 5, 15, "Turbo, repeat, triage");

    // 3: Custom...
    Font::draw_string(surface, 3, 17, (cur == 3 ? "> CUSTOM..." : "  CUSTOM..."));
    Font::draw_string(surface, 5, 18, "Fine-tune each setting");

    // Help text at bottom
    if (intro.is_startup_wizard()) {
        Font::draw_string(surface, 4, 22, "CONFIRM: Save & Continue");
        Font::draw_string(surface, 4, 24, "Tip: Change in Field Menu");
    } else {
        Font::draw_string(surface, 4, 22, "CONFIRM: Select Preset");
        Font::draw_string(surface, 4, 24, "CANCEL: Back to Title");
    }
}

void IntroRenderer::draw_custom_config(PixelSurface& surface, const IntroEngine& intro, const QoLSettings* qol) {
    UIRenderer::clear(surface, 0xFF000000);

    WindowBox::draw_box(surface, 1, 1, 30, 28);
    Font::draw_string(surface, 3, 2, "CUSTOM GAMEPLAY SETTINGS");

    ConfigTab tab = intro.get_custom_tab();
    uint8_t cur = intro.get_custom_cursor();

    // Draw Tab Bar at row 4 (inner columns 2..29, matching MenuRenderer::draw_config_menu)
    if (tab == ConfigTab::DISPLAY) Font::draw_string(surface, 3, 4, "[DISP]", 0xFFFFD700);
    else Font::draw_string(surface, 4, 4, "DISP", 0xFF8B949E);

    if (tab == ConfigTab::AUDIO) Font::draw_string(surface, 10, 4, "[AUDIO]", 0xFFFFD700);
    else Font::draw_string(surface, 11, 4, "AUDIO", 0xFF8B949E);

    if (tab == ConfigTab::GAMEPLAY) Font::draw_string(surface, 18, 4, "[GAME]", 0xFFFFD700);
    else Font::draw_string(surface, 19, 4, "GAME", 0xFF8B949E);

    if (tab == ConfigTab::QOL_UI) Font::draw_string(surface, 25, 4, "[QOL]", 0xFFFFD700);
    else Font::draw_string(surface, 26, 4, "QOL", 0xFF8B949E);

    Font::draw_string(surface, 2, 5, "----------------------------", 0xFF30363D);

    auto entries = hud_widgets::build_config_entries(tab, qol, true);

    int y_start = (entries.size() <= 6) ? 7 : (entries.size() >= 10 ? 6 : 6);
    int y_spacing = (entries.size() <= 6) ? 3 : (entries.size() >= 10 ? 1 : 2);

    for (size_t i = 0; i < entries.size(); ++i) {
        int y = y_start + static_cast<int>(i) * y_spacing;
        if (cur == i) {
            Font::draw_string(surface, 2, y, ">", 0xFFFFD700);
            Font::draw_string(surface, 4, y, entries[i].label, 0xFFFFFFFF);
            Font::draw_string(surface, 18, y, entries[i].val, 0xFFFFD700);
        } else {
            Font::draw_string(surface, 4, y, entries[i].label, 0xFFC9D1D9);
            Font::draw_string(surface, 18, y, entries[i].val, 0xFF8B949E);
        }
    }

    // Done button at index == entries.size()
    bool is_done = (cur == entries.size());
    Font::draw_string(surface, 7, 25, (is_done ? "> [ DONE / START ]" : "  [ DONE / START ]"),
                      is_done ? 0xFFFFD700 : 0xFFC9D1D9);
    Font::draw_string(surface, 2, 27, "TAB:Page A/D:Set ENTER:Done", 0xFF8B949E);
}

void IntroRenderer::draw_party_creation(PixelSurface& surface, uint64_t frame_counter, const IntroEngine& intro, const DataLoader& loader) {
    UIRenderer::clear(surface, 0xFF000000);

    uint8_t active_slot = intro.get_active_slot();
    bool anim_frame = (frame_counter / 16) % 2 != 0;

    // 4 Boxes in 2x2 Grid matching disassembly lut_PtyGenBuf
    static const int box_coords[4][2] = {
        {4, 3}, {17, 3},
        {4, 14}, {17, 14}
    };

    for (int i = 0; i < 4; ++i) {
        int bx = box_coords[i][0];
        int by = box_coords[i][1];
        const auto& slot = intro.get_slot(i);

        // Draw blue box with double-line border
        WindowBox::draw_box(surface, bx, by, 11, 10);

        // 1. Class Name centered inside top of box
        std::string cname = data_utils::get_class_name(slot.class_id);
        int name_x = bx + 1 + std::max(0, (9 - static_cast<int>(cname.length())) / 2);
        Font::draw_string(surface, name_x, by + 1, cname);

        // 2. Animated Class Sprite in center (16x24)
        int spr_px = bx * 8 + 36;
        int spr_py = by * 8 + 20;
        ClassType ctype = IntroEngine::get_class_type(slot.class_id);
        std::array<uint8_t, 4> pal = loader.get_battle_sprite_palette(ctype);

        const auto& bank_09 = loader.get_chr_bank_09();
        size_t hero_base = 0x1000 + (static_cast<size_t>(slot.class_id) * 512);

        static const uint8_t party_gen_pose[2][3] = {
            {0x00, 0x02, 0x04}, // Standing
            {0x00, 0x02, 0x06}  // Step
        };
        int p_idx = anim_frame ? 1 : 0;

        if (hero_base + 128 <= bank_09.size()) {
            for (int r = 0; r < 3; ++r) {
                uint8_t base_tile = party_gen_pose[p_idx][r];
                size_t off_l = hero_base + static_cast<size_t>(base_tile) * 16;
                size_t off_r = hero_base + static_cast<size_t>(base_tile + 1) * 16;
                if (off_l + 16 <= bank_09.size() && off_r + 16 <= bank_09.size()) {
                    PixelBuffer8x8 tile_l = CHRDecoder::decode_chr_tile(&bank_09[off_l], pal, false, false, true);
                    PixelBuffer8x8 tile_r = CHRDecoder::decode_chr_tile(&bank_09[off_r], pal, false, false, true);
                    UIRenderer::draw_chr_tile(surface, spr_px, spr_py + r * 8, tile_l);
                    UIRenderer::draw_chr_tile(surface, spr_px + 8, spr_py + r * 8, tile_r);
                }
            }
        } else {
            UIRenderer::draw_rect(surface, spr_px, spr_py, 16, 24, 0xFF4080FF);
        }

        // 3. Name or placeholder underline below sprite
        std::string dname = slot.name;
        while (dname.length() < 4) dname.push_back('_');
        Font::draw_string(surface, bx + 3, by + 7, dname);

        // 4. Cursor on active slot
        if (i == active_slot && intro.get_state() == IntroState::PARTY_CREATION_CLASS) {
            Font::draw_string(surface, bx + 1, by + 4, ">");
        }
    }

    // If currently typing name, draw the Name Input Keyboard overlay
    if (intro.get_state() == IntroState::PARTY_CREATION_NAME) {
        draw_name_input_screen(surface, intro);
    }
}

void IntroRenderer::draw_name_input_screen(PixelSurface& surface, const IntroEngine& intro) {
    // 1. Top Small Name Window (X=13, Y=2, W=6, H=4 in tile coords)
    WindowBox::draw_box(surface, 13, 2, 6, 4);
    uint8_t slot_idx = intro.get_active_slot();
    const auto& slot = intro.get_slot(slot_idx);
    std::string typed_name = slot.name;
    while (typed_name.length() < 4) typed_name.push_back('_');
    Font::draw_string(surface, 14, 3, typed_name);

    // 2. Big Keyboard Window (X=4, Y=7, W=24, H=19 in tile coords)
    WindowBox::draw_box(surface, 4, 7, 24, 19);

    uint8_t cur_x = intro.get_kb_cursor_x();
    uint8_t cur_y = intro.get_kb_cursor_y();

    // 7 Rows x 10 Columns
    for (int r = 0; r < 7; ++r) {
        for (int c = 0; c < 10; ++c) {
            char ch = intro.get_kb_char_at(static_cast<uint8_t>(c), static_cast<uint8_t>(r));
            int tx = 6 + c * 2;
            int ty = 9 + r * 2;
            std::string s(1, ch);
            Font::draw_string(surface, tx, ty, s);

            // Highlight cursor
            if (c == cur_x && r == cur_y) {
                Font::draw_string(surface, tx - 1, ty, ">");
            }
        }
    }

    // Bottom caption: "SELECT  NAME"
    Font::draw_string(surface, 10, 24, "SELECT  NAME");
}

} // namespace ff1
