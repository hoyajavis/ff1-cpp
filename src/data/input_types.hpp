#ifndef INPUT_TYPES_HPP
#define INPUT_TYPES_HPP

#include <cstdint>

namespace ff1 {

// 4-Way Direction for player and NPC movement
enum class Direction : uint8_t {
    RIGHT = 1,
    LEFT = 2,
    DOWN = 4,
    UP = 8
};

// Input Keys for Menu, Map, Battle, & UI navigation
enum class InputKey : uint8_t {
    NONE = 0,
    UP,
    DOWN,
    LEFT,
    RIGHT,
    CONFIRM,
    CANCEL,
    START,
    SELECT,
    AUTO_REPEAT
};

// Active input device for dynamic prompt switching
enum class InputDevice : uint8_t {
    KEYBOARD = 0,
    GAMEPAD  = 1
};

// Glyphs style for controller button prompts
enum class ControllerPromptStyle : uint8_t {
    XBOX        = 0, // (A), (B), (X), (Y), [LB], [RB], [START], [BACK]
    PLAYSTATION = 1, // (X), (O), ([]), (/\\), [L1], [R1], [OPTIONS], [SHARE]
    NINTENDO    = 2  // (B), (A), (Y), (X), [L], [R], [+], [-]
};

} // namespace ff1

#endif // INPUT_TYPES_HPP
