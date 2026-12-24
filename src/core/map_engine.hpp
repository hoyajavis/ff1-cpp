#ifndef MAP_ENGINE_HPP
#define MAP_ENGINE_HPP

#include "data/game_types.hpp"
#include "data/input_types.hpp"
#include "data/data_loader.hpp"
#include "data/map_loader.hpp"
#include "engine/rng.hpp"
#include "state/save_system.hpp"
#include "dialogue_engine.hpp"
#include "teleport_resolver.hpp"
#include "quest_engine.hpp"
#include "engine/qol_settings.hpp"
#include <vector>
#include <string>
#include <cstdint>

namespace ff1 {

struct MapNPC {
    uint8_t id = 0;
    int x = 0;
    int y = 0;
    Direction facing = Direction::DOWN;
    uint8_t graphic_id = 0;
    uint8_t move_type = 0; // bit 6 = stationary, bit 7 = in_room
    std::string dialogue;
    bool active = true;
    int shop_id = -1;     // If >= 0, interacting opens shop
    int battle_id = -1;   // If >= 0, interacting triggers battle formation
    uint8_t quest_id = 0; // Special quest handler ID
    int move_timer = 0;   // Countdown timer for next wandering step
};

struct MapChest {
    int x = 0;
    int y = 0;
    uint8_t chest_id = 0;
    uint8_t item_or_gp = 0;
    uint16_t value = 0;
    bool opened = false;
};

class MapEngine {
public:
    MapEngine(const DataLoader& loader, const MapLoader& map_loader, RNG& rng);
    ~MapEngine() = default;

    MapEngine(const MapEngine&) = delete;
    MapEngine& operator=(const MapEngine&) = delete;
    MapEngine(MapEngine&&) = delete;
    MapEngine& operator=(MapEngine&&) = delete;

    void load_map(uint8_t map_id, MapType type, const GameSaveData* save = nullptr);
    void sync_npcs_with_save(const GameSaveData& save_data);

    bool is_port_tile(int x, int y) const;
    bool can_land_airship(int x, int y) const;
    bool land_airship(GameSaveData& save_data, std::string& out_message);
    bool can_move_to(int x, int y, VehicleType vehicle, const GameSaveData* save) const;
    bool can_move_to(int x, int y, VehicleType vehicle) const;
    bool move_player(Direction dir, GameSaveData& save_data, std::string& out_message, int& out_spike_battle, int& out_shop_id);
    bool move_player(Direction dir, GameSaveData& save_data, std::string& out_message, int& out_spike_battle);
    bool move_player(Direction dir, GameSaveData& save_data, std::string& out_message);

    bool check_interaction(GameSaveData& save_data, std::string& out_message, int& out_shop_id, int& out_battle_id);
    bool check_interaction(GameSaveData& save_data, std::string& out_message);

    bool check_door_unlock(int target_x, int target_y, GameSaveData& save_data, std::string& out_message);
    bool check_event_trigger(GameSaveData& save_data, std::string& out_message, int& out_spike_battle);
    bool check_event_trigger(GameSaveData& save_data, std::string& out_message);

    bool check_encounter(VehicleType vehicle);

    uint8_t get_current_map_id() const { return current_map_id_; }
    MapType get_map_type() const { return map_type_; }
    Direction get_player_facing() const { return player_facing_; }
    void set_player_facing(Direction dir) { player_facing_ = dir; }

    bool is_in_room() const { return in_room_; }
    void set_in_room(bool in_room) { in_room_ = in_room; }
    int get_door_transition_timer() const { return door_transition_timer_; }
    void set_door_transition_timer(int t) { door_transition_timer_ = t; }

    // Dash Traversal (US-6.2)
    void set_dash_mode(bool dash) { dash_mode_ = dash; }
    bool is_dash_active() const { return dash_mode_; }
    int get_step_frames() const { return dash_mode_ ? 2 : 4; }

    // Post-Battle Hazard / Encounter Grace Period
    int get_hazard_grace_steps() const { return hazard_grace_steps_; }
    void set_hazard_grace_steps(int steps) { hazard_grace_steps_ = steps; }

    const std::vector<MapNPC>& get_npcs() const { return npcs_; }
    const std::vector<MapChest>& get_chests() const { return chests_; }
    void update_npcs(const GameSaveData& save_data);

    uint8_t get_tile_at(int x, int y) const;
    void set_tile_at(int x, int y, uint8_t tile);
    int get_width() const { return width_; }
    int get_height() const { return height_; }
    std::string get_map_name() const { return current_map_name_; }

    // QoL Configuration & Helpers
    void set_qol_settings(const QoLSettings* qol) { qol_settings_ = qol; }
    const QoLSettings* get_qol_settings() const { return qol_settings_; }

    static bool is_dungeon_map(uint8_t map_id) {
        // Standard maps: 0..7 are Towns, 8..11 are Castles. Maps 12..59 are Dungeons.
        return map_id >= 12 && map_id <= 59;
    }

    static bool is_stationary_npc(const MapNPC& npc) {
        return (npc.move_type & 0x40) != 0;
    }

    TeleportResolver& get_teleport_resolver() { return teleport_resolver_; }
    const TeleportResolver& get_teleport_resolver() const { return teleport_resolver_; }

    bool is_pending_exit_prompt() const { return pending_exit_prompt_; }
    void cancel_exit_prompt() { pending_exit_prompt_ = false; }

    // Dialogue Pagination (Delegated to DialogueEngine)
    bool is_dialogue_active() const { return dialogue_.is_active(); }
    void start_dialogue(const std::string& text) { dialogue_.start_dialogue(text); }
    bool advance_dialogue() { return dialogue_.advance_dialogue(); }
    void close_dialogue() { dialogue_.close_dialogue(); }
    std::string get_current_dialogue_page_text() const { return dialogue_.get_current_page_text(); }
    bool has_next_dialogue_page() const { return dialogue_.has_next_page(); }
    int get_dialogue_page() const { return dialogue_.get_current_page(); }
    int get_dialogue_total_pages() const { return dialogue_.get_total_pages(); }

private:
    const DataLoader& loader_;
    const MapLoader& map_loader_;
    RNG& rng_;

    DialogueEngine dialogue_;
    TeleportResolver teleport_resolver_;

    uint8_t current_map_id_ = 0;
    std::string current_map_name_ = "Overworld";
    MapType map_type_ = MapType::OVERWORLD;
    Direction player_facing_ = Direction::DOWN;
    bool in_room_ = false;
    int door_transition_timer_ = 0;
    const QoLSettings* qol_settings_ = nullptr;
    bool pending_exit_prompt_ = false;
    bool dash_mode_ = false;
    int hazard_grace_steps_ = 0;

    int width_ = 256;
    int height_ = 256;

    std::vector<uint8_t> tile_data_;
    std::vector<MapNPC> npcs_;
    std::vector<MapChest> chests_;
    std::vector<TeleportEntry> teleports_;

    void setup_map_npcs(uint8_t map_id, const GameSaveData* save = nullptr);
    bool get_standard_tile_props(uint8_t tile, uint8_t& out_prop0, uint8_t& out_prop1, uint8_t* out_tileset_id = nullptr) const;
    static void direction_delta(Direction dir, int& dx, int& dy);
};

} // namespace ff1

#endif // MAP_ENGINE_HPP
