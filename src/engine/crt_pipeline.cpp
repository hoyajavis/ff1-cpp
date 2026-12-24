#include "crt_pipeline.hpp"
#include <cmath>
#include <cstring>
#include <algorithm>
#include <limits>

namespace ff1 {

static const char* CRT_GEOM_GLSL_SRC = R"(/*
   CRT-Geom Shader (libretro / cgwg)
   Single-pass CRT emulation with curvature, Gaussian beam scanlines, and phosphor dotmask.
*/
#version 120

uniform sampler2D u_SourceTexture;
uniform vec2 u_SourceSize;
uniform vec2 u_OutputSize;
uniform float CURVATURE;
uniform float SCANLINE_WEIGHT;
uniform float CRT_MASK_WEIGHT;
uniform float DOTMASK;

vec2 transform(vec2 coord) {
    if (CURVATURE < 0.001) return coord;
    coord = (coord - 0.5) * 2.0;
    coord.x *= 1.0 + (coord.y * coord.y) * 0.08 * CURVATURE;
    coord.y *= 1.0 + (coord.x * coord.x) * 0.10 * CURVATURE;
    return coord * 0.5 + 0.5;
}

float corner(vec2 coord) {
    if (CURVATURE < 0.001) return 1.0;
    vec2 c = abs(coord - 0.5) * 2.0;
    vec2 dist = max(c - vec2(0.96, 0.96), 0.0);
    return 1.0 - smoothstep(0.0, 0.04, length(dist));
}

void main() {
    vec2 uv = gl_TexCoord[0].xy;
    vec2 crt_uv = transform(uv);
    
    if (crt_uv.x < 0.0 || crt_uv.x > 1.0 || crt_uv.y < 0.0 || crt_uv.y > 1.0) {
        gl_FragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }
    
    // Scanline Gaussian Beam Profile
    float y_tex = crt_uv.y * u_SourceSize.y - 0.5;
    float f = fract(y_tex);
    vec4 c1 = texture2D(u_SourceTexture, vec2(crt_uv.x, (floor(y_tex) + 0.5) / u_SourceSize.y));
    vec4 c2 = texture2D(u_SourceTexture, vec2(crt_uv.x, (floor(y_tex) + 1.5) / u_SourceSize.y));
    
    float w1 = exp(-SCANLINE_WEIGHT * f * f * 6.0);
    float w2 = exp(-SCANLINE_WEIGHT * (1.0 - f) * (1.0 - f) * 6.0);
    vec4 color = (c1 * w1 + c2 * w2) / (w1 + w2);
    
    // Phosphor Mask
    if (DOTMASK > 0.5) {
        float mod_x = mod(floor(gl_FragCoord.x), (DOTMASK > 1.5) ? 2.0 : 3.0);
        vec3 mask = vec3(1.0);
        if (DOTMASK < 1.5) {
            // Aperture Grille
            if (mod_x < 0.5) mask = vec3(1.0, 1.0 - CRT_MASK_WEIGHT, 1.0 - CRT_MASK_WEIGHT);
            else if (mod_x < 1.5) mask = vec3(1.0 - CRT_MASK_WEIGHT, 1.0, 1.0 - CRT_MASK_WEIGHT);
            else mask = vec3(1.0 - CRT_MASK_WEIGHT, 1.0 - CRT_MASK_WEIGHT, 1.0);
        } else {
            // Slot Mask
            float mod_y = mod(floor(gl_FragCoord.y), 2.0);
            if (mod_x < 0.5) mask = (mod_y < 0.5) ? vec3(1.0, 1.0 - CRT_MASK_WEIGHT, 1.0) : vec3(1.0 - CRT_MASK_WEIGHT, 1.0, 1.0 - CRT_MASK_WEIGHT);
            else mask = (mod_y < 0.5) ? vec3(1.0 - CRT_MASK_WEIGHT, 1.0, 1.0 - CRT_MASK_WEIGHT) : vec3(1.0, 1.0 - CRT_MASK_WEIGHT, 1.0);
        }
        color.rgb *= mask;
    }
    
    color.rgb *= corner(crt_uv);
    gl_FragColor = color;
}
)";

static const char* CRT_LOTTES_GLSL_SRC = R"(/*
   CRT-Lottes Shader (Timothy Lottes / NVIDIA)
   Single-pass sub-pixel aperture grille phosphor mask with scanline beam shaping.
*/
#version 120

uniform sampler2D u_SourceTexture;
uniform vec2 u_SourceSize;
uniform vec2 u_OutputSize;
uniform float hardScan;
uniform float hardPix;
uniform vec2 warp;
uniform float maskDark;
uniform float maskLight;
uniform int shadowMask;

vec2 Warp(vec2 pos) {
    pos = pos * 2.0 - 1.0;
    pos *= vec2(1.0 + (pos.y * pos.y) * warp.x, 1.0 + (pos.x * pos.x) * warp.y);
    return pos * 0.5 + 0.5;
}

vec3 ToLinear(vec3 c) {
    return pow(c, vec3(2.4));
}

vec3 ToSRGB(vec3 c) {
    return pow(c, vec3(1.0 / 2.2));
}

vec3 Fetch(vec2 pos, vec2 off) {
    pos = (floor(pos * u_SourceSize + off) + vec2(0.5, 0.5)) / u_SourceSize;
    if (max(abs(pos.x - 0.5), abs(pos.y - 0.5)) > 0.5) return vec3(0.0);
    return ToLinear(texture2D(u_SourceTexture, pos).rgb);
}

float Gaus(float pos, float scale) {
    return exp2(scale * pow(abs(pos), 2.0));
}

vec3 Horz3(vec2 pos, float off) {
    vec3 b = Fetch(pos, vec2(-1.0, off));
    vec3 c = Fetch(pos, vec2( 0.0, off));
    vec3 d = Fetch(pos, vec2( 1.0, off));
    float dst = fract(pos.x * u_SourceSize.x);
    float scale = hardPix;
    float wb = Gaus(dst - 1.0, scale);
    float wc = Gaus(dst + 0.0, scale);
    float wd = Gaus(dst + 1.0, scale);
    return (b * wb + c * wc + d * wd) / (wb + wc + wd);
}

vec3 Mask(vec2 pos) {
    vec3 mask = vec3(maskDark);
    if (shadowMask == 1) {
        // Trinitron / Aperture Grille
        float m = fract(pos.x * u_OutputSize.x * (1.0 / 3.0));
        if (m < (1.0 / 3.0)) mask.r = maskLight;
        else if (m < (2.0 / 3.0)) mask.g = maskLight;
        else mask.b = maskLight;
    } else if (shadowMask == 2) {
        // VGA Shadow Mask
        float mx = fract(pos.x * u_OutputSize.x * 0.5);
        float my = fract(pos.y * u_OutputSize.y * 0.5);
        if (mx < 0.5) {
            if (my < 0.5) mask = vec3(maskLight, maskDark, maskLight);
            else mask = vec3(maskDark, maskLight, maskDark);
        } else {
            if (my < 0.5) mask = vec3(maskDark, maskLight, maskDark);
            else mask = vec3(maskLight, maskDark, maskLight);
        }
    } else {
        mask = vec3(1.0);
    }
    return mask;
}

void main() {
    vec2 pos = Warp(gl_TexCoord[0].xy);
    if (pos.x < 0.0 || pos.x > 1.0 || pos.y < 0.0 || pos.y > 1.0) {
        gl_FragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }
    
    float dst = fract(pos.y * u_SourceSize.y);
    float wa = Gaus(dst - 1.0, hardScan);
    float wb = Gaus(dst + 0.0, hardScan);
    
    vec3 a = Horz3(pos, -1.0);
    vec3 b = Horz3(pos,  0.0);
    
    vec3 color = (a * wa + b * wb) / (wa + wb);
    color *= Mask(pos);
    
    gl_FragColor = vec4(ToSRGB(color), 1.0);
}
)";

static const char* CUSTOM_CRT_GLSL_SRC = R"(/*
   Custom CRT Post-Processing Shader (Authentic Trinitron & Phosphor Bloom)
   Features:
   1. Lens Curvature (Barrel distortion)
   2. Horizontal NTSC Color Bleed & Pedestal Warmth
   3. Luminance-Dependent Dynamic Beam Width Scanlines
   4. Phosphor Aperture Grille RGB Sub-pixel Mask
   5. Threshold Phosphor Bloom & Halation Glow
   6. Corner Vignette & Bezel Rounding
*/
#version 120

uniform sampler2D u_SourceTexture;
uniform vec2 u_SourceSize;
uniform vec2 u_OutputSize;
uniform float u_CurvatureAmount;
uniform float u_ScanlineIntensity;
uniform float u_MaskStrength;
uniform float u_BloomRadius;
uniform float u_LumaBleed;
uniform float u_CornerVignette;

vec2 Warp(vec2 coord) {
    if (u_CurvatureAmount < 0.001) return coord;
    vec2 cc = (coord - 0.5) * 2.0;
    vec2 dist = cc.yx * cc.yx;
    cc += cc * dist * u_CurvatureAmount;
    return cc * 0.5 + 0.5;
}

float CornerMask(vec2 coord) {
    if (u_CurvatureAmount < 0.001) return 1.0;
    vec2 c = abs(coord - 0.5) * 2.0;
    vec2 d = max(c - vec2(0.95, 0.95), 0.0);
    return 1.0 - smoothstep(0.0, 0.05, length(d));
}

void main() {
    vec2 uv = Warp(gl_TexCoord[0].xy);
    if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0) {
        gl_FragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }
    
    // 1. NTSC Horizontal Chroma/Luma Bleed
    vec2 dx = vec2(1.0 / u_SourceSize.x, 0.0);
    vec4 center = texture2D(u_SourceTexture, uv);
    vec4 left   = texture2D(u_SourceTexture, uv - dx * 0.75);
    vec4 right  = texture2D(u_SourceTexture, uv + dx * 0.75);
    vec4 base_color = center * (1.0 - u_LumaBleed * 0.5) + (left + right) * (u_LumaBleed * 0.25);
    
    float luma = dot(base_color.rgb, vec3(0.299, 0.587, 0.114));
    
    // 2. Luminance-Dependent Dynamic Beam Scanlines
    float y_pos = uv.y * u_SourceSize.y;
    float scan_frac = fract(y_pos);
    float beam_width = mix(0.20, 0.45, luma);
    float dist_to_center = abs(scan_frac - 0.5);
    float scan_atten = smoothstep(beam_width, 0.0, dist_to_center);
    float scan_mod = 1.0 - (1.0 - scan_atten) * u_ScanlineIntensity;
    
    vec3 color = base_color.rgb * scan_mod;
    
    // 3. Phosphor Aperture Grille RGB Sub-pixel Mask
    if (u_MaskStrength > 0.001) {
        float triad = mod(floor(gl_FragCoord.x), 3.0);
        vec3 mask = vec3(1.0 - u_MaskStrength);
        if (triad < 0.5) mask.r = 1.0;
        else if (triad < 1.5) mask.g = 1.0;
        else mask.b = 1.0;
        color *= mask;
    }
    
    // 4. Phosphor Bloom & Halation (Threshold Glow)
    if (u_BloomRadius > 0.001 && luma > 0.6) {
        float glow_factor = (luma - 0.6) * 0.5 * (u_BloomRadius / 2.0);
        color += base_color.rgb * glow_factor;
    }
    
    // 5. Corner Vignette & Bezel Rounding
    if (u_CornerVignette > 0.001) {
        vec2 v = (uv - 0.5) * 2.0;
        float vig = 1.0 - dot(v, v) * u_CornerVignette * 0.5;
        color *= clamp(vig, 0.0, 1.0);
    }
    
    color *= CornerMask(uv);
    
    // Vintage CRT Warm Gamma (2.2 -> 2.4) & pedestal boost
    color = pow(color, vec3(1.05)) * 1.04 + vec3(0.005);
    
    gl_FragColor = vec4(clamp(color, 0.0, 1.0), base_color.a);
}
)";

const char* CRTPipeline::get_custom_crt_glsl_source() {
    return CUSTOM_CRT_GLSL_SRC;
}

const char* CRTPipeline::get_crt_geom_glsl_source() {
    return CRT_GEOM_GLSL_SRC;
}

const char* CRTPipeline::get_crt_lottes_glsl_source() {
    return CRT_LOTTES_GLSL_SRC;
}

CRTParams CRTPipeline::get_preset_params(CRTPreset preset) {
    CRTParams p;
    switch (preset) {
        case CRTPreset::CRISP_PIXELS_OFF:
            p.model_type = 0;
            p.curvature = 0.0f;
            p.scanline_weight = 0.0f;
            p.crt_mask_weight = 0.0f;
            p.dotmask = 0.0f;
            p.corner_round = 0.0f;
            break;

        case CRTPreset::CUSTOM_CRT: // alias AUTHENTIC_CRT
            // Custom CRT Flat (Warm Phosphor Bloom & Dynamic Beam Scanlines)
            p.model_type = 2;
            p.custom_curvature = 0.0f;
            p.custom_scanline_intensity = 0.40f;
            p.custom_mask_strength = 0.30f;
            p.custom_bloom_radius = 2.0f;
            p.custom_luma_bleed = 0.25f;
            p.custom_vignette = 0.15f;
            break;

        case CRTPreset::CUSTOM_CRT_CURVED: // alias CURVED_VINTAGE_CRT
            // Custom CRT Curved (Barrel Distortion + Vignette Bezel + Bloom)
            p.model_type = 2;
            p.custom_curvature = 0.04f;
            p.custom_scanline_intensity = 0.40f;
            p.custom_mask_strength = 0.30f;
            p.custom_bloom_radius = 2.0f;
            p.custom_luma_bleed = 0.25f;
            p.custom_vignette = 0.25f;
            break;

        case CRTPreset::CRT_GEOM:
            p.model_type = 0;
            p.curvature = 0.0f;
            p.scanline_weight = 0.30f;
            p.crt_mask_weight = 0.30f;
            p.dotmask = 1.0f; // Aperture Grille
            p.corner_round = 0.0f;
            break;

        case CRTPreset::CRT_GEOM_CURVED:
            p.model_type = 0;
            p.curvature = 1.0f;
            p.scanline_weight = 0.30f;
            p.crt_mask_weight = 0.30f;
            p.dotmask = 1.0f; // Aperture Grille
            p.corner_round = 0.03f;
            break;

        case CRTPreset::CRT_LOTTES:
            // CRT-Lottes Flat (Sony Trinitron / BVM)
            p.model_type = 1;
            p.hardScan = -8.0f;
            p.hardPix = -3.0f;
            p.warp_x = 0.0f;
            p.warp_y = 0.0f;
            p.maskDark = 0.50f;
            p.maskLight = 1.50f;
            p.shadowMask = 1; // Trinitron Aperture Grille
            break;

        case CRTPreset::CRT_LOTTES_CURVED:
            // CRT-Lottes Curved (Classic BVM Glass)
            p.model_type = 1;
            p.hardScan = -8.0f;
            p.hardPix = -3.0f;
            p.warp_x = 1.0f / 32.0f;
            p.warp_y = 1.0f / 24.0f;
            p.maskDark = 0.50f;
            p.maskLight = 1.50f;
            p.shadowMask = 1; // Trinitron Aperture Grille
            break;
    }
    return p;
}

// Precomputed LUT structures for high-performance CRT rasterization
namespace {

struct GammaTable {
    uint8_t table[256];
    GammaTable() {
        for (int i = 0; i < 256; ++i) {
            float val = std::pow(i / 255.0f, 1.05f) * 255.0f * 1.04f + 1.2f;
            table[i] = static_cast<uint8_t>(std::clamp(static_cast<int>(val + 0.5f), 0, 255));
        }
    }
};
static const GammaTable g_gamma_lut;

struct GeomBeamLUT {
    float cached_param = std::numeric_limits<float>::quiet_NaN();
    float w0[256];
    float w1[256];
    void init(float scan_weight) {
        if (cached_param == scan_weight) return;
        cached_param = scan_weight;
        for (int i = 0; i < 256; ++i) {
            float f = i / 255.0f;
            float a = std::exp(-scan_weight * f * f * 6.0f);
            float b = std::exp(-scan_weight * (1.0f - f) * (1.0f - f) * 6.0f);
            float sum = 1.0f / (a + b);
            w0[i] = a * sum;
            w1[i] = b * sum;
        }
    }
};

struct LottesScanLUT {
    float cached_param = std::numeric_limits<float>::quiet_NaN();
    float wa[256];
    float wb[256];
    void init(float hard_scan) {
        if (cached_param == hard_scan) return;
        cached_param = hard_scan;
        for (int i = 0; i < 256; ++i) {
            float dst_y = i / 255.0f;
            float a = std::exp2(hard_scan * (dst_y - 1.0f) * (dst_y - 1.0f));
            float b = std::exp2(hard_scan * dst_y * dst_y);
            float sum = 1.0f / (a + b);
            wa[i] = a * sum;
            wb[i] = b * sum;
        }
    }
};

struct LottesPixLUT {
    float cached_param = std::numeric_limits<float>::quiet_NaN();
    float wl[256];
    float wm[256];
    float wr[256];
    void init(float hard_pix) {
        if (cached_param == hard_pix) return;
        cached_param = hard_pix;
        for (int i = 0; i < 256; ++i) {
            float dst_x = i / 255.0f;
            float l = std::exp2(hard_pix * (dst_x - 1.0f) * (dst_x - 1.0f));
            float m = std::exp2(hard_pix * dst_x * dst_x);
            float r = std::exp2(hard_pix * (dst_x + 1.0f) * (dst_x + 1.0f));
            float sum = 1.0f / (l + m + r);
            wl[i] = l * sum;
            wm[i] = m * sum;
            wr[i] = r * sum;
        }
    }
};

} // namespace

void CRTPipeline::process_frame(
    const uint32_t* src,
    uint32_t* dst,
    int width,
    int height,
    CRTPreset preset,
    const CRTParams& params
) {
    if (!src || !dst || width <= 0 || height <= 0) return;

    if (preset == CRTPreset::CRISP_PIXELS_OFF) {
        std::memcpy(dst, src, static_cast<size_t>(width) * static_cast<size_t>(height) * sizeof(uint32_t));
        return;
    }

    float inv_w = 1.0f / static_cast<float>(width);
    float inv_h = 1.0f / static_cast<float>(height);

    // ==========================================
    // Model 1: CRT-Lottes (Timothy Lottes / NVIDIA)
    // ==========================================
    if (params.model_type == 1) {
        bool enable_warp = (params.warp_x > 0.0001f || params.warp_y > 0.0001f);
        float wx = params.warp_x;
        float wy = params.warp_y;
        float mask_dark = params.maskDark;
        float mask_light = params.maskLight;
        int shadow_mask = params.shadowMask;

        thread_local LottesScanLUT scan_lut;
        scan_lut.init(params.hardScan);

        thread_local LottesPixLUT pix_lut;
        pix_lut.init(params.hardPix);

        if (!enable_warp) {
            float wa = scan_lut.wa[128];
            float wb = scan_lut.wb[128];
            float wl = pix_lut.wl[128];
            float wm = pix_lut.wm[128];
            float wr = pix_lut.wr[128];

            #pragma omp parallel for schedule(static)
            for (int y = 0; y < height; ++y) {
                int row_offset = y * width;
                int y_mod = y & 1;
                int y0 = y;
                int y1 = (y + 1 < height) ? (y + 1) : y;
                const uint32_t* src_row0 = &src[y0 * width];
                const uint32_t* src_row1 = &src[y1 * width];
                uint32_t* dst_row = &dst[row_offset];

                for (int x = 0, triad = 0; x < width; ++x, triad = (triad == 2) ? 0 : triad + 1) {
                    int x_left = (x > 0) ? (x - 1) : 0;
                    int x_right = (x + 1 < width) ? (x + 1) : (width - 1);

                    uint32_t c_l0 = src_row0[x_left];
                    uint32_t c_m0 = src_row0[x];
                    uint32_t c_r0 = src_row0[x_right];

                    float r_row0 = ((c_l0 >> 16) & 0xFF) * wl + ((c_m0 >> 16) & 0xFF) * wm + ((c_r0 >> 16) & 0xFF) * wr;
                    float g_row0 = ((c_l0 >> 8) & 0xFF) * wl + ((c_m0 >> 8) & 0xFF) * wm + ((c_r0 >> 8) & 0xFF) * wr;
                    float b_row0 = (c_l0 & 0xFF) * wl + (c_m0 & 0xFF) * wm + (c_r0 & 0xFF) * wr;

                    uint32_t c_l1 = src_row1[x_left];
                    uint32_t c_m1 = src_row1[x];
                    uint32_t c_r1 = src_row1[x_right];

                    float r_row1 = ((c_l1 >> 16) & 0xFF) * wl + ((c_m1 >> 16) & 0xFF) * wm + ((c_r1 >> 16) & 0xFF) * wr;
                    float g_row1 = ((c_l1 >> 8) & 0xFF) * wl + ((c_m1 >> 8) & 0xFF) * wm + ((c_r1 >> 8) & 0xFF) * wr;
                    float b_row1 = (c_l1 & 0xFF) * wl + (c_m1 & 0xFF) * wm + (c_r1 & 0xFF) * wr;

                    float rf = r_row0 * wa + r_row1 * wb;
                    float gf = g_row0 * wa + g_row1 * wb;
                    float bf = b_row0 * wa + b_row1 * wb;

                    if (shadow_mask == 1) {
                        if (triad == 0) { rf *= mask_light; gf *= mask_dark; bf *= mask_dark; }
                        else if (triad == 1) { rf *= mask_dark; gf *= mask_light; bf *= mask_dark; }
                        else { rf *= mask_dark; gf *= mask_dark; bf *= mask_light; }
                    } else if (shadow_mask == 2) {
                        int mx = x & 1;
                        if (mx == 0) {
                            if (y_mod == 0) { rf *= mask_light; gf *= mask_dark; bf *= mask_light; }
                            else { rf *= mask_dark; gf *= mask_light; bf *= mask_dark; }
                        } else {
                            if (y_mod == 0) { rf *= mask_dark; gf *= mask_light; bf *= mask_dark; }
                            else { rf *= mask_light; gf *= mask_dark; bf *= mask_light; }
                        }
                    }

                    uint8_t a = (c_m0 >> 24) & 0xFF;
                    dst_row[x] = (static_cast<uint32_t>(a) << 24) |
                                 (static_cast<uint32_t>(std::clamp(static_cast<int>(rf + 0.5f), 0, 255)) << 16) |
                                 (static_cast<uint32_t>(std::clamp(static_cast<int>(gf + 0.5f), 0, 255)) << 8) |
                                 static_cast<uint32_t>(std::clamp(static_cast<int>(bf + 0.5f), 0, 255));
                }
            }
            return;
        }

        #pragma omp parallel for schedule(static)
        for (int y = 0; y < height; ++y) {
            float norm_y = (static_cast<float>(y) + 0.5f) * inv_h;
            int row_offset = y * width;
            int y_mod = y & 1;

            for (int x = 0, triad = 0; x < width; ++x, triad = (triad == 2) ? 0 : triad + 1) {
                float norm_x = (static_cast<float>(x) + 0.5f) * inv_w;
                float px = norm_x;
                float py = norm_y;

                float pos_x = px * 2.0f - 1.0f;
                float pos_y = py * 2.0f - 1.0f;
                pos_x *= (1.0f + (pos_y * pos_y) * wx);
                pos_y *= (1.0f + (pos_x * pos_x) * wy);
                px = pos_x * 0.5f + 0.5f;
                py = pos_y * 0.5f + 0.5f;

                if (px < 0.0f || px >= 1.0f || py < 0.0f || py >= 1.0f) {
                    dst[row_offset + x] = 0xFF000000;
                    continue;
                }

                float src_y = py * static_cast<float>(height);
                int y0 = std::clamp(static_cast<int>(std::floor(src_y - 0.5f)), 0, height - 1);
                int y1 = std::clamp(y0 + 1, 0, height - 1);
                float dst_y = src_y - std::floor(src_y);
                uint8_t y_idx = static_cast<uint8_t>(std::clamp(static_cast<int>(dst_y * 255.0f), 0, 255));
                float wa = scan_lut.wa[y_idx];
                float wb = scan_lut.wb[y_idx];

                float src_x = px * static_cast<float>(width);
                int x_mid = std::clamp(static_cast<int>(std::floor(src_x)), 0, width - 1);
                int x_left = std::max(0, x_mid - 1);
                int x_right = std::min(width - 1, x_mid + 1);
                float dst_x = src_x - std::floor(src_x);
                uint8_t x_idx = static_cast<uint8_t>(std::clamp(static_cast<int>(dst_x * 255.0f), 0, 255));
                float wl = pix_lut.wl[x_idx];
                float wm = pix_lut.wm[x_idx];
                float wr = pix_lut.wr[x_idx];

                // Sample row y0
                uint32_t c_l0 = src[y0 * width + x_left];
                uint32_t c_m0 = src[y0 * width + x_mid];
                uint32_t c_r0 = src[y0 * width + x_right];

                float r_row0 = ((c_l0 >> 16) & 0xFF) * wl + ((c_m0 >> 16) & 0xFF) * wm + ((c_r0 >> 16) & 0xFF) * wr;
                float g_row0 = ((c_l0 >> 8) & 0xFF) * wl + ((c_m0 >> 8) & 0xFF) * wm + ((c_r0 >> 8) & 0xFF) * wr;
                float b_row0 = (c_l0 & 0xFF) * wl + (c_m0 & 0xFF) * wm + (c_r0 & 0xFF) * wr;

                // Sample row y1
                uint32_t c_l1 = src[y1 * width + x_left];
                uint32_t c_m1 = src[y1 * width + x_mid];
                uint32_t c_r1 = src[y1 * width + x_right];

                float r_row1 = ((c_l1 >> 16) & 0xFF) * wl + ((c_m1 >> 16) & 0xFF) * wm + ((c_r1 >> 16) & 0xFF) * wr;
                float g_row1 = ((c_l1 >> 8) & 0xFF) * wl + ((c_m1 >> 8) & 0xFF) * wm + ((c_r1 >> 8) & 0xFF) * wr;
                float b_row1 = (c_l1 & 0xFF) * wl + (c_m1 & 0xFF) * wm + (c_r1 & 0xFF) * wr;

                float rf = r_row0 * wa + r_row1 * wb;
                float gf = g_row0 * wa + g_row1 * wb;
                float bf = b_row0 * wa + b_row1 * wb;

                // Sub-pixel Shadow Mask / Aperture Grille
                float mr = mask_dark, mg = mask_dark, mb = mask_dark;
                if (shadow_mask == 1) {
                    if (triad == 0) mr = mask_light;
                    else if (triad == 1) mg = mask_light;
                    else mb = mask_light;
                } else if (shadow_mask == 2) {
                    int mx = x & 1;
                    if (mx == 0) {
                        if (y_mod == 0) { mr = mask_light; mb = mask_light; }
                        else { mg = mask_light; }
                    } else {
                        if (y_mod == 0) { mg = mask_light; }
                        else { mr = mask_light; mb = mask_light; }
                    }
                } else {
                    mr = 1.0f; mg = 1.0f; mb = 1.0f;
                }

                rf *= mr;
                gf *= mg;
                bf *= mb;

                uint8_t a = (c_m0 >> 24) & 0xFF;
                dst[row_offset + x] = (static_cast<uint32_t>(a) << 24) |
                                     (static_cast<uint32_t>(std::clamp(static_cast<int>(rf + 0.5f), 0, 255)) << 16) |
                                     (static_cast<uint32_t>(std::clamp(static_cast<int>(gf + 0.5f), 0, 255)) << 8) |
                                     static_cast<uint32_t>(std::clamp(static_cast<int>(bf + 0.5f), 0, 255));
            }
        }
        return;
    }

    // ==========================================
    // Model 2: Custom CRT (Warm Phosphor Bloom / Halation / NTSC Bleed / Dynamic Beam)
    // ==========================================
    if (params.model_type == 2) {
        bool enable_curvature = (params.custom_curvature > 0.001f);
        float curv = params.custom_curvature;
        float scan_intensity = params.custom_scanline_intensity;
        float mask_strength = params.custom_mask_strength;
        float bloom_radius = params.custom_bloom_radius;
        float luma_bleed = params.custom_luma_bleed;
        float vignette = params.custom_vignette;
        const uint8_t* gamma_lut = g_gamma_lut.table;

        if (!enable_curvature) {
            float mask_mult = 1.0f - mask_strength;
            float luma_bleed_mid = 1.0f - luma_bleed * 0.5f;
            float luma_bleed_sides = luma_bleed * 0.25f;

            #pragma omp parallel for schedule(static)
            for (int y = 0; y < height; ++y) {
                int row_offset = y * width;
                const uint32_t* src_row = &src[row_offset];
                uint32_t* dst_row = &dst[row_offset];

                float vy = (static_cast<float>(y) * inv_h - 0.5f) * 2.0f;
                float vy_sq_term = (vy * vy) * vignette * 0.5f;

                for (int x = 0, triad = 0; x < width; ++x, triad = (triad == 2) ? 0 : triad + 1) {
                    int x_left = (x > 0) ? (x - 1) : 0;
                    int x_right = (x + 1 < width) ? (x + 1) : (width - 1);

                    uint32_t c_mid = src_row[x];
                    uint32_t c_l = src_row[x_left];
                    uint32_t c_r = src_row[x_right];

                    float r_mid = (c_mid >> 16) & 0xFF, g_mid = (c_mid >> 8) & 0xFF, b_mid = c_mid & 0xFF;
                    float r_l = (c_l >> 16) & 0xFF, g_l = (c_l >> 8) & 0xFF, b_l = c_l & 0xFF;
                    float r_r = (c_r >> 16) & 0xFF, g_r = (c_r >> 8) & 0xFF, b_r = c_r & 0xFF;

                    float r = r_mid * luma_bleed_mid + (r_l + r_r) * luma_bleed_sides;
                    float g = g_mid * luma_bleed_mid + (g_l + g_r) * luma_bleed_sides;
                    float b = b_mid * luma_bleed_mid + (b_l + b_r) * luma_bleed_sides;

                    float luma = (r * 0.299f + g * 0.587f + b * 0.114f) / 255.0f;

                    if (mask_strength > 0.001f) {
                        if (triad == 0) { g *= mask_mult; b *= mask_mult; }
                        else if (triad == 1) { r *= mask_mult; b *= mask_mult; }
                        else { r *= mask_mult; g *= mask_mult; }
                    }

                    if (bloom_radius > 0.001f && luma > 0.60f) {
                        float glow_factor = (luma - 0.60f) * 0.5f * (bloom_radius * 0.5f);
                        r += r_mid * glow_factor;
                        g += g_mid * glow_factor;
                        b += b_mid * glow_factor;
                    }

                    if ((y & 1) != 0 && scan_intensity > 0.001f) {
                        float scan_dim = 1.0f - scan_intensity * (1.0f - luma * 0.45f);
                        r *= scan_dim;
                        g *= scan_dim;
                        b *= scan_dim;
                    }

                    if (vignette > 0.001f) {
                        float vx = (static_cast<float>(x) * inv_w - 0.5f) * 2.0f;
                        float vig_factor = 1.0f - ((vx * vx) * vignette * 0.5f + vy_sq_term);
                        vig_factor = (vig_factor > 0.0f) ? vig_factor : 0.0f;
                        r *= vig_factor;
                        g *= vig_factor;
                        b *= vig_factor;
                    }

                    uint8_t ru = gamma_lut[static_cast<uint8_t>(std::clamp(static_cast<int>(r + 0.5f), 0, 255))];
                    uint8_t gu = gamma_lut[static_cast<uint8_t>(std::clamp(static_cast<int>(g + 0.5f), 0, 255))];
                    uint8_t bu = gamma_lut[static_cast<uint8_t>(std::clamp(static_cast<int>(b + 0.5f), 0, 255))];

                    uint8_t a = (c_mid >> 24) & 0xFF;
                    dst_row[x] = (static_cast<uint32_t>(a) << 24) |
                                 (static_cast<uint32_t>(ru) << 16) |
                                 (static_cast<uint32_t>(gu) << 8) |
                                 static_cast<uint32_t>(bu);
                }
            }
            return;
        }

        #pragma omp parallel for schedule(static)
        for (int y = 0; y < height; ++y) {
            float norm_y = (static_cast<float>(y) + 0.5f) * inv_h;
            int row_offset = y * width;
            float cc_y_base = (norm_y - 0.5f) * 2.0f;
            float dist_y_base = cc_y_base * cc_y_base * curv;

            for (int x = 0, triad = 0; x < width; ++x, triad = (triad == 2) ? 0 : triad + 1) {
                float norm_x = (static_cast<float>(x) + 0.5f) * inv_w;
                float px = norm_x;
                float py = norm_y;

                float cc_x = (px - 0.5f) * 2.0f;
                float cc_y = cc_y_base;
                float dist_x = cc_x * cc_x * curv;
                cc_x += cc_x * dist_y_base;
                cc_y += cc_y * dist_x;
                px = cc_x * 0.5f + 0.5f;
                py = cc_y * 0.5f + 0.5f;

                if (px < 0.0f || px >= 1.0f || py < 0.0f || py >= 1.0f) {
                    dst[row_offset + x] = 0xFF000000;
                    continue;
                }

                // Corner Bezel
                float abs_x = std::abs(cc_x);
                float abs_y = std::abs(cc_y);
                float cdx = std::max(0.0f, abs_x - 0.95f);
                float cdy = std::max(0.0f, abs_y - 0.95f);
                if ((cdx * cdx + cdy * cdy) >= 0.0025f) { // 0.05^2
                    dst[row_offset + x] = 0xFF000000;
                    continue;
                }

                // Sample base pixel with horizontal NTSC bleed
                int src_y = std::clamp(static_cast<int>(py * static_cast<float>(height)), 0, height - 1);
                int src_x = std::clamp(static_cast<int>(px * static_cast<float>(width)), 0, width - 1);
                int src_x_left = (src_x > 0) ? (src_x - 1) : 0;
                int src_x_right = (src_x + 1 < width) ? (src_x + 1) : (width - 1);

                uint32_t c_mid = src[src_y * width + src_x];
                uint32_t c_l = src[src_y * width + src_x_left];
                uint32_t c_r = src[src_y * width + src_x_right];

                float r_mid = (c_mid >> 16) & 0xFF, g_mid = (c_mid >> 8) & 0xFF, b_mid = c_mid & 0xFF;
                float r_l = (c_l >> 16) & 0xFF, g_l = (c_l >> 8) & 0xFF, b_l = c_l & 0xFF;
                float r_r = (c_r >> 16) & 0xFF, g_r = (c_r >> 8) & 0xFF, b_r = c_r & 0xFF;

                float r = r_mid * (1.0f - luma_bleed * 0.5f) + (r_l + r_r) * (luma_bleed * 0.25f);
                float g = g_mid * (1.0f - luma_bleed * 0.5f) + (g_l + g_r) * (luma_bleed * 0.25f);
                float b = b_mid * (1.0f - luma_bleed * 0.5f) + (b_l + b_r) * (luma_bleed * 0.25f);

                float luma = (r * 0.299f + g * 0.587f + b * 0.114f) / 255.0f;

                // Dynamic luminance-dependent scanlines
                float y_pos = py * static_cast<float>(height);
                float scan_frac = y_pos - std::floor(y_pos);
                float beam_width = 0.20f + luma * 0.25f;
                float dist_to_center = std::abs(scan_frac - 0.5f);
                float scan_atten = (dist_to_center < beam_width) ? (1.0f - dist_to_center / beam_width) : 0.0f;
                float scan_mod = 1.0f - (1.0f - scan_atten) * scan_intensity;

                r *= scan_mod;
                g *= scan_mod;
                b *= scan_mod;

                // Phosphor Aperture Grille RGB Sub-pixel Mask
                if (mask_strength > 0.001f) {
                    if (triad == 0) { g *= (1.0f - mask_strength); b *= (1.0f - mask_strength); }
                    else if (triad == 1) { r *= (1.0f - mask_strength); b *= (1.0f - mask_strength); }
                    else { r *= (1.0f - mask_strength); g *= (1.0f - mask_strength); }
                }

                // Phosphor Bloom & Halation (Threshold Glow)
                if (bloom_radius > 0.001f && luma > 0.60f) {
                    float glow_factor = (luma - 0.60f) * 0.5f * (bloom_radius / 2.0f);
                    r += r_mid * glow_factor;
                    g += g_mid * glow_factor;
                    b += b_mid * glow_factor;
                }

                // Corner Vignette
                if (vignette > 0.001f) {
                    float vx = (px - 0.5f) * 2.0f;
                    float vy = (py - 0.5f) * 2.0f;
                    float vig_factor = 1.0f - (vx * vx + vy * vy) * vignette * 0.5f;
                    vig_factor = std::clamp(vig_factor, 0.0f, 1.0f);
                    r *= vig_factor;
                    g *= vig_factor;
                    b *= vig_factor;
                }

                // Warm CRT gamma using LUT lookup
                uint8_t ru = gamma_lut[static_cast<uint8_t>(std::clamp(static_cast<int>(r + 0.5f), 0, 255))];
                uint8_t gu = gamma_lut[static_cast<uint8_t>(std::clamp(static_cast<int>(g + 0.5f), 0, 255))];
                uint8_t bu = gamma_lut[static_cast<uint8_t>(std::clamp(static_cast<int>(b + 0.5f), 0, 255))];

                uint8_t a = (c_mid >> 24) & 0xFF;
                dst[row_offset + x] = (static_cast<uint32_t>(a) << 24) |
                                     (static_cast<uint32_t>(ru) << 16) |
                                     (static_cast<uint32_t>(gu) << 8) |
                                     static_cast<uint32_t>(bu);
            }
        }
        return;
    }

    // ==========================================
    // Model 0: CRT-Geom (cgwg)
    // ==========================================
    if (params.model_type == 0) {
        bool enable_curvature = (params.curvature > 0.001f);
        float curv = params.curvature;
        float scan_weight = params.scanline_weight;
        float mask_weight = params.crt_mask_weight;
        float dotmask = params.dotmask;

        thread_local GeomBeamLUT geom_lut;
        if (scan_weight > 0.001f) {
            geom_lut.init(scan_weight);
        }

        if (!enable_curvature) {
            float w0 = (scan_weight > 0.001f) ? geom_lut.w0[0] : 1.0f;
            float w1 = (scan_weight > 0.001f) ? geom_lut.w1[0] : 0.0f;
            float mask_mult = 1.0f - mask_weight;

            #pragma omp parallel for schedule(static)
            for (int y = 0; y < height; ++y) {
                int row_offset = y * width;
                int y1 = (y + 1 < height) ? (y + 1) : y;
                const uint32_t* src_row0 = &src[row_offset];
                const uint32_t* src_row1 = &src[y1 * width];
                uint32_t* dst_row = &dst[row_offset];
                int mask_y_mod = y & 1;

                for (int x = 0, triad = 0; x < width; ++x, triad = (triad == 2) ? 0 : triad + 1) {
                    uint32_t c0 = src_row0[x];
                    uint32_t c1 = src_row1[x];

                    float r0 = static_cast<float>((c0 >> 16) & 0xFF);
                    float g0 = static_cast<float>((c0 >> 8) & 0xFF);
                    float b0 = static_cast<float>(c0 & 0xFF);

                    float r1 = static_cast<float>((c1 >> 16) & 0xFF);
                    float g1 = static_cast<float>((c1 >> 8) & 0xFF);
                    float b1 = static_cast<float>(c1 & 0xFF);

                    float rf = r0 * w0 + r1 * w1;
                    float gf = g0 * w0 + g1 * w1;
                    float bf = b0 * w0 + b1 * w1;

                    if (dotmask > 0.5f && mask_weight > 0.001f) {
                        if (dotmask < 1.5f) {
                            if (triad == 0) { gf *= mask_mult; bf *= mask_mult; }
                            else if (triad == 1) { rf *= mask_mult; bf *= mask_mult; }
                            else { rf *= mask_mult; gf *= mask_mult; }
                        } else {
                            int triad_x = x & 1;
                            if (triad_x == 0) {
                                if (mask_y_mod == 0) gf *= mask_mult;
                                else { rf *= mask_mult; bf *= mask_mult; }
                            } else {
                                if (mask_y_mod == 0) { rf *= mask_mult; bf *= mask_mult; }
                                else gf *= mask_mult;
                            }
                        }
                    }

                    uint8_t a = (c0 >> 24) & 0xFF;
                    dst_row[x] = (static_cast<uint32_t>(a) << 24) |
                                 (static_cast<uint32_t>(std::clamp(static_cast<int>(rf + 0.5f), 0, 255)) << 16) |
                                 (static_cast<uint32_t>(std::clamp(static_cast<int>(gf + 0.5f), 0, 255)) << 8) |
                                 static_cast<uint32_t>(std::clamp(static_cast<int>(bf + 0.5f), 0, 255));
                }
            }
            return;
        }

        #pragma omp parallel for schedule(static)
        for (int y = 0; y < height; ++y) {
            float norm_y = (static_cast<float>(y) + 0.5f) * inv_h;
            float cy = (norm_y - 0.5f) * 2.0f;
            float cy2 = cy * cy;
            int row_offset = y * width;
            int mask_y_mod = y & 1;

            for (int x = 0, triad = 0; x < width; ++x, triad = (triad == 2) ? 0 : triad + 1) {
                float norm_x = (static_cast<float>(x) + 0.5f) * inv_w;
                float crt_u = norm_x;
                float crt_v = norm_y;
                float corner_atten = 1.0f;

                // --- 1. CRT-Geom Curvature Transform ---
                float cx = (norm_x - 0.5f) * 2.0f;
                float cx2 = cx * cx;

                float dist_cx = cx * (1.0f + cy2 * 0.08f * curv);
                float dist_cy = cy * (1.0f + cx2 * 0.10f * curv);

                crt_u = dist_cx * 0.5f + 0.5f;
                crt_v = dist_cy * 0.5f + 0.5f;

                // Out of screen bounds - bezel black
                if (crt_u < 0.0f || crt_u >= 1.0f || crt_v < 0.0f || crt_v >= 1.0f) {
                    dst[row_offset + x] = 0xFF000000;
                    continue;
                }

                // CRT-Geom Corner Bezel Rounding
                float abs_cx = std::abs(dist_cx);
                float abs_cy = std::abs(dist_cy);
                float corner_dx = std::max(0.0f, abs_cx - 0.94f);
                float corner_dy = std::max(0.0f, abs_cy - 0.94f);
                float corner_dist_sq = corner_dx * corner_dx + corner_dy * corner_dy;
                if (corner_dist_sq > 0.0f) {
                    if (corner_dist_sq >= 0.0036f) { // 0.06^2
                        dst[row_offset + x] = 0xFF000000;
                        continue;
                    }
                    corner_atten = 1.0f - (std::sqrt(corner_dist_sq) / 0.06f);
                }

                float y_tex = crt_v * static_cast<float>(height) - 0.5f;
                int y0 = std::clamp(static_cast<int>(std::floor(y_tex)), 0, height - 1);
                int y1 = std::clamp(y0 + 1, 0, height - 1);
                float f = y_tex - std::floor(y_tex);
                float w0 = 1.0f;
                float w1 = 0.0f;
                if (scan_weight > 0.001f) {
                    uint8_t f_idx = static_cast<uint8_t>(std::clamp(static_cast<int>(f * 255.0f), 0, 255));
                    w0 = geom_lut.w0[f_idx];
                    w1 = geom_lut.w1[f_idx];
                }
                int x_sample = std::clamp(static_cast<int>(crt_u * static_cast<float>(width)), 0, width - 1);

                uint32_t c0 = src[y0 * width + x_sample];
                uint32_t c1 = src[y1 * width + x_sample];

                float r0 = static_cast<float>((c0 >> 16) & 0xFF);
                float g0 = static_cast<float>((c0 >> 8) & 0xFF);
                float b0 = static_cast<float>(c0 & 0xFF);

                float r1 = static_cast<float>((c1 >> 16) & 0xFF);
                float g1 = static_cast<float>((c1 >> 8) & 0xFF);
                float b1 = static_cast<float>(c1 & 0xFF);

                float rf = r0 * w0 + r1 * w1;
                float gf = g0 * w0 + g1 * w1;
                float bf = b0 * w0 + b1 * w1;

                // --- 3. CRT-Geom Phosphor Dotmask ---
                if (dotmask > 0.5f && mask_weight > 0.001f) {
                    float mask_r = 1.0f;
                    float mask_g = 1.0f;
                    float mask_b = 1.0f;

                    if (dotmask < 1.5f) {
                        // Aperture Grille (Trinitron RGB triads)
                        if (triad == 0) {
                            mask_g = 1.0f - mask_weight;
                            mask_b = 1.0f - mask_weight;
                        } else if (triad == 1) {
                            mask_r = 1.0f - mask_weight;
                            mask_b = 1.0f - mask_weight;
                        } else {
                            mask_r = 1.0f - mask_weight;
                            mask_g = 1.0f - mask_weight;
                        }
                    } else {
                        // Slot Mask
                        int triad_x = x & 1;
                        if (triad_x == 0) {
                            if (mask_y_mod == 0) {
                                mask_g = 1.0f - mask_weight;
                            } else {
                                mask_r = 1.0f - mask_weight;
                                mask_b = 1.0f - mask_weight;
                            }
                        } else {
                            if (mask_y_mod == 0) {
                                mask_r = 1.0f - mask_weight;
                                mask_b = 1.0f - mask_weight;
                            } else {
                                mask_g = 1.0f - mask_weight;
                            }
                        }
                    }

                    rf *= mask_r;
                    gf *= mask_g;
                    bf *= mask_b;
                }

                // Apply corner attenuation
                if (corner_atten < 0.999f) {
                    rf *= corner_atten;
                    gf *= corner_atten;
                    bf *= corner_atten;
                }

                uint8_t a = (c0 >> 24) & 0xFF;
                dst[row_offset + x] = (static_cast<uint32_t>(a) << 24) |
                                     (static_cast<uint32_t>(std::clamp(static_cast<int>(rf + 0.5f), 0, 255)) << 16) |
                                     (static_cast<uint32_t>(std::clamp(static_cast<int>(gf + 0.5f), 0, 255)) << 8) |
                                     static_cast<uint32_t>(std::clamp(static_cast<int>(bf + 0.5f), 0, 255));
            }
        }
        return;
    }
}

} // namespace ff1
