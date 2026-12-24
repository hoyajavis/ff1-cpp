#include "battle_fx.hpp"
#include "ui_renderer.hpp"
#include <algorithm>
#include <cmath>

namespace ff1 {

void BattleFXManager::spawn_slash(float target_x, float target_y) {
    // 8 sparks radiating outwards in a slash arc
    for (int i = 0; i < 8; ++i) {
        float angle = -0.8f + (static_cast<float>(i) * 0.25f);
        float speed = 2.0f + (static_cast<float>(i % 3) * 0.8f);
        BattleParticle p;
        p.x = target_x;
        p.y = target_y;
        p.vx = std::cos(angle) * speed;
        p.vy = std::sin(angle) * speed;
        p.color = (i % 2 == 0) ? 0xFFFFFFFF : 0xFFFFD700;
        p.timer = 0;
        p.max_timer = 16;
        p.size = 2;
        p.behavior = ParticleBehavior::RADIAL_BURST;
        p.active = true;
        particles_.push_back(p);
    }
}

void BattleFXManager::spawn_fire_burst(float target_x, float target_y, uint8_t count) {
    static const uint32_t fire_cols[4] = { 0xFFFF4500, 0xFFFFA500, 0xFFFFD700, 0xFFFFFFFF }; // Orange-Red, Orange, Gold, White
    for (uint8_t i = 0; i < count; ++i) {
        float angle = -1.57f + (static_cast<float>(i % 7) - 3.0f) * 0.35f;
        float speed = 1.2f + static_cast<float>(i % 4) * 0.6f;
        BattleParticle p;
        p.x = target_x + static_cast<float>((i % 5) - 2) * 3.0f;
        p.y = target_y + static_cast<float>((i % 3) - 1) * 2.0f;
        p.vx = std::cos(angle) * speed * 0.6f;
        p.vy = -std::abs(std::sin(angle) * speed) - 0.8f; // Strong upward drift
        p.gravity = -0.04f; // Continues rising like flame embers
        p.color = fire_cols[i % 4];
        p.timer = 0;
        p.max_timer = 20 + (i % 5);
        p.size = (i % 3 == 0) ? 3 : 2;
        p.behavior = ParticleBehavior::RISING_EMBER;
        p.active = true;
        particles_.push_back(p);
    }
}

void BattleFXManager::spawn_ice_cascade(float target_x, float target_y, uint8_t count) {
    static const uint32_t ice_cols[3] = { 0xFF79C0FF, 0xFFA5D6FF, 0xFFFFFFFF }; // Cyan, Frost Blue, Diamond White
    for (uint8_t i = 0; i < count; ++i) {
        float angle = 1.57f + (static_cast<float>(i % 7) - 3.0f) * 0.3f;
        float speed = 1.5f + static_cast<float>(i % 4) * 0.7f;
        BattleParticle p;
        p.x = target_x + static_cast<float>((i % 7) - 3) * 3.5f;
        p.y = target_y - 12.0f + static_cast<float>(i % 4) * 2.0f; // Starts above
        p.vx = std::cos(angle) * speed * 0.4f;
        p.vy = std::abs(std::sin(angle) * speed) + 0.8f; // Falling sharp crystals
        p.gravity = 0.12f;
        p.color = ice_cols[i % 3];
        p.timer = 0;
        p.max_timer = 18 + (i % 4);
        p.size = (i % 2 == 0) ? 2 : 3;
        p.behavior = ParticleBehavior::FALLING_CRYSTAL;
        p.active = true;
        particles_.push_back(p);
    }
}

void BattleFXManager::spawn_lightning_sparks(float target_x, float target_y, uint8_t count) {
    static const uint32_t lit_cols[3] = { 0xFFFFDF5D, 0xFF79C0FF, 0xFFFFFFFF }; // Bright Yellow, Spark Blue, White
    for (uint8_t i = 0; i < count; ++i) {
        float angle = (static_cast<float>(i) / static_cast<float>(count)) * 6.2831853f;
        float speed = 2.5f + static_cast<float>(i % 4) * 1.0f; // High speed
        BattleParticle p;
        p.x = target_x;
        p.y = target_y;
        p.vx = std::cos(angle) * speed;
        p.vy = std::sin(angle) * speed;
        p.drag = 0.88f;
        p.color = lit_cols[i % 3];
        p.timer = 0;
        p.max_timer = 14 + (i % 3);
        p.size = 2;
        p.behavior = ParticleBehavior::ZIGZAG_SPARK;
        p.active = true;
        particles_.push_back(p);
    }
}

void BattleFXManager::spawn_holy_radiance(float target_x, float target_y, uint8_t count) {
    static const uint32_t holy_cols[3] = { 0xFFFFD700, 0xFFFFF8DC, 0xFFFFFFFF }; // Gold, Cornsilk, Pure White
    for (uint8_t i = 0; i < count; ++i) {
        float angle = (static_cast<float>(i) / static_cast<float>(count)) * 6.2831853f;
        float speed = 1.2f + static_cast<float>(i % 3) * 0.6f;
        BattleParticle p;
        p.x = target_x;
        p.y = target_y;
        p.vx = std::cos(angle) * speed;
        p.vy = std::sin(angle) * speed - 0.5f; // Slight upward buoyancy
        p.color = holy_cols[i % 3];
        p.timer = 0;
        p.max_timer = 22;
        p.size = (i % 2 == 0) ? 2 : 3;
        p.behavior = ParticleBehavior::RADIAL_BURST;
        p.active = true;
        particles_.push_back(p);
    }
}

void BattleFXManager::spawn_healing_motes(float target_x, float target_y, uint8_t count) {
    static const uint32_t heal_cols[3] = { 0xFF56D364, 0xFF7EE787, 0xFFFFFFFF }; // Emerald Green, Light Green, Soft White
    for (uint8_t i = 0; i < count; ++i) {
        BattleParticle p;
        p.x = target_x + static_cast<float>((i % 5) - 2) * 3.0f;
        p.y = target_y + 6.0f - static_cast<float>(i % 3) * 3.0f;
        p.vx = static_cast<float>((i % 3) - 1) * 0.3f;
        p.vy = -1.2f - static_cast<float>(i % 3) * 0.4f; // Gentle upward motes
        p.gravity = -0.02f;
        p.color = heal_cols[i % 3];
        p.timer = 0;
        p.max_timer = 24;
        p.size = (i % 2 == 0) ? 2 : 3;
        p.behavior = ParticleBehavior::HEALING_MOTE;
        p.active = true;
        particles_.push_back(p);
    }
}

void BattleFXManager::spawn_nuclear_nova(float target_x, float target_y, uint8_t count) {
    static const uint32_t nuke_cols[4] = { 0xFFFF0033, 0xFFFF7B72, 0xFFFFDF5D, 0xFFFFFFFF }; // Crimson, Bright Red, Solar Yellow, White
    for (uint8_t i = 0; i < count; ++i) {
        float angle = (static_cast<float>(i) / static_cast<float>(count)) * 6.2831853f;
        float speed = 2.5f + static_cast<float>(i % 5) * 1.0f; // High velocity concentric shockwave
        BattleParticle p;
        p.x = target_x;
        p.y = target_y;
        p.vx = std::cos(angle) * speed;
        p.vy = std::sin(angle) * speed;
        p.color = nuke_cols[i % 4];
        p.timer = 0;
        p.max_timer = 24;
        p.size = (i % 2 == 0) ? 3 : 4;
        p.behavior = ParticleBehavior::EXPANDING_NOVA;
        p.active = true;
        particles_.push_back(p);
    }
}

void BattleFXManager::spawn_status_cloud(float target_x, float target_y, uint32_t color, uint8_t count) {
    for (uint8_t i = 0; i < count; ++i) {
        float angle = (static_cast<float>(i) / static_cast<float>(count)) * 6.2831853f;
        float speed = 0.8f + static_cast<float>(i % 3) * 0.5f;
        BattleParticle p;
        p.x = target_x + std::cos(angle) * 4.0f;
        p.y = target_y + std::sin(angle) * 4.0f;
        p.vx = std::cos(angle + 1.2f) * speed;
        p.vy = std::sin(angle + 1.2f) * speed;
        p.color = (i % 3 == 0) ? 0xFFFFFFFF : color;
        p.timer = 0;
        p.max_timer = 20;
        p.size = 2;
        p.behavior = ParticleBehavior::SWIRLING_CLOUD;
        p.active = true;
        particles_.push_back(p);
    }
}

void BattleFXManager::spawn_magic_vfx(float target_x, float target_y, uint8_t spell_or_skill_id, uint8_t element) {
    // 1. Healing Spells (CURE, CUR2, CUR3, CUR4, HEAL, HEL2, HEL3)
    if (spell_or_skill_id == 0 || spell_or_skill_id == 16 || spell_or_skill_id == 19 || spell_or_skill_id == 32 ||
        spell_or_skill_id == 35 || spell_or_skill_id == 48 || spell_or_skill_id == 51) {
        spawn_healing_motes(target_x, target_y, 14);
        return;
    }

    // 2. Nuclear / Catastrophic Spells & Skills (NUKE, FADE, NUCLEAR)
    if (spell_or_skill_id == 60 || spell_or_skill_id == 57 || spell_or_skill_id == (25 + 66)) {
        spawn_nuclear_nova(target_x, target_y, 32);
        return;
    }

    // 3. Holy / Undead Smites (HARM, HRM2, HRM3, HRM4)
    if (spell_or_skill_id == 1 || spell_or_skill_id == 17 || spell_or_skill_id == 34 || spell_or_skill_id == 49) {
        spawn_holy_radiance(target_x, target_y, 16);
        return;
    }

    // 4. Element-Specific Emitters
    if (element & 0x10) { // Fire (FIRE, FIR2, FIR3, HEAT, BLAZE, CREMATION, INFERNO, SCORCH)
        spawn_fire_burst(target_x, target_y, 16);
    } else if (element & 0x20) { // Ice (ICE, ICE2, ICE3, FROST)
        spawn_ice_cascade(target_x, target_y, 16);
    } else if (element & 0x40) { // Lightning (LIT, LIT2, LIT3, THUNDER)
        spawn_lightning_sparks(target_x, target_y, 16);
    } else if (element & 0x08) { // Death / Dark (RUB, BANE, XXXX, SQUIRT, CRACK, INK)
        spawn_status_cloud(target_x, target_y, 0xFFFF7B72, 14); // Crimson Death Cloud
    } else if (element & 0x02) { // Poison / Toxic (PURE, TOXIC, POISON, POISON_GAS)
        spawn_status_cloud(target_x, target_y, 0xFF56D364, 14); // Toxic Green Cloud
    } else if (element & 0x04) { // Time (HOLD, STOP, ZAP, STARE)
        spawn_status_cloud(target_x, target_y, 0xFFD2A8FF, 14); // Purple Time Warp
    } else if (element & 0x01) { // Status (SLEP, MUTE, DARK, CONF, GLANCE, GAZE, TRANCE)
        spawn_status_cloud(target_x, target_y, 0xFF79C0FF, 14); // Cyan Status Shimmer
    } else { // Neutral / Water / Non-Elemental (TSUNAMI, CYCLONE, SNORT, RUSE, FAST)
        if (spell_or_skill_id == (24 + 66)) { // TSUNAMI
            spawn_ice_cascade(target_x, target_y, 20); // Tidal Cascade
        } else if (spell_or_skill_id == (20 + 66)) { // CYCLONE
            spawn_status_cloud(target_x, target_y, 0xFFF0F6FC, 20); // Wind Vortex
        } else {
            spawn_spell_particles(target_x, target_y, element, 16);
        }
    }
}

void BattleFXManager::spawn_spell_particles(float target_x, float target_y, uint8_t spell_element, uint8_t count) {
    uint32_t base_color = 0xFFF0F6FC; // Neutral
    if (spell_element & 0x01) { // Status / Dia
        base_color = 0xFF79C0FF; // Ice blue
    } else if (spell_element & 0x02) { // Poison / Tox
        base_color = 0xFF56D364; // Toxic green
    } else if (spell_element & 0x04) { // Time / Harm
        base_color = 0xFFD2A8FF; // Purple
    } else if (spell_element & 0x08) { // Death / Rub
        base_color = 0xFFFF7B72; // Dark Red
    } else if (spell_element & 0x10) { // Fire
        base_color = 0xFFFFA657; // Flame Orange
    } else if (spell_element & 0x20) { // Ice
        base_color = 0xFFA5D6FF; // Frost Cyan
    } else if (spell_element & 0x40) { // Lightning / Lit
        base_color = 0xFFFFDF5D; // Bright Yellow
    }

    for (uint8_t i = 0; i < count; ++i) {
        float angle = (static_cast<float>(i) / static_cast<float>(count)) * 6.2831853f;
        float speed = 1.5f + static_cast<float>(i % 4) * 0.7f;
        BattleParticle p;
        p.x = target_x;
        p.y = target_y;
        p.vx = std::cos(angle) * speed;
        p.vy = std::sin(angle) * speed;
        p.color = (i % 3 == 0) ? 0xFFFFFFFF : base_color;
        p.timer = 0;
        p.max_timer = 20;
        p.size = (i % 2 == 0) ? 2 : 3;
        p.behavior = ParticleBehavior::RADIAL_BURST;
        p.active = true;
        particles_.push_back(p);
    }
}

void BattleFXManager::update() {
    for (auto& p : particles_) {
        if (!p.active) continue;
        p.timer++;
        p.x += p.vx;
        p.y += p.vy;
        p.vy += p.gravity;
        p.vx *= p.drag;
        p.vy *= p.drag;

        if (p.behavior == ParticleBehavior::ZIGZAG_SPARK && (p.timer % 3 == 0)) {
            // Jitter for electric arcs
            p.vx += (p.timer % 2 == 0) ? 0.6f : -0.6f;
        }

        if (p.timer >= p.max_timer) {
            p.active = false;
        }
    }

    particles_.erase(
        std::remove_if(particles_.begin(), particles_.end(), [](const BattleParticle& p) {
            return !p.active;
        }),
        particles_.end()
    );
}

void BattleFXManager::render(PixelSurface& surface) const {
    for (const auto& p : particles_) {
        if (!p.active) continue;
        int px = static_cast<int>(p.x);
        int py = static_cast<int>(p.y);
        UIRenderer::draw_rect(surface, px, py, p.size, p.size, p.color);
    }
}

} // namespace ff1
