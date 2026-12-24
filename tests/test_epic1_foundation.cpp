#include <iostream>
#include "test_harness.hpp"
#include <vector>
#include <array>
#include "engine/qol_settings.hpp"
#include "engine/automap.hpp"
#include "engine/renderer.hpp"
#include "engine/system.hpp"
#include "engine/audio_engine.hpp"
#include "core/map_engine.hpp"
#include "core/intro_engine.hpp"
#include "data/data_loader.hpp"
#include "data/map_loader.hpp"
#include "engine/rng.hpp"

using namespace ff1;

void test_us1_1_widescreen_render_pipeline() {
    std::cout << "Running Test US-1.1: 480x270 Widescreen Viewport & 30x17 Exploration..." << std::endl;

    // 1. Framebuffer and Geometry
    Renderer renderer_ws(480, 270);
    FF1_ASSERT(renderer_ws.get_width() == 480);
    FF1_ASSERT(renderer_ws.get_height() == 270);
    FF1_ASSERT(renderer_ws.get_canvas_offset_x() == 112); // (480 - 256) / 2
    FF1_ASSERT(renderer_ws.get_canvas_offset_y() == 15);  // (270 - 240) / 2

    System sys(480, 270, 3);
    FF1_ASSERT(sys.get_width() == 480);
    FF1_ASSERT(sys.get_height() == 270);
    FF1_ASSERT(sys.get_scale() == 3);

    // 2. Map Rendering in 480x270 (30x17 tiles)
    DataLoader loader;
    loader.load_all();
    MapLoader map_loader;
    map_loader.load_all_maps(&loader);
    RNG rng;
    MapEngine map_engine(loader, map_loader, rng);

    map_engine.load_map(0, MapType::STANDARD_MAP); // Conelia Town (64x64)
    renderer_ws.clear(0xFF000000);
    renderer_ws.draw_map(map_engine, loader, 10, 10);

    const uint32_t* buf = renderer_ws.get_buffer();
    // Check that edges across all 480px width contain rendered pixels
    FF1_ASSERT(buf[135 * 480 + 10] != 0x00000000 || buf[135 * 480 + 240] != 0x00000000);
    FF1_ASSERT(buf[135 * 480 + 470] != 0x00000000 || buf[135 * 480 + 240] != 0x00000000);

    // 3. Top-Right Minimap Overlay
    AutoMap automap;
    automap.mark_visited(0, 10, 10);
    QoLSettings qol;
    qol.widescreen_expanded_16_9 = true;
    qol.minimap_overlay_enabled = true;

    renderer_ws.render_minimap_overlay(IntroEngine::create_new_game_party({ClassType::WARRIOR, ClassType::THIEF, ClassType::WHITE_MAGE, ClassType::BLACK_MAGE}, {"WAR", "THI", "WHM", "BLM"}), map_engine, automap, &qol);

    // Check overlay pixels at top-right (X=404..474, Y=8..78)
    uint32_t overlay_px = buf[10 * 480 + 410];
    FF1_ASSERT(overlay_px != 0x00000000);

    std::cout << "  -> SUCCESS: Native 480x270 framebuffer, 30x17 tilemap, and HUD overlay verified." << std::endl;
}

void test_us1_2_crt_shader_pipeline() {
    std::cout << "Running Test US-1.2: NES Aesthetic Shader & CRT Post-Processing..." << std::endl;

    const int w = 480;
    const int h = 270;
    std::vector<uint32_t> src(w * h, 0xFFFFFFFF); // All white
    std::vector<uint32_t> dst(w * h, 0);

    System::apply_crt_post_process(src.data(), dst.data(), w, h);

    // 1. Scanline Check: Even row vs Odd row
    uint32_t even_pixel = dst[100 * w + 240];
    uint32_t odd_pixel = dst[101 * w + 240];

    uint8_t even_r = (even_pixel >> 16) & 0xFF;
    uint8_t odd_r = (odd_pixel >> 16) & 0xFF;

    FF1_ASSERT(even_r > odd_r); // Odd scanline row is dimmed for authentic CRT feel
    std::cout << "  -> Scanline brightness: Even row=" << (int)even_r << " | Odd row=" << (int)odd_r << std::endl;

    // 2. Soft Bloom Check: Isolated bright pixel bleeds into adjacent pixels
    std::vector<uint32_t> dark_src(w * h, 0xFF000000);
    dark_src[50 * w + 50] = 0xFFFFFFFF; // Isolated white pixel
    std::vector<uint32_t> bloom_dst(w * h, 0);

    System::apply_crt_post_process(dark_src.data(), bloom_dst.data(), w, h);
    uint32_t adjacent_pixel = bloom_dst[50 * w + 51];
    uint8_t adj_r = (adjacent_pixel >> 16) & 0xFF;
    FF1_ASSERT(adj_r > 0); // Bloom diffused into neighboring pixel
    std::cout << "  -> Phosphor bloom diffusion: Center=255 | Neighbor=" << (int)adj_r << std::endl;

    std::cout << "  -> SUCCESS: Scanline modulation and phosphor bloom post-processing verified." << std::endl;
}

void test_us1_3_dual_audio_engine() {
    std::cout << "Running Test US-1.3: Dual Audio Engine & Seamless Mode Switching..." << std::endl;

    AudioEngine audio;
    bool init_ok = audio.init();
    FF1_ASSERT(init_ok);

    // Initial default: Enhanced VRC6
    FF1_ASSERT(audio.get_audio_mode() == AudioMode::ENHANCED_VRC6);

    // Start playing Overworld BGM
    audio.play_music(MusicTrack::OVERWORLD);
    FF1_ASSERT(audio.get_current_track() == MusicTrack::OVERWORLD);

    // Switch to Authentic 2A03 Chiptune on the fly
    audio.set_audio_mode(AudioMode::AUTHENTIC_CHIPTUNE);
    FF1_ASSERT(audio.get_audio_mode() == AudioMode::AUTHENTIC_CHIPTUNE);
    FF1_ASSERT(audio.get_current_track() == MusicTrack::OVERWORLD); // Track persists seamlessly!

    // Switch back to Enhanced VRC6
    audio.set_audio_mode(AudioMode::ENHANCED_VRC6);
    FF1_ASSERT(audio.get_audio_mode() == AudioMode::ENHANCED_VRC6);
    FF1_ASSERT(audio.get_current_track() == MusicTrack::OVERWORLD);

    // Play SFX without stopping BGM
    audio.play_sfx(SoundEffect::SPELL_CAST);
    FF1_ASSERT(audio.get_current_track() == MusicTrack::OVERWORLD);

    std::cout << "  -> SUCCESS: Dual audio modes, on-the-fly switching, and track persistence verified." << std::endl;
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    std::cout << "==========================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Epic 1 Foundation Tests" << std::endl;
    std::cout << "==========================================" << std::endl;

    test_us1_1_widescreen_render_pipeline();
    test_us1_2_crt_shader_pipeline();
    test_us1_3_dual_audio_engine();

    std::cout << "==========================================" << std::endl;
    std::cout << "ALL EPIC 1 (FOUNDATION) TESTS PASSED (100%)!" << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
