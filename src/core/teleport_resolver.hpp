#ifndef TELEPORT_RESOLVER_HPP
#define TELEPORT_RESOLVER_HPP

#include "data/map_types.hpp"
#include "data/data_loader.hpp"
#include <vector>
#include <cstdint>

namespace ff1 {

struct WarpStackEntry {
    uint8_t map_id = 0;
    int x = 0;
    int y = 0;
};

class TeleportResolver {
public:
    TeleportResolver() = default;
    ~TeleportResolver() = default;

    void set_last_overworld_pos(int x, int y) {
        last_overworld_x_ = x;
        last_overworld_y_ = y;
    }
    int get_last_overworld_x() const { return last_overworld_x_; }
    int get_last_overworld_y() const { return last_overworld_y_; }

    void clear_warp_stack() { warp_stack_.clear(); }
    void push_warp(uint8_t map_id, int x, int y) { warp_stack_.push_back({map_id, x, y}); }
    bool has_warp_stack() const { return !warp_stack_.empty(); }
    WarpStackEntry pop_warp() {
        if (warp_stack_.empty()) return {0, last_overworld_x_, last_overworld_y_};
        auto entry = warp_stack_.back();
        warp_stack_.pop_back();
        return entry;
    }

    bool resolve_overworld_entrance(uint8_t tile_idx, const DataLoader& loader, int& out_x, int& out_y, uint8_t& out_target_map);

private:
    int last_overworld_x_ = 153;
    int last_overworld_y_ = 160;
    std::vector<WarpStackEntry> warp_stack_;
};

} // namespace ff1

#endif // TELEPORT_RESOLVER_HPP
