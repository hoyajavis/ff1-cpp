#ifndef FONT_HPP
#define FONT_HPP

#include "pixel_surface.hpp"
#include <string>
#include <cstdint>

namespace ff1 {

class Font {
public:
    static constexpr char GLYPH_MAGIC_ORB = '\x01';
    static void draw_string(PixelSurface& surface, int tile_x, int tile_y, const std::string& text, uint32_t color = 0xFFFFFFFF);
    static void draw_string_px(PixelSurface& surface, int px, int py, const std::string& text, uint32_t color = 0xFFFFFFFF);
    static void draw_string(uint32_t* pixel_buffer, int pitch, int tile_x, int tile_y, const std::string& text, uint32_t color = 0xFFFFFFFF);
    static void draw_string_px(uint32_t* pixel_buffer, int pitch, int px, int py, const std::string& text, uint32_t color = 0xFFFFFFFF);
};

} // namespace ff1

#endif // FONT_HPP
