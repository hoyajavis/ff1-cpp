#ifndef MENU_RENDERER_HPP
#define MENU_RENDERER_HPP

#include "ui/pixel_surface.hpp"
#include "data/game_types.hpp"
#include "state/save_system.hpp"
#include <cstdint>

namespace ff1 {

class MenuEngine;
class DataLoader;
class InputManager;
struct QoLSettings;

class MenuRenderer {
public:
    static void draw_main_menu(PixelSurface& surface, const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader);
    static void draw_item_menu(PixelSurface& surface, const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader);
    static void draw_equip_menu(PixelSurface& surface, const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader);
    static void draw_magic_menu(PixelSurface& surface, const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader);
    static void draw_status_menu(PixelSurface& surface, const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader);
    static void draw_world_map_screen(PixelSurface& surface, uint64_t frame_counter, const DataLoader& loader, int player_x, int player_y);
    static void draw_world_map_screen(PixelSurface& surface, uint64_t frame_counter, const DataLoader& loader, const GameSaveData& save_data);
    static void draw_title_banner(PixelSurface& surface, const DataLoader& loader, int x, int y);
    static void draw_shop(PixelSurface& surface, const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader);
    static void draw_config_menu(PixelSurface& surface, const MenuEngine& menu, const QoLSettings* qol, const InputManager* input = nullptr);
    static void draw_bestiary_screen(PixelSurface& surface, const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader);
};

} // namespace ff1

#endif // MENU_RENDERER_HPP
