#include "input_manager.hpp"
#include <cstring>
#include <cmath>
#include <iostream>

namespace ff1 {

static constexpr int16_t kDeadzone = 8000;

InputManager::InputManager() {
    reset();
    init_controllers();
}

InputManager::~InputManager() {
    close_controller();
}

void InputManager::init_controllers() {
    if (controller_) return;
    int num_joysticks = SDL_NumJoysticks();
    for (int i = 0; i < num_joysticks; ++i) {
        if (SDL_IsGameController(i)) {
            controller_ = SDL_GameControllerOpen(i);
            if (controller_) {
                std::cout << "InputManager: Opened GameController '"
                          << SDL_GameControllerName(controller_) << "'" << std::endl;
                active_device_ = InputDevice::GAMEPAD;
                break;
            }
        }
    }
}

void InputManager::close_controller() {
    if (controller_) {
        SDL_GameControllerClose(controller_);
        controller_ = nullptr;
    }
}

void InputManager::handle_event(const SDL_Event& event) {
    if (event.type == SDL_CONTROLLERDEVICEADDED) {
        if (!controller_) {
            controller_ = SDL_GameControllerOpen(event.cdevice.which);
            if (controller_) {
                std::cout << "InputManager: GameController connected: "
                          << SDL_GameControllerName(controller_) << std::endl;
                active_device_ = InputDevice::GAMEPAD;
            }
        }
    } else if (event.type == SDL_CONTROLLERDEVICEREMOVED) {
        if (controller_) {
            SDL_Joystick* j = SDL_GameControllerGetJoystick(controller_);
            if (j && SDL_JoystickInstanceID(j) == event.cdevice.which) {
                std::cout << "InputManager: GameController removed." << std::endl;
                close_controller();
                active_device_ = InputDevice::KEYBOARD;
            }
        }
    } else if (event.type == SDL_KEYDOWN) {
        active_device_ = InputDevice::KEYBOARD;
    } else if (event.type == SDL_CONTROLLERBUTTONDOWN) {
        active_device_ = InputDevice::GAMEPAD;
    } else if (event.type == SDL_CONTROLLERAXISMOTION) {
        if (std::abs(event.caxis.value) > kDeadzone) {
            active_device_ = InputDevice::GAMEPAD;
        }
    }
}

void InputManager::reset() {
    current_state_.fill(0);
    previous_state_.fill(0);
    current_buttons_.fill(0);
    previous_buttons_.fill(0);
    stick_x_ = 0;
    stick_y_ = 0;
    prev_stick_x_ = 0;
    prev_stick_y_ = 0;
    move_cooldown_ = 0;
}

void InputManager::update() {
    previous_state_ = current_state_;
    previous_buttons_ = current_buttons_;
    prev_stick_x_ = stick_x_;
    prev_stick_y_ = stick_y_;

    int num_keys = 0;
    const uint8_t* raw_keys = SDL_GetKeyboardState(&num_keys);
    if (raw_keys && num_keys > 0) {
        size_t copy_len = (num_keys < static_cast<int>(current_state_.size())) ? num_keys : current_state_.size();
        std::memcpy(current_state_.data(), raw_keys, copy_len);
    }

    if (controller_) {
        for (int b = 0; b < SDL_CONTROLLER_BUTTON_MAX; ++b) {
            current_buttons_[b] = SDL_GameControllerGetButton(controller_, static_cast<SDL_GameControllerButton>(b));
        }
        stick_x_ = SDL_GameControllerGetAxis(controller_, SDL_CONTROLLER_AXIS_LEFTX);
        stick_y_ = SDL_GameControllerGetAxis(controller_, SDL_CONTROLLER_AXIS_LEFTY);
    }
}

bool InputManager::is_held(SDL_Scancode code) const {
    if (code >= 0 && static_cast<size_t>(code) < current_state_.size()) {
        return current_state_[code] != 0;
    }
    return false;
}

bool InputManager::was_just_pressed(SDL_Scancode code) const {
    if (code >= 0 && static_cast<size_t>(code) < current_state_.size()) {
        return (current_state_[code] != 0) && (previous_state_[code] == 0);
    }
    return false;
}

bool InputManager::was_just_released(SDL_Scancode code) const {
    if (code >= 0 && static_cast<size_t>(code) < current_state_.size()) {
        return (current_state_[code] == 0) && (previous_state_[code] != 0);
    }
    return false;
}

bool InputManager::is_button_held(SDL_GameControllerButton btn) const {
    if (btn >= 0 && static_cast<size_t>(btn) < current_buttons_.size()) {
        return current_buttons_[btn] != 0;
    }
    return false;
}

bool InputManager::was_button_just_pressed(SDL_GameControllerButton btn) const {
    if (btn >= 0 && static_cast<size_t>(btn) < current_buttons_.size()) {
        return (current_buttons_[btn] != 0) && (previous_buttons_[btn] == 0);
    }
    return false;
}

bool InputManager::was_button_just_released(SDL_GameControllerButton btn) const {
    if (btn >= 0 && static_cast<size_t>(btn) < current_buttons_.size()) {
        return (current_buttons_[btn] == 0) && (previous_buttons_[btn] != 0);
    }
    return false;
}

static const SDL_Scancode kUpCodes[] = { SDL_SCANCODE_UP, SDL_SCANCODE_W };
static const SDL_Scancode kDownCodes[] = { SDL_SCANCODE_DOWN, SDL_SCANCODE_S };
static const SDL_Scancode kLeftCodes[] = { SDL_SCANCODE_LEFT, SDL_SCANCODE_A };
static const SDL_Scancode kRightCodes[] = { SDL_SCANCODE_RIGHT, SDL_SCANCODE_D };
static const SDL_Scancode kConfirmCodes[] = { SDL_SCANCODE_SPACE, SDL_SCANCODE_RETURN, SDL_SCANCODE_Z };
static const SDL_Scancode kCancelCodes[] = { SDL_SCANCODE_BACKSPACE, SDL_SCANCODE_X, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_DELETE };
static const SDL_Scancode kStartCodes[] = { SDL_SCANCODE_M };
static const SDL_Scancode kSelectCodes[] = { SDL_SCANCODE_TAB, SDL_SCANCODE_RSHIFT, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_T };
static const SDL_Scancode kAutoRepeatCodes[] = { SDL_SCANCODE_R };

bool InputManager::check_scancodes_held(const SDL_Scancode* scancodes, size_t count) const {
    for (size_t i = 0; i < count; ++i) {
        if (is_held(scancodes[i])) return true;
    }
    return false;
}

bool InputManager::check_scancodes_just_pressed(const SDL_Scancode* scancodes, size_t count) const {
    for (size_t i = 0; i < count; ++i) {
        if (was_just_pressed(scancodes[i])) return true;
    }
    return false;
}

bool InputManager::check_scancodes_just_released(const SDL_Scancode* scancodes, size_t count) const {
    for (size_t i = 0; i < count; ++i) {
        if (was_just_released(scancodes[i])) return true;
    }
    return false;
}

bool InputManager::is_held(InputKey key) const {
    switch (key) {
        case InputKey::UP:
            return check_scancodes_held(kUpCodes, sizeof(kUpCodes)/sizeof(kUpCodes[0])) ||
                   is_button_held(SDL_CONTROLLER_BUTTON_DPAD_UP) || (stick_y_ < -kDeadzone);
        case InputKey::DOWN:
            return check_scancodes_held(kDownCodes, sizeof(kDownCodes)/sizeof(kDownCodes[0])) ||
                   is_button_held(SDL_CONTROLLER_BUTTON_DPAD_DOWN) || (stick_y_ > kDeadzone);
        case InputKey::LEFT:
            return check_scancodes_held(kLeftCodes, sizeof(kLeftCodes)/sizeof(kLeftCodes[0])) ||
                   is_button_held(SDL_CONTROLLER_BUTTON_DPAD_LEFT) || (stick_x_ < -kDeadzone);
        case InputKey::RIGHT:
            return check_scancodes_held(kRightCodes, sizeof(kRightCodes)/sizeof(kRightCodes[0])) ||
                   is_button_held(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || (stick_x_ > kDeadzone);
        case InputKey::CONFIRM:
            return check_scancodes_held(kConfirmCodes, sizeof(kConfirmCodes)/sizeof(kConfirmCodes[0])) ||
                   is_button_held(SDL_CONTROLLER_BUTTON_A);
        case InputKey::CANCEL:
            return check_scancodes_held(kCancelCodes, sizeof(kCancelCodes)/sizeof(kCancelCodes[0])) ||
                   is_button_held(SDL_CONTROLLER_BUTTON_B);
        case InputKey::START:
            return check_scancodes_held(kStartCodes, sizeof(kStartCodes)/sizeof(kStartCodes[0])) ||
                   is_button_held(SDL_CONTROLLER_BUTTON_START);
        case InputKey::SELECT:
            return check_scancodes_held(kSelectCodes, sizeof(kSelectCodes)/sizeof(kSelectCodes[0])) ||
                   is_button_held(SDL_CONTROLLER_BUTTON_BACK);
        case InputKey::AUTO_REPEAT:
            return check_scancodes_held(kAutoRepeatCodes, sizeof(kAutoRepeatCodes)/sizeof(kAutoRepeatCodes[0])) ||
                   is_button_held(SDL_CONTROLLER_BUTTON_Y);
        default:
            return false;
    }
}

bool InputManager::was_just_pressed(InputKey key) const {
    switch (key) {
        case InputKey::UP:
            return check_scancodes_just_pressed(kUpCodes, sizeof(kUpCodes)/sizeof(kUpCodes[0])) ||
                   was_button_just_pressed(SDL_CONTROLLER_BUTTON_DPAD_UP) ||
                   ((stick_y_ < -kDeadzone) && (prev_stick_y_ >= -kDeadzone));
        case InputKey::DOWN:
            return check_scancodes_just_pressed(kDownCodes, sizeof(kDownCodes)/sizeof(kDownCodes[0])) ||
                   was_button_just_pressed(SDL_CONTROLLER_BUTTON_DPAD_DOWN) ||
                   ((stick_y_ > kDeadzone) && (prev_stick_y_ <= kDeadzone));
        case InputKey::LEFT:
            return check_scancodes_just_pressed(kLeftCodes, sizeof(kLeftCodes)/sizeof(kLeftCodes[0])) ||
                   was_button_just_pressed(SDL_CONTROLLER_BUTTON_DPAD_LEFT) ||
                   ((stick_x_ < -kDeadzone) && (prev_stick_x_ >= -kDeadzone));
        case InputKey::RIGHT:
            return check_scancodes_just_pressed(kRightCodes, sizeof(kRightCodes)/sizeof(kRightCodes[0])) ||
                   was_button_just_pressed(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) ||
                   ((stick_x_ > kDeadzone) && (prev_stick_x_ <= kDeadzone));
        case InputKey::CONFIRM:
            return check_scancodes_just_pressed(kConfirmCodes, sizeof(kConfirmCodes)/sizeof(kConfirmCodes[0])) ||
                   was_button_just_pressed(SDL_CONTROLLER_BUTTON_A);
        case InputKey::CANCEL:
            return check_scancodes_just_pressed(kCancelCodes, sizeof(kCancelCodes)/sizeof(kCancelCodes[0])) ||
                   was_button_just_pressed(SDL_CONTROLLER_BUTTON_B);
        case InputKey::START:
            return check_scancodes_just_pressed(kStartCodes, sizeof(kStartCodes)/sizeof(kStartCodes[0])) ||
                   was_button_just_pressed(SDL_CONTROLLER_BUTTON_START);
        case InputKey::SELECT:
            return check_scancodes_just_pressed(kSelectCodes, sizeof(kSelectCodes)/sizeof(kSelectCodes[0])) ||
                   was_button_just_pressed(SDL_CONTROLLER_BUTTON_BACK);
        case InputKey::AUTO_REPEAT:
            return check_scancodes_just_pressed(kAutoRepeatCodes, sizeof(kAutoRepeatCodes)/sizeof(kAutoRepeatCodes[0])) ||
                   was_button_just_pressed(SDL_CONTROLLER_BUTTON_Y);
        default:
            return false;
    }
}

bool InputManager::was_just_released(InputKey key) const {
    switch (key) {
        case InputKey::UP:
            return check_scancodes_just_released(kUpCodes, sizeof(kUpCodes)/sizeof(kUpCodes[0])) ||
                   was_button_just_released(SDL_CONTROLLER_BUTTON_DPAD_UP) ||
                   ((stick_y_ >= -kDeadzone) && (prev_stick_y_ < -kDeadzone));
        case InputKey::DOWN:
            return check_scancodes_just_released(kDownCodes, sizeof(kDownCodes)/sizeof(kDownCodes[0])) ||
                   was_button_just_released(SDL_CONTROLLER_BUTTON_DPAD_DOWN) ||
                   ((stick_y_ <= kDeadzone) && (prev_stick_y_ > kDeadzone));
        case InputKey::LEFT:
            return check_scancodes_just_released(kLeftCodes, sizeof(kLeftCodes)/sizeof(kLeftCodes[0])) ||
                   was_button_just_released(SDL_CONTROLLER_BUTTON_DPAD_LEFT) ||
                   ((stick_x_ >= -kDeadzone) && (prev_stick_x_ < -kDeadzone));
        case InputKey::RIGHT:
            return check_scancodes_just_released(kRightCodes, sizeof(kRightCodes)/sizeof(kRightCodes[0])) ||
                   was_button_just_released(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) ||
                   ((stick_x_ <= kDeadzone) && (prev_stick_x_ > kDeadzone));
        case InputKey::CONFIRM:
            return check_scancodes_just_released(kConfirmCodes, sizeof(kConfirmCodes)/sizeof(kConfirmCodes[0])) ||
                   was_button_just_released(SDL_CONTROLLER_BUTTON_A);
        case InputKey::CANCEL:
            return check_scancodes_just_released(kCancelCodes, sizeof(kCancelCodes)/sizeof(kCancelCodes[0])) ||
                   was_button_just_released(SDL_CONTROLLER_BUTTON_B);
        case InputKey::START:
            return check_scancodes_just_released(kStartCodes, sizeof(kStartCodes)/sizeof(kStartCodes[0])) ||
                   was_button_just_released(SDL_CONTROLLER_BUTTON_START);
        case InputKey::SELECT:
            return check_scancodes_just_released(kSelectCodes, sizeof(kSelectCodes)/sizeof(kSelectCodes[0])) ||
                   was_button_just_released(SDL_CONTROLLER_BUTTON_BACK);
        case InputKey::AUTO_REPEAT:
            return check_scancodes_just_released(kAutoRepeatCodes, sizeof(kAutoRepeatCodes)/sizeof(kAutoRepeatCodes[0])) ||
                   was_button_just_released(SDL_CONTROLLER_BUTTON_Y);
        default:
            return false;
    }
}

InputKey InputManager::get_just_pressed_key() const {
    if (was_just_pressed(InputKey::UP)) return InputKey::UP;
    if (was_just_pressed(InputKey::DOWN)) return InputKey::DOWN;
    if (was_just_pressed(InputKey::LEFT)) return InputKey::LEFT;
    if (was_just_pressed(InputKey::RIGHT)) return InputKey::RIGHT;
    if (was_just_pressed(InputKey::CONFIRM)) return InputKey::CONFIRM;
    if (was_just_pressed(InputKey::CANCEL)) return InputKey::CANCEL;
    if (was_just_pressed(InputKey::START)) return InputKey::START;
    if (was_just_pressed(InputKey::SELECT)) return InputKey::SELECT;
    if (was_just_pressed(InputKey::AUTO_REPEAT)) return InputKey::AUTO_REPEAT;
    return InputKey::NONE;
}

// -------------------------------------------------------------
// Direct State Injection (Automated Tests)
// -------------------------------------------------------------
void InputManager::simulate_scancode(SDL_Scancode code, bool pressed) {
    if (code >= 0 && static_cast<size_t>(code) < current_state_.size()) {
        previous_state_[code] = current_state_[code];
        current_state_[code] = pressed ? 1 : 0;
        if (pressed) active_device_ = InputDevice::KEYBOARD;
    }
}

void InputManager::simulate_controller_button(SDL_GameControllerButton btn, bool pressed) {
    if (btn >= 0 && static_cast<size_t>(btn) < current_buttons_.size()) {
        previous_buttons_[btn] = current_buttons_[btn];
        current_buttons_[btn] = pressed ? 1 : 0;
        if (pressed) active_device_ = InputDevice::GAMEPAD;
    }
}

void InputManager::simulate_stick(int16_t x, int16_t y) {
    prev_stick_x_ = stick_x_;
    prev_stick_y_ = stick_y_;
    stick_x_ = x;
    stick_y_ = y;
    if (std::abs(x) > kDeadzone || std::abs(y) > kDeadzone) {
        active_device_ = InputDevice::GAMEPAD;
    }
}

// -------------------------------------------------------------
// Contextual Button Prompt Formatters
// -------------------------------------------------------------
std::string InputManager::get_prompt_confirm(ControllerPromptStyle style) const {
    if (active_device_ == InputDevice::KEYBOARD) return "[SPACE]";
    switch (style) {
        case ControllerPromptStyle::PLAYSTATION: return "(X)";
        case ControllerPromptStyle::NINTENDO:    return "(A)";
        case ControllerPromptStyle::XBOX:
        default:                                 return "(A)";
    }
}

std::string InputManager::get_prompt_cancel(ControllerPromptStyle style) const {
    if (active_device_ == InputDevice::KEYBOARD) return "[ESC]";
    switch (style) {
        case ControllerPromptStyle::PLAYSTATION: return "(O)";
        case ControllerPromptStyle::NINTENDO:    return "(B)";
        case ControllerPromptStyle::XBOX:
        default:                                 return "(B)";
    }
}

std::string InputManager::get_prompt_menu(ControllerPromptStyle style) const {
    if (active_device_ == InputDevice::KEYBOARD) return "[M]";
    switch (style) {
        case ControllerPromptStyle::PLAYSTATION: return "(/\\)";
        case ControllerPromptStyle::NINTENDO:    return "(X)";
        case ControllerPromptStyle::XBOX:
        default:                                 return "(Y)";
    }
}

std::string InputManager::get_prompt_dash(ControllerPromptStyle style) const {
    if (active_device_ == InputDevice::KEYBOARD) return "[SHIFT]";
    switch (style) {
        case ControllerPromptStyle::PLAYSTATION: return "(O)";
        case ControllerPromptStyle::NINTENDO:    return "(B)";
        case ControllerPromptStyle::XBOX:
        default:                                 return "(B)";
    }
}

std::string InputManager::get_prompt_triage(ControllerPromptStyle style) const {
    if (active_device_ == InputDevice::KEYBOARD) return "[H]";
    switch (style) {
        case ControllerPromptStyle::PLAYSTATION: return "([])";
        case ControllerPromptStyle::NINTENDO:    return "(Y)";
        case ControllerPromptStyle::XBOX:
        default:                                 return "(X)";
    }
}

std::string InputManager::get_prompt_turbo(ControllerPromptStyle style) const {
    if (active_device_ == InputDevice::KEYBOARD) return "[TAB]";
    switch (style) {
        case ControllerPromptStyle::PLAYSTATION: return "[R1]";
        case ControllerPromptStyle::NINTENDO:    return "[R]";
        case ControllerPromptStyle::XBOX:
        default:                                 return "[RB]";
    }
}

std::string InputManager::get_prompt_minimap(ControllerPromptStyle style) const {
    if (active_device_ == InputDevice::KEYBOARD) return "[N]";
    switch (style) {
        case ControllerPromptStyle::PLAYSTATION: return "[SHARE]";
        case ControllerPromptStyle::NINTENDO:    return "[-]";
        case ControllerPromptStyle::XBOX:
        default:                                 return "[BACK]";
    }
}

} // namespace ff1
