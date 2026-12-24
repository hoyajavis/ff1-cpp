#include "intro_renderer.hpp"
#include "ui_renderer.hpp"
#include "menu_renderer.hpp"
#include "ui/font.hpp"
#include "ui/window_box.hpp"
#include "chr_decoder.hpp"
#include "core/intro_engine.hpp"
#include "data/data_loader.hpp"
#include "data/game_data_utils.hpp"
#include <algorithm>
#include <string>

namespace ff1 {

void IntroRenderer::draw_intro_story(PixelSurface& surface, uint64_t frame_counter, const IntroEngine& intro) {
    (void)intro;
    UIRenderer::clear(surface, 0xFF000000);

    // Opening Prologue Story Text (from NES 0D_BF20_introtext.bin)
    static const char* story_lines[] = {
        "The world is veiled in",
        "darkness. The wind stops,",
        "the sea is wild, and the",
        "earth begins to rot.",
        "The people wait, their",
        "only hope, a prophecy....",
        "",
        "\"When the world is in",
        " darkness, Four Warriors",
        " will come....\"",
        "",
        "After a long journey,",
        "four young warriors arrive,",
        "each holding an ORB."
    };

    int start_y = 4;
    for (int i = 0; i < 14; ++i) {
        if (story_lines[i][0] != '\0') {
            Font::draw_string(surface, 3, start_y + i, story_lines[i]);
        }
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

    // Bottom Copyright text
    Font::draw_string(surface, 8, 25, "(C) 1987 SQUARE");
    Font::draw_string(surface, 7, 27, "(C) 1990 NINTENDO");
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
    Font::draw_string(surface, 5, 7, "smart retarget, bugs fixed");

    // 1: Purist 1987 NES
    Font::draw_string(surface, 3, 9, (cur == 1 ? "> PURIST 1987 NES" : "  PURIST 1987 NES"));
    Font::draw_string(surface, 5, 10, "100% authentic NES mechanics");
    Font::draw_string(surface, 5, 11, "Ineffective, 1x speed, bugs");

    // 2: Fast-Forward
    Font::draw_string(surface, 3, 13, (cur == 2 ? "> FAST-FORWARD / ACCEL" : "  FAST-FORWARD / ACCEL"));
    Font::draw_string(surface, 5, 14, "Accelerated grinding & runs");
    Font::draw_string(surface, 5, 15, "Turbo, auto-repeat, triage");

    // 3: Custom...
    Font::draw_string(surface, 3, 17, (cur == 3 ? "> CUSTOM..." : "  CUSTOM..."));
    Font::draw_string(surface, 5, 18, "Fine-tune individual flags");

    // Help text at bottom
    if (intro.is_startup_wizard()) {
        Font::draw_string(surface, 4, 22, "CONFIRM: Save & Continue");
        Font::draw_string(surface, 4, 24, "Tip: Change anytime in Menu");
    } else {
        Font::draw_string(surface, 4, 22, "CONFIRM: Select Preset");
        Font::draw_string(surface, 4, 24, "CANCEL: Back to Title");
    }
}

static std::string format_intro_vol_slider(uint8_t vol) {
    int bars = (vol + 5) / 10;
    std::string s = "[";
    for (int i = 0; i < 10; ++i) {
        s += (i < bars) ? '|' : ' ';
    }
    s += "] ";
    if (vol < 10) s += "  ";
    else if (vol < 100) s += " ";
    s += std::to_string(vol) + "%";
    return s;
}

void IntroRenderer::draw_custom_config(PixelSurface& surface, const IntroEngine& intro, const QoLSettings* qol) {
    UIRenderer::clear(surface, 0xFF000000);

    WindowBox::draw_box(surface, 1, 1, 30, 28);
    Font::draw_string(surface, 3, 2, "CUSTOM GAMEPLAY SETTINGS");

    ConfigTab tab = intro.get_custom_tab();
    uint8_t cur = intro.get_custom_cursor();

    // Draw Tab Bar at row 4
    std::string tab_str = " ";
    tab_str += (tab == ConfigTab::DISPLAY)  ? ">[DISPLAY]< " : " [DISPLAY]  ";
    tab_str += (tab == ConfigTab::AUDIO)    ? ">[AUDIO]< "   : " [AUDIO]    ";
    tab_str += (tab == ConfigTab::GAMEPLAY) ? ">[GAME]< "    : " [GAME]     ";
    tab_str += (tab == ConfigTab::QOL_UI)   ? ">[QOL]<"      : " [QOL]";
    Font::draw_string(surface, 2, 4, tab_str);

    struct OptEntry {
        std::string label;
        std::string val;
    };
    std::vector<OptEntry> entries;

    if (tab == ConfigTab::DISPLAY) {
        std::string crt_str = "< CUSTOM CRT (WARM) >";
        if (qol) {
            switch (qol->crt_preset) {
                case CRTPreset::CRISP_PIXELS_OFF:   crt_str = "< RAW PIXELS (OFF) >"; break;
                case CRTPreset::CUSTOM_CRT:         crt_str = "< CUSTOM CRT (WARM) >"; break;
                case CRTPreset::CUSTOM_CRT_CURVED:  crt_str = "< CUSTOM CRT (CURV) >"; break;
                case CRTPreset::CRT_GEOM:           crt_str = "< CRT-GEOM (ARCADE) >"; break;
                case CRTPreset::CRT_GEOM_CURVED:    crt_str = "< CRT-GEOM (CURVED) >"; break;
                case CRTPreset::CRT_LOTTES:         crt_str = "< CRT-LOTTES (TRIN) >"; break;
                case CRTPreset::CRT_LOTTES_CURVED:  crt_str = "< CRT-LOTTES (CURV) >"; break;
            }
        }
        entries.push_back({"CRT Shader Model", crt_str});
        entries.push_back({"Widescreen 16:9", (qol && qol->widescreen_canvas_426x240) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Minimap HUD Overlay", (qol && qol->minimap_overlay_enabled) ? "[ON ]" : "[OFF]"});
        entries.push_back({"High-Contrast Mode", (qol && qol->high_contrast_ui) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Screen Shake FX", (qol && qol->screen_shake_enabled) ? "[ON ]" : "[OFF]"});
    } else if (tab == ConfigTab::AUDIO) {
        entries.push_back({"Audio Synthesis", (qol && qol->audio_mode == AudioMode::AUTHENTIC_CHIPTUNE) ? "< PURIST 2A03 >" : "< ENHANCED VRC6>"});
        entries.push_back({"SFX Channel Mode", (qol && qol->authentic_channel_stealing) ? "< PURIST 1987 >" : "< MODERN POLY >"});
        entries.push_back({"Master Volume", format_intro_vol_slider(qol ? qol->master_volume : 100)});
        entries.push_back({"BGM Music Volume", format_intro_vol_slider(qol ? qol->bgm_volume : 100)});
        entries.push_back({"SFX Audio Volume", format_intro_vol_slider(qol ? qol->sfx_volume : 100)});
    } else if (tab == ConfigTab::GAMEPLAY) {
        std::string preset_str = "< MODERN ENHANCED >";
        if (qol) {
            switch (qol->active_preset) {
                case GameplayPreset::MODERN_ENHANCED: preset_str = "< MODERN ENHANCED >"; break;
                case GameplayPreset::PURIST_1987:     preset_str = "< PURIST 1987 NES >"; break;
                case GameplayPreset::FAST_FORWARD:    preset_str = "< FAST-FORWARD    >"; break;
                case GameplayPreset::CUSTOM:          preset_str = "< CUSTOM SETTINGS >"; break;
            }
        }
        entries.push_back({"Gameplay Preset", preset_str});
        entries.push_back({"Smart Retargeting", (qol && qol->retarget_mode == RetargetMode::SMART_RETARGET) ? "[SMART]" : "[INEFF]"});
        entries.push_back({"Turbo Fast-Forward", (qol && qol->turbo_fast_forward) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Auto-Battle Repeat", (qol && qol->auto_battle_repeat_turn) ? "[ON ]" : "[OFF]"});
        entries.push_back({"B-Dash Sprint Run", (qol && qol->enable_dash_sprint) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Fix NES Spell Bugs", (qol && qol->fix_nes_spell_bugs) ? "[ON ]" : "[OFF]"});
    } else if (tab == ConfigTab::QOL_UI) {
        entries.push_back({"Shop Quantity Slider", (qol && qol->bulk_shop_purchase) ? "[ON ]" : "[OFF]"});
        entries.push_back({"One-Touch Restock", (qol && qol->quick_restock_shortcut) ? "[ON ]" : "[OFF]"});
        entries.push_back({"One-Touch Triage", (qol && qol->one_touch_party_triage) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Active Buff Auras", (qol && qol->show_active_buff_auras) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Inline Spell MP", (qol && qol->inline_spell_mp_counters) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Shop Equip Preview", (qol && qol->shop_equip_preview) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Spike Tile Cues", (qol && qol->spike_tile_subtle_cues) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Exit Confirmation", (qol && qol->dungeon_exit_prompt) ? "[ON ]" : "[OFF]"});
        std::string prompt_style = "[XBOX]";
        if (qol) {
            switch (qol->controller_prompt_style) {
                case ControllerPromptStyle::XBOX: prompt_style = "[XBOX]"; break;
                case ControllerPromptStyle::PLAYSTATION: prompt_style = "[PS]"; break;
                case ControllerPromptStyle::NINTENDO: prompt_style = "[NINTENDO]"; break;
            }
        }
        entries.push_back({"Button Prompts", prompt_style});
        std::string quicksave_str = "[SUSPEND]";
        if (qol) {
            switch (qol->quicksave_mode) {
                case QuicksaveMode::SUSPEND: quicksave_str = "[SUSPEND]"; break;
                case QuicksaveMode::PERSISTENT: quicksave_str = "[PERSIST]"; break;
                case QuicksaveMode::OFF: quicksave_str = "[OFF]"; break;
            }
        }
        entries.push_back({"Quicksave Mode", quicksave_str});
    }

    int y_start = (entries.size() <= 6) ? 7 : (entries.size() >= 9 ? 5 : 6);
    int y_spacing = (entries.size() <= 6) ? 3 : 2;

    for (size_t i = 0; i < entries.size(); ++i) {
        int y = y_start + static_cast<int>(i) * y_spacing;
        std::string prefix = (cur == i) ? "> " : "  ";
        Font::draw_string(surface, 2, y, prefix + entries[i].label);
        
        int val_x = (entries[i].val.length() > 10) ? 17 : 24;
        Font::draw_string(surface, val_x, y, entries[i].val);
    }

    // Done button at index == entries.size()
    bool is_done = (cur == entries.size());
    Font::draw_string(surface, 4, 25, (is_done ? "> [ DONE / START GAME ]" : "  [ DONE / START GAME ]"));
    Font::draw_string(surface, 2, 27, "[SELECT] Tab  [A/D] Set  [START] Done");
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
