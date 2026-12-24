#ifndef HUD_WIDGETS_HPP
#define HUD_WIDGETS_HPP

#include "data/game_types.hpp"
#include "engine/qol_settings.hpp"
#include "pixel_surface.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace ff1::hud_widgets {

struct StatusBadge {
    const char* text = "";
    uint32_t color = 0xFF8B949E;
};

struct ConfigDisplayEntry {
    std::string label;
    std::string val;
};

uint32_t get_hp_color(uint16_t hp, uint16_t max_hp, uint8_t status_ailments);
StatusBadge get_status_badge(uint16_t hp, uint8_t status_ailments, bool include_ok = false, bool short_3char = false);
void draw_mp_charges(PixelSurface& surface, int px, int py, const PartyCharacter& hero);
std::string format_volume_slider(uint8_t vol, int bar_count = 5);
std::vector<ConfigDisplayEntry> build_config_entries(ConfigTab tab, const QoLSettings* qol, bool compact = true);

} // namespace ff1::hud_widgets

#endif // HUD_WIDGETS_HPP
