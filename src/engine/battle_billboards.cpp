#include "battle_billboards.hpp"
#include "ui/font.hpp"
#include "ui_renderer.hpp"
#include <algorithm>

namespace ff1 {

void BattleBillboardManager::spawn_damage(float x, float y, int damage, int hits, bool is_crit, bool is_weakness) {
    CombatBillboard b;
    b.x = x;
    b.y = y;
    b.vx = is_crit ? 0.2f : 0.0f;
    b.vy = is_crit ? -1.8f : -1.2f;
    b.text = std::to_string(damage);
    if (hits > 1) {
        b.sub_text = std::to_string(hits) + " HITS!";
    }
    b.is_crit = is_crit;

    if (is_crit) {
        b.color = 0xFFFFD700; // Gold
    } else if (is_weakness) {
        b.color = 0xFFFF7B72; // Coral Red / Weakness
    } else {
        b.color = 0xFFF0F6FC; // Crisp White
    }

    b.timer = 0;
    b.max_timer = 36;
    b.active = true;
    billboards_.push_back(b);
}

void BattleBillboardManager::spawn_heal(float x, float y, int heal_amount) {
    CombatBillboard b;
    b.x = x;
    b.y = y;
    b.vx = 0.0f;
    b.vy = -1.0f;
    b.text = "+" + std::to_string(heal_amount);
    b.sub_text = "";
    b.color = 0xFF3FB950; // Vibrant Green
    b.timer = 0;
    b.max_timer = 36;
    b.active = true;
    billboards_.push_back(b);
}

void BattleBillboardManager::spawn_miss(float x, float y, bool is_ineffective) {
    CombatBillboard b;
    b.x = x;
    b.y = y;
    b.vx = 0.0f;
    b.vy = -0.8f;
    b.text = is_ineffective ? "INEFFECTIVE" : "MISS";
    b.sub_text = "";
    b.color = 0xFF8B949E; // Muted Gray
    b.timer = 0;
    b.max_timer = 36;
    b.active = true;
    billboards_.push_back(b);
}

void BattleBillboardManager::update() {
    const float gravity = 0.04f;
    for (auto& b : billboards_) {
        if (!b.active) continue;
        b.timer++;
        b.x += b.vx;
        b.y += b.vy;
        b.vy += gravity; // Parabolic trajectory
        if (b.timer >= b.max_timer) {
            b.active = false;
        }
    }

    billboards_.erase(
        std::remove_if(billboards_.begin(), billboards_.end(), [](const CombatBillboard& b) {
            return !b.active;
        }),
        billboards_.end()
    );
}

void BattleBillboardManager::render(PixelSurface& surface) const {
    for (const auto& b : billboards_) {
        if (!b.active) continue;

        int px = static_cast<int>(b.x);
        int py = static_cast<int>(b.y);

        // Subtle dark drop-shadow for contrast
        Font::draw_string_px(surface, px + 1, py + 1, b.text, 0xFF000000);
        Font::draw_string_px(surface, px, py, b.text, b.color);

        if (!b.sub_text.empty()) {
            Font::draw_string_px(surface, px + 1, py + 10, b.sub_text, 0xFF000000);
            Font::draw_string_px(surface, px, py + 9, b.sub_text, b.is_crit ? 0xFFFFA657 : 0xFFE5C07B);
        }
    }
}

} // namespace ff1
