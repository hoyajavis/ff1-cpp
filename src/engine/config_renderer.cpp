#include "menu_renderer.hpp"
#include "ui_renderer.hpp"
#include "ui/font.hpp"
#include "ui/hud_widgets.hpp"
#include "ui/window_box.hpp"
#include "core/menu_engine.hpp"
#include "engine/input_manager.hpp"
#include "engine/qol_settings.hpp"
#include <string>

namespace ff1 {

void MenuRenderer::draw_config_menu(PixelSurface& surface, const MenuEngine& menu, const QoLSettings* qol, const InputManager* input) {
    UIRenderer::clear(surface, 0xFF0A1428);

    WindowBox::draw_box(surface, 1, 1, 30, 28);
    Font::draw_string(surface, 5, 2, "GAMEPLAY CONFIGURATION", 0xFF58A6FF);
    Font::draw_string(surface, 2, 3, "----------------------------", 0xFF30363D);

    ConfigTab tab = menu.get_config_tab();
    uint8_t cur = menu.get_config_cursor();

    // Draw Tab Bar at row 4 (inner columns 2..29)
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

    int y_start = (entries.size() <= 6) ? 8 : (entries.size() >= 10 ? 6 : 7);
    int y_spacing = (entries.size() <= 6) ? 3 : 2;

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

    Font::draw_string(surface, 2, 25, "----------------------------", 0xFF30363D);

    if (input && input->get_active_device() == InputDevice::GAMEPAD) {
        ControllerPromptStyle style = qol ? qol->controller_prompt_style : ControllerPromptStyle::XBOX;
        std::string footer = "[" + input->get_prompt_minimap(style) + "]Tab [PAD]Set [" + input->get_prompt_cancel(style) + "]Back";
        int fx = (footer.length() <= 26) ? (2 + (28 - static_cast<int>(footer.length())) / 2) : 2;
        if (footer.length() > 28) footer.resize(28);
        Font::draw_string(surface, fx, 27, footer, 0xFF8B949E);
    } else {
        Font::draw_string(surface, 4, 27, "TAB:Page L/R:Set B:Back", 0xFF8B949E);
    }
}

} // namespace ff1
