#ifndef QOL_SETTINGS_HPP
#define QOL_SETTINGS_HPP

#include <cstdint>
#include "audio_engine.hpp"
#include "crt_pipeline.hpp"
#include "data/input_types.hpp"

namespace ff1 {

enum class GameplayPreset : uint8_t {
    MODERN_ENHANCED = 0, // Recommended default: QoL enabled, spell bugs fixed
    PURIST_1987     = 1, // 100% authentic NES mechanics & historical friction
    FAST_FORWARD    = 2, // Accelerated grinding, 2x battle speed, auto-repeat
    CUSTOM          = 3  // User-defined custom settings
};

enum class RetargetMode : uint8_t {
    AUTHENTIC_NES  = 0, // Strict target lock; attacks miss with 'Ineffective'
    SMART_RETARGET = 1  // Automatically redirects hits to next living enemy
};

enum class QuicksaveMode : uint8_t {
    SUSPEND    = 0, // Default: single-use bookmark; file deleted on resume (immune to save-scumming)
    PERSISTENT = 1, // Traditional sandbox quicksave; file remains on disk after loading
    OFF        = 2  // Authentic 1987 NES; saves only at Inns and Overworld Tents/Cabins/Houses
};

enum class ConfigTab : uint8_t {
    DISPLAY  = 0,
    AUDIO    = 1,
    GAMEPLAY = 2,
    QOL_UI   = 3
};

struct QoLSettings {
    GameplayPreset active_preset    = GameplayPreset::MODERN_ENHANCED;

    // EPIC-1: Foundation & Presentation (US-1.1, US-1.2, US-1.3)
    bool widescreen_expanded_16_9   = true;  // Native 480x270 16:9 expanded viewport (US-1.1)
    bool crt_shader_enabled         = false; // Backward-compatible boolean toggle
    CRTPreset crt_preset            = CRTPreset::AUTHENTIC_CRT; // Trinitron/Slot-Mask CRT Pipeline (US-1.2)
    CRTParams crt_params            = CRTPipeline::get_preset_params(CRTPreset::AUTHENTIC_CRT);
    AudioMode audio_mode            = AudioMode::ENHANCED_VRC6; // Dual audio engine (US-1.3)
    bool minimap_overlay_enabled    = true;  // Clean top-right HUD minimap overlay

    // Management & Shopping (QoL-MGMT)
    bool bulk_shop_purchase         = true;  // Quantity sliders (FEAT-101)
    bool quick_restock_shortcut     = true;  // One-touch potion top-off (FEAT-102)
    bool highlight_usable_gear      = true;  // Show [SPELL] tags on gear in combat (FEAT-103)
    bool one_touch_party_triage     = true;  // Quick auto-heal from bag (FEAT-104)

    // Combat Pacing & Clarity (QoL-COMBAT)
    RetargetMode retarget_mode      = RetargetMode::SMART_RETARGET; // (FEAT-201)
    bool auto_battle_repeat_turn    = true;  // Repeat turn hotkey (FEAT-202)
    bool turbo_fast_forward         = true;  // 2x/4x execution speed (FEAT-203)
    bool elemental_hit_feedback     = true;  // Visual & SFX weakness triggers (FEAT-204)

    // Magic & Stats (QoL-MAGIC)
    bool fix_nes_spell_bugs         = true;  // Fix TMPR, SABR, LOCK (FEAT-301)
    bool show_active_buff_auras     = true;  // Visual aura on buffed heroes (FEAT-302)
    bool inline_spell_mp_counters   = true;  // Display charges next to spells (FEAT-303)
    bool shop_equip_preview         = true;  // Show party equip compatibility (FEAT-304)

    // Navigation & Traversal (QoL-NAV)
    bool enable_dash_sprint         = true;  // 2x run velocity with B-button (FEAT-401)
    bool spike_tile_subtle_cues     = true;  // Visual/audio indicators for trap tiles (FEAT-402)
    bool dungeon_exit_prompt        = true;  // Confirmation modal on exit pads (FEAT-403)
    QuicksaveMode quicksave_mode    = QuicksaveMode::SUSPEND; // Suspend/Bookmark Save behavior (US-6.3)

    // Accessibility & Polish (EPIC-7: US-7.1, US-7.2, US-7.3, Phase 5)
    bool high_contrast_ui           = false; // High-contrast border and text styles (US-7.1)
    bool screen_shake_enabled       = true;  // Toggleable screen shake for spells/crits (US-7.1)
    bool authentic_channel_stealing = false; // false = Modern concurrent mixing (polyphonic SFX+BGM); true = Authentic 1987 NES channel stealing (Pulse 2 muted during SFX)
    uint8_t master_volume           = 100;   // Master volume 0..100 (US-7.2)
    uint8_t bgm_volume              = 100;   // BGM volume 0..100 (US-7.2)
    uint8_t sfx_volume              = 100;   // SFX volume 0..100 (US-7.2)
    bool enable_battle_transitions  = true;  // Scanline curtain wipe on battle entry (Phase 5)
    bool enable_map_fade_transitions = true; // 4-step palette brightness fade for map teleports (Phase 5)
    bool enable_spatial_stereo_audio = true; // Left/Right combat stereo sound panning (Phase 5)
    ControllerPromptStyle controller_prompt_style = ControllerPromptStyle::XBOX; // Controller button glyph style (Xbox, PlayStation, Nintendo)
    bool startup_wizard_completed   = false; // First-time setup onboarding flag (Sprint 8)

    // Legacy Widescreen Sidebars
    bool widescreen_canvas_426x240  = false;
    bool ambient_dungeon_automap    = true;
    bool ambient_party_vitals_hud   = true;
    bool zero_layer_action_trays    = true;
    bool three_pane_shop_ui         = true;

    bool save_to_file(const std::string& path) const;
    bool load_from_file(const std::string& path);

    void apply_preset(GameplayPreset preset) {
        active_preset = preset;
        if (preset == GameplayPreset::PURIST_1987) {
            crt_preset = CRTPreset::CURVED_VINTAGE_CRT;
            crt_params = CRTPipeline::get_preset_params(CRTPreset::CURVED_VINTAGE_CRT);
            bulk_shop_purchase = false;
            quick_restock_shortcut = false;
            highlight_usable_gear = false;
            one_touch_party_triage = false;
            retarget_mode = RetargetMode::AUTHENTIC_NES;
            auto_battle_repeat_turn = false;
            turbo_fast_forward = false;
            elemental_hit_feedback = false;
            fix_nes_spell_bugs = false;
            show_active_buff_auras = false;
            inline_spell_mp_counters = false;
            shop_equip_preview = false;
            enable_dash_sprint = false;
            spike_tile_subtle_cues = false;
            dungeon_exit_prompt = false;
            quicksave_mode = QuicksaveMode::OFF;
            authentic_channel_stealing = true;
            widescreen_canvas_426x240 = false;
            ambient_dungeon_automap = false;
            ambient_party_vitals_hud = false;
            zero_layer_action_trays = false;
            three_pane_shop_ui = false;
            enable_battle_transitions = false;
            enable_map_fade_transitions = false;
            enable_spatial_stereo_audio = false;
        } else if (preset == GameplayPreset::MODERN_ENHANCED) {
            *this = QoLSettings(); // Default modern values
            active_preset = GameplayPreset::MODERN_ENHANCED;
            crt_preset = CRTPreset::AUTHENTIC_CRT;
            crt_params = CRTPipeline::get_preset_params(CRTPreset::AUTHENTIC_CRT);
            authentic_channel_stealing = false;
            quicksave_mode = QuicksaveMode::SUSPEND;
        } else if (preset == GameplayPreset::FAST_FORWARD) {
            *this = QoLSettings();
            active_preset = GameplayPreset::FAST_FORWARD;
            crt_preset = CRTPreset::CRISP_PIXELS_OFF;
            crt_params = CRTPipeline::get_preset_params(CRTPreset::CRISP_PIXELS_OFF);
            authentic_channel_stealing = false;
            turbo_fast_forward = true;
            auto_battle_repeat_turn = true;
            quicksave_mode = QuicksaveMode::PERSISTENT;
        }
    }
};

} // namespace ff1

#endif // QOL_SETTINGS_HPP
