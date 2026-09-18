#ifndef CRT_PIPELINE_HPP
#define CRT_PIPELINE_HPP

#include <cstdint>
#include <vector>
#include <algorithm>

namespace ff1 {

enum class CRTPreset : uint8_t {
    CRISP_PIXELS_OFF   = 0, // Disabled / Raw Pixels: Bypasses shader pass
    CUSTOM_CRT         = 1, // Custom CRT (Warm Phosphor Bloom Flat)
    AUTHENTIC_CRT      = 1, // Compatibility alias
    CUSTOM_CRT_CURVED  = 2, // Custom CRT (Curved Glass, Vignette & Bezel)
    CURVED_VINTAGE_CRT = 2, // Compatibility alias
    CRT_GEOM           = 3, // CRT-Geom (Arcade / Consumer Flat)
    CRT_GEOM_CURVED    = 4, // CRT-Geom (Curved Glass)
    CRT_LOTTES         = 5, // CRT-Lottes (Sony Trinitron / BVM Flat)
    CRT_LOTTES_CURVED  = 6  // CRT-Lottes (Curved BVM)
};

struct CRTParams {
    // Model selector: 0 = CRT-Geom, 1 = CRT-Lottes, 2 = Custom CRT
    int model_type                 = 2;

    // Custom CRT Specific Uniforms (Phosphor Bloom / Halation / NTSC Bleed / Dynamic Beam)
    float custom_curvature         = 0.0f;  // u_CurvatureAmount (0.0 - 0.1)
    float custom_scanline_intensity = 0.40f; // u_ScanlineIntensity (0.0 - 1.0)
    float custom_mask_strength     = 0.30f; // u_MaskStrength (0.0 - 1.0)
    float custom_bloom_radius      = 2.0f;  // u_BloomRadius (0.0 - 5.0)
    float custom_luma_bleed        = 0.25f; // u_LumaBleed (0.0 - 1.0)
    float custom_vignette          = 0.15f; // u_CornerVignette (0.0 - 1.0)

    // CRT-Geom Specific Uniforms (cgwg)
    float curvature                = 0.0f;  // CURVATURE: 0.0 (Flat) or 1.0 (Curved glass)
    float scanline_weight          = 0.3f;  // SCANLINE_WEIGHT: Beam thickness & scanline intensity (default 0.3)
    float crt_mask_weight          = 0.3f;  // CRT_MASK_WEIGHT: Phosphor aperture grille opacity (default 0.3)
    float dotmask                  = 1.0f;  // DOTMASK: 0.0 = None, 1.0 = Aperture Grille, 2.0 = Slot Mask
    float corner_round             = 0.03f; // Corner bezel rounding radius

    // CRT-Lottes Specific Uniforms (Timothy Lottes / NVIDIA)
    float hardScan                 = -8.0f; // Horizontal scanline softness/sharpness (lower = sharper)
    float hardPix                  = -3.0f; // Vertical sub-pixel sharpness
    float warp_x                   = 0.0f;  // Barrel curvature X (0.0 flat, 1.0/32.0 curved)
    float warp_y                   = 0.0f;  // Barrel curvature Y (0.0 flat, 1.0/24.0 curved)
    float maskDark                 = 0.5f;  // Shadow intensity in phosphor mask dark areas
    float maskLight                = 1.5f;  // Phosphor mask brightness boost
    int shadowMask                 = 1;     // Mask style: 0=Off, 1=Trinitron/Aperture Grille, 2=VGA/Shadow Mask
};

class CRTPipeline {
public:
    static void process_frame(
        const uint32_t* src,
        uint32_t* dst,
        int width,
        int height,
        CRTPreset preset,
        const CRTParams& params
    );

    // Apply preset defaults
    static CRTParams get_preset_params(CRTPreset preset);

    // Embedded Reference GLSL Shaders
    static const char* get_custom_crt_glsl_source();
    static const char* get_crt_geom_glsl_source();
    static const char* get_crt_lottes_glsl_source();

private:
    static inline float calculate_luma(uint8_t r, uint8_t g, uint8_t b) {
        return (0.299f * r + 0.587f * g + 0.114f * b) / 255.0f;
    }
};

} // namespace ff1

#endif // CRT_PIPELINE_HPP
