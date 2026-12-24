#include "engine/battle_renderer.hpp"
#include "ui/font.hpp"
#include "engine/ui_renderer.hpp"
#include "core/battle_engine.hpp"
#include "engine/rng.hpp"
#include "data/data_loader.hpp"
#include "test_harness.hpp"
#include <iostream>
#include <vector>

using namespace ff1;

void test_magic_orb_glyph() {
    std::cout << "Running Test: Magic Orb Glyph Rendering..." << std::endl;
    std::vector<uint32_t> buf(8 * 8, 0);
    PixelSurface surf(buf.data(), buf.size(), 8, 8, 8, 0, 0);

    std::string s = std::string(1, Font::GLYPH_MAGIC_ORB);
    Font::draw_string_px(surf, 0, 0, s, 0xFF58A6FF);

    int active_pixels = 0;
    for (uint32_t p : buf) {
        if (p == 0xFF58A6FF) active_pixels++;
    }
    // Glyph bitmask: 0x3C, 0x66, 0xDB, 0xDB, 0xFC, 0x7E, 0x3C, 0x00 -> 36 active bits
    FF1_ASSERT(active_pixels == 36 && "Magic Orb glyph must render exactly 36 active pixels");
    std::cout << "  -> SUCCESS: Magic Orb glyph verified (36 pixels rendered in mana cyan)." << std::endl;
}

void test_battle_ui_4_3_boundaries_and_colors() {
    std::cout << "Running Test: Classic 4:3 Mode Panel Boundaries & Color Hierarchy..." << std::endl;

    DataLoader loader;
    bool data_ok = loader.load_all();
    FF1_ASSERT(data_ok);

    RNG rng;
    BattleEngine battle(loader, rng, true);
    GameSaveData save;

    // Hero 0: Fighter/Warrior, Healthy (100% HP), Non-caster
    save.party[0].char_class = ClassType::WARRIOR;
    save.party[0].name = "FHTR";
    save.party[0].stats.hp = 250;
    save.party[0].stats.max_hp = 250;
    save.party[0].status_ailments = 0;

    // Hero 1: Thief, Caution Wounded (40% HP), Non-caster
    save.party[1].char_class = ClassType::THIEF;
    save.party[1].name = "THIF";
    save.party[1].stats.hp = 72;
    save.party[1].stats.max_hp = 180;
    save.party[1].status_ailments = 0;

    // Hero 2: White Mage, Critical Alarm (15% HP), Caster with charges
    save.party[2].char_class = ClassType::WHITE_MAGE;
    save.party[2].name = "WMAG";
    save.party[2].stats.hp = 21;
    save.party[2].stats.max_hp = 140;
    save.party[2].stats.mp[0] = 3;
    save.party[2].stats.mp[1] = 2;
    save.party[2].stats.mp[2] = 1;
    save.party[2].status_ailments = 0;

    // Hero 3: Black Mage, Dead (0 HP), Caster with charges
    save.party[3].char_class = ClassType::BLACK_MAGE;
    save.party[3].name = "BMAG";
    save.party[3].stats.hp = 0;
    save.party[3].stats.max_hp = 120;
    save.party[3].stats.mp[0] = 2;
    save.party[3].stats.mp[1] = 1;
    save.party[3].status_ailments = Status::DEAD;

    // Start battle
    battle.start_battle(save, 1, 0x3D, MapType::OVERWORLD);

    // Render on 256x240 classic surface
    std::vector<uint32_t> buf(256 * 240, 0);
    PixelSurface surf(buf.data(), buf.size(), 256, 240, 256, 0, 0);

    BattleRenderer::draw_battle(surf, 0, battle, save, loader);

    // Verify right-side boundary: NO pixel in the party panel can exceed X = 248 (box right border is 249)
    // Party panel is Y = 152 to 235, X = 128 to 249
    for (int y = 152; y < 236; ++y) {
        for (int x = 249; x < 256; ++x) {
            uint32_t p = surf.get_pixel(x, y);
            FF1_ASSERT(p != 0xFF3FB950 && p != 0xFFE5C07B && p != 0xFFFF6B6B && p != 0xFF58A6FF);
        }
    }

    // Verify Line 2 on Fighter (Hero 0) has NO magic orb or charge digits
    // Hero 0 by = 152 + 4 = 156, Line 2 is y = 165..172
    bool hero0_has_line2 = false;
    for (int y = 165; y <= 172; ++y) {
        for (int x = 129; x < 248; ++x) {
            uint32_t p = surf.get_pixel(x, y);
            if (p == 0xFF58A6FF || p == 0xFFF0F6FC) {
                hero0_has_line2 = true;
            }
        }
    }
    FF1_ASSERT(!hero0_has_line2 && "Non-caster Fighter must have a clean blank Line 2");

    // Verify Line 2 on White Mage (Hero 2) HAS magic orb (cyan) and charges
    // Hero 2 by = 152 + 4 + 2 * 19 = 194, Line 2 is y = 203..210
    bool hero2_has_orb = false;
    for (int y = 203; y <= 210; ++y) {
        for (int x = 129; x < 150; ++x) {
            if (surf.get_pixel(x, y) == 0xFF58A6FF) {
                hero2_has_orb = true;
            }
        }
    }
    FF1_ASSERT(hero2_has_orb && "White Mage Line 2 must render Magic Orb glyph in mana cyan");

    std::cout << "  -> SUCCESS: Classic 4:3 mode verified with zero clipping and clean non-caster blanks." << std::endl;
}

void test_battle_ui_16_9_widescreen() {
    std::cout << "Running Test: Modern 16:9 Widescreen Mode..." << std::endl;

    DataLoader loader;
    loader.load_all();

    RNG rng;
    BattleEngine battle(loader, rng, true);
    GameSaveData save;

    save.party[0].char_class = ClassType::WARRIOR;
    save.party[0].name = "FHTR";
    save.party[0].stats.hp = 250;
    save.party[0].stats.max_hp = 250;

    save.party[2].char_class = ClassType::WHITE_MAGE;
    save.party[2].name = "WMAG";
    save.party[2].stats.hp = 140;
    save.party[2].stats.max_hp = 140;
    save.party[2].stats.mp[0] = 3;

    battle.start_battle(save, 1, 0x3D, MapType::OVERWORLD);

    std::vector<uint32_t> buf(480 * 270, 0);
    PixelSurface surf(buf.data(), buf.size(), 480, 270, 480, 0, 0);

    BattleRenderer::draw_battle(surf, 0, battle, save, loader);

    // Verify panel boundary: panel is X = 248 to 473, Y = 175 to 266
    for (int y = 175; y < 266; ++y) {
        for (int x = 473; x < 480; ++x) {
            uint32_t p = surf.get_pixel(x, y);
            FF1_ASSERT(p != 0xFF3FB950 && p != 0xFF58A6FF);
        }
    }

    std::cout << "  -> SUCCESS: Modern 16:9 widescreen layout verified." << std::endl;
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    std::cout << "==========================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Battle UI Overhaul Tests" << std::endl;
    std::cout << "==========================================" << std::endl;

    test_magic_orb_glyph();
    test_battle_ui_4_3_boundaries_and_colors();
    test_battle_ui_16_9_widescreen();

    std::cout << "==========================================" << std::endl;
    std::cout << "ALL BATTLE UI OVERHAUL TESTS PASSED (100%)!" << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
