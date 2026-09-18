#include "qol_settings.hpp"
#include <fstream>
#include <iostream>

namespace ff1 {

bool QoLSettings::save_to_file(const std::string& path) const {
    std::ofstream out(path, std::ios::binary);
    if (!out.is_open()) return false;

    // Magic Header "FF1C" (FF1 Config)
    out.write("FF1C", 4);

    // Write binary settings
    uint8_t preset = static_cast<uint8_t>(active_preset);
    out.put(static_cast<char>(preset));

    out.put(static_cast<char>(widescreen_expanded_16_9 ? 1 : 0));
    out.put(static_cast<char>(crt_shader_enabled ? 1 : 0));
    out.put(static_cast<char>(static_cast<uint8_t>(crt_preset)));
    out.put(static_cast<char>(static_cast<uint8_t>(audio_mode)));
    out.put(static_cast<char>(minimap_overlay_enabled ? 1 : 0));

    out.put(static_cast<char>(bulk_shop_purchase ? 1 : 0));
    out.put(static_cast<char>(quick_restock_shortcut ? 1 : 0));
    out.put(static_cast<char>(highlight_usable_gear ? 1 : 0));
    out.put(static_cast<char>(one_touch_party_triage ? 1 : 0));

    out.put(static_cast<char>(static_cast<uint8_t>(retarget_mode)));
    out.put(static_cast<char>(auto_battle_repeat_turn ? 1 : 0));
    out.put(static_cast<char>(turbo_fast_forward ? 1 : 0));
    out.put(static_cast<char>(elemental_hit_feedback ? 1 : 0));

    out.put(static_cast<char>(fix_nes_spell_bugs ? 1 : 0));
    out.put(static_cast<char>(show_active_buff_auras ? 1 : 0));
    out.put(static_cast<char>(inline_spell_mp_counters ? 1 : 0));
    out.put(static_cast<char>(shop_equip_preview ? 1 : 0));

    out.put(static_cast<char>(enable_dash_sprint ? 1 : 0));
    out.put(static_cast<char>(spike_tile_subtle_cues ? 1 : 0));
    out.put(static_cast<char>(dungeon_exit_prompt ? 1 : 0));

    out.put(static_cast<char>(high_contrast_ui ? 1 : 0));
    out.put(static_cast<char>(screen_shake_enabled ? 1 : 0));
    out.put(static_cast<char>(authentic_channel_stealing ? 1 : 0));
    out.put(static_cast<char>(master_volume));
    out.put(static_cast<char>(bgm_volume));
    out.put(static_cast<char>(sfx_volume));
    out.put(static_cast<char>(static_cast<uint8_t>(controller_prompt_style)));
    out.put(static_cast<char>(enable_battle_transitions ? 1 : 0));
    out.put(static_cast<char>(enable_map_fade_transitions ? 1 : 0));
    out.put(static_cast<char>(enable_spatial_stereo_audio ? 1 : 0));
    out.put(static_cast<char>(startup_wizard_completed ? 1 : 0));
    out.put(static_cast<char>(static_cast<uint8_t>(quicksave_mode)));

    return true;
}

bool QoLSettings::load_from_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) return false;

    char magic[4];
    if (!in.read(magic, 4)) return false;
    if (magic[0] != 'F' || magic[1] != 'F' || magic[2] != '1' || magic[3] != 'C') return false;

    char c;
    if (in.get(c)) active_preset = static_cast<GameplayPreset>(c);

    if (in.get(c)) widescreen_expanded_16_9 = (c != 0);
    if (in.get(c)) crt_shader_enabled = (c != 0);
    if (in.get(c)) {
        crt_preset = static_cast<CRTPreset>(c);
        crt_params = CRTPipeline::get_preset_params(crt_preset);
    }
    if (in.get(c)) audio_mode = static_cast<AudioMode>(c);
    if (in.get(c)) minimap_overlay_enabled = (c != 0);

    if (in.get(c)) bulk_shop_purchase = (c != 0);
    if (in.get(c)) quick_restock_shortcut = (c != 0);
    if (in.get(c)) highlight_usable_gear = (c != 0);
    if (in.get(c)) one_touch_party_triage = (c != 0);

    if (in.get(c)) retarget_mode = static_cast<RetargetMode>(c);
    if (in.get(c)) auto_battle_repeat_turn = (c != 0);
    if (in.get(c)) turbo_fast_forward = (c != 0);
    if (in.get(c)) elemental_hit_feedback = (c != 0);

    if (in.get(c)) fix_nes_spell_bugs = (c != 0);
    if (in.get(c)) show_active_buff_auras = (c != 0);
    if (in.get(c)) inline_spell_mp_counters = (c != 0);
    if (in.get(c)) shop_equip_preview = (c != 0);

    if (in.get(c)) enable_dash_sprint = (c != 0);
    if (in.get(c)) spike_tile_subtle_cues = (c != 0);
    if (in.get(c)) dungeon_exit_prompt = (c != 0);

    if (in.get(c)) high_contrast_ui = (c != 0);
    if (in.get(c)) screen_shake_enabled = (c != 0);
    if (in.get(c)) authentic_channel_stealing = (c != 0);
    if (in.get(c)) master_volume = static_cast<uint8_t>(c);
    if (in.get(c)) bgm_volume = static_cast<uint8_t>(c);
    if (in.get(c)) sfx_volume = static_cast<uint8_t>(c);
    if (in.get(c)) controller_prompt_style = static_cast<ControllerPromptStyle>(c);
    if (in.get(c)) enable_battle_transitions = (c != 0);
    if (in.get(c)) enable_map_fade_transitions = (c != 0);
    if (in.get(c)) enable_spatial_stereo_audio = (c != 0);
    if (in.get(c)) startup_wizard_completed = (c != 0);
    if (in.get(c)) quicksave_mode = static_cast<QuicksaveMode>(static_cast<uint8_t>(c));

    return true;
}

} // namespace ff1
