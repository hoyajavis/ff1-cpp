#ifndef PIXEL_SURFACE_HPP
#define PIXEL_SURFACE_HPP

#include <span>
#include <cstdint>
#include <cstddef>

namespace ff1 {

struct PixelSurface {
    std::span<uint32_t> pixels;
    int width = 256;
    int height = 240;
    int stride = 256;
    int offset_x = 0;
    int offset_y = 0;

    PixelSurface(std::span<uint32_t> px, int w = 256, int h = 240, int str = 0, int off_x = 0, int off_y = 0)
        : pixels(px), width(w), height(h), stride(str == 0 ? w : str), offset_x(off_x), offset_y(off_y) {}

    PixelSurface(uint32_t* ptr, size_t count, int w = 256, int h = 240, int str = 0, int off_x = 0, int off_y = 0)
        : pixels(ptr, count), width(w), height(h), stride(str == 0 ? w : str), offset_x(off_x), offset_y(off_y) {}

    void set_pixel(int x, int y, uint32_t color) {
        if (x >= 0 && x < width && y >= 0 && y < height && stride > 0) {
            int actual_x = x + offset_x;
            int actual_y = y + offset_y;
            if (actual_x >= 0 && actual_y >= 0 && actual_x < stride) {
                size_t idx = static_cast<size_t>(actual_y) * static_cast<size_t>(stride) + static_cast<size_t>(actual_x);
                if (idx < pixels.size()) {
                    pixels[idx] = color;
                }
            }
        }
    }

    uint32_t get_pixel(int x, int y) const {
        if (x >= 0 && x < width && y >= 0 && y < height && stride > 0) {
            int actual_x = x + offset_x;
            int actual_y = y + offset_y;
            if (actual_x >= 0 && actual_y >= 0 && actual_x < stride) {
                size_t idx = static_cast<size_t>(actual_y) * static_cast<size_t>(stride) + static_cast<size_t>(actual_x);
                if (idx < pixels.size()) {
                    return pixels[idx];
                }
            }
        }
        return 0;
    }
};

} // namespace ff1

#endif // PIXEL_SURFACE_HPP
