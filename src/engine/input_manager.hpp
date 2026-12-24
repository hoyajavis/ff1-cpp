#ifndef INPUT_MANAGER_HPP
#define INPUT_MANAGER_HPP

#include "data/input_types.hpp"
#include <SDL.h>
#include <array>
#include <cstdint>
#include <string>

namespace ff1 {

class InputManager {
public:
    InputManager();
    ~InputManager();

    InputManager(const InputManager&) = delete;
    InputManager& operator=(const InputManager&) = delete;
    InputManager(InputManager&&) = delete;
    InputManager& operator=(InputManager&&) = delete;

    // GameController lifecycle
    void init_controllers();
    void close_controller();
    bool is_gamepad_connected() const { return controller_ != nullptr; }

    // Event pump hook (detects hotplugging, device switching)
    void handle_event(const SDL_Event& event);

    // Call once per frame after event polling
    void update();

    // Raw SDL scancode queries
    bool is_held(SDL_Scancode code) const;
    bool was_just_pressed(SDL_Scancode code) const;
    bool was_just_released(SDL_Scancode code) const;

    // Raw GameController button queries
    bool is_button_held(SDL_GameControllerButton btn) const;
    bool was_button_just_pressed(SDL_GameControllerButton btn) const;
    bool was_button_just_released(SDL_GameControllerButton btn) const;

    // Left Analog Stick queries
    int16_t get_stick_x() const { return stick_x_; }
    int16_t get_stick_y() const { return stick_y_; }

    // Logical game key queries (maps arrows/WASD/D-Pad/Stick, Confirm/Cancel/Start/Select)
    bool is_held(InputKey key) const;
    bool was_just_pressed(InputKey key) const;
    bool was_just_released(InputKey key) const;

    // Returns the highest-priority logical key that was just pressed this frame
    InputKey get_just_pressed_key() const;

    // Movement debounce / cooldown management
    bool can_move() const { return move_cooldown_ <= 0; }
    void set_move_cooldown(int ticks) { move_cooldown_ = ticks; }
    void tick_move_cooldown() { if (move_cooldown_ > 0) --move_cooldown_; }
    int get_move_cooldown() const { return move_cooldown_; }

    // Active input device detection
    InputDevice get_active_device() const { return active_device_; }
    void set_active_device(InputDevice dev) { active_device_ = dev; }

    // Contextual button prompt helpers
    std::string get_prompt_confirm(ControllerPromptStyle style = ControllerPromptStyle::XBOX) const;
    std::string get_prompt_cancel(ControllerPromptStyle style = ControllerPromptStyle::XBOX) const;
    std::string get_prompt_menu(ControllerPromptStyle style = ControllerPromptStyle::XBOX) const;
    std::string get_prompt_dash(ControllerPromptStyle style = ControllerPromptStyle::XBOX) const;
    std::string get_prompt_triage(ControllerPromptStyle style = ControllerPromptStyle::XBOX) const;
    std::string get_prompt_turbo(ControllerPromptStyle style = ControllerPromptStyle::XBOX) const;
    std::string get_prompt_minimap(ControllerPromptStyle style = ControllerPromptStyle::XBOX) const;

    // Direct state injection for automated tests
    void simulate_scancode(SDL_Scancode code, bool pressed);
    void simulate_controller_button(SDL_GameControllerButton btn, bool pressed);
    void simulate_stick(int16_t x, int16_t y);

    // Reset all internal key state buffers
    void reset();

private:
    SDL_GameController* controller_ = nullptr;
    InputDevice active_device_ = InputDevice::KEYBOARD;

    std::array<uint8_t, SDL_NUM_SCANCODES> current_state_{};
    std::array<uint8_t, SDL_NUM_SCANCODES> previous_state_{};

    std::array<uint8_t, SDL_CONTROLLER_BUTTON_MAX> current_buttons_{};
    std::array<uint8_t, SDL_CONTROLLER_BUTTON_MAX> previous_buttons_{};

    int16_t stick_x_ = 0;
    int16_t stick_y_ = 0;
    int16_t prev_stick_x_ = 0;
    int16_t prev_stick_y_ = 0;

    int move_cooldown_ = 0;

    bool check_scancodes_held(const SDL_Scancode* scancodes, size_t count) const;
    bool check_scancodes_just_pressed(const SDL_Scancode* scancodes, size_t count) const;
    bool check_scancodes_just_released(const SDL_Scancode* scancodes, size_t count) const;
};

} // namespace ff1

#endif // INPUT_MANAGER_HPP
