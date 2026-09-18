#include "teleport_resolver.hpp"

namespace ff1 {

bool TeleportResolver::resolve_overworld_entrance(uint8_t tile_idx, const DataLoader& loader, int& out_x, int& out_y, uint8_t& out_target_map) {
    const auto& bank_00 = loader.get_chr_bank_00();
    if (bank_00.size() >= 0x2E00 && (static_cast<size_t>(tile_idx) * 2 + 1) < bank_00.size()) {
        uint8_t prop1 = bank_00[static_cast<size_t>(tile_idx) * 2 + 1];
        if (prop1 & 0x80) {
            uint8_t tele_id = prop1 & 0x3F;
            out_x          = bank_00[0x2C00 + tele_id];
            out_y          = bank_00[0x2C20 + tele_id];
            out_target_map = bank_00[0x2C40 + tele_id];

            warp_stack_.clear();
            return true;
        }
    }
    return false;
}

} // namespace ff1
