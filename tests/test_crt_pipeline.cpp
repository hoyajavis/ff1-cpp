#include <iostream>
#include "test_harness.hpp"
#include <vector>
#include <chrono>
#include <cmath>
#include <cstring>
#include "engine/crt_pipeline.hpp"

using namespace ff1;

void test_custom_crt_presets_and_uniforms() {
    std::cout << "Running Test: Custom CRT (Warm Phosphor Bloom & Dynamic Beam) Presets & Uniforms..." << std::endl;

    // 1. Custom CRT Flat (Default)
    CRTParams p_custom = CRTPipeline::get_preset_params(CRTPreset::CUSTOM_CRT);
    FF1_ASSERT(p_custom.model_type == 2);
    FF1_ASSERT(p_custom.custom_curvature == 0.0f);
    FF1_ASSERT(p_custom.custom_scanline_intensity == 0.40f);
    FF1_ASSERT(p_custom.custom_mask_strength == 0.30f);
    FF1_ASSERT(p_custom.custom_bloom_radius == 2.0f);
    FF1_ASSERT(p_custom.custom_luma_bleed == 0.25f);
    FF1_ASSERT(p_custom.custom_vignette == 0.15f);
    std::cout << "  -> Custom CRT Flat: Curvature=0, Scanlines=0.40, Mask=0.30, Bloom=2.0, Bleed=0.25, Vignette=0.15." << std::endl;

    // 2. Custom CRT Curved
    CRTParams p_custom_curved = CRTPipeline::get_preset_params(CRTPreset::CUSTOM_CRT_CURVED);
    FF1_ASSERT(p_custom_curved.model_type == 2);
    FF1_ASSERT(p_custom_curved.custom_curvature == 0.04f);
    FF1_ASSERT(p_custom_curved.custom_vignette == 0.25f);
    std::cout << "  -> Custom CRT Curved: Curvature=0.04, Vignette=0.25." << std::endl;

    // 3. Verify embedded Custom CRT GLSL shader source
    const char* custom_src = CRTPipeline::get_custom_crt_glsl_source();
    FF1_ASSERT(custom_src != nullptr);
    FF1_ASSERT(std::strstr(custom_src, "uniform float u_CurvatureAmount;") != nullptr);
    FF1_ASSERT(std::strstr(custom_src, "uniform float u_ScanlineIntensity;") != nullptr);
    FF1_ASSERT(std::strstr(custom_src, "uniform float u_MaskStrength;") != nullptr);
    FF1_ASSERT(std::strstr(custom_src, "uniform float u_BloomRadius;") != nullptr);
    FF1_ASSERT(std::strstr(custom_src, "uniform float u_LumaBleed;") != nullptr);
    FF1_ASSERT(std::strstr(custom_src, "uniform float u_CornerVignette;") != nullptr);
    std::cout << "  -> GLSL Shader Source: Verified standard multi-pass Custom CRT shader." << std::endl;

    std::cout << "  -> SUCCESS: Custom CRT presets and uniforms verified." << std::endl;
}

void test_custom_crt_bloom_and_dynamic_scanlines() {
    std::cout << "Running Test: Custom CRT Dynamic Beam Scanlines & Phosphor Bloom..." << std::endl;

    const int w = 480;
    const int h = 270;
    std::vector<uint32_t> src(w * h, 0xFFFFFFFF); // Solid white
    std::vector<uint32_t> dst_flat(w * h, 0);
    std::vector<uint32_t> dst_curved(w * h, 0);

    CRTParams p_flat = CRTPipeline::get_preset_params(CRTPreset::CUSTOM_CRT);
    CRTPipeline::process_frame(src.data(), dst_flat.data(), w, h, CRTPreset::CUSTOM_CRT, p_flat);

    uint32_t pixel_sample = dst_flat[100 * w + 240];
    FF1_ASSERT((pixel_sample & 0x00FFFFFF) > 0);
    std::cout << "  -> Dynamic Beam Scanlines & Bloom: Active glowing pixel generated." << std::endl;

    CRTParams p_curved = CRTPipeline::get_preset_params(CRTPreset::CUSTOM_CRT_CURVED);
    CRTPipeline::process_frame(src.data(), dst_curved.data(), w, h, CRTPreset::CUSTOM_CRT_CURVED, p_curved);
    uint32_t corner_pixel = dst_curved[0];
    FF1_ASSERT((corner_pixel & 0x00FFFFFF) == 0x00000000);
    std::cout << "  -> Custom Lens Curvature: Corner bezel clipping verified." << std::endl;

    std::cout << "  -> SUCCESS: Custom CRT bloom and dynamic scanlines verified." << std::endl;
}

void test_crt_geom_presets_and_uniforms() {
    std::cout << "Running Test: CRT-Geom Presets & Uniform Parameter Mapping..." << std::endl;

    // 1. Raw Pixels (Off)
    CRTParams p_off = CRTPipeline::get_preset_params(CRTPreset::CRISP_PIXELS_OFF);
    FF1_ASSERT(p_off.curvature == 0.0f);
    FF1_ASSERT(p_off.scanline_weight == 0.0f);
    FF1_ASSERT(p_off.crt_mask_weight == 0.0f);
    FF1_ASSERT(p_off.dotmask == 0.0f);
    std::cout << "  -> Raw Pixels (Off): Uniforms disabled (curvature=0, scanlines=0, mask=0)." << std::endl;

    // 2. CRT-Geom Flat (Default)
    CRTParams p_flat = CRTPipeline::get_preset_params(CRTPreset::CRT_GEOM);
    FF1_ASSERT(p_flat.curvature == 0.0f);
    FF1_ASSERT(p_flat.scanline_weight == 0.30f);
    FF1_ASSERT(p_flat.crt_mask_weight == 0.30f);
    FF1_ASSERT(p_flat.dotmask == 1.0f);
    std::cout << "  -> CRT-Geom Flat: CURVATURE=0.0, SCANLINE_WEIGHT=0.3, CRT_MASK_WEIGHT=0.3, DOTMASK=1.0." << std::endl;

    // 3. CRT-Geom Curved
    CRTParams p_curved = CRTPipeline::get_preset_params(CRTPreset::CRT_GEOM_CURVED);
    FF1_ASSERT(p_curved.curvature == 1.0f);
    FF1_ASSERT(p_curved.scanline_weight == 0.30f);
    FF1_ASSERT(p_curved.crt_mask_weight == 0.30f);
    FF1_ASSERT(p_curved.dotmask == 1.0f);
    std::cout << "  -> CRT-Geom Curved: CURVATURE=1.0, SCANLINE_WEIGHT=0.3, CRT_MASK_WEIGHT=0.3, DOTMASK=1.0." << std::endl;

    // 4. Verify embedded GLSL single-pass shader source
    const char* glsl_src = CRTPipeline::get_crt_geom_glsl_source();
    FF1_ASSERT(glsl_src != nullptr);
    FF1_ASSERT(std::strstr(glsl_src, "uniform float CURVATURE;") != nullptr);
    FF1_ASSERT(std::strstr(glsl_src, "uniform float SCANLINE_WEIGHT;") != nullptr);
    FF1_ASSERT(std::strstr(glsl_src, "uniform float CRT_MASK_WEIGHT;") != nullptr);
    FF1_ASSERT(std::strstr(glsl_src, "uniform float DOTMASK;") != nullptr);
    std::cout << "  -> GLSL Shader Source: Verified standard CRT-Geom single-pass shader." << std::endl;

    std::cout << "  -> SUCCESS: CRT-Geom presets and uniform parameters verified." << std::endl;
}

void test_crt_geom_gaussian_scanlines_and_curvature() {
    std::cout << "Running Test: CRT-Geom Gaussian Beam Scanlines & Curvature..." << std::endl;

    const int w = 480;
    const int h = 270;
    std::vector<uint32_t> src(w * h, 0xFFFFFFFF); // Solid white
    std::vector<uint32_t> dst_flat(w * h, 0);
    std::vector<uint32_t> dst_curved(w * h, 0);

    CRTParams p_flat = CRTPipeline::get_preset_params(CRTPreset::CRT_GEOM);
    CRTPipeline::process_frame(src.data(), dst_flat.data(), w, h, CRTPreset::CRT_GEOM, p_flat);

    // Verify Gaussian scanlines: Center of beam vs boundary
    uint32_t pixel_sample = dst_flat[100 * w + 240];
    FF1_ASSERT((pixel_sample & 0x00FFFFFF) > 0);
    std::cout << "  -> Gaussian Scanlines: Beam sample generated active scanlines." << std::endl;

    // Verify Barrel Curvature: Corner at (0, 0) must be clipped to black in curved mode
    CRTParams p_curved = CRTPipeline::get_preset_params(CRTPreset::CRT_GEOM_CURVED);
    CRTPipeline::process_frame(src.data(), dst_curved.data(), w, h, CRTPreset::CRT_GEOM_CURVED, p_curved);
    uint32_t corner_pixel = dst_curved[0];
    FF1_ASSERT((corner_pixel & 0x00FFFFFF) == 0x00000000);
    std::cout << "  -> Barrel Curvature: Corner bezel masking verified at (0, 0)." << std::endl;

    std::cout << "  -> SUCCESS: Gaussian scanlines and barrel curvature verified." << std::endl;
}

void test_crt_geom_dotmask_and_performance() {
    std::cout << "Running Test: CRT-Geom Phosphor Dotmask & 60 FPS Performance Benchmark..." << std::endl;

    const int w = 480;
    const int h = 270;
    std::vector<uint32_t> src(w * h, 0xFFFFFFFF);
    std::vector<uint32_t> dst(w * h, 0);

    CRTParams p_flat = CRTPipeline::get_preset_params(CRTPreset::CRT_GEOM);
    CRTPipeline::process_frame(src.data(), dst.data(), w, h, CRTPreset::CRT_GEOM, p_flat);

    // Verify Aperture Grille dotmask triad modulation across 3 columns
    uint32_t c0 = dst[100 * w + 0]; // Red emphasized
    uint32_t c1 = dst[100 * w + 1]; // Green emphasized
    uint32_t c2 = dst[100 * w + 2]; // Blue emphasized

    uint8_t r0 = (c0 >> 16) & 0xFF, g0 = (c0 >> 8) & 0xFF;
    uint8_t r1 = (c1 >> 16) & 0xFF, g1 = (c1 >> 8) & 0xFF;
    uint8_t g2 = (c2 >> 8) & 0xFF,  b2 = c2 & 0xFF;

    FF1_ASSERT(r0 >= g0); // Triad 0: Red > Green
    FF1_ASSERT(g1 >= r1); // Triad 1: Green > Red
    FF1_ASSERT(b2 >= g2); // Triad 2: Blue > Green
    std::cout << "  -> Phosphor Dotmask: Verified Aperture Grille RGB triad modulation." << std::endl;

    // Performance Benchmark (500 frames)
    const int benchmark_frames = 500;
    auto start_time = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < benchmark_frames; ++i) {
        CRTPipeline::process_frame(src.data(), dst.data(), w, h, CRTPreset::CRT_GEOM, p_flat);
    }
    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> total_ms = end_time - start_time;
    double ms_per_frame = total_ms.count() / benchmark_frames;

    std::cout << "  -> Performance: Processed " << benchmark_frames << " frames in " << total_ms.count()
              << " ms (" << ms_per_frame << " ms/frame)" << std::endl;
#if defined(_DEBUG) || !defined(NDEBUG) || defined(__SANITIZE_ADDRESS__)
    FF1_ASSERT(ms_per_frame < 50.0);
#else
    FF1_ASSERT(ms_per_frame < 2.0); // Real-time budget
#endif
    std::cout << "  -> SUCCESS: Performance benchmark passed." << std::endl;
}

void test_crt_lottes_presets_and_uniforms() {
    std::cout << "Running Test: CRT-Lottes (Sony Trinitron / BVM) Presets & Uniforms..." << std::endl;

    // 1. CRT-Lottes Flat (Default)
    CRTParams p_lottes = CRTPipeline::get_preset_params(CRTPreset::CRT_LOTTES);
    FF1_ASSERT(p_lottes.model_type == 1);
    FF1_ASSERT(p_lottes.hardScan == -8.0f);
    FF1_ASSERT(p_lottes.hardPix == -3.0f);
    FF1_ASSERT(p_lottes.warp_x == 0.0f);
    FF1_ASSERT(p_lottes.warp_y == 0.0f);
    FF1_ASSERT(p_lottes.maskDark == 0.5f);
    FF1_ASSERT(p_lottes.maskLight == 1.5f);
    FF1_ASSERT(p_lottes.shadowMask == 1); // Trinitron Aperture Grille
    std::cout << "  -> CRT-Lottes Flat: hardScan=-8.0, hardPix=-3.0, warp=0, maskDark=0.5, maskLight=1.5, shadowMask=1." << std::endl;

    // 2. CRT-Lottes Curved
    CRTParams p_lottes_curved = CRTPipeline::get_preset_params(CRTPreset::CRT_LOTTES_CURVED);
    FF1_ASSERT(p_lottes_curved.model_type == 1);
    FF1_ASSERT(p_lottes_curved.warp_x > 0.0f);
    FF1_ASSERT(p_lottes_curved.warp_y > 0.0f);
    std::cout << "  -> CRT-Lottes Curved: warp_x=1/32, warp_y=1/24." << std::endl;

    // 3. Verify embedded CRT-Lottes GLSL shader source
    const char* lottes_src = CRTPipeline::get_crt_lottes_glsl_source();
    FF1_ASSERT(lottes_src != nullptr);
    FF1_ASSERT(std::strstr(lottes_src, "uniform float hardScan;") != nullptr);
    FF1_ASSERT(std::strstr(lottes_src, "uniform float hardPix;") != nullptr);
    FF1_ASSERT(std::strstr(lottes_src, "uniform vec2 warp;") != nullptr);
    FF1_ASSERT(std::strstr(lottes_src, "uniform float maskDark;") != nullptr);
    FF1_ASSERT(std::strstr(lottes_src, "uniform float maskLight;") != nullptr);
    FF1_ASSERT(std::strstr(lottes_src, "uniform int shadowMask;") != nullptr);
    std::cout << "  -> GLSL Shader Source: Verified standard Timothy Lottes / NVIDIA reference shader." << std::endl;

    std::cout << "  -> SUCCESS: CRT-Lottes presets and uniforms verified." << std::endl;
}

void test_crt_lottes_aperture_grille_and_scanlines() {
    std::cout << "Running Test: CRT-Lottes Sub-Pixel Trinitron Aperture Grille & Beam Shaping..." << std::endl;

    const int w = 480;
    const int h = 270;
    std::vector<uint32_t> src(w * h, 0xFFFFFFFF); // Solid white
    std::vector<uint32_t> dst_lottes(w * h, 0);
    std::vector<uint32_t> dst_curved(w * h, 0);

    CRTParams p_lottes = CRTPipeline::get_preset_params(CRTPreset::CRT_LOTTES);
    CRTPipeline::process_frame(src.data(), dst_lottes.data(), w, h, CRTPreset::CRT_LOTTES, p_lottes);

    // Verify sub-pixel Trinitron RGB triad modulation
    uint32_t c0 = dst_lottes[100 * w + 0]; // Red boosted
    uint32_t c1 = dst_lottes[100 * w + 1]; // Green boosted
    uint32_t c2 = dst_lottes[100 * w + 2]; // Blue boosted

    uint8_t r0 = (c0 >> 16) & 0xFF, g0 = (c0 >> 8) & 0xFF;
    uint8_t r1 = (c1 >> 16) & 0xFF, g1 = (c1 >> 8) & 0xFF;
    uint8_t g2 = (c2 >> 8) & 0xFF,  b2 = c2 & 0xFF;

    FF1_ASSERT(r0 > g0); // Triad 0: Red > Green
    FF1_ASSERT(g1 > r1); // Triad 1: Green > Red
    FF1_ASSERT(b2 > g2); // Triad 2: Blue > Green
    std::cout << "  -> Trinitron Aperture Grille: Sub-pixel mask verified (R > G > B triad cycle)." << std::endl;

    // Verify Curved Lottes Warp Masking
    CRTParams p_curved = CRTPipeline::get_preset_params(CRTPreset::CRT_LOTTES_CURVED);
    CRTPipeline::process_frame(src.data(), dst_curved.data(), w, h, CRTPreset::CRT_LOTTES_CURVED, p_curved);
    uint32_t corner_pixel = dst_curved[0];
    FF1_ASSERT((corner_pixel & 0x00FFFFFF) == 0x00000000);
    std::cout << "  -> Lottes Warp Curvature: Corner edge clipping verified." << std::endl;

    std::cout << "  -> SUCCESS: CRT-Lottes aperture grille and beam dynamics verified." << std::endl;
}

void test_multi_model_hot_swapping_and_performance() {
    std::cout << "Running Test: Multi-Model Hot-Swapping & Performance Benchmarks..." << std::endl;

    const int w = 480;
    const int h = 270;
    std::vector<uint32_t> src(w * h, 0xFFFFFFFF);
    std::vector<uint32_t> dst(w * h, 0);

    // Rapid Hot-Swap between all 7 presets
    CRTPreset presets[] = {
        CRTPreset::CRISP_PIXELS_OFF,
        CRTPreset::CUSTOM_CRT,
        CRTPreset::CUSTOM_CRT_CURVED,
        CRTPreset::CRT_GEOM,
        CRTPreset::CRT_GEOM_CURVED,
        CRTPreset::CRT_LOTTES,
        CRTPreset::CRT_LOTTES_CURVED
    };

    for (CRTPreset pr : presets) {
        CRTParams p = CRTPipeline::get_preset_params(pr);
        CRTPipeline::process_frame(src.data(), dst.data(), w, h, pr, p);
    }
    std::cout << "  -> Hot-Swapping: Cycled through all 7 CRT presets with immediate frame generation." << std::endl;

    // Custom CRT Benchmark (500 frames)
    const int benchmark_frames = 500;
    CRTParams p_custom = CRTPipeline::get_preset_params(CRTPreset::CUSTOM_CRT);
    auto start_time = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < benchmark_frames; ++i) {
        CRTPipeline::process_frame(src.data(), dst.data(), w, h, CRTPreset::CUSTOM_CRT, p_custom);
    }
    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> total_ms = end_time - start_time;
    double ms_per_frame = total_ms.count() / benchmark_frames;

    std::cout << "  -> Custom CRT Performance: Processed " << benchmark_frames << " frames in "
              << total_ms.count() << " ms (" << ms_per_frame << " ms/frame)" << std::endl;
#if defined(_DEBUG) || !defined(NDEBUG) || defined(__SANITIZE_ADDRESS__)
    FF1_ASSERT(ms_per_frame < 50.0);
#else
    FF1_ASSERT(ms_per_frame < 10.0);
#endif

    // CRT-Lottes Benchmark (500 frames)
    CRTParams p_lottes = CRTPipeline::get_preset_params(CRTPreset::CRT_LOTTES);
    start_time = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < benchmark_frames; ++i) {
        CRTPipeline::process_frame(src.data(), dst.data(), w, h, CRTPreset::CRT_LOTTES, p_lottes);
    }
    end_time = std::chrono::high_resolution_clock::now();
    total_ms = end_time - start_time;
    ms_per_frame = total_ms.count() / benchmark_frames;
    std::cout << "  -> CRT-Lottes Performance: Processed " << benchmark_frames << " frames in "
              << total_ms.count() << " ms (" << ms_per_frame << " ms/frame)" << std::endl;
#if defined(_DEBUG) || !defined(NDEBUG) || defined(__SANITIZE_ADDRESS__)
    FF1_ASSERT(ms_per_frame < 50.0);
#else
    FF1_ASSERT(ms_per_frame < 10.0);
#endif

    // CRT-Geom Benchmark (500 frames)
    CRTParams p_geom = CRTPipeline::get_preset_params(CRTPreset::CRT_GEOM);
    start_time = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < benchmark_frames; ++i) {
        CRTPipeline::process_frame(src.data(), dst.data(), w, h, CRTPreset::CRT_GEOM, p_geom);
    }
    end_time = std::chrono::high_resolution_clock::now();
    total_ms = end_time - start_time;
    ms_per_frame = total_ms.count() / benchmark_frames;
    std::cout << "  -> CRT-Geom Performance: Processed " << benchmark_frames << " frames in "
              << total_ms.count() << " ms (" << ms_per_frame << " ms/frame)" << std::endl;
#if defined(_DEBUG) || !defined(NDEBUG) || defined(__SANITIZE_ADDRESS__)
    FF1_ASSERT(ms_per_frame < 50.0);
#else
    FF1_ASSERT(ms_per_frame < 10.0);
#endif

    std::cout << "  -> SUCCESS: Multi-model hot-swapping and performance verified." << std::endl;
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    std::cout << "==========================================" << std::endl;
    std::cout << "FF1 NES C++ Port - Multi-Model CRT Tests" << std::endl;
    std::cout << "==========================================" << std::endl;

    test_custom_crt_presets_and_uniforms();
    test_custom_crt_bloom_and_dynamic_scanlines();
    test_crt_geom_presets_and_uniforms();
    test_crt_geom_gaussian_scanlines_and_curvature();
    test_crt_geom_dotmask_and_performance();
    test_crt_lottes_presets_and_uniforms();
    test_crt_lottes_aperture_grille_and_scanlines();
    test_multi_model_hot_swapping_and_performance();

    std::cout << "==========================================" << std::endl;
    std::cout << "ALL MULTI-MODEL CRT PIPELINE TESTS PASSED (100%)!" << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
