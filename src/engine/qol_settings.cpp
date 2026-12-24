#include "qol_settings.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

namespace ff1 {

namespace {

constexpr uint8_t kConfigVersionSentinel = 0xFF;
constexpr uint8_t kConfigVersionCurrent  = 2;

inline void write_u8(std::ostream& os, uint8_t val) {
    os.put(static_cast<char>(val));
}

inline void write_u32(std::ostream& os, uint32_t val) {
    uint8_t buf[4] = {
        static_cast<uint8_t>(val & 0xFF),
        static_cast<uint8_t>((val >> 8) & 0xFF),
        static_cast<uint8_t>((val >> 16) & 0xFF),
        static_cast<uint8_t>((val >> 24) & 0xFF)
    };
    os.write(reinterpret_cast<const char*>(buf), 4);
}

inline bool read_u8(std::istream& is, uint8_t& val) {
    char c;
    if (is.get(c)) {
        val = static_cast<uint8_t>(c);
        return true;
    }
    return false;
}

inline uint32_t decode_u32_le(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

uint32_t compute_crc32(const uint8_t* data, size_t len) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; ++i) {
        crc ^= static_cast<uint32_t>(data[i]);
        for (int b = 0; b < 8; ++b) {
            uint32_t mask = static_cast<uint32_t>(-static_cast<int32_t>(crc & 1u));
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }
    return ~crc;
}

bool atomic_write_file(const std::string& filepath, const std::string& bytes) {
    std::filesystem::path dst_path(filepath);
    std::filesystem::path tmp_path(filepath + ".tmp");
    {
        std::ofstream out(tmp_path, std::ios::binary | std::ios::trunc);
        if (!out.is_open()) return false;
        out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        out.flush();
        if (!out.good()) {
            out.close();
            std::error_code rm_ec;
            std::filesystem::remove(tmp_path, rm_ec);
            return false;
        }
    }
    std::error_code ec;
    std::filesystem::rename(tmp_path, dst_path, ec);
    if (ec) {
        std::error_code rm_ec;
        std::filesystem::remove(tmp_path, rm_ec);
        return false;
    }
    return true;
}

void clamp_settings(QoLSettings& s) {
    if (static_cast<uint8_t>(s.active_preset) > static_cast<uint8_t>(GameplayPreset::CUSTOM)) {
        s.active_preset = GameplayPreset::MODERN_ENHANCED;
    }
    if (static_cast<uint8_t>(s.crt_preset) > static_cast<uint8_t>(CRTPreset::CRT_LOTTES_CURVED)) {
        s.crt_preset = CRTPreset::AUTHENTIC_CRT;
    }
    s.crt_params = CRTPipeline::get_preset_params(s.crt_preset);

    if (static_cast<uint8_t>(s.audio_mode) > static_cast<uint8_t>(AudioMode::ENHANCED_VRC6)) {
        s.audio_mode = AudioMode::ENHANCED_VRC6;
    }
    if (static_cast<uint8_t>(s.retarget_mode) > static_cast<uint8_t>(RetargetMode::SMART_RETARGET)) {
        s.retarget_mode = RetargetMode::SMART_RETARGET;
    }
    if (static_cast<uint8_t>(s.controller_prompt_style) > static_cast<uint8_t>(ControllerPromptStyle::NINTENDO)) {
        s.controller_prompt_style = ControllerPromptStyle::XBOX;
    }
    if (static_cast<uint8_t>(s.quicksave_mode) > static_cast<uint8_t>(QuicksaveMode::OFF)) {
        s.quicksave_mode = QuicksaveMode::SUSPEND;
    }

    s.master_volume = std::min<uint8_t>(s.master_volume, 100);
    s.bgm_volume = std::min<uint8_t>(s.bgm_volume, 100);
    s.sfx_volume = std::min<uint8_t>(s.sfx_volume, 100);
}

} // anonymous namespace

bool QoLSettings::save_to_file(const std::string& path) const {
    std::ostringstream out(std::ios::binary);

    // Magic Header "FF1C" + 0xFF version sentinel + version 2
    out.write("FF1C", 4);
    write_u8(out, kConfigVersionSentinel);
    write_u8(out, kConfigVersionCurrent);

    // Core settings (33 bytes, matching v1 field order)
    write_u8(out, static_cast<uint8_t>(active_preset));

    write_u8(out, widescreen_expanded_16_9 ? 1 : 0);
    write_u8(out, crt_shader_enabled ? 1 : 0);
    write_u8(out, static_cast<uint8_t>(crt_preset));
    write_u8(out, static_cast<uint8_t>(audio_mode));
    write_u8(out, minimap_overlay_enabled ? 1 : 0);

    write_u8(out, bulk_shop_purchase ? 1 : 0);
    write_u8(out, quick_restock_shortcut ? 1 : 0);
    write_u8(out, highlight_usable_gear ? 1 : 0);
    write_u8(out, one_touch_party_triage ? 1 : 0);

    write_u8(out, static_cast<uint8_t>(retarget_mode));
    write_u8(out, auto_battle_repeat_turn ? 1 : 0);
    write_u8(out, turbo_fast_forward ? 1 : 0);
    write_u8(out, elemental_hit_feedback ? 1 : 0);

    write_u8(out, fix_nes_spell_bugs ? 1 : 0);
    write_u8(out, show_active_buff_auras ? 1 : 0);
    write_u8(out, inline_spell_mp_counters ? 1 : 0);
    write_u8(out, shop_equip_preview ? 1 : 0);

    write_u8(out, enable_dash_sprint ? 1 : 0);
    write_u8(out, spike_tile_subtle_cues ? 1 : 0);
    write_u8(out, dungeon_exit_prompt ? 1 : 0);

    write_u8(out, high_contrast_ui ? 1 : 0);
    write_u8(out, screen_shake_enabled ? 1 : 0);
    write_u8(out, authentic_channel_stealing ? 1 : 0);
    write_u8(out, std::min<uint8_t>(master_volume, 100));
    write_u8(out, std::min<uint8_t>(bgm_volume, 100));
    write_u8(out, std::min<uint8_t>(sfx_volume, 100));
    write_u8(out, static_cast<uint8_t>(controller_prompt_style));
    write_u8(out, enable_battle_transitions ? 1 : 0);
    write_u8(out, enable_map_fade_transitions ? 1 : 0);
    write_u8(out, enable_spatial_stereo_audio ? 1 : 0);
    write_u8(out, startup_wizard_completed ? 1 : 0);
    write_u8(out, static_cast<uint8_t>(quicksave_mode));

    // Version 2 additions: 5 previously omitted UI flags
    write_u8(out, widescreen_canvas_426x240 ? 1 : 0);
    write_u8(out, ambient_dungeon_automap ? 1 : 0);
    write_u8(out, ambient_party_vitals_hud ? 1 : 0);
    write_u8(out, zero_layer_action_trays ? 1 : 0);
    write_u8(out, three_pane_shop_ui ? 1 : 0);

    if (!out.good()) return false;

    std::string payload = out.str();
    uint32_t crc = compute_crc32(reinterpret_cast<const uint8_t*>(payload.data()), payload.size());
    std::ostringstream crc_stream(std::ios::binary);
    write_u32(crc_stream, crc);
    payload.append(crc_stream.str());

    return atomic_write_file(path, payload);
}

bool QoLSettings::load_from_file(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return false;
    std::streamsize sz = file.tellg();
    if (sz < 5) return false;
    file.seekg(0, std::ios::beg);
    std::string raw(static_cast<size_t>(sz), '\0');
    if (!file.read(&raw[0], sz)) return false;

    if (raw.compare(0, 4, "FF1C") != 0) return false;

    QoLSettings tmp{};
    uint8_t byte4 = static_cast<uint8_t>(raw[4]);

    if (byte4 == kConfigVersionSentinel) {
        // Versioned format: "FF1C" + 0xFF + version + payload + 4-byte CRC32
        if (raw.size() < 10) return false;
        uint8_t version = static_cast<uint8_t>(raw[5]);
        if (version != kConfigVersionCurrent) return false;

        size_t payload_len = raw.size() - 4;
        uint32_t stored_crc = decode_u32_le(reinterpret_cast<const uint8_t*>(raw.data() + payload_len));
        uint32_t computed_crc = compute_crc32(reinterpret_cast<const uint8_t*>(raw.data()), payload_len);
        if (stored_crc != computed_crc) return false;

        std::istringstream in(std::string(raw.data() + 6, payload_len - 6), std::ios::binary);
        uint8_t v = 0;

        auto req_u8 = [&](uint8_t& dst) -> bool { return read_u8(in, dst); };
        auto req_bool = [&](bool& dst) -> bool {
            uint8_t b = 0;
            if (!read_u8(in, b)) return false;
            dst = (b != 0);
            return true;
        };

        if (!req_u8(v)) return false; tmp.active_preset = static_cast<GameplayPreset>(v);
        if (!req_bool(tmp.widescreen_expanded_16_9)) return false;
        if (!req_bool(tmp.crt_shader_enabled)) return false;
        if (!req_u8(v)) return false; tmp.crt_preset = static_cast<CRTPreset>(v);
        if (!req_u8(v)) return false; tmp.audio_mode = static_cast<AudioMode>(v);
        if (!req_bool(tmp.minimap_overlay_enabled)) return false;

        if (!req_bool(tmp.bulk_shop_purchase)) return false;
        if (!req_bool(tmp.quick_restock_shortcut)) return false;
        if (!req_bool(tmp.highlight_usable_gear)) return false;
        if (!req_bool(tmp.one_touch_party_triage)) return false;

        if (!req_u8(v)) return false; tmp.retarget_mode = static_cast<RetargetMode>(v);
        if (!req_bool(tmp.auto_battle_repeat_turn)) return false;
        if (!req_bool(tmp.turbo_fast_forward)) return false;
        if (!req_bool(tmp.elemental_hit_feedback)) return false;

        if (!req_bool(tmp.fix_nes_spell_bugs)) return false;
        if (!req_bool(tmp.show_active_buff_auras)) return false;
        if (!req_bool(tmp.inline_spell_mp_counters)) return false;
        if (!req_bool(tmp.shop_equip_preview)) return false;

        if (!req_bool(tmp.enable_dash_sprint)) return false;
        if (!req_bool(tmp.spike_tile_subtle_cues)) return false;
        if (!req_bool(tmp.dungeon_exit_prompt)) return false;

        if (!req_bool(tmp.high_contrast_ui)) return false;
        if (!req_bool(tmp.screen_shake_enabled)) return false;
        if (!req_bool(tmp.authentic_channel_stealing)) return false;
        if (!req_u8(tmp.master_volume)) return false;
        if (!req_u8(tmp.bgm_volume)) return false;
        if (!req_u8(tmp.sfx_volume)) return false;
        if (!req_u8(v)) return false; tmp.controller_prompt_style = static_cast<ControllerPromptStyle>(v);
        if (!req_bool(tmp.enable_battle_transitions)) return false;
        if (!req_bool(tmp.enable_map_fade_transitions)) return false;
        if (!req_bool(tmp.enable_spatial_stereo_audio)) return false;
        if (!req_bool(tmp.startup_wizard_completed)) return false;
        if (!req_u8(v)) return false; tmp.quicksave_mode = static_cast<QuicksaveMode>(v);

        if (!req_bool(tmp.widescreen_canvas_426x240)) return false;
        if (!req_bool(tmp.ambient_dungeon_automap)) return false;
        if (!req_bool(tmp.ambient_party_vitals_hud)) return false;
        if (!req_bool(tmp.zero_layer_action_trays)) return false;
        if (!req_bool(tmp.three_pane_shop_ui)) return false;
    } else {
        // Legacy v1 unversioned format (backward compatibility)
        std::istringstream in(std::string(raw.data() + 4, raw.size() - 4), std::ios::binary);
        uint8_t v = 0;
        if (read_u8(in, v)) tmp.active_preset = static_cast<GameplayPreset>(v);

        if (read_u8(in, v)) tmp.widescreen_expanded_16_9 = (v != 0);
        if (read_u8(in, v)) tmp.crt_shader_enabled = (v != 0);
        if (read_u8(in, v)) tmp.crt_preset = static_cast<CRTPreset>(v);
        if (read_u8(in, v)) tmp.audio_mode = static_cast<AudioMode>(v);
        if (read_u8(in, v)) tmp.minimap_overlay_enabled = (v != 0);

        if (read_u8(in, v)) tmp.bulk_shop_purchase = (v != 0);
        if (read_u8(in, v)) tmp.quick_restock_shortcut = (v != 0);
        if (read_u8(in, v)) tmp.highlight_usable_gear = (v != 0);
        if (read_u8(in, v)) tmp.one_touch_party_triage = (v != 0);

        if (read_u8(in, v)) tmp.retarget_mode = static_cast<RetargetMode>(v);
        if (read_u8(in, v)) tmp.auto_battle_repeat_turn = (v != 0);
        if (read_u8(in, v)) tmp.turbo_fast_forward = (v != 0);
        if (read_u8(in, v)) tmp.elemental_hit_feedback = (v != 0);

        if (read_u8(in, v)) tmp.fix_nes_spell_bugs = (v != 0);
        if (read_u8(in, v)) tmp.show_active_buff_auras = (v != 0);
        if (read_u8(in, v)) tmp.inline_spell_mp_counters = (v != 0);
        if (read_u8(in, v)) tmp.shop_equip_preview = (v != 0);

        if (read_u8(in, v)) tmp.enable_dash_sprint = (v != 0);
        if (read_u8(in, v)) tmp.spike_tile_subtle_cues = (v != 0);
        if (read_u8(in, v)) tmp.dungeon_exit_prompt = (v != 0);

        if (read_u8(in, v)) tmp.high_contrast_ui = (v != 0);
        if (read_u8(in, v)) tmp.screen_shake_enabled = (v != 0);
        if (read_u8(in, v)) tmp.authentic_channel_stealing = (v != 0);
        if (read_u8(in, v)) tmp.master_volume = v;
        if (read_u8(in, v)) tmp.bgm_volume = v;
        if (read_u8(in, v)) tmp.sfx_volume = v;
        if (read_u8(in, v)) tmp.controller_prompt_style = static_cast<ControllerPromptStyle>(v);
        if (read_u8(in, v)) tmp.enable_battle_transitions = (v != 0);
        if (read_u8(in, v)) tmp.enable_map_fade_transitions = (v != 0);
        if (read_u8(in, v)) tmp.enable_spatial_stereo_audio = (v != 0);
        if (read_u8(in, v)) tmp.startup_wizard_completed = (v != 0);
        if (read_u8(in, v)) tmp.quicksave_mode = static_cast<QuicksaveMode>(v);
    }

    clamp_settings(tmp);
    *this = tmp;
    return true;
}

} // namespace ff1
