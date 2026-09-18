#ifndef BATTLE_FX_HPP
#define BATTLE_FX_HPP

#include "ui/pixel_surface.hpp"
#include <vector>
#include <cstdint>

namespace ff1 {

enum class ParticleBehavior : uint8_t {
    RADIAL_BURST,
    RISING_EMBER,
    FALLING_CRYSTAL,
    ZIGZAG_SPARK,
    EXPANDING_NOVA,
    HEALING_MOTE,
    SWIRLING_CLOUD
};

struct BattleParticle {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float gravity = 0.0f;
    float drag = 0.94f;
    uint32_t color = 0xFFFFFFFF;
    int timer = 0;
    int max_timer = 20;
    uint8_t size = 2; // 1 to 4px
    ParticleBehavior behavior = ParticleBehavior::RADIAL_BURST;
    bool active = true;
};

class BattleFXManager {
public:
    BattleFXManager() = default;
    ~BattleFXManager() = default;

    void spawn_slash(float target_x, float target_y);
    void spawn_spell_particles(float target_x, float target_y, uint8_t spell_element, uint8_t count = 16);

    void spawn_fire_burst(float target_x, float target_y, uint8_t count = 16);
    void spawn_ice_cascade(float target_x, float target_y, uint8_t count = 16);
    void spawn_lightning_sparks(float target_x, float target_y, uint8_t count = 16);
    void spawn_holy_radiance(float target_x, float target_y, uint8_t count = 16);
    void spawn_healing_motes(float target_x, float target_y, uint8_t count = 14);
    void spawn_nuclear_nova(float target_x, float target_y, uint8_t count = 32);
    void spawn_status_cloud(float target_x, float target_y, uint32_t color, uint8_t count = 14);

    void spawn_magic_vfx(float target_x, float target_y, uint8_t spell_or_skill_id, uint8_t element);

    void update();
    void render(PixelSurface& surface) const;
    void clear() { particles_.clear(); }

    const std::vector<BattleParticle>& get_particles() const { return particles_; }

private:
    std::vector<BattleParticle> particles_;
};

} // namespace ff1

#endif // BATTLE_FX_HPP
