cmake_minimum_required(VERSION 3.20)
project(ff1_cpp CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_definitions(SDL_MAIN_HANDLED)

# Options
option(FF1_ENABLE_TESTS "Build verification unit tests" ON)
option(FF1_ENABLE_ASAN "Enable AddressSanitizer (and UBSan on GCC/Clang)" OFF)

if(MSVC AND FF1_ENABLE_ASAN)
    string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    string(REPLACE "/RTC1" "" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
endif()

function(ff1_configure_target target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /permissive- /utf-8)
        if(FF1_ENABLE_ASAN)
            target_compile_options(${target_name} PRIVATE /fsanitize=address /Z7)
            target_link_options(${target_name} PRIVATE /INCREMENTAL:NO)
        endif()
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
        if(FF1_ENABLE_ASAN)
            target_compile_options(${target_name} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer -g)
            target_link_options(${target_name} PRIVATE -fsanitize=address,undefined)
        endif()
    endif()
endfunction()

# Include FetchContent for SDL2
include(FetchContent)
FetchContent_Declare(
    SDL2
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG        release-2.30.1
    GIT_SHALLOW    TRUE
)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(SDL2)

# Source files for core data & game engine library
set(FF1_CORE_SOURCES
    # Data layer
    src/data/nes_constants.hpp
    src/data/input_types.hpp
    src/data/game_types.hpp
    src/data/game_data_utils.hpp
    src/data/game_data_utils.cpp
    src/data/asset_resolver.hpp
    src/data/asset_resolver.cpp
    src/data/data_loader.hpp
    src/data/data_loader.cpp
    src/data/map_loader.hpp
    src/data/map_loader.cpp
    src/data/map_types.hpp
    src/data/text_decoder.hpp
    src/data/text_decoder.cpp
    
    # State management
    src/state/save_system.hpp
    src/state/save_system.cpp
    
    # Engine & Platform
    src/engine/qol_settings.hpp
    src/engine/qol_settings.cpp
    src/engine/rng.hpp
    src/engine/rng.cpp
    src/engine/input_manager.hpp
    src/engine/input_manager.cpp
    src/engine/frame_timer.hpp
    src/engine/frame_timer.cpp
    src/engine/renderer.hpp
    src/engine/renderer.cpp
    src/engine/transition_engine.hpp
    src/engine/transition_engine.cpp
    src/engine/ui_renderer.hpp
    src/engine/ui_renderer.cpp
    src/engine/map_renderer.hpp
    src/engine/map_renderer.cpp
    src/engine/battle_renderer.hpp
    src/engine/battle_renderer.cpp
    src/engine/battle_billboards.hpp
    src/engine/battle_billboards.cpp
    src/engine/battle_fx.hpp
    src/engine/battle_fx.cpp
    src/engine/menu_renderer.hpp
    src/engine/menu_renderer.cpp
    src/engine/menu_world_renderer.cpp
    src/engine/menu_shop_renderer.cpp
    src/engine/config_renderer.cpp
    src/engine/intro_renderer.hpp
    src/engine/intro_renderer.cpp
    src/engine/cutscene_renderer.hpp
    src/engine/cutscene_renderer.cpp
    src/engine/system.hpp
    src/engine/system.cpp
    src/engine/automap.hpp
    src/engine/crt_pipeline.hpp
    src/engine/crt_pipeline.cpp
    src/engine/audio_synth.hpp
    src/engine/audio_synth.cpp
    src/engine/audio_engine.hpp
    src/engine/audio_engine.cpp
    src/engine/mod_loader.hpp
    src/engine/mod_loader.cpp
    src/engine/chr_decoder.hpp
    src/engine/chr_decoder.cpp
    
    # UI
    src/ui/pixel_surface.hpp
    src/ui/window_box.hpp
    src/ui/window_box.cpp
    src/ui/font.hpp
    src/ui/font.cpp
    src/ui/hud_widgets.hpp
    src/ui/hud_widgets.cpp
    src/ui/rom_launcher.hpp
    src/ui/rom_launcher.cpp
    
    # Core Gameplay Engines & Application Shell
    src/core/game_app.hpp
    src/core/game_app.cpp
    src/core/combat_formulas.hpp
    src/core/combat_formulas.cpp
    src/core/battle_ai.hpp
    src/core/battle_ai.cpp
    src/core/battle_turn_queue.hpp
    src/core/battle_turn_queue.cpp
    src/core/battle_types.hpp
    src/core/battle_engine.hpp
    src/core/battle_engine.cpp
    src/core/battle_formation.cpp
    src/core/battle_menu.cpp
    src/core/battle_actions.cpp
    src/core/battle_magic.cpp
    src/core/map_engine.hpp
    src/core/map_engine.cpp
    src/core/dialogue_engine.hpp
    src/core/dialogue_engine.cpp
    src/core/teleport_resolver.hpp
    src/core/teleport_resolver.cpp
    src/core/quest_engine.hpp
    src/core/quest_engine.cpp
    src/core/equipment_manager.hpp
    src/core/equipment_manager.cpp
    src/core/camping_system.hpp
    src/core/camping_system.cpp
    src/core/triage_helper.hpp
    src/core/shop_engine.hpp
    src/core/shop_engine.cpp
    src/core/shop_transactions.cpp
    src/core/spell_inventory.hpp
    src/core/spell_inventory.cpp
    src/core/menu_engine.hpp
    src/core/menu_engine.cpp
    src/core/intro_engine.hpp
    src/core/intro_engine.cpp
    src/core/cutscene_engine.hpp
    src/core/cutscene_engine.cpp
    src/core/minigame_engine.hpp
    src/core/minigame_engine.cpp
)

find_package(OpenMP)

# Core engine static library
add_library(ff1_core STATIC ${FF1_CORE_SOURCES})
target_include_directories(ff1_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(ff1_core PUBLIC SDL2::SDL2-static)
if(OpenMP_CXX_FOUND)
    target_link_libraries(ff1_core PUBLIC OpenMP::OpenMP_CXX)
endif()
if(WIN32)
    target_link_libraries(ff1_core PUBLIC comdlg32)
endif()

ff1_configure_target(ff1_core)

# Main executable
set(FF1_EXTRA_SOURCES "")
if(WIN32)
    set(FF1_EXTRA_SOURCES resources/ff1.rc)
endif()

add_executable(ff1_cpp src/main.cpp ${FF1_EXTRA_SOURCES})
target_link_libraries(ff1_cpp PRIVATE ff1_core)
ff1_configure_target(ff1_cpp)
if(MSVC)
    target_link_options(ff1_cpp PRIVATE /MANIFEST:NO)
endif()

# Unit tests executable
if(FF1_ENABLE_TESTS)
    enable_testing()

    function(ff1_add_test test_name)
        set(test_run_dir "${CMAKE_CURRENT_BINARY_DIR}/test_runs/${test_name}")
        file(MAKE_DIRECTORY "${test_run_dir}")
        add_executable(${test_name} "tests/${test_name}.cpp")
        target_link_libraries(${test_name} PRIVATE ff1_core)
        ff1_configure_target(${test_name})
        add_test(
            NAME ${test_name}
            COMMAND $<TARGET_FILE:${test_name}>
            WORKING_DIRECTORY "${test_run_dir}"
        )
        set_tests_properties(${test_name} PROPERTIES
            TIMEOUT 30
            ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy"
        )
    endfunction()

    ff1_add_test(test_loader)
    ff1_add_test(test_qol_phase1)
    ff1_add_test(test_qol_phase2)
    ff1_add_test(test_qol_phase3)
    ff1_add_test(test_qol_phase4)
    ff1_add_test(test_qol_phase5)
    ff1_add_test(test_qol_ux)
    ff1_add_test(test_gameplay_fixes)
    ff1_add_test(test_epic1_foundation)
    ff1_add_test(test_sprint2_combat_core)
    ff1_add_test(test_sprint3_battle_ui)
    ff1_add_test(test_sprint4_magic_systems)
    ff1_add_test(test_sprint5_inventory_eco)
    ff1_add_test(test_sprint6_world_qol)
    ff1_add_test(test_sprint7_polish_release)
    ff1_add_test(test_audio_engine)
    ff1_add_test(test_crt_pipeline)
    ff1_add_test(test_sfx_disassembly_parity)
    ff1_add_test(test_phase1_spells_and_items)
    ff1_add_test(test_phase2_npc_simulation)
    ff1_add_test(test_phase3_shop_and_magic)
    ff1_add_test(test_phase4_bestiary)
    ff1_add_test(test_phase5_transitions_and_audio)
    ff1_add_test(test_battle_ui_overhaul)
    ff1_add_test(test_menu_navigation)
    ff1_add_test(test_shop_bulk_and_clinic)
    ff1_add_test(test_spell_inventory)
    ff1_add_test(test_subsystem_integration)
    ff1_add_test(test_gamepad_and_prompts)
    ff1_add_test(test_full_game_progression)
    ff1_add_test(test_standalone_distribution)
    ff1_add_test(test_magic_shop_ui)
    ff1_add_test(test_party_menu_redesign)
    ff1_add_test(test_quicksave_system)
    ff1_add_test(test_world_map_cartography)
    ff1_add_test(test_phase1_safety_and_persistence)
    ff1_add_test(test_phase2_gameplay_integrity)
    ff1_add_test(test_phase3_architecture_and_hygiene)

    set_tests_properties(
        test_crt_pipeline
        test_magic_shop_ui
        test_sfx_disassembly_parity
        test_spell_inventory
        test_standalone_distribution
        PROPERTIES LABELS "rom_free"
    )
endif()
