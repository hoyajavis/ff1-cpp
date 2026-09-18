#include "ui_renderer.hpp"
#include "ui/font.hpp"
#include "ui/window_box.hpp"
#include <algorithm>

namespace ff1 {

void UIRenderer::clear(PixelSurface& surface, uint32_t color) {
    std::fill(surface.pixels.begin(), surface.pixels.end(), color);
}

void UIRenderer::draw_rect(PixelSurface& surface, int px, int py, int pw, int ph, uint32_t color) {
    for (int y = py; y < py + ph; ++y) {
        if (y < 0 || y >= surface.height) continue;
        for (int x = px; x < px + pw; ++x) {
            if (x < 0 || x >= surface.width) continue;
            surface.set_pixel(x, y, color);
        }
    }
}

void UIRenderer::draw_chr_tile(PixelSurface& surface, int px, int py, const PixelBuffer8x8& tile) {
    for (int y = 0; y < 8; ++y) {
        int screen_y = py + y;
        if (screen_y < 0 || screen_y >= surface.height) continue;
        for (int x = 0; x < 8; ++x) {
            int screen_x = px + x;
            if (screen_x < 0 || screen_x >= surface.width) continue;
            uint32_t pixel = tile[y * 8 + x];
            if ((pixel & 0xFF000000) != 0) {
                surface.set_pixel(screen_x, screen_y, pixel);
            }
        }
    }
}

void UIRenderer::draw_dialogue_box(PixelSurface& surface, uint64_t frame_counter, const std::string& page_text, bool has_more_pages, int page, int total_pages) {
    (void)page;
    (void)total_pages;

    // Authentic NES Dialogue Box: 32 columns x 7 rows at bottom of screen (y = 22..28)
    WindowBox::draw_box(surface, 0, 22, 32, 7);

    // Draw lines of dialogue text
    Font::draw_string(surface, 1, 23, page_text);

    // Draw blinking paging indicator if there are more pages
    if (has_more_pages) {
        bool blink = ((frame_counter / 16) % 2) == 0;
        if (blink) {
            Font::draw_string(surface, 30, 27, "v", 0xFFFFFF00);
        }
    }
}

} // namespace ff1
