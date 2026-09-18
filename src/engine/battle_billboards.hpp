#ifndef BATTLE_BILLBOARDS_HPP
#define BATTLE_BILLBOARDS_HPP

#include "ui/pixel_surface.hpp"
#include <string>
#include <vector>
#include <cstdint>

namespace ff1 {

struct CombatBillboard {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = -1.2f;
    std::string text;
    std::string sub_text; // e.g. "4 HITS!"
    uint32_t color = 0xFFFFFFFF;
    int timer = 0;
    int max_timer = 36;   // ~600ms at 60 FPS
    bool is_crit = false;
    bool active = true;
};

class BattleBillboardManager {
public:
    BattleBillboardManager() = default;
    ~BattleBillboardManager() = default;

    void spawn_damage(float x, float y, int damage, int hits, bool is_crit, bool is_weakness = false);
    void spawn_heal(float x, float y, int heal_amount);
    void spawn_miss(float x, float y, bool is_ineffective = false);

    void update();
    void render(PixelSurface& surface) const;
    void clear() { billboards_.clear(); }

    const std::vector<CombatBillboard>& get_billboards() const { return billboards_; }

private:
    std::vector<CombatBillboard> billboards_;
};

} // namespace ff1

#endif // BATTLE_BILLBOARDS_HPP
