#ifndef NES_CONSTANTS_HPP
#define NES_CONSTANTS_HPP

#include <cstdint>
#include <cstddef>

namespace ff1::constants {

// Screen & Tile Metrics
constexpr int SCREEN_WIDTH = 256;
constexpr int SCREEN_HEIGHT = 240;
constexpr int TILE_SIZE = 8;
constexpr int TILE_GRID_WIDTH = 32;   // 256 / 8
constexpr int TILE_GRID_HEIGHT = 30;  // 240 / 8

// World & Map Dimensions
constexpr int OVERWORLD_WIDTH = 256;
constexpr int OVERWORLD_HEIGHT = 256;
constexpr size_t OVERWORLD_SIZE_BYTES = 65536;
constexpr int STANDARD_MAP_WIDTH = 64;
constexpr int STANDARD_MAP_HEIGHT = 64;
constexpr size_t STANDARD_MAP_SIZE_BYTES = 4096;
constexpr size_t TOTAL_STANDARD_MAPS = 64;

// Default Starting State
constexpr int STARTING_OVERWORLD_X = 153;
constexpr int STARTING_OVERWORLD_Y = 160;
constexpr uint32_t STARTING_GOLD = 500;

// ROM Bank 00 Offsets
constexpr size_t ROM_OW_ENTR_X_OFFSET   = 0x2C00;
constexpr size_t ROM_OW_ENTR_Y_OFFSET   = 0x2C20;
constexpr size_t ROM_OW_ENTR_MAP_OFFSET = 0x2C40;
constexpr size_t ROM_MAP_BANKS_OFFSET   = 0x2CC0;
constexpr size_t ROM_TILE_PAL_OFFSET    = 0x2D00;
constexpr size_t ROM_MAP_OBJ_GFX_OFFSET = 0x2E00;
constexpr size_t ROM_MAP_OBJ_PAL_OFFSET = 0x2EC0;
constexpr size_t ROM_GAME_FLAGS_OFFSET  = 0x2F00;
constexpr size_t ROM_MAP_OBJ_SPAWN_OFFSET = 0x3400;

// Combat & Formula Constants
constexpr int BASE_HIT_CHANCE = 168;
constexpr int SPELL_BASE_HIT_CHANCE = 148;
constexpr int BLIND_HIT_PENALTY = -40;
constexpr int BLIND_EVADE_PENALTY = -40;

} // namespace ff1::constants

#endif // NES_CONSTANTS_HPP
