#include "chr_decoder.hpp"

namespace ff1 {

PixelBuffer8x8 CHRDecoder::decode_chr_tile(
    std::span<const uint8_t, 16> chr_data_16bytes,
    const std::array<uint8_t, 4>& palette_indices,
    bool flip_x,
    bool flip_y,
    bool is_sprite
) {
    PixelBuffer8x8 buffer;
    for (int y = 0; y < 8; ++y) {
        int src_y = flip_y ? (7 - y) : y;
        uint8_t p0 = chr_data_16bytes[static_cast<size_t>(src_y)];
        uint8_t p1 = chr_data_16bytes[static_cast<size_t>(src_y + 8)];

        for (int x = 0; x < 8; ++x) {
            int src_x = flip_x ? (7 - x) : x;
            uint8_t bit0 = static_cast<uint8_t>((p0 >> (7 - src_x)) & 1);
            uint8_t bit1 = static_cast<uint8_t>((p1 >> (7 - src_x)) & 1);
            uint8_t color_idx = static_cast<uint8_t>((bit1 << 1) | bit0);

            if (color_idx == 0) {
                if (is_sprite) {
                    buffer[static_cast<size_t>(y * 8 + x)] = 0x00000000; // Transparent for sprites/OAM
                } else {
                    uint8_t bg_color = palette_indices[0];
                    buffer[static_cast<size_t>(y * 8 + x)] = lut_NESPalette[bg_color % 64]; // Universal BG color
                }
            } else {
                uint8_t nes_color = palette_indices[color_idx % 4];
                buffer[static_cast<size_t>(y * 8 + x)] = lut_NESPalette[nes_color % 64];
            }
        }
    }
    return buffer;
}

PixelBuffer8x8 CHRDecoder::decode_chr_tile(
    const uint8_t* chr_data_16bytes,
    const std::array<uint8_t, 4>& palette_indices,
    bool flip_x,
    bool flip_y,
    bool is_sprite
) {
    if (!chr_data_16bytes) {
        PixelBuffer8x8 buffer;
        buffer.fill(is_sprite ? 0x00000000 : lut_NESPalette[palette_indices[0] % 64]);
        return buffer;
    }
    return decode_chr_tile(std::span<const uint8_t, 16>(chr_data_16bytes, 16), palette_indices, flip_x, flip_y, is_sprite);
}

std::vector<PixelBuffer8x8> CHRDecoder::decode_chr_bank(
    const std::vector<uint8_t>& bank_data,
    const std::array<uint8_t, 4>& palette_indices,
    bool is_sprite
) {
    std::vector<PixelBuffer8x8> tiles;
    size_t num_tiles = bank_data.size() / 16;
    tiles.reserve(num_tiles);

    for (size_t i = 0; i < num_tiles; ++i) {
        tiles.push_back(decode_chr_tile(&bank_data[i * 16], palette_indices, false, false, is_sprite));
    }
    return tiles;
}

PixelBuffer8x8 CHRDecoder::decode_1bpp_tile(
    std::span<const uint8_t, 8> chr_data_8bytes,
    uint32_t fg_color,
    uint32_t bg_color
) {
    PixelBuffer8x8 buffer;
    for (int y = 0; y < 8; ++y) {
        uint8_t row = chr_data_8bytes[static_cast<size_t>(y)];
        for (int x = 0; x < 8; ++x) {
            int bit = 7 - x;
            bool is_set = (row & (1 << bit)) != 0;
            buffer[static_cast<size_t>(y * 8 + x)] = is_set ? fg_color : bg_color;
        }
    }
    return buffer;
}

PixelBuffer8x8 CHRDecoder::decode_1bpp_tile(
    const uint8_t* chr_data_8bytes,
    uint32_t fg_color,
    uint32_t bg_color
) {
    PixelBuffer8x8 buffer;
    if (!chr_data_8bytes) {
        buffer.fill(bg_color);
        return buffer;
    }
    return decode_1bpp_tile(std::span<const uint8_t, 8>(chr_data_8bytes, 8), fg_color, bg_color);
}

} // namespace ff1
