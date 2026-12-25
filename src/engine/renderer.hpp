#ifndef RENDERER_HPP
#define RENDERER_HPP

#include "data/game_types.hpp"
#include "data/input_types.hpp"
#include "state/save_system.hpp"
#include "engine/chr_decoder.hpp"
#include "engine/automap.hpp"
#include "engine/qol_settings.hpp"
#include <vector>
#include <string>
#include <cstdint>

namespace ff1 {

class MapEngine;
class BattleEngine;
class CutsceneEngine;
class MiniGameEngine;
class IntroEngine;
class MenuEngine;
class DataLoader;
class InputManager;
struct MapNPC;

class Renderer {
public:
    explicit Renderer(int width = 480, int height = 270);
    ~Renderer() = default;

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    Renderer(Renderer&&) noexcept = default;
    Renderer& operator=(Renderer&&) noexcept = default;

    void clear(uint32_t color = 0xFF000000);
    uint32_t* get_buffer() { return buffer_.data(); }
    const uint32_t* get_buffer() const { return buffer_.data(); }

    int get_width() const { return width_; }
    int get_height() const { return height_; }
    int get_canvas_offset_x() const { return (width_ > 256) ? ((width_ - 256) / 2) : 0; }
    int get_canvas_offset_y() const { return (height_ > 240) ? ((height_ - 240) / 2) : 0; }

    // Map & Entity Rasterizers reading real NES CHR banks
    void draw_map(const MapEngine& map, const DataLoader& loader, int center_x, int center_y);
    void draw_player(const PartyCharacter& lead_char, const DataLoader& loader, Direction facing, VehicleType vehicle = VehicleType::WALK, uint8_t map_id = 0, bool is_overworld = false);
    void draw_npc(const MapNPC& npc, int camera_x, int camera_y, const DataLoader& loader, uint8_t map_id = 0, bool is_overworld = false);
    void draw_npc(int tile_x, int tile_y, int camera_x, int camera_y, const DataLoader& loader, uint32_t color = 0xFF40E0D0);

    // Full Battle Visual Engine
    void draw_battle(const BattleEngine& battle, const GameSaveData& save_data, const DataLoader& loader);

    // Title Screen, Presets & Party Creation Rasterizers
    void draw_intro_story(const IntroEngine& intro, const DataLoader* loader = nullptr);
    void draw_title_screen(const IntroEngine& intro, bool has_save_file, bool has_suspend_save = false, const DataLoader* loader = nullptr);
    void draw_preset_selection(const IntroEngine& intro);
    void draw_custom_config(const IntroEngine& intro, const QoLSettings* qol);
    void draw_party_creation(const IntroEngine& intro, const DataLoader& loader);
    void draw_name_input_screen(const IntroEngine& intro);

    // Cinematic & 15-Puzzle Rasterizers
    void draw_cutscene(const CutsceneEngine& cutscene, const DataLoader& loader);
    void draw_puzzle(const MiniGameEngine& minigame, const DataLoader& loader);

    // Field Menu & Sub-Screens
    void draw_main_menu(const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader);
    void draw_item_menu(const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader);
    void draw_equip_menu(const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader);
    void draw_magic_menu(const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader);
    void draw_status_menu(const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader);
    void draw_config_menu(const MenuEngine& menu, const QoLSettings* qol, const InputManager* input = nullptr);
    void draw_bestiary_screen(const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader);
    void draw_world_map_screen(const DataLoader& loader, int player_x, int player_y);
    void draw_world_map_screen(const DataLoader& loader, const GameSaveData& save_data);
    void draw_shop(const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader);
    void draw_dialogue_box(const std::string& page_text, bool has_more_pages = false, int page = 0, int total_pages = 1);

    // Non-intrusive HUD Overlays (US-1.1) & Legacy Sidebars
    void render_minimap_overlay(const GameSaveData& save_data, const MapEngine& map, const AutoMap& automap, const QoLSettings* qol);
    void render_widescreen_sidebars(const GameSaveData& save_data, const MapEngine& map, const AutoMap& automap, const QoLSettings* qol);

    // CHR Tile Rasterizer
    void draw_chr_tile(int px, int py, const PixelBuffer8x8& tile);

private:
    int width_ = 480;
    int height_ = 270;
    std::vector<uint32_t> buffer_;
    uint64_t frame_counter_ = 0;

    void draw_rect(int px, int py, int pw, int ph, uint32_t color);
};

} // namespace ff1

#endif // RENDERER_HPP
