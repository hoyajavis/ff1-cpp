#include "game_app.hpp"
#include "ui/window_box.hpp"
#include "ui/font.hpp"
#include "triage_helper.hpp"
#include <iostream>
#include <array>
#include <filesystem>

namespace ff1 {

GameApp::GameApp()
    : sys_(480, 270, 3),
      renderer_(480, 270),
      map_engine_(loader_, map_loader_, rng_),
      battle_engine_(loader_, rng_, true),
      menu_engine_(loader_) {}

bool GameApp::init(const std::string& base_data_path, const std::string& mod_path) {
    // 1. Data & Mod Loaders
    loader_ = DataLoader(base_data_path);
    if (!loader_.load_all()) {
        std::cerr << "Notice: Binary files loaded with standard fallback defaults." << std::endl;
    }

    map_loader_ = MapLoader(base_data_path);
    map_loader_.load_all_maps(&loader_);

    mod_loader_ = ModLoader(mod_path);
    mod_loader_.scan_mod_directory();

    // 2. Load Configuration & Settings
    bool config_loaded = qol_settings_.load_from_file("ff1_config.dat");
    if (!config_loaded || !qol_settings_.startup_wizard_completed) {
        intro_engine_.start_startup_wizard();
    }

    // 3. Audio & Subsystems
    audio_.init();
    audio_.load_score_data(loader_.get_score_data());
    sync_live_settings();
    minigame_.close_game();

    // 3. System (Window / Renderer)
    if (!sys_.init("Final Fantasy I - NES C++ Port")) {
        return false;
    }

    // 4. Game State & Party Initialization
    std::array<ClassType, 4> default_classes = {
        ClassType::WARRIOR,
        ClassType::THIEF,
        ClassType::WHITE_MAGE,
        ClassType::BLACK_MAGE
    };
    std::array<std::string, 4> default_names = {"WAR1", "THI2", "WHT3", "BLK4"};
    game_save_ = IntroEngine::create_new_game_party(default_classes, default_names);
    game_save_.key_items_and_flags[static_cast<size_t>(KeyItem::MYSTIC_KEY)] = 1;

    has_save_ = save_system_.load_game("ff1_save.sav", game_save_);

    battle_engine_.set_qol_settings(&qol_settings_);
    map_engine_.set_qol_settings(&qol_settings_);
    menu_engine_.set_qol_settings(&qol_settings_);
    intro_engine_.set_qol_settings(&qol_settings_);

    map_engine_.load_map(0, MapType::OVERWORLD);
    audio_.play_music(MusicTrack::PRELUDE);

    dialogue_msg_ = "WASD: move, SPACE: act, F9: battle, C: cutscene, P: puzzle, M: menu, T: title";
    dialogue_msg_timer_ = 360; // 6 seconds for startup help text
    in_battle_ = false;
    running_ = true;

    return true;
}

SceneState GameApp::get_current_scene() const {
    if (intro_engine_.get_state() != IntroState::COMPLETE) {
        return SceneState::INTRO;
    }
    if (minigame_.is_active()) {
        return SceneState::PUZZLE;
    }
    if (cutscene_.is_playing()) {
        return SceneState::CUTSCENE;
    }
    if (in_battle_) {
        return SceneState::BATTLE;
    }
    if (menu_engine_.get_state() == MenuState::SHOP) {
        return SceneState::SHOP;
    }
    if (menu_engine_.get_state() != MenuState::CLOSED) {
        return SceneState::MENU;
    }
    return SceneState::FIELD;
}

void GameApp::run() {
    while (running_) {
        step_frame();
    }
}

void GameApp::step_frame() {
    timer_.begin_frame();
    process_input();
    update(timer_.get_delta_time());
    render();
    sys_.update_texture(renderer_.get_buffer(), qol_settings_.crt_preset, qol_settings_.crt_params);
    sys_.render_present();
    timer_.sleep_until_next_frame();
}

void GameApp::process_input() {
    running_ = sys_.poll_events(&input_);
    input_.update();

    if (input_.was_just_pressed(SDL_SCANCODE_ESCAPE)) {
        if (get_current_scene() == SceneState::FIELD && !map_engine_.is_dialogue_active()) {
            running_ = false;
            return;
        }
    }

    if (intro_engine_.get_state() != IntroState::COMPLETE) {
        handle_intro_input();
    } else {
        handle_global_hotkeys();

        if (minigame_.is_active()) {
            handle_puzzle_input();
        } else if (cutscene_.is_playing()) {
            // Cutscene handles its own progress through timer updates
        } else if (in_battle_) {
            handle_battle_input();
        } else if (menu_engine_.get_state() != MenuState::CLOSED) {
            handle_menu_input();
        } else {
            handle_field_input();
        }
    }
}

void GameApp::reset_to_title_screen(bool play_prelude) {
    menu_engine_.close_menu();
    minigame_.close_game();
    cutscene_.end_cutscene();
    map_engine_.close_dialogue();
    transition_engine_.cancel();
    in_battle_ = false;
    pending_battle_id_ = -1;
    pending_battle_formation_ = -1;
    dialogue_msg_.clear();
    dialogue_msg_timer_ = 0;
    timer_.set_speed_multiplier(1.0f);
    std::error_code ec;
    has_save_ = std::filesystem::exists("ff1_save.sav", ec);
    intro_engine_.reset_to_title();
    if (play_prelude) {
        audio_.play_music(MusicTrack::PRELUDE);
    }
}

void GameApp::handle_global_hotkeys() {
    // Return to Title Screen (T)
    if (input_.was_just_pressed(SDL_SCANCODE_T)) {
        reset_to_title_screen(true);
    }

    // Trigger 15-Puzzle Mini-Game (P)
    if (input_.was_just_pressed(SDL_SCANCODE_P)) {
        if (minigame_.is_active()) {
            minigame_.close_game();
        } else {
            minigame_.start_game();
        }
    }

    // Trigger Opening Cutscene (C)
    if (input_.was_just_pressed(SDL_SCANCODE_C)) {
        if (!cutscene_.is_playing() && !minigame_.is_active()) {
            cutscene_.start_cutscene(CutsceneType::OPENING_BRIDGE);
        }
    }

    // Cycle CRT Preset (F7)
    if (input_.was_just_pressed(SDL_SCANCODE_F7)) {
        if (qol_settings_.crt_preset == CRTPreset::CRISP_PIXELS_OFF) {
            qol_settings_.crt_preset = CRTPreset::AUTHENTIC_CRT;
            qol_settings_.crt_params = CRTPipeline::get_preset_params(CRTPreset::AUTHENTIC_CRT);
            dialogue_msg_ = "CRT Preset: Authentic CRT (Default)";
        } else if (qol_settings_.crt_preset == CRTPreset::AUTHENTIC_CRT) {
            qol_settings_.crt_preset = CRTPreset::CURVED_VINTAGE_CRT;
            qol_settings_.crt_params = CRTPipeline::get_preset_params(CRTPreset::CURVED_VINTAGE_CRT);
            dialogue_msg_ = "CRT Preset: Curved Vintage CRT";
        } else {
            qol_settings_.crt_preset = CRTPreset::CRISP_PIXELS_OFF;
            qol_settings_.crt_params = CRTPipeline::get_preset_params(CRTPreset::CRISP_PIXELS_OFF);
            dialogue_msg_ = "CRT Preset: Crisp Pixels (Off)";
        }
        dialogue_msg_timer_ = 2.0f;
    }

    // Fast-Forward Turbo Speed (Tab / RB)
    if (qol_settings_.turbo_fast_forward &&
        (input_.is_held(SDL_SCANCODE_TAB) || input_.is_button_held(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER))) {
        timer_.set_speed_multiplier(3.0f);
    } else {
        timer_.set_speed_multiplier(1.0f);
    }
}

void GameApp::sync_live_settings() {
    audio_.set_master_volume(qol_settings_.master_volume);
    audio_.set_bgm_volume(qol_settings_.bgm_volume);
    audio_.set_sfx_volume(qol_settings_.sfx_volume);
    audio_.set_audio_mode(qol_settings_.audio_mode);
    audio_.set_channel_stealing(qol_settings_.authentic_channel_stealing);
    qol_settings_.save_to_file("ff1_config.dat");
}

void GameApp::handle_intro_input() {
    InputKey ikey = input_.get_just_pressed_key();
    if (ikey != InputKey::NONE) {
        bool has_suspend = SaveSystem::has_suspend_save("quicksave.sav");
        IntroAction act = intro_engine_.handle_input(ikey, has_save_ || has_suspend);
        sync_live_settings();
        if (act == IntroAction::START_NEW_GAME) {
            game_save_ = intro_engine_.finalize_party();
            map_engine_.load_map(0, MapType::OVERWORLD);
            audio_.play_music(MusicTrack::OVERWORLD);
            audio_.play_sfx(SoundEffect::SELECT);
        } else if (act == IntroAction::CONTINUE_GAME) {
            bool load_ok = false;
            if (has_suspend) {
                if (qol_settings_.quicksave_mode == QuicksaveMode::SUSPEND) {
                    load_ok = SaveSystem::load_and_consume_suspend("quicksave.sav", game_save_);
                } else {
                    load_ok = SaveSystem::load_game("quicksave.sav", game_save_);
                }
            } else {
                load_ok = save_system_.load_game("ff1_save.sav", game_save_);
            }
            if (!load_ok) {
                reset_to_title_screen(true);
                dialogue_msg_ = "Failed to load save file.";
                dialogue_msg_timer_ = 180;
                audio_.play_sfx(SoundEffect::ERROR_BUZZ);
                return;
            }
            if (game_save_.in_overworld) {
                map_engine_.load_map(0, MapType::OVERWORLD);
                if (game_save_.vehicle == static_cast<uint8_t>(VehicleType::AIRSHIP)) {
                    audio_.play_music(MusicTrack::AIRSHIP);
                } else if (game_save_.vehicle == static_cast<uint8_t>(VehicleType::SHIP)) {
                    audio_.play_music(MusicTrack::SHIP);
                } else {
                    audio_.play_music(MusicTrack::OVERWORLD);
                }
            } else {
                map_engine_.load_map(game_save_.cur_map, MapType::STANDARD_MAP);
                const auto& tilesets = loader_.get_tileset_assignments();
                uint8_t ts = (game_save_.cur_map < tilesets.size()) ? (tilesets[game_save_.cur_map] & 0x07) : 0;
                switch (ts) {
                    case 0: audio_.play_music(MusicTrack::TOWN); break;
                    case 1: audio_.play_music(MusicTrack::CASTLE); break;
                    case 2: audio_.play_music(MusicTrack::DUNGEON); break;
                    case 3: audio_.play_music(MusicTrack::MATOYA); break;
                    case 4: audio_.play_music(MusicTrack::VOLCANO); break;
                    case 5: audio_.play_music(MusicTrack::SEA_SHRINE); break;
                    case 6: audio_.play_music(MusicTrack::FLOATING_CASTLE); break;
                    case 7: audio_.play_music(MusicTrack::CHURCH); break;
                    default: audio_.play_music(MusicTrack::DUNGEON); break;
                }
            }
            audio_.play_sfx(SoundEffect::SELECT);
        } else if (act == IntroAction::SOUND_SEL) {
            audio_.play_sfx(SoundEffect::SELECT);
        } else if (act == IntroAction::SOUND_MOVE) {
            audio_.play_sfx(SoundEffect::CURSOR_MOVE);
        }
    }
}

void GameApp::handle_battle_input() {
    if (battle_engine_.get_state() != BattleState::ROUND_EXECUTION) {
        InputKey bkey = input_.get_just_pressed_key();
        if (bkey != InputKey::NONE) {
            battle_engine_.handle_battle_input(bkey, game_save_, audio_);
        }
    }
}

void GameApp::handle_menu_input() {
    InputKey mkey = input_.get_just_pressed_key();
    if (mkey != InputKey::NONE) {
        MenuAction mact = menu_engine_.handle_input(mkey, game_save_, map_engine_, audio_, dialogue_msg_);
        sync_live_settings();
        if (mact == MenuAction::SOUND_MOVE) audio_.play_sfx(SoundEffect::CURSOR_MOVE);
        else if (mact == MenuAction::SOUND_SEL) audio_.play_sfx(SoundEffect::SELECT);
        else if (mact == MenuAction::SOUND_CANCEL) audio_.play_sfx(SoundEffect::CURSOR_MOVE);
        else if (mact == MenuAction::SOUND_CAST) audio_.play_sfx(SoundEffect::SPELL_CAST);
        else if (mact == MenuAction::SAVE_GAME_TRIGGERED) {
            has_save_ = true;
            audio_.play_sfx(SoundEffect::FANFARE);
        } else if (mact == MenuAction::QUICKSAVE_SUSPEND_TRIGGERED) {
            SaveSystem::save_suspend("quicksave.sav", game_save_);
            audio_.play_sfx(SoundEffect::FANFARE);
            reset_to_title_screen(true);
        } else if (mact == MenuAction::QUICKSAVE_PERSISTENT_TRIGGERED) {
            SaveSystem::save_suspend("quicksave.sav", game_save_);
            audio_.play_sfx(SoundEffect::FANFARE);
            dialogue_msg_ = "GAME SAVED!";
            dialogue_msg_timer_ = 180;
        }
    }
}

void GameApp::handle_field_input() {
    if (map_engine_.get_door_transition_timer() > 0) {
        map_engine_.set_door_transition_timer(map_engine_.get_door_transition_timer() - 1);
    }

    if (dialogue_msg_timer_ > 0) {
        dialogue_msg_timer_--;
        if (dialogue_msg_timer_ == 0 && !map_engine_.is_dialogue_active()) {
            dialogue_msg_.clear();
        }
    }

    input_.tick_move_cooldown();

    // Authentic NES Dialogue Dismissal:
    // When dialogue is active, CONFIRM advances/closes, CANCEL closes, and ANY DIRECTION button closes immediately
    if (map_engine_.is_dialogue_active()) {
        if (input_.was_just_pressed(InputKey::CONFIRM)) {
            if (map_engine_.advance_dialogue()) {
                audio_.play_sfx(SoundEffect::CURSOR_MOVE);
            } else {
                dialogue_msg_.clear();
                dialogue_msg_timer_ = 0;
                audio_.play_sfx(SoundEffect::DIALOGUE_CLOSE);
            }
        } else if (input_.was_just_pressed(InputKey::CANCEL) ||
                   input_.was_just_pressed(InputKey::UP) ||
                   input_.was_just_pressed(InputKey::DOWN) ||
                   input_.was_just_pressed(InputKey::LEFT) ||
                   input_.was_just_pressed(InputKey::RIGHT)) {
            map_engine_.close_dialogue();
            dialogue_msg_.clear();
            dialogue_msg_timer_ = 0;
            audio_.play_sfx(SoundEffect::DIALOGUE_CLOSE);
        }

        if (!map_engine_.is_dialogue_active() && pending_battle_id_ >= 0 && !in_battle_ && !transition_engine_.is_active()) {
            if (qol_settings_.enable_battle_transitions) {
                pending_battle_formation_ = pending_battle_id_;
                pending_battle_tile_ = map_engine_.get_tile_at(game_save_.player_x, game_save_.player_y);
                pending_battle_map_type_ = map_engine_.get_map_type();
                transition_engine_.start_battle_wipe(24);
                audio_.fade_out_music(24);
                audio_.play_sfx(SoundEffect::BATTLE_SWOOSH);
            } else {
                in_battle_ = true;
                uint8_t cur_tile = map_engine_.get_tile_at(game_save_.player_x, game_save_.player_y);
                battle_engine_.start_battle(game_save_, static_cast<uint8_t>(pending_battle_id_), cur_tile, map_engine_.get_map_type());
                audio_.play_music(MusicTrack::BATTLE);
            }
            pending_battle_id_ = -1;
            return;
        }
        return;
    }

    if (input_.can_move()) {
        std::string msg;
        bool moved = false;
        int spike_battle = -1;
        int shop_id = -1;
        int cooldown_rate = (game_save_.vehicle == static_cast<uint8_t>(VehicleType::AIRSHIP)) ? 4 : 8;
        if (qol_settings_.enable_dash_sprint &&
            (input_.is_held(SDL_SCANCODE_LSHIFT) || input_.is_held(SDL_SCANCODE_RSHIFT) ||
             input_.is_held(SDL_SCANCODE_B) || input_.is_held(InputKey::CANCEL))) {
            cooldown_rate = std::max(1, cooldown_rate / 2);
        }

        uint8_t prev_map_id = map_engine_.get_current_map_id();
        MapType prev_map_type = map_engine_.get_map_type();

        if (input_.is_held(InputKey::UP)) {
            moved = map_engine_.move_player(Direction::UP, game_save_, msg, spike_battle, shop_id);
            input_.set_move_cooldown(cooldown_rate);
        } else if (input_.is_held(InputKey::DOWN)) {
            moved = map_engine_.move_player(Direction::DOWN, game_save_, msg, spike_battle, shop_id);
            input_.set_move_cooldown(cooldown_rate);
        } else if (input_.is_held(InputKey::LEFT)) {
            moved = map_engine_.move_player(Direction::LEFT, game_save_, msg, spike_battle, shop_id);
            input_.set_move_cooldown(cooldown_rate);
        } else if (input_.is_held(InputKey::RIGHT)) {
            moved = map_engine_.move_player(Direction::RIGHT, game_save_, msg, spike_battle, shop_id);
            input_.set_move_cooldown(cooldown_rate);
        }

        if (moved) {
            automap_.mark_visited(map_engine_.get_current_map_id(), game_save_.player_x, game_save_.player_y);
            if (!msg.empty()) {
                dialogue_msg_ = msg;
                dialogue_msg_timer_ = 180; // 3 seconds for transient movement notices
            } else {
                dialogue_msg_.clear();
                dialogue_msg_timer_ = 0;
            }

            bool map_changed = (map_engine_.get_current_map_id() != prev_map_id || map_engine_.get_map_type() != prev_map_type);

            // Synchronize area BGM to current map and vehicle
            if (!in_battle_) {
                MusicTrack desired_track = MusicTrack::OVERWORLD;
                if (map_engine_.get_map_type() == MapType::OVERWORLD) {
                    if (game_save_.vehicle == static_cast<uint8_t>(VehicleType::AIRSHIP)) {
                        desired_track = MusicTrack::AIRSHIP;
                    } else if (game_save_.vehicle == static_cast<uint8_t>(VehicleType::SHIP)) {
                        desired_track = MusicTrack::SHIP;
                    } else {
                        desired_track = MusicTrack::OVERWORLD;
                    }
                } else {
                    uint8_t cur_map = map_engine_.get_current_map_id();
                    const auto& tilesets = loader_.get_tileset_assignments();
                    uint8_t ts = (cur_map < tilesets.size()) ? (tilesets[cur_map] & 0x07) : 0;
                    switch (ts) {
                        case 0: desired_track = MusicTrack::TOWN; break;
                        case 1: desired_track = MusicTrack::CASTLE; break;
                        case 2: desired_track = MusicTrack::DUNGEON; break;
                        case 3: desired_track = MusicTrack::MATOYA; break;
                        case 4: desired_track = MusicTrack::VOLCANO; break;
                        case 5: desired_track = MusicTrack::SEA_SHRINE; break;
                        case 6: desired_track = MusicTrack::FLOATING_CASTLE; break;
                        case 7: desired_track = MusicTrack::CHURCH; break;
                        default: desired_track = MusicTrack::DUNGEON; break;
                    }
                }
                if (map_changed && qol_settings_.enable_map_fade_transitions) {
                    transition_engine_.start_map_fade_in(12);
                    if (desired_track != audio_.get_current_track()) {
                        audio_.play_music(desired_track);
                        audio_.fade_in_music(12);
                    }
                } else {
                    audio_.play_music(desired_track);
                }
            }
            if (shop_id >= 0) {
                menu_engine_.open_shop(shop_id, game_save_);
                audio_.play_sfx(SoundEffect::SELECT);
            } else if (spike_battle >= 0 && !in_battle_ && !transition_engine_.is_active()) {
                uint8_t cur_tile = map_engine_.get_tile_at(game_save_.player_x, game_save_.player_y);
                if (qol_settings_.enable_battle_transitions) {
                    pending_battle_formation_ = spike_battle;
                    pending_battle_tile_ = cur_tile;
                    pending_battle_map_type_ = map_engine_.get_map_type();
                    transition_engine_.start_battle_wipe(24);
                    audio_.fade_out_music(24);
                    audio_.play_sfx(SoundEffect::BATTLE_SWOOSH);
                } else {
                    in_battle_ = true;
                    battle_engine_.start_battle(game_save_, spike_battle, cur_tile, map_engine_.get_map_type());
                    audio_.play_music(MusicTrack::BATTLE);
                }
            } else if (!in_battle_ && !transition_engine_.is_active() && map_engine_.check_encounter(static_cast<VehicleType>(game_save_.vehicle))) {
                uint8_t cur_tile = map_engine_.get_tile_at(game_save_.player_x, game_save_.player_y);
                uint8_t formation_id = loader_.get_random_encounter_formation(
                    map_engine_.get_map_type(),
                    map_engine_.get_current_map_id(),
                    game_save_.player_x,
                    game_save_.player_y,
                    game_save_.vehicle,
                    rng_.next_byte()
                );
                if (qol_settings_.enable_battle_transitions) {
                    pending_battle_formation_ = formation_id;
                    pending_battle_tile_ = cur_tile;
                    pending_battle_map_type_ = map_engine_.get_map_type();
                    transition_engine_.start_battle_wipe(24);
                    audio_.fade_out_music(24);
                    audio_.play_sfx(SoundEffect::BATTLE_SWOOSH);
                } else {
                    in_battle_ = true;
                    battle_engine_.start_battle(game_save_, formation_id, cur_tile, map_engine_.get_map_type());
                    audio_.play_music(MusicTrack::BATTLE);
                }
            }
        }
    }

    // One-Touch Party Triage (H / Controller X)
    if ((input_.was_just_pressed(SDL_SCANCODE_H) || input_.was_button_just_pressed(SDL_CONTROLLER_BUTTON_X)) && qol_settings_.one_touch_party_triage) {
        TriageResult tr = perform_party_triage(game_save_);
        dialogue_msg_ = tr.message;
        dialogue_msg_timer_ = 180;
        if (tr.executed) {
            audio_.play_sfx(SoundEffect::SPELL_CAST);
        } else {
            audio_.play_sfx(SoundEffect::SELECT);
        }
    }

    // Land Airship (L / Controller Left Stick)
    if ((input_.was_just_pressed(SDL_SCANCODE_L) || input_.was_button_just_pressed(SDL_CONTROLLER_BUTTON_LEFTSTICK)) && game_save_.vehicle == static_cast<uint8_t>(VehicleType::AIRSHIP)) {
        std::string land_msg;
        if (map_engine_.land_airship(game_save_, land_msg)) {
            audio_.play_sfx(SoundEffect::SELECT);
        }
        dialogue_msg_ = land_msg;
        dialogue_msg_timer_ = 180;
    }

    // Interaction / Talk / Advance (Confirm)
    if (input_.was_just_pressed(InputKey::CONFIRM)) {
        std::string interact_msg;
        int shop_id = -1;
        int battle_id = -1;
        if (map_engine_.check_interaction(game_save_, interact_msg, shop_id, battle_id)) {
            dialogue_msg_ = interact_msg;
            map_engine_.start_dialogue(interact_msg);
            if (shop_id >= 0) {
                menu_engine_.open_shop(shop_id, game_save_);
                audio_.play_sfx(SoundEffect::SELECT);
            } else if (battle_id >= 0) {
                pending_battle_id_ = battle_id;
                audio_.play_sfx(SoundEffect::SELECT);
            } else {
                audio_.play_sfx(SoundEffect::DIALOGUE_OPEN);
            }
        }
    }

    // Trigger Area Battle (F9 — moved off B to avoid Dash/World Map conflict)
    if (input_.was_just_pressed(SDL_SCANCODE_F9) && !in_battle_) {
        in_battle_ = true;
        uint8_t cur_tile = map_engine_.get_tile_at(game_save_.player_x, game_save_.player_y);
        uint8_t formation_id = loader_.get_random_encounter_formation(
            map_engine_.get_map_type(),
            map_engine_.get_current_map_id(),
            game_save_.player_x,
            game_save_.player_y,
            game_save_.vehicle,
            rng_.next_byte()
        );
        battle_engine_.start_battle(game_save_, formation_id, cur_tile, map_engine_.get_map_type());
        audio_.play_music(MusicTrack::BATTLE);
    }

    // Field Menu Toggle (M / Start / Controller Y — TAB reserved for Turbo)
    if (input_.was_just_pressed(SDL_SCANCODE_M) ||
        input_.was_button_just_pressed(SDL_CONTROLLER_BUTTON_Y) || input_.was_just_pressed(InputKey::START)) {
        menu_engine_.open_main_menu();
        audio_.play_sfx(SoundEffect::SELECT);
    }

    // Quick HUD Mini-Map (N / Controller Back) vs Full Cartography Map (B + SELECT)
    bool b_held = input_.is_held(SDL_SCANCODE_B) || input_.is_button_held(SDL_CONTROLLER_BUTTON_B);
    bool select_pressed = input_.was_just_pressed(SDL_SCANCODE_RSHIFT) ||
                          input_.was_just_pressed(SDL_SCANCODE_SPACE) ||
                          input_.was_just_pressed(InputKey::SELECT);
    bool back_pressed = input_.was_button_just_pressed(SDL_CONTROLLER_BUTTON_BACK);

    if (b_held && (select_pressed || back_pressed) && map_engine_.get_map_type() == MapType::OVERWORLD) {
        menu_engine_.open_world_map();
        audio_.play_sfx(SoundEffect::SELECT);
    } else if (input_.was_just_pressed(SDL_SCANCODE_N) || back_pressed) {
        qol_settings_.minimap_overlay_enabled = !qol_settings_.minimap_overlay_enabled;
        audio_.play_sfx(SoundEffect::SELECT);
    }

    // Field Quicksave Hotkey (F5)
    if (input_.was_just_pressed(SDL_SCANCODE_F5) && !in_battle_) {
        if (qol_settings_.quicksave_mode == QuicksaveMode::OFF) {
            dialogue_msg_ = "Quicksave disabled in Purist mode.";
            dialogue_msg_timer_ = 180;
            audio_.play_sfx(SoundEffect::CURSOR_MOVE);
        } else if (qol_settings_.quicksave_mode == QuicksaveMode::PERSISTENT) {
            SaveSystem::save_suspend("quicksave.sav", game_save_);
            audio_.play_sfx(SoundEffect::FANFARE);
            dialogue_msg_ = "QUICKSAVE SAVED!";
            dialogue_msg_timer_ = 180;
        } else { // SUSPEND
            SaveSystem::save_suspend("quicksave.sav", game_save_);
            audio_.play_sfx(SoundEffect::FANFARE);
            reset_to_title_screen(true);
        }
    }
}

void GameApp::handle_puzzle_input() {
    if (input_.was_just_pressed(InputKey::CONFIRM)) {
        minigame_.move_tile(14); // Perform slide move
        audio_.play_sfx(SoundEffect::MINIGAME_SLIDE);
    }

    if (minigame_.check_win_condition()) {
        uint32_t reward = minigame_.calculate_gp_reward();
        game_save_.gold += reward;
        dialogue_msg_ = "15-Puzzle Solved! Won " + std::to_string(reward) + " GP!";
        minigame_.close_game();
    }
}

void GameApp::update(float dt) {
    (void)dt;

    if (transition_engine_.is_active()) {
        transition_engine_.update();
        if (!transition_engine_.is_active()) {
            if (pending_battle_formation_ >= 0) {
                in_battle_ = true;
                battle_engine_.start_battle(game_save_, static_cast<uint8_t>(pending_battle_formation_), pending_battle_tile_, pending_battle_map_type_);
                audio_.play_music(MusicTrack::BATTLE);
                pending_battle_formation_ = -1;
            }
        }
    }

    if (minigame_.is_active()) {
        // Puzzle logic updated on input
    } else if (cutscene_.is_playing()) {
        cutscene_.update();
    } else if (in_battle_) {
        if (battle_engine_.get_state() == BattleState::ROUND_EXECUTION) {
            if (battle_engine_.get_animation_state().active) {
                battle_engine_.update_animation(game_save_, audio_);
            } else {
                battle_engine_.step_combat_turn(game_save_, audio_);
            }
        }

        if (battle_engine_.get_state() == BattleState::GAME_OVER) {
            audio_.play_music(MusicTrack::GAME_OVER);
            reset_to_title_screen(false);
        } else if (battle_engine_.get_state() == BattleState::COMPLETE) {
            in_battle_ = false;
            map_engine_.set_hazard_grace_steps(2);
            if (battle_engine_.is_victory() && game_save_.cur_map == 60) {
                game_save_.key_items_and_flags[QuestFlag::CHAOS_DEFEATED] = 1;
                game_save_.key_items_and_flags[QuestFlag::GAME_COMPLETED] = 1;
                cutscene_.start_cutscene(CutsceneType::ENDING_CREDITS);
                audio_.play_music(MusicTrack::FANFARE);
                dialogue_msg_ = "The 2000 year time loop is broken! Final Fantasy I Complete!";
            } else {
                MusicTrack resume_track = MusicTrack::OVERWORLD;
                if (map_engine_.get_map_type() == MapType::OVERWORLD) {
                    if (game_save_.vehicle == static_cast<uint8_t>(VehicleType::AIRSHIP)) {
                        resume_track = MusicTrack::AIRSHIP;
                    } else if (game_save_.vehicle == static_cast<uint8_t>(VehicleType::SHIP)) {
                        resume_track = MusicTrack::SHIP;
                    } else {
                        resume_track = MusicTrack::OVERWORLD;
                    }
                } else {
                    uint8_t cur_map = map_engine_.get_current_map_id();
                    const auto& tilesets = loader_.get_tileset_assignments();
                    uint8_t ts = (cur_map < tilesets.size()) ? (tilesets[cur_map] & 0x07) : 0;
                    switch (ts) {
                        case 0: resume_track = MusicTrack::TOWN; break;
                        case 1: resume_track = MusicTrack::CASTLE; break;
                        case 2: resume_track = MusicTrack::DUNGEON; break;
                        case 3: resume_track = MusicTrack::MATOYA; break;
                        case 4: resume_track = MusicTrack::VOLCANO; break;
                        case 5: resume_track = MusicTrack::SEA_SHRINE; break;
                        case 6: resume_track = MusicTrack::FLOATING_CASTLE; break;
                        case 7: resume_track = MusicTrack::CHURCH; break;
                        default: resume_track = MusicTrack::DUNGEON; break;
                    }
                }
                audio_.play_music(resume_track);
                dialogue_msg_ = battle_engine_.is_victory() ? "Battle Won!" : (battle_engine_.is_escaped() ? "Escaped from Battle!" : "Party Defeated...");
            }
        }
    } else if (intro_engine_.get_state() == IntroState::COMPLETE &&
               !minigame_.is_active() &&
               !cutscene_.is_playing() &&
               !in_battle_ &&
               menu_engine_.get_state() == MenuState::CLOSED &&
               !map_engine_.is_dialogue_active()) {
        map_engine_.update_npcs(game_save_);
    }
}

void GameApp::render() {
    renderer_.clear(0xFF102040);

    if (intro_engine_.get_state() == IntroState::INTRO_STORY) {
        renderer_.draw_intro_story(intro_engine_);
    } else if (intro_engine_.get_state() == IntroState::TITLE_SCREEN) {
        bool has_suspend = SaveSystem::has_suspend_save("quicksave.sav");
        renderer_.draw_title_screen(intro_engine_, has_save_, has_suspend, &loader_);
    } else if (intro_engine_.get_state() == IntroState::PRESET_SELECT) {
        renderer_.draw_preset_selection(intro_engine_);
    } else if (intro_engine_.get_state() == IntroState::CUSTOM_CONFIG) {
        renderer_.draw_custom_config(intro_engine_, &qol_settings_);
    } else if (intro_engine_.get_state() == IntroState::PARTY_CREATION_NAME) {
        renderer_.draw_name_input_screen(intro_engine_);
    } else if (intro_engine_.get_state() != IntroState::COMPLETE) {
        renderer_.draw_party_creation(intro_engine_, loader_);
    } else if (minigame_.is_active()) {
        renderer_.draw_puzzle(minigame_, loader_);
    } else if (cutscene_.is_playing()) {
        renderer_.draw_cutscene(cutscene_, loader_);
    } else if (in_battle_) {
        renderer_.draw_battle(battle_engine_, game_save_, loader_);
    } else if (menu_engine_.get_state() == MenuState::SHOP) {
        renderer_.draw_shop(menu_engine_, game_save_, loader_);
    } else if (menu_engine_.get_state() == MenuState::MAIN_MENU || menu_engine_.get_state() == MenuState::LINEUP_SELECT || menu_engine_.get_state() == MenuState::QUICKSAVE_PROMPT) {
        renderer_.draw_main_menu(menu_engine_, game_save_, loader_);
    } else if (menu_engine_.get_state() == MenuState::BESTIARY) {
        renderer_.draw_bestiary_screen(menu_engine_, game_save_, loader_);
    } else if (menu_engine_.get_state() == MenuState::CONFIG_MENU) {
        renderer_.draw_config_menu(menu_engine_, &qol_settings_, &input_);
    } else if (menu_engine_.get_state() == MenuState::ITEM_MENU || menu_engine_.get_state() == MenuState::ITEM_TARGET_SELECT || menu_engine_.get_state() == MenuState::CAMPING_SAVE_PROMPT) {
        renderer_.draw_item_menu(menu_engine_, game_save_, loader_);
    } else if (menu_engine_.get_state() == MenuState::EQUIP_MENU) {
        renderer_.draw_equip_menu(menu_engine_, game_save_, loader_);
    } else if (menu_engine_.get_state() == MenuState::MAGIC_MENU || menu_engine_.get_state() == MenuState::MAGIC_TARGET_SELECT) {
        renderer_.draw_magic_menu(menu_engine_, game_save_, loader_);
    } else if (menu_engine_.get_state() == MenuState::STATUS_MENU) {
        renderer_.draw_status_menu(menu_engine_, game_save_, loader_);
    } else if (menu_engine_.get_state() == MenuState::WORLD_MAP_SCREEN) {
        renderer_.draw_world_map_screen(loader_, game_save_);
    } else {
        render_field();
    }

    if (intro_engine_.get_state() == IntroState::COMPLETE) {
        if (!qol_settings_.widescreen_expanded_16_9 && qol_settings_.widescreen_canvas_426x240) {
            renderer_.render_widescreen_sidebars(game_save_, map_engine_, automap_, &qol_settings_);
        }
    }
}

void GameApp::render_field() {
    renderer_.draw_map(map_engine_, loader_, game_save_.player_x, game_save_.player_y);

    // Draw docked ship if visible and player is on foot
    if (map_engine_.get_map_type() == MapType::OVERWORLD && game_save_.ship_visible && game_save_.vehicle != static_cast<uint8_t>(VehicleType::SHIP)) {
        renderer_.draw_npc(game_save_.ship_x, game_save_.ship_y, game_save_.player_x, game_save_.player_y, loader_, 0xFF6080D0);
    }

    for (const auto& npc : map_engine_.get_npcs()) {
        if (npc.active) {
            // Authentic NES Room Occlusion: NPCs inside rooms are only visible when the player is inside the room
            if (map_engine_.get_map_type() == MapType::STANDARD_MAP) {
                bool npc_in_room = (npc.move_type & 0x80) != 0;
                if (npc_in_room != map_engine_.is_in_room()) {
                    continue;
                }
            }
            bool is_ow = (map_engine_.get_map_type() == MapType::OVERWORLD);
            uint8_t map_id = map_engine_.get_current_map_id();
            renderer_.draw_npc(npc, game_save_.player_x, game_save_.player_y, loader_, map_id, is_ow);
        }
    }

    bool is_ow = (map_engine_.get_map_type() == MapType::OVERWORLD);
    uint8_t map_id = map_engine_.get_current_map_id();
    renderer_.draw_player(game_save_.party[0], loader_, map_engine_.get_player_facing(), static_cast<VehicleType>(game_save_.vehicle), map_id, is_ow);

    // Top-right HUD Minimap Overlay
    if (qol_settings_.minimap_overlay_enabled) {
        renderer_.render_minimap_overlay(game_save_, map_engine_, automap_, &qol_settings_);
    }

    // Header HUD in 4:3 mode (stride matches renderer width with canvas offsets)
    if (!qol_settings_.widescreen_expanded_16_9) {
        PixelSurface hud_surf(
            renderer_.get_buffer(),
            static_cast<size_t>(renderer_.get_width()) * static_cast<size_t>(renderer_.get_height()),
            256,
            240,
            renderer_.get_width(),
            renderer_.get_canvas_offset_x(),
            renderer_.get_canvas_offset_y()
        );
        WindowBox::draw_box(hud_surf, 0, 0, 32, 3);
        Font::draw_string(hud_surf, 1, 1, map_engine_.get_map_name() + " (" + std::to_string(game_save_.player_x) + "," + std::to_string(game_save_.player_y) + ") GP:" + std::to_string(game_save_.gold));
    }

    // Dialogue Box at bottom
    if (map_engine_.is_dialogue_active()) {
        renderer_.draw_dialogue_box(map_engine_.get_current_dialogue_page_text(),
                                   map_engine_.has_next_dialogue_page(),
                                   map_engine_.get_dialogue_page(),
                                   map_engine_.get_dialogue_total_pages());
    } else if (!dialogue_msg_.empty()) {
        renderer_.draw_dialogue_box(dialogue_msg_, false);
    }

    // Active screen transitions (battle curtain wipe & map brightness fades)
    if (transition_engine_.is_active()) {
        transition_engine_.render(renderer_.get_buffer(), renderer_.get_width(), renderer_.get_height());
    }
}

} // namespace ff1
