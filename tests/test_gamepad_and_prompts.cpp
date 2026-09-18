#include <cassert>
#include <iostream>
#include <vector>
#include <cstdio>
#include "engine/input_manager.hpp"
#include "engine/qol_settings.hpp"
#include "core/menu_engine.hpp"
#include "engine/menu_renderer.hpp"
#include "data/data_loader.hpp"
#include "data/map_loader.hpp"
#include "core/map_engine.hpp"
#include "engine/audio_engine.hpp"
#include "engine/rng.hpp"
#include "ui/pixel_surface.hpp"

using namespace ff1;

void test_device_auto_detection() {
    std::cout << "[TEST] Running test_device_auto_detection..." << std::endl;
    InputManager input;

    // Defaults to KEYBOARD
    assert(input.get_active_device() == InputDevice::KEYBOARD);

    // Controller button switches device to GAMEPAD
    input.simulate_controller_button(SDL_CONTROLLER_BUTTON_A, true);
    assert(input.get_active_device() == InputDevice::GAMEPAD);

    // Keyboard key switches device to KEYBOARD
    input.simulate_scancode(SDL_SCANCODE_SPACE, true);
    assert(input.get_active_device() == InputDevice::KEYBOARD);

    // Analog stick deflection beyond deadzone switches to GAMEPAD
    input.simulate_stick(12000, 0);
    assert(input.get_active_device() == InputDevice::GAMEPAD);

    // Analog stick deflection within deadzone does not switch
    input.set_active_device(InputDevice::KEYBOARD);
    input.simulate_stick(5000, -3000);
    assert(input.get_active_device() == InputDevice::KEYBOARD);

    std::cout << "  -> test_device_auto_detection passed!" << std::endl;
}

void test_controller_and_stick_mapping() {
    std::cout << "[TEST] Running test_controller_and_stick_mapping..." << std::endl;
    InputManager input;

    // Test Button A -> CONFIRM
    input.simulate_controller_button(SDL_CONTROLLER_BUTTON_A, true);
    assert(input.is_held(InputKey::CONFIRM));
    assert(input.was_just_pressed(InputKey::CONFIRM));
    assert(input.get_just_pressed_key() == InputKey::CONFIRM);

    // Test Button B -> CANCEL
    input.reset();
    input.simulate_controller_button(SDL_CONTROLLER_BUTTON_B, true);
    assert(input.is_held(InputKey::CANCEL));
    assert(input.was_just_pressed(InputKey::CANCEL));

    // Test Button START -> START
    input.reset();
    input.simulate_controller_button(SDL_CONTROLLER_BUTTON_START, true);
    assert(input.is_held(InputKey::START));
    assert(input.was_just_pressed(InputKey::START));

    // Test Button BACK -> SELECT
    input.reset();
    input.simulate_controller_button(SDL_CONTROLLER_BUTTON_BACK, true);
    assert(input.is_held(InputKey::SELECT));
    assert(input.was_just_pressed(InputKey::SELECT));

    // Test Button Y -> AUTO_REPEAT
    input.reset();
    input.simulate_controller_button(SDL_CONTROLLER_BUTTON_Y, true);
    assert(input.is_held(InputKey::AUTO_REPEAT));
    assert(input.was_just_pressed(InputKey::AUTO_REPEAT));

    // Test D-Pad Up / Down / Left / Right
    input.reset();
    input.simulate_controller_button(SDL_CONTROLLER_BUTTON_DPAD_UP, true);
    assert(input.is_held(InputKey::UP));
    assert(input.was_just_pressed(InputKey::UP));

    input.reset();
    input.simulate_controller_button(SDL_CONTROLLER_BUTTON_DPAD_DOWN, true);
    assert(input.is_held(InputKey::DOWN));
    assert(input.was_just_pressed(InputKey::DOWN));

    input.reset();
    input.simulate_controller_button(SDL_CONTROLLER_BUTTON_DPAD_LEFT, true);
    assert(input.is_held(InputKey::LEFT));
    assert(input.was_just_pressed(InputKey::LEFT));

    input.reset();
    input.simulate_controller_button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT, true);
    assert(input.is_held(InputKey::RIGHT));
    assert(input.was_just_pressed(InputKey::RIGHT));

    // Test Analog Stick Deflection
    // Deadzone is 8000
    input.reset();
    input.simulate_stick(0, -9000); // UP
    assert(input.is_held(InputKey::UP));
    assert(input.was_just_pressed(InputKey::UP));

    input.reset();
    input.simulate_stick(0, 9000); // DOWN
    assert(input.is_held(InputKey::DOWN));
    assert(input.was_just_pressed(InputKey::DOWN));

    input.reset();
    input.simulate_stick(-10000, 0); // LEFT
    assert(input.is_held(InputKey::LEFT));
    assert(input.was_just_pressed(InputKey::LEFT));

    input.reset();
    input.simulate_stick(10000, 0); // RIGHT
    assert(input.is_held(InputKey::RIGHT));
    assert(input.was_just_pressed(InputKey::RIGHT));

    // Deadzone rejection
    input.reset();
    input.simulate_stick(5000, -7500);
    assert(!input.is_held(InputKey::UP));
    assert(!input.is_held(InputKey::RIGHT));

    std::cout << "  -> test_controller_and_stick_mapping passed!" << std::endl;
}

void test_prompt_formatting() {
    std::cout << "[TEST] Running test_prompt_formatting..." << std::endl;
    InputManager input;

    // Keyboard mode
    input.set_active_device(InputDevice::KEYBOARD);
    assert(input.get_prompt_confirm() == "[SPACE]");
    assert(input.get_prompt_cancel() == "[ESC]");
    assert(input.get_prompt_menu() == "[M]");
    assert(input.get_prompt_dash() == "[SHIFT]");
    assert(input.get_prompt_triage() == "[H]");
    assert(input.get_prompt_turbo() == "[TAB]");
    assert(input.get_prompt_minimap() == "[N]");

    // Gamepad - Xbox Style
    input.set_active_device(InputDevice::GAMEPAD);
    assert(input.get_prompt_confirm(ControllerPromptStyle::XBOX) == "(A)");
    assert(input.get_prompt_cancel(ControllerPromptStyle::XBOX) == "(B)");
    assert(input.get_prompt_menu(ControllerPromptStyle::XBOX) == "(Y)");
    assert(input.get_prompt_dash(ControllerPromptStyle::XBOX) == "(B)");
    assert(input.get_prompt_triage(ControllerPromptStyle::XBOX) == "(X)");
    assert(input.get_prompt_turbo(ControllerPromptStyle::XBOX) == "[RB]");
    assert(input.get_prompt_minimap(ControllerPromptStyle::XBOX) == "[BACK]");

    // Gamepad - PlayStation Style
    assert(input.get_prompt_confirm(ControllerPromptStyle::PLAYSTATION) == "(X)");
    assert(input.get_prompt_cancel(ControllerPromptStyle::PLAYSTATION) == "(O)");
    assert(input.get_prompt_menu(ControllerPromptStyle::PLAYSTATION) == "(/\\)");
    assert(input.get_prompt_dash(ControllerPromptStyle::PLAYSTATION) == "(O)");
    assert(input.get_prompt_triage(ControllerPromptStyle::PLAYSTATION) == "([])");
    assert(input.get_prompt_turbo(ControllerPromptStyle::PLAYSTATION) == "[R1]");
    assert(input.get_prompt_minimap(ControllerPromptStyle::PLAYSTATION) == "[SHARE]");

    // Gamepad - Nintendo Style
    assert(input.get_prompt_confirm(ControllerPromptStyle::NINTENDO) == "(A)");
    assert(input.get_prompt_cancel(ControllerPromptStyle::NINTENDO) == "(B)");
    assert(input.get_prompt_menu(ControllerPromptStyle::NINTENDO) == "(X)");
    assert(input.get_prompt_dash(ControllerPromptStyle::NINTENDO) == "(B)");
    assert(input.get_prompt_triage(ControllerPromptStyle::NINTENDO) == "(Y)");
    assert(input.get_prompt_turbo(ControllerPromptStyle::NINTENDO) == "[R]");
    assert(input.get_prompt_minimap(ControllerPromptStyle::NINTENDO) == "[-]");

    std::cout << "  -> test_prompt_formatting passed!" << std::endl;
}

void test_config_menu_integration_and_persistence() {
    std::cout << "[TEST] Running test_config_menu_integration_and_persistence..." << std::endl;
    DataLoader loader;
    bool ok = loader.load_all();
    (void)ok;
    MapLoader map_loader;
    RNG rng;
    MapEngine map_eng(loader, map_loader, rng);
    AudioEngine audio;
    std::string msg;

    QoLSettings qol;
    MenuEngine menu(loader);
    GameSaveData dummy_save{};
    menu.set_qol_settings(&qol);

    // Open Config Menu from Main Menu
    menu.open_main_menu();
    for (int i = 0; i < 5; ++i) {
        menu.handle_input(InputKey::DOWN, dummy_save, map_eng, audio, msg);
    }
    assert(menu.get_main_cursor() == 5);
    menu.handle_input(InputKey::CONFIRM, dummy_save, map_eng, audio, msg);
    assert(menu.get_state() == MenuState::CONFIG_MENU);

    // Switch to QOL_UI tab (tab index 3: DISPLAY=0, AUDIO=1, GAMEPLAY=2, QOL_UI=3)
    menu.handle_input(InputKey::SELECT, dummy_save, map_eng, audio, msg); // -> AUDIO
    menu.handle_input(InputKey::SELECT, dummy_save, map_eng, audio, msg); // -> GAMEPLAY
    menu.handle_input(InputKey::SELECT, dummy_save, map_eng, audio, msg); // -> QOL_UI
    assert(menu.get_config_tab() == ConfigTab::QOL_UI);

    // Navigate down to item index 8 (Button Prompts)
    for (int i = 0; i < 8; ++i) {
        menu.handle_input(InputKey::DOWN, dummy_save, map_eng, audio, msg);
    }
    assert(menu.get_config_cursor() == 8);

    // Initial style is XBOX
    assert(qol.controller_prompt_style == ControllerPromptStyle::XBOX);

    // Cycle right -> PLAYSTATION
    menu.handle_input(InputKey::RIGHT, dummy_save, map_eng, audio, msg);
    assert(qol.controller_prompt_style == ControllerPromptStyle::PLAYSTATION);

    // Cycle right -> NINTENDO
    menu.handle_input(InputKey::RIGHT, dummy_save, map_eng, audio, msg);
    assert(qol.controller_prompt_style == ControllerPromptStyle::NINTENDO);

    // Cycle right -> XBOX
    menu.handle_input(InputKey::RIGHT, dummy_save, map_eng, audio, msg);
    assert(qol.controller_prompt_style == ControllerPromptStyle::XBOX);

    // Cycle left -> NINTENDO
    menu.handle_input(InputKey::LEFT, dummy_save, map_eng, audio, msg);
    assert(qol.controller_prompt_style == ControllerPromptStyle::NINTENDO);

    // Persistence test
    const char* test_file = "test_gamepad_config.dat";
    assert(qol.save_to_file(test_file));

    QoLSettings loaded_qol;
    assert(loaded_qol.load_from_file(test_file));
    assert(loaded_qol.controller_prompt_style == ControllerPromptStyle::NINTENDO);
    std::remove(test_file);

    // Surface render test
    std::vector<uint32_t> buf(256 * 240, 0);
    PixelSurface surface(buf.data(), buf.size(), 256, 240);
    InputManager input;
    input.set_active_device(InputDevice::GAMEPAD);

    // Render with gamepad active
    MenuRenderer::draw_config_menu(surface, menu, &qol, &input);
    // Ensure screen was rendered to (non-zero buffer)
    bool has_pixels = false;
    for (uint32_t p : buf) {
        if (p != 0) {
            has_pixels = true;
            break;
        }
    }
    assert(has_pixels);

    std::cout << "  -> test_config_menu_integration_and_persistence passed!" << std::endl;
}

int main() {
    std::cout << "=== Running Gamepad and Contextual Prompts Test Suite ===" << std::endl;
    test_device_auto_detection();
    test_controller_and_stick_mapping();
    test_prompt_formatting();
    test_config_menu_integration_and_persistence();
    std::cout << "=== All Gamepad and Contextual Prompt tests PASSED successfully! ===" << std::endl;
    return 0;
}
