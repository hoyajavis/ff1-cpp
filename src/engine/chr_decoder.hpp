#ifndef CHR_DECODER_HPP
#define CHR_DECODER_HPP

#include <vector>
#include <array>
#include <span>
#include <cstdint>

namespace ff1 {

// 64 Standard NES Hardware RGB Palette Colors
inline constexpr std::array<uint32_t, 64> lut_NESPalette = {
    0xFF666666, 0xFF002A88, 0xFF1412A7, 0xFF3B00A4, 0xFF5C007E, 0xFF6E0040, 0xFF6C0600, 0xFF561D00,
    0xFF333500, 0xFF0B4800, 0xFF005200, 0xFF004F08, 0xFF00404D, 0xFF000000, 0xFF000000, 0xFF000000,
    0xFFADADAD, 0xFF155FD9, 0xFF4240FF, 0xFF7527FE, 0xFFA01ACC, 0xFFB71E7B, 0xFFB53120, 0xFF994E00,
    0xFF6B6D00, 0xFF2F8200, 0xFF058F00, 0xFF008A30, 0xFF007C8D, 0xFF000000, 0xFF000000, 0xFF000000,
    0xFFFFFFFF, 0xFF64B0FF, 0xFF9290FF, 0xFFC676FF, 0xFFF36EFF, 0xFFFE6FBF, 0xFFFE816E, 0xFFE59F29,
    0xFFB7C000, 0xFF7CBD00, 0xFF52CA2B, 0xFF45CA75, 0xFF46BDBF, 0xFF4E4E4E, 0xFF000000, 0xFF000000,
    0xFFFFFFFF, 0xFFC0E0FF, 0xFFD3D2FF, 0xFFE8C8FF, 0xFFFBC2FF, 0xFFFEC2EA, 0xFFFEC9C2, 0xFFF5D6A4,
    0xFFE2E4A2, 0xFFCAEA9D, 0xFFB9EEB9, 0xFFB4EED4, 0xFFB5E7F5, 0xFFB8B8B8, 0xFF000000, 0xFF000000
};

// 8x8 RGBA Pixel Tile Buffer (64 uint32_t pixels)
using PixelBuffer8x8 = std::array<uint32_t, 64>;

class CHRDecoder {
public:
    // Decodes 16-byte 2-bit planar NES CHR tile with optional horizontal/vertical flipping and sprite transparency
    static PixelBuffer8x8 decode_chr_tile(
        std::span<const uint8_t, 16> chr_data_16bytes,
        const std::array<uint8_t, 4>& palette_indices,
        bool flip_x = false,
        bool flip_y = false,
        bool is_sprite = false
    );

    static PixelBuffer8x8 decode_chr_tile(
        const uint8_t* chr_data_16bytes,
        const std::array<uint8_t, 4>& palette_indices,
        bool flip_x = false,
        bool flip_y = false,
        bool is_sprite = false
    );

    // Decodes a complete bank of CHR tiles (16 KB = 1024 tiles of 16 bytes each)
    static std::vector<PixelBuffer8x8> decode_chr_bank(
        const std::vector<uint8_t>& bank_data,
        const std::array<uint8_t, 4>& palette_indices,
        bool is_sprite = false
    );

    // Decodes 8-byte 1-bit planar NES CHR tile (used in 15-Puzzle numbers)
    static PixelBuffer8x8 decode_1bpp_tile(
        std::span<const uint8_t, 8> chr_data_8bytes,
        uint32_t fg_color = 0xFFFFFFFF,
        uint32_t bg_color = 0xFF000000
    );

    static PixelBuffer8x8 decode_1bpp_tile(
        const uint8_t* chr_data_8bytes,
        uint32_t fg_color = 0xFFFFFFFF,
        uint32_t bg_color = 0xFF000000
    );
};

} // namespace ff1

#endif // CHR_DECODER_HPP
