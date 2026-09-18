#ifndef AUTOMAP_HPP
#define AUTOMAP_HPP

#include <vector>
#include <array>
#include <cstdint>

namespace ff1 {

class AutoMap {
public:
    AutoMap() {
        visited_.resize(64); // 64 standard maps
        for (auto& m : visited_) {
            m.fill(0);
        }
    }

    void mark_visited(uint8_t map_id, int center_x, int center_y) {
        if (map_id >= 64) return;
        for (int dy = -2; dy <= 2; ++dy) {
            for (int dx = -2; dx <= 2; ++dx) {
                int tx = center_x + dx;
                int ty = center_y + dy;
                if (tx >= 0 && tx < 64 && ty >= 0 && ty < 64) {
                    size_t bit_idx = static_cast<size_t>(ty * 64 + tx);
                    size_t byte_idx = bit_idx / 8;
                    uint8_t bit_mask = static_cast<uint8_t>(1 << (bit_idx % 8));
                    visited_[map_id][byte_idx] |= bit_mask;
                }
            }
        }
    }

    bool is_visited(uint8_t map_id, int x, int y) const {
        if (map_id >= 64 || x < 0 || x >= 64 || y < 0 || y >= 64) return false;
        size_t bit_idx = static_cast<size_t>(y * 64 + x);
        size_t byte_idx = bit_idx / 8;
        uint8_t bit_mask = static_cast<uint8_t>(1 << (bit_idx % 8));
        return (visited_[map_id][byte_idx] & bit_mask) != 0;
    }

    int count_visited(uint8_t map_id) const {
        if (map_id >= 64) return 0;
        int count = 0;
        for (uint8_t byte : visited_[map_id]) {
            for (int b = 0; b < 8; ++b) {
                if (byte & (1 << b)) count++;
            }
        }
        return count;
    }

    void reset_map(uint8_t map_id) {
        if (map_id < 64) {
            visited_[map_id].fill(0);
        }
    }

    void reset_all() {
        for (auto& m : visited_) {
            m.fill(0);
        }
    }

private:
    // 64 maps, 64x64 tiles = 4096 bits = 512 bytes per map
    std::vector<std::array<uint8_t, 512>> visited_;
};

} // namespace ff1

#endif // AUTOMAP_HPP
