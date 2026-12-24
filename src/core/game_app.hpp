#ifndef GAME_APP_HPP
#define GAME_APP_HPP

#include "engine/system.hpp"
#include "engine/renderer.hpp"
#include "engine/rng.hpp"
#include "engine/transition_engine.hpp"
#include "engine/audio_engine.hpp"
#include "engine/mod_loader.hpp"
#include "engine/input_manager.hpp"
#include "engine/frame_timer.hpp"
#include "data/data_loader.hpp"
#include "data/map_loader.hpp"
#include "state/save_system.hpp"
#include "core/battle_engine.hpp"
#include "core/map_engine.hpp"
#include "core/menu_engine.hpp"
#include "core/intro_engine.hpp"
#include "core/cutscene_engine.hpp"
#include "core/minigame_engine.hpp"
#include "engine/qol_settings.hpp"

#include <string>
#include <memory>

namespace ff1 {

enum class SceneState {
    INTRO,
    FIELD,
    BATTLE,
    MENU,
    SHOP,
    CUTSCENE,
    PUZZLE
};

class GameApp {
public:
    GameApp();
    ~GameApp() = default;

    // Non-copyable, non-movable application shell
    GameApp(const GameApp&) = delete;
    GameApp& operator=(const GameApp&) = delete;
    GameApp(GameApp&&) = delete;
    GameApp& operator=(GameApp&&) = delete;

    // Initialize all engine subsystems and load initial state
    bool init(const std::string& base_data_path = "", const std::string& mod_path = "./mods");

    // Main game loop (runs until window is closed or ESC pressed)
    void run();

    // Execute a single frame (input, update, render, and present)
    void step_frame();

    // Subsystem accessors
    SceneState get_current_scene() const;
    bool is_running() const { return running_; }
    void quit() { running_ = false; }

    const GameSaveData& get_save_data() const { return game_save_; }
    GameSaveData& get_save_data() { return game_save_; }

    const MapEngine& get_map_engine() const { return map_engine_; }
    MapEngine& get_map_engine() { return map_engine_; }

    const BattleEngine& get_battle_engine() const { return battle_engine_; }
    BattleEngine& get_battle_engine() { return battle_engine_; }

    const MenuEngine& get_menu_engine() const { return menu_engine_; }
    MenuEngine& get_menu_engine() { return menu_engine_; }

    const IntroEngine& get_intro_engine() const { return intro_engine_; }
    IntroEngine& get_intro_engine() { return intro_engine_; }

    const DataLoader& get_data_loader() const { return loader_; }
    const InputManager& get_input_manager() const { return input_; }
    InputManager& get_input_manager() { return input_; }
    const FrameTimer& get_frame_timer() const { return timer_; }

    const QoLSettings& get_qol_settings() const { return qol_settings_; }
    QoLSettings& get_qol_settings() { return qol_settings_; }
    void set_qol_preset(GameplayPreset preset) { qol_settings_.apply_preset(preset); }

    const AutoMap& get_automap() const { return automap_; }
    AutoMap& get_automap() { return automap_; }

    const TransitionEngine& get_transition_engine() const { return transition_engine_; }
    TransitionEngine& get_transition_engine() { return transition_engine_; }

    int get_post_battle_grace_steps() const { return map_engine_.get_hazard_grace_steps(); }
    void set_post_battle_grace_steps(int steps) { map_engine_.set_hazard_grace_steps(steps); }

private:
    // Lifecycle methods
    void process_input();
    void update(float dt);
    void render();
    void sync_live_settings();
    void reset_to_title_screen(bool play_prelude = true);

    // Scene-specific input handlers
    void handle_global_hotkeys();
    void handle_intro_input();
    void handle_field_input();
    void handle_battle_input();
    void handle_menu_input();
    void handle_puzzle_input();

    // Scene-specific rendering dispatchers
    void render_intro();
    void render_field();
    void render_battle();
    void render_menu();
    void render_puzzle();
    void render_cutscene();

    // Core subsystems (sys_ declared before audio_ and input_ so SDL_Quit runs last)
    System sys_;
    DataLoader loader_;
    MapLoader map_loader_;
    ModLoader mod_loader_;
    RNG rng_;
    AudioEngine audio_;
    CutsceneEngine cutscene_;
    MiniGameEngine minigame_;
    Renderer renderer_;
    MapEngine map_engine_;
    BattleEngine battle_engine_;
    MenuEngine menu_engine_;
    IntroEngine intro_engine_;
    SaveSystem save_system_;
    InputManager input_;
    FrameTimer timer_;
    AutoMap automap_;
    TransitionEngine transition_engine_;

    // High-level game state
    GameSaveData game_save_{};
    bool has_save_ = false;
    std::string dialogue_msg_;
    int dialogue_msg_timer_ = 0;
    int pending_battle_id_ = -1;
    int pending_battle_formation_ = -1;
    uint8_t pending_battle_tile_ = 0;
    MapType pending_battle_map_type_ = MapType::OVERWORLD;
    bool in_battle_ = false;
    bool running_ = true;
    QoLSettings qol_settings_{};
};

} // namespace ff1

#endif // GAME_APP_HPP
