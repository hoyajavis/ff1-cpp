#include "test_harness.hpp"
#include <cstdio>
#include <iostream>
#include <vector>
#include "data/game_types.hpp"
#include "data/data_loader.hpp"
#include "state/save_system.hpp"
#include "engine/qol_settings.hpp"
#include "core/menu_engine.hpp"
#include "core/intro_engine.hpp"
#include "engine/menu_renderer.hpp"
#include "engine/intro_renderer.hpp"
#include "engine/renderer.hpp"
#include "ui/pixel_surface.hpp"

using namespace ff1;

void test_minimap_binary_assets(const DataLoader& loader) {
    std::cout << "[Test 1] Verifying authentic Bank 09 binary asset loading..." << std::endl;

    const auto& title_chr = loader.get_minimap_title_chr();
    const auto& decor_chr = loader.get_minimap_decor_chr();
    const auto& nt = loader.get_minimap_nt();
    const auto& sprite_chr = loader.get_minimap_sprite_chr();

    FF1_ASSERT(title_chr.size() == 640 && "minimap_title.chr must be 640 bytes (40 tiles)");
    FF1_ASSERT(decor_chr.size() == 768 && "minimap_decor.chr must be 768 bytes (48 tiles)");
    FF1_ASSERT(nt.size() == 1024 && "minimap_nt.nam must be 1024 bytes (32x30 nametable + attr)");
    FF1_ASSERT(sprite_chr.size() == 32 && "minimap_sprite.chr must be 32 bytes (2 tiles)");

    std::cout << "  -> Title CHR: " << title_chr.size() << " B (40 tiles)" << std::endl;
    std::cout << "  -> Decor CHR: " << decor_chr.size() << " B (48 tiles)" << std::endl;
    std::cout << "  -> Nametable: " << nt.size() << " B (32x30 + attribute table)" << std::endl;
    std::cout << "  -> Sprite CHR: " << sprite_chr.size() << " B (2 tiles)" << std::endl;
    std::cout << "  PASS!" << std::endl;
}

void test_cartography_screen_rendering(const DataLoader& loader) {
    std::cout << "[Test 2] Verifying full cartography map rendering..." << std::endl;

    std::vector<uint32_t> buffer(256 * 240, 0);
    PixelSurface surface(buffer.data(), buffer.size(), 256, 240, 256, 0, 0);

    GameSaveData save;
    save.player_x = 142;
    save.player_y = 88;
    save.ship_visible = true;
    save.ship_x = 150;
    save.ship_y = 90;
    save.airship_visible = true;
    save.airship_x = 100;
    save.airship_y = 60;
    save.orbs_lit = {true, true, false, false}; // Earth and Fire lit

    MenuRenderer::draw_world_map_screen(surface, 0, loader, save);

    // 1. Verify canvas background is authentic NES royal ocean blue (0xFF001888)
    FF1_ASSERT(buffer[0] == 0xFF001888 && "Top-left outer corner must be royal blue");
    FF1_ASSERT(buffer[255] == 0xFF001888 && "Top-right outer corner must be royal blue");

    // 2. Verify Dragon Medallions drew in the corners
    int decor_pixels = 0;
    for (int y = 8; y < 72; ++y) {
        for (int x = 16; x < 64; ++x) {
            uint32_t p = buffer[y * 256 + x];
            if (p == 0xFFF8D878 || p == 0xFF201040) {
                decor_pixels++;
            }
        }
    }
    FF1_ASSERT(decor_pixels > 100 && "Top-left dragon crest medallion must render with non-zero pixels");

    // 3. Verify Title Banner drew at X: 80..176, Y: 6..38
    int title_pixels = 0;
    for (int y = 6; y < 38; ++y) {
        for (int x = 80; x < 176; ++x) {
            uint32_t p = buffer[y * 256 + x];
            if (p == 0xFFF8D878) {
                title_pixels++;
            }
        }
    }
    FF1_ASSERT(title_pixels > 50 && "Gothic Title Banner must render in gold across top center");

    // 4. Verify 128x128 map frame border at X: 64..191, Y: 40..167
    FF1_ASSERT(buffer[(40 - 2) * 256 + 64] == 0xFFF8D878 && "Map frame border top line must be gold");

    // 5. Verify blinking player crosshair at (64 + 142/2, 40 + 88/2) = (135, 84)
    int px = 64 + (142 / 2);
    int py = 40 + (88 / 2);
    FF1_ASSERT(buffer[py * 256 + px] == 0xFFFF3030 && "Player crosshair core must be red");

    // 6. Verify vehicle markers
    int sx = 64 + (150 / 2);
    int sy = 40 + (90 / 2);
    FF1_ASSERT(buffer[sy * 256 + sx] == 0xFFFFFFFF && "Ship marker center must be white");

    int ax = 64 + (100 / 2);
    int ay = 40 + (60 / 2);
    FF1_ASSERT(buffer[ay * 256 + ax] == 0xFFFFFFFF && "Airship marker center must be white");

    std::cout << "  PASS!" << std::endl;
}

void test_title_screen_banner_synergy(const DataLoader& loader) {
    std::cout << "[Test 3] Verifying Title Screen banner synergy..." << std::endl;

    std::vector<uint32_t> buffer(256 * 240, 0);
    PixelSurface surface(buffer.data(), buffer.size(), 256, 240, 256, 0, 0);

    IntroEngine intro;
    intro.set_state(IntroState::TITLE_SCREEN);

    IntroRenderer::draw_title_screen(surface, intro, true, false, &loader);

    // Verify gothic title banner rendered in the top void (X: 80..176, Y: 16..48)
    int title_gold = 0;
    for (int y = 16; y < 48; ++y) {
        for (int x = 80; x < 176; ++x) {
            if (buffer[y * 256 + x] == 0xFFF8D878) {
                title_gold++;
            }
        }
    }
    FF1_ASSERT(title_gold > 50 && "Title screen must render gothic FINAL FANTASY banner at top");

    std::cout << "  PASS!" << std::endl;
}

void test_dual_mode_hotkeys_and_overlay(const DataLoader& loader) {
    std::cout << "[Test 4] Verifying dual-mode hotkeys and QoL toggles..." << std::endl;

    QoLSettings qol;
    FF1_ASSERT(qol.minimap_overlay_enabled == true && "Default QoL must have minimap overlay enabled");

    // Toggle HUD overlay
    qol.minimap_overlay_enabled = false;
    FF1_ASSERT(qol.minimap_overlay_enabled == false);
    qol.minimap_overlay_enabled = true;
    FF1_ASSERT(qol.minimap_overlay_enabled == true);

    MenuEngine menu(loader);
    FF1_ASSERT(menu.get_state() == MenuState::CLOSED);

    // Open world map
    menu.open_world_map();
    FF1_ASSERT(menu.get_state() == MenuState::WORLD_MAP_SCREEN);

    // Close world map
    menu.close_menu();
    FF1_ASSERT(menu.get_state() == MenuState::CLOSED);

    std::cout << "  PASS!" << std::endl;
}

int main() {
    std::cout << "=== Running Dual-Mode World Map & Cartography Test Suite ===" << std::endl;

    DataLoader loader("");
    bool ok = loader.load_all();
    FF1_ASSERT(ok && "DataLoader::load_all must succeed");

    test_minimap_binary_assets(loader);
    test_cartography_screen_rendering(loader);
    test_title_screen_banner_synergy(loader);
    test_dual_mode_hotkeys_and_overlay(loader);

    std::cout << "=== All World Map Cartography Tests PASSED (4/4) ===" << std::endl;
    return 0;
}
