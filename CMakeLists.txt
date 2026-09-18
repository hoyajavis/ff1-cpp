cmake_minimum_required(VERSION 3.20)
project(ff1_cpp CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_definitions(SDL_MAIN_HANDLED)

# Options
option(FF1_ENABLE_TESTS "Build verification unit tests" ON)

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
    
    # Core Gameplay Engines & Application Shell
    src/core/game_app.hpp
    src/core/game_app.cpp
    src/core/combat_formulas.hpp
    src/core/combat_formulas.cpp
    src/core/battle_ai.hpp
    src/core/battle_ai.cpp
    src/core/battle_turn_queue.hpp
    src/core/battle_turn_queue.cpp
    src/core/battle_engine.hpp
    src/core/battle_engine.cpp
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

if(MSVC)
    target_compile_options(ff1_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(ff1_core PRIVATE -Wall -Wextra -Wpedantic)
    if(OpenMP_CXX_FOUND)
        target_compile_options(ff1_core PRIVATE -fopenmp)
    endif()
endif()

# Main executable
set(FF1_EXTRA_SOURCES "")
if(WIN32)
    set(FF1_EXTRA_SOURCES resources/ff1.rc)
endif()

add_executable(ff1_cpp src/main.cpp ${FF1_EXTRA_SOURCES})
target_link_libraries(ff1_cpp PRIVATE ff1_core SDL2::SDL2-static)
if(MSVC)
    target_compile_options(ff1_cpp PRIVATE /W4 /permissive-)
else()
    target_compile_options(ff1_cpp PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Unit tests executable
if(FF1_ENABLE_TESTS)
    enable_testing()
    add_executable(test_loader tests/test_loader.cpp)
    target_link_libraries(test_loader PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_loader PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_loader PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_loader COMMAND test_loader)

    add_executable(test_qol_phase1 tests/test_qol_phase1.cpp)
    target_link_libraries(test_qol_phase1 PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_qol_phase1 PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_qol_phase1 PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_qol_phase1 COMMAND test_qol_phase1)

    add_executable(test_qol_phase2 tests/test_qol_phase2.cpp)
    target_link_libraries(test_qol_phase2 PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_qol_phase2 PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_qol_phase2 PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_qol_phase2 COMMAND test_qol_phase2)

    add_executable(test_qol_phase3 tests/test_qol_phase3.cpp)
    target_link_libraries(test_qol_phase3 PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_qol_phase3 PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_qol_phase3 PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_qol_phase3 COMMAND test_qol_phase3)

    add_executable(test_qol_phase4 tests/test_qol_phase4.cpp)
    target_link_libraries(test_qol_phase4 PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_qol_phase4 PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_qol_phase4 PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_qol_phase4 COMMAND test_qol_phase4)

    add_executable(test_qol_phase5 tests/test_qol_phase5.cpp)
    target_link_libraries(test_qol_phase5 PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_qol_phase5 PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_qol_phase5 PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_qol_phase5 COMMAND test_qol_phase5)

    add_executable(test_qol_ux tests/test_qol_ux.cpp)
    target_link_libraries(test_qol_ux PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_qol_ux PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_qol_ux PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_qol_ux COMMAND test_qol_ux)

    add_executable(test_gameplay_fixes tests/test_gameplay_fixes.cpp)
    target_link_libraries(test_gameplay_fixes PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_gameplay_fixes PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_gameplay_fixes PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_gameplay_fixes COMMAND test_gameplay_fixes)

    add_executable(test_epic1_foundation tests/test_epic1_foundation.cpp)
    target_link_libraries(test_epic1_foundation PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_epic1_foundation PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_epic1_foundation PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_epic1_foundation COMMAND test_epic1_foundation)

    add_executable(test_sprint2_combat_core tests/test_sprint2_combat_core.cpp)
    target_link_libraries(test_sprint2_combat_core PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_sprint2_combat_core PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_sprint2_combat_core PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_sprint2_combat_core COMMAND test_sprint2_combat_core)

    add_executable(test_sprint3_battle_ui tests/test_sprint3_battle_ui.cpp)
    target_link_libraries(test_sprint3_battle_ui PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_sprint3_battle_ui PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_sprint3_battle_ui PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_sprint3_battle_ui COMMAND test_sprint3_battle_ui)

    add_executable(test_sprint4_magic_systems tests/test_sprint4_magic_systems.cpp)
    target_link_libraries(test_sprint4_magic_systems PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_sprint4_magic_systems PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_sprint4_magic_systems PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_sprint4_magic_systems COMMAND test_sprint4_magic_systems)

    add_executable(test_sprint5_inventory_eco tests/test_sprint5_inventory_eco.cpp)
    target_link_libraries(test_sprint5_inventory_eco PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_sprint5_inventory_eco PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_sprint5_inventory_eco PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_sprint5_inventory_eco COMMAND test_sprint5_inventory_eco)

    add_executable(test_sprint6_world_qol tests/test_sprint6_world_qol.cpp)
    target_link_libraries(test_sprint6_world_qol PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_sprint6_world_qol PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_sprint6_world_qol PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_sprint6_world_qol COMMAND test_sprint6_world_qol)

    add_executable(test_sprint7_polish_release tests/test_sprint7_polish_release.cpp)
    target_link_libraries(test_sprint7_polish_release PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_sprint7_polish_release PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_sprint7_polish_release PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_sprint7_polish_release COMMAND test_sprint7_polish_release)

    add_executable(test_audio_engine tests/test_audio_engine.cpp)
    target_link_libraries(test_audio_engine PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_audio_engine PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_audio_engine PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_audio_engine COMMAND test_audio_engine)

    add_executable(test_crt_pipeline tests/test_crt_pipeline.cpp)
    target_link_libraries(test_crt_pipeline PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_crt_pipeline PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_crt_pipeline PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_crt_pipeline COMMAND test_crt_pipeline)

    add_executable(test_sfx_disassembly_parity tests/test_sfx_disassembly_parity.cpp)
    target_link_libraries(test_sfx_disassembly_parity PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_sfx_disassembly_parity PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_sfx_disassembly_parity PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_sfx_disassembly_parity COMMAND test_sfx_disassembly_parity)

    add_executable(test_phase1_spells_and_items tests/test_phase1_spells_and_items.cpp)
    target_link_libraries(test_phase1_spells_and_items PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_phase1_spells_and_items PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_phase1_spells_and_items PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_phase1_spells_and_items COMMAND test_phase1_spells_and_items)

    add_executable(test_phase2_npc_simulation tests/test_phase2_npc_simulation.cpp)
    target_link_libraries(test_phase2_npc_simulation PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_phase2_npc_simulation PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_phase2_npc_simulation PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_phase2_npc_simulation COMMAND test_phase2_npc_simulation)

    add_executable(test_phase3_shop_and_magic tests/test_phase3_shop_and_magic.cpp)
    target_link_libraries(test_phase3_shop_and_magic PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_phase3_shop_and_magic PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_phase3_shop_and_magic PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_phase3_shop_and_magic COMMAND test_phase3_shop_and_magic)

    add_executable(test_phase4_bestiary tests/test_phase4_bestiary.cpp)
    target_link_libraries(test_phase4_bestiary PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_phase4_bestiary PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_phase4_bestiary PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_phase4_bestiary COMMAND test_phase4_bestiary)

    add_executable(test_phase5_transitions_and_audio tests/test_phase5_transitions_and_audio.cpp)
    target_link_libraries(test_phase5_transitions_and_audio PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_phase5_transitions_and_audio PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_phase5_transitions_and_audio PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_phase5_transitions_and_audio COMMAND test_phase5_transitions_and_audio)

    add_executable(test_battle_ui_overhaul tests/test_battle_ui_overhaul.cpp)
    target_link_libraries(test_battle_ui_overhaul PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_battle_ui_overhaul PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_battle_ui_overhaul PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_battle_ui_overhaul COMMAND test_battle_ui_overhaul)

    add_executable(test_menu_navigation tests/test_menu_navigation.cpp)
    target_link_libraries(test_menu_navigation PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_menu_navigation PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_menu_navigation PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_menu_navigation COMMAND test_menu_navigation)

    add_executable(test_shop_bulk_and_clinic tests/test_shop_bulk_and_clinic.cpp)
    target_link_libraries(test_shop_bulk_and_clinic PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_shop_bulk_and_clinic PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_shop_bulk_and_clinic PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_shop_bulk_and_clinic COMMAND test_shop_bulk_and_clinic)

    add_executable(test_spell_inventory tests/test_spell_inventory.cpp)
    target_link_libraries(test_spell_inventory PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_spell_inventory PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_spell_inventory PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_spell_inventory COMMAND test_spell_inventory)

    add_executable(test_subsystem_integration tests/test_subsystem_integration.cpp)
    target_link_libraries(test_subsystem_integration PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_subsystem_integration PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_subsystem_integration PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_subsystem_integration COMMAND test_subsystem_integration)

    add_executable(test_gamepad_and_prompts tests/test_gamepad_and_prompts.cpp)
    target_link_libraries(test_gamepad_and_prompts PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_gamepad_and_prompts PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_gamepad_and_prompts PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_gamepad_and_prompts COMMAND test_gamepad_and_prompts)

    add_executable(test_full_game_progression tests/test_full_game_progression.cpp)
    target_link_libraries(test_full_game_progression PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_full_game_progression PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_full_game_progression PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_full_game_progression COMMAND test_full_game_progression)

    add_executable(test_standalone_distribution tests/test_standalone_distribution.cpp)
    target_link_libraries(test_standalone_distribution PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_standalone_distribution PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_standalone_distribution PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_standalone_distribution COMMAND test_standalone_distribution)

    add_executable(test_magic_shop_ui tests/test_magic_shop_ui.cpp)
    target_link_libraries(test_magic_shop_ui PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_magic_shop_ui PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_magic_shop_ui PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_magic_shop_ui COMMAND test_magic_shop_ui)

    add_executable(test_party_menu_redesign tests/test_party_menu_redesign.cpp)
    target_link_libraries(test_party_menu_redesign PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_party_menu_redesign PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_party_menu_redesign PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_party_menu_redesign COMMAND test_party_menu_redesign)

    add_executable(test_quicksave_system tests/test_quicksave_system.cpp)
    target_link_libraries(test_quicksave_system PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_quicksave_system PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_quicksave_system PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_quicksave_system COMMAND test_quicksave_system)

    add_executable(test_world_map_cartography tests/test_world_map_cartography.cpp)
    target_link_libraries(test_world_map_cartography PRIVATE ff1_core SDL2::SDL2-static)
    if(MSVC)
        target_compile_options(test_world_map_cartography PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_world_map_cartography PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME test_world_map_cartography COMMAND test_world_map_cartography)
endif()
