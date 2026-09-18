#ifndef BATTLE_RENDERER_HPP
#define BATTLE_RENDERER_HPP

#include "ui/pixel_surface.hpp"
#include "data/game_types.hpp"
#include "state/save_system.hpp"
#include <cstdint>

namespace ff1 {

class BattleEngine;
class DataLoader;

class BattleRenderer {
public:
    static void draw_battle(PixelSurface& surface, uint64_t frame_counter, const BattleEngine& battle, const GameSaveData& save_data, const DataLoader& loader);
};

} // namespace ff1

#endif // BATTLE_RENDERER_HPP
