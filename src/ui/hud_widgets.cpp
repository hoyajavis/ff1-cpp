#include "hud_widgets.hpp"
#include "data/game_data_utils.hpp"
#include "engine/ui_renderer.hpp"
#include "ui/font.hpp"

namespace ff1::hud_widgets {

uint32_t get_hp_color(uint16_t hp, uint16_t max_hp, uint8_t status_ailments) {
    if (hp == 0 || (status_ailments & Status::DEATH)) return 0xFFDA3633;
    float pct = (max_hp > 0) ? (static_cast<float>(hp) / static_cast<float>(max_hp)) : 0.0f;
    if (pct <= 0.20f) return 0xFFFF6B6B;
    if (pct <= 0.50f) return 0xFFE5C07B;
    return 0xFF3FB950;
}

StatusBadge get_status_badge(uint16_t hp, uint8_t status_ailments, bool include_ok, bool short_3char) {
    if (hp == 0 || (status_ailments & Status::DEATH)) {
        return {short_3char ? "DTH" : "DEAD", 0xFFDA3633};
    }
    if (status_ailments & Status::STONE) {
        return {short_3char ? "STN" : "STON", 0xFF8B949E};
    }
    if (status_ailments & Status::POISON) {
        return {short_3char ? "PSN" : "POIS", 0xFF7EE787};
    }
    if (status_ailments & Status::PARALYSIS) {
        return {short_3char ? "PRL" : "PARA", 0xFFE5C07B};
    }
    if (status_ailments & Status::BLIND) {
        return {short_3char ? "BLD" : "BLND", 0xFF8B949E};
    }
    if (status_ailments & Status::SLEEP) {
        return {short_3char ? "SLP" : "SLEP", 0xFF58A6FF};
    }
    if (status_ailments & Status::SILENCE) {
        return {short_3char ? "MUT" : "MUTE", 0xFFD2A8FF};
    }
    if (include_ok) {
        return {"OK", 0xFF3FB950};
    }
    return {"", 0xFF8B949E};
}

void draw_mp_charges(PixelSurface& surface, int px, int py, const PartyCharacter& hero) {
    if (!data_utils::is_caster_class(hero.char_class)) return;

    std::string orb_str(1, Font::GLYPH_MAGIC_ORB);
    Font::draw_string_px(surface, px, py, orb_str, 0xFF58A6FF);

    int cur_charge_x = px + 13;
    for (int t = 0; t < 8; ++t) {
        uint8_t charges = hero.stats.mp[t];
        uint32_t charge_col = (charges > 0) ? 0xFFF0F6FC : 0xFF484F58;
        Font::draw_string_px(surface, cur_charge_x, py, std::to_string(charges), charge_col);

        if (t < 7) {
            UIRenderer::draw_rect(surface, cur_charge_x + 9, py + 1, 1, 6, 0xFF30363D);
            cur_charge_x += 13;
        }
    }
}

std::string format_volume_slider(uint8_t vol, int bar_count) {
    int bars = (static_cast<int>(vol) * bar_count + 50) / 100;
    if (bars > bar_count) bars = bar_count;
    if (bars < 0) bars = 0;
    std::string s = "[";
    for (int i = 0; i < bar_count; ++i) {
        s += (i < bars) ? '|' : ' ';
    }
    s += "] ";
    if (vol < 10) s += "  ";
    else if (vol < 100) s += " ";
    s += std::to_string(vol) + "%";
    return s;
}

std::vector<ConfigDisplayEntry> build_config_entries(ConfigTab tab, const QoLSettings* qol, bool compact) {
    std::vector<ConfigDisplayEntry> entries;

    if (tab == ConfigTab::DISPLAY) {
        std::string crt_str = compact ? "[WARM]" : "< CUSTOM CRT (WARM) >";
        if (qol) {
            if (compact) {
                switch (qol->crt_preset) {
                    case CRTPreset::CRISP_PIXELS_OFF:   crt_str = "[OFF]"; break;
                    case CRTPreset::CUSTOM_CRT:         crt_str = "[WARM]"; break;
                    case CRTPreset::CUSTOM_CRT_CURVED:  crt_str = "[WARM CRV]"; break;
                    case CRTPreset::CRT_GEOM:           crt_str = "[ARCADE]"; break;
                    case CRTPreset::CRT_GEOM_CURVED:    crt_str = "[ARCADE CV]"; break;
                    case CRTPreset::CRT_LOTTES:         crt_str = "[TRINITRON]"; break;
                    case CRTPreset::CRT_LOTTES_CURVED:  crt_str = "[TRIN CRV]"; break;
                }
            } else {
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
        }
        entries.push_back({compact ? "CRT Shader" : "CRT Shader Model", crt_str});
        entries.push_back({compact ? "Widescreen" : "Widescreen 16:9",
                           compact ? ((qol && qol->widescreen_canvas_426x240) ? "[16:9]" : "[4:3]")
                                   : ((qol && qol->widescreen_canvas_426x240) ? "[ON ]" : "[OFF]")});
        entries.push_back({compact ? "Minimap HUD" : "Minimap HUD Overlay", (qol && qol->minimap_overlay_enabled) ? "[ON ]" : "[OFF]"});
        entries.push_back({compact ? "Hi-Contrast" : "High-Contrast Mode", (qol && qol->high_contrast_ui) ? "[ON ]" : "[OFF]"});
        entries.push_back({compact ? "Screen Shake" : "Screen Shake FX", (qol && qol->screen_shake_enabled) ? "[ON ]" : "[OFF]"});
    } else if (tab == ConfigTab::AUDIO) {
        if (compact) {
            entries.push_back({"Audio Synth", (qol && qol->audio_mode == AudioMode::AUTHENTIC_CHIPTUNE) ? "[2A03 NES]" : "[VRC6 ENH]"});
            entries.push_back({"SFX Channels", (qol && qol->authentic_channel_stealing) ? "[1987 NES]" : "[POLY 8CH]"});
            entries.push_back({"Master Vol", format_volume_slider(qol ? qol->master_volume : 100, 5)});
            entries.push_back({"BGM Volume", format_volume_slider(qol ? qol->bgm_volume : 100, 5)});
            entries.push_back({"SFX Volume", format_volume_slider(qol ? qol->sfx_volume : 100, 5)});
        } else {
            entries.push_back({"Audio Synthesis", (qol && qol->audio_mode == AudioMode::AUTHENTIC_CHIPTUNE) ? "< PURIST 2A03 >" : "< ENHANCED VRC6>"});
            entries.push_back({"SFX Channel Mode", (qol && qol->authentic_channel_stealing) ? "< PURIST 1987 >" : "< MODERN POLY >"});
            entries.push_back({"Master Volume", format_volume_slider(qol ? qol->master_volume : 100, 10)});
            entries.push_back({"BGM Music Volume", format_volume_slider(qol ? qol->bgm_volume : 100, 10)});
            entries.push_back({"SFX Audio Volume", format_volume_slider(qol ? qol->sfx_volume : 100, 10)});
        }
    } else if (tab == ConfigTab::GAMEPLAY) {
        std::string preset_str = compact ? "[MODERN]" : "< MODERN ENHANCED >";
        if (qol) {
            if (compact) {
                switch (qol->active_preset) {
                    case GameplayPreset::MODERN_ENHANCED: preset_str = "[MODERN]"; break;
                    case GameplayPreset::PURIST_1987:     preset_str = "[PURIST]"; break;
                    case GameplayPreset::FAST_FORWARD:    preset_str = "[TURBO]"; break;
                    case GameplayPreset::CUSTOM:          preset_str = "[CUSTOM]"; break;
                }
            } else {
                switch (qol->active_preset) {
                    case GameplayPreset::MODERN_ENHANCED: preset_str = "< MODERN ENHANCED >"; break;
                    case GameplayPreset::PURIST_1987:     preset_str = "< PURIST 1987 NES >"; break;
                    case GameplayPreset::FAST_FORWARD:    preset_str = "< FAST-FORWARD    >"; break;
                    case GameplayPreset::CUSTOM:          preset_str = "< CUSTOM SETTINGS >"; break;
                }
            }
        }
        entries.push_back({compact ? "Preset" : "Gameplay Preset", preset_str});
        entries.push_back({compact ? "Auto Retarget" : "Smart Retargeting",
                           (qol && qol->retarget_mode == RetargetMode::SMART_RETARGET)
                               ? "[SMART]"
                               : (compact ? "[INEFFECT]" : "[INEFF]")});
        entries.push_back({compact ? "Fast-Forward" : "Turbo Fast-Forward", (qol && qol->turbo_fast_forward) ? "[ON ]" : "[OFF]"});
        entries.push_back({compact ? "Auto-Battle" : "Auto-Battle Repeat", (qol && qol->auto_battle_repeat_turn) ? "[ON ]" : "[OFF]"});
        entries.push_back({compact ? "Dash Sprint" : "B-Dash Sprint Run", (qol && qol->enable_dash_sprint) ? "[ON ]" : "[OFF]"});
        entries.push_back({compact ? "Fix Spell Bug" : "Fix NES Spell Bugs", (qol && qol->fix_nes_spell_bugs) ? "[ON ]" : "[OFF]"});
    } else if (tab == ConfigTab::QOL_UI) {
        entries.push_back({compact ? "Shop Slider" : "Shop Quantity Slider", (qol && qol->bulk_shop_purchase) ? "[ON ]" : "[OFF]"});
        entries.push_back({compact ? "Quick Restock" : "One-Touch Restock", (qol && qol->quick_restock_shortcut) ? "[ON ]" : "[OFF]"});
        entries.push_back({compact ? "Party Triage" : "One-Touch Triage", (qol && qol->one_touch_party_triage) ? "[ON ]" : "[OFF]"});
        entries.push_back({compact ? "Buff Auras" : "Active Buff Auras", (qol && qol->show_active_buff_auras) ? "[ON ]" : "[OFF]"});
        entries.push_back({compact ? "Inline MP" : "Inline Spell MP", (qol && qol->inline_spell_mp_counters) ? "[ON ]" : "[OFF]"});
        entries.push_back({compact ? "Equip Preview" : "Shop Equip Preview", (qol && qol->shop_equip_preview) ? "[ON ]" : "[OFF]"});
        entries.push_back({compact ? "Spike Cues" : "Spike Tile Cues", (qol && qol->spike_tile_subtle_cues) ? "[ON ]" : "[OFF]"});
        entries.push_back({compact ? "Exit Prompt" : "Exit Confirmation", (qol && qol->dungeon_exit_prompt) ? "[ON ]" : "[OFF]"});
        std::string prompt_style = "[XBOX]";
        if (qol) {
            switch (qol->controller_prompt_style) {
                case ControllerPromptStyle::XBOX: prompt_style = "[XBOX]"; break;
                case ControllerPromptStyle::PLAYSTATION: prompt_style = "[PS]"; break;
                case ControllerPromptStyle::NINTENDO: prompt_style = "[NINTENDO]"; break;
            }
        }
        entries.push_back({compact ? "Prompts" : "Button Prompts", prompt_style});
        std::string quicksave_str = "[SUSPEND]";
        if (qol) {
            switch (qol->quicksave_mode) {
                case QuicksaveMode::SUSPEND: quicksave_str = "[SUSPEND]"; break;
                case QuicksaveMode::PERSISTENT: quicksave_str = "[PERSIST]"; break;
                case QuicksaveMode::OFF: quicksave_str = "[OFF]"; break;
            }
        }
        entries.push_back({compact ? "Quicksave" : "Quicksave Mode", quicksave_str});
    }

    return entries;
}

} // namespace ff1::hud_widgets
