#include "window_box.hpp"

namespace ff1 {

void WindowBox::draw_box(PixelSurface& surface, int tile_x, int tile_y, int tile_w, int tile_h) {
    if (tile_w < 2 || tile_h < 2) return;

    int px = tile_x * 8;
    int py = tile_y * 8;
    int pw = tile_w * 8;
    int ph = tile_h * 8;

    uint32_t border_color = 0xFFFFFFFF; // White border
    uint32_t bg_color     = 0xFF000000; // Black background

    // Fill background
    for (int y = py; y < py + ph; ++y) {
        for (int x = px; x < px + pw; ++x) {
            surface.set_pixel(x, y, bg_color);
        }
    }

    // Outer border (with rounded corners)
    for (int x = px + 1; x < px + pw - 1; ++x) {
        surface.set_pixel(x, py, border_color);
        surface.set_pixel(x, py + ph - 1, border_color);
    }
    for (int y = py + 1; y < py + ph - 1; ++y) {
        surface.set_pixel(px, y, border_color);
        surface.set_pixel(px + pw - 1, y, border_color);
    }

    // Inner double-line border (classic NES FF1 style, 2 pixels inside)
    if (pw >= 16 && ph >= 16) {
        int ipx = px + 2;
        int ipy = py + 2;
        int ipw = pw - 4;
        int iph = ph - 4;
        for (int x = ipx; x < ipx + ipw; ++x) {
            surface.set_pixel(x, ipy, border_color);
            surface.set_pixel(x, ipy + iph - 1, border_color);
        }
        for (int y = ipy; y < ipy + iph; ++y) {
            surface.set_pixel(ipx, y, border_color);
            surface.set_pixel(ipx + ipw - 1, y, border_color);
        }
    }
}

void WindowBox::draw_box(uint32_t* pixel_buffer, int pitch, int tile_x, int tile_y, int tile_w, int tile_h) {
    if (!pixel_buffer || pitch <= 0 || tile_w < 2 || tile_h < 2) return;
    PixelSurface surf(pixel_buffer, static_cast<size_t>(pitch * 240), pitch, 240);
    draw_box(surf, tile_x, tile_y, tile_w, tile_h);
}

} // namespace ff1
