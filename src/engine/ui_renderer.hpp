#ifndef UI_RENDERER_HPP
#define UI_RENDERER_HPP

#include "ui/pixel_surface.hpp"
#include "engine/chr_decoder.hpp"
#include <string>
#include <cstdint>

namespace ff1 {

class UIRenderer {
public:
    static void clear(PixelSurface& surface, uint32_t color = 0xFF000000);
    static void draw_rect(PixelSurface& surface, int px, int py, int pw, int ph, uint32_t color);
    static void draw_chr_tile(PixelSurface& surface, int px, int py, const PixelBuffer8x8& tile);
    static void draw_dialogue_box(PixelSurface& surface, uint64_t frame_counter, const std::string& page_text, bool has_more_pages = false, int page = 0, int total_pages = 1);
};

} // namespace ff1

#endif // UI_RENDERER_HPP
