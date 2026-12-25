#include "battle_renderer.hpp"
#include "battle_billboards.hpp"
#include "battle_fx.hpp"
#include "ui_renderer.hpp"
#include "ui/font.hpp"
#include "ui/window_box.hpp"
#include "chr_decoder.hpp"
#include "core/battle_engine.hpp"
#include "core/menu_engine.hpp"
#include "data/data_loader.hpp"
#include "data/game_data_utils.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace ff1 {

void BattleRenderer::draw_battle(
    PixelSurface& surface,
    uint64_t frame_counter,
    const BattleEngine& battle,
    const GameSaveData& save_data,
    const DataLoader& loader
) {
    (void)frame_counter;
    const auto& anim = battle.get_animation_state();
    BattleState bstate = battle.get_state();
    int shake_x = anim.active ? anim.screen_shake : 0;
    bool is_ws = (surface.width >= 426);

    // 0. Screen Background Clear (brief impact flash on frames 6..8 for magic/skills)
    uint32_t bg_clear = 0xFF0D1117; // Modern Deep Slate
    if (anim.active && anim.screen_flash && anim.timer >= 6 && anim.timer <= 8) {
        bg_clear = lut_NESPalette[anim.flash_color % 64];
    }
    UIRenderer::clear(surface, bg_clear);

    // 1. Draw Backdrop Scenery
    const auto& bank_07 = loader.get_chr_bank_07();
    const auto& bank_08 = loader.get_chr_bank_08();
    const auto& bank_09 = loader.get_chr_bank_09();
    const auto& fiend_tsa = loader.get_fiend_tsa();
    const auto& chaos_tsa = loader.get_chaos_tsa();

    uint8_t bd_id = battle.get_backdrop_id();
    uint8_t pal_idx = bd_id & 0x07;
    std::array<uint8_t, 4> bpal = loader.get_backdrop_palette(pal_idx);

    const uint8_t* bd_page_data = nullptr;
    size_t bd_page_len = 0;
    if (bd_id < 8) {
        size_t bd_page_off = static_cast<size_t>(bd_id) * 2048;
        if (bd_page_off + 2048 <= bank_07.size()) {
            bd_page_data = &bank_07[bd_page_off];
            bd_page_len = 2048;
        }
    } else {
        size_t bd_page_off = static_cast<size_t>(bd_id - 8) * 2048;
        if (bd_page_off + 2048 <= bank_08.size()) {
            bd_page_data = &bank_08[bd_page_off];
            bd_page_len = 2048;
        }
    }

    int stage_h = is_ws ? 172 : 152;
    int num_cols = (surface.width + 7) / 8;

    // Render repeating backdrop tiles across top stage
    if (bd_page_data != nullptr) {
        for (int row = 0; row < 4; ++row) {
            uint8_t additive = static_cast<uint8_t>(row * 4);
            int py = (is_ws ? 22 : 16) + row * 8;

            for (int col = 0; col < num_cols; ++col) {
                uint8_t tile_pattern = (col % 4) + 1;
                uint8_t tile_num = tile_pattern + additive;
                size_t tile_off = static_cast<size_t>(tile_num) * 16;
                if (tile_off + 16 <= bd_page_len) {
                    PixelBuffer8x8 tile = CHRDecoder::decode_chr_tile(&bd_page_data[tile_off], bpal, false, false, false);
                    UIRenderer::draw_chr_tile(surface, col * 8 + shake_x, py, tile);
                }
            }
        }
    }

    // Horizon & Arena Separator Line
    uint32_t horizon_col = lut_NESPalette[bpal[1] % 64];
    int horizon_y = is_ws ? 54 : 48;
    UIRenderer::draw_rect(surface, 0, horizon_y, surface.width, 1, horizon_col);

    // 2. Draw Active Monsters
    const auto& monsters = battle.get_monsters();
    const auto& formation = battle.get_formation();

    uint8_t pattern_sel = formation.pattern_sel;
    const uint8_t* page_data = nullptr;
    size_t page_len = 0;

    if (pattern_sel < 8) {
        size_t page_off = static_cast<size_t>(pattern_sel) * 2048;
        if (page_off + 2048 <= bank_07.size()) {
            page_data = &bank_07[page_off];
            page_len = 2048;
        }
    } else {
        size_t page_off = static_cast<size_t>(pattern_sel - 8) * 2048;
        if (page_off + 2048 <= bank_08.size()) {
            page_data = &bank_08[page_off];
            page_len = 2048;
        }
    }

    auto get_monster_center = [&](const ActiveMonster& mon, float& out_x, float& out_y) {
        int mx = mon.screen_x + (is_ws ? 32 : 0);
        int my = mon.screen_y + (is_ws ? 12 : 0);
        int half_w = (mon.size_type == 3) ? 56 : (mon.size_type == 2) ? 32 : (mon.size_type == 1) ? 24 : 16;
        int half_h = (mon.size_type == 3) ? 48 : (mon.size_type == 2) ? 32 : (mon.size_type == 1) ? 24 : 16;
        out_x = static_cast<float>(mx + half_w);
        out_y = static_cast<float>(my + half_h);
    };

    auto monster_hit_this_anim = [&](size_t m_idx, bool& out_slain) -> bool {
        out_slain = false;
        if (!anim.active) return false;
        if (!anim.target_hits.empty()) {
            for (const auto& h : anim.target_hits) {
                if (!h.is_party && h.idx == m_idx) {
                    out_slain = h.slain;
                    return !h.is_heal && !h.is_ineffective && !h.is_miss;
                }
            }
            return false;
        }
        if (anim.action_type == ActionType::ATTACK && anim.is_party_actor && anim.target_idx == m_idx && !anim.is_miss && !anim.is_ineffective) {
            out_slain = anim.target_slain;
            return true;
        }
        return false;
    };

    for (size_t m = 0; m < monsters.size(); ++m) {
        bool slain_this_anim = false;
        bool hit_this_anim = monster_hit_this_anim(m, slain_this_anim);

        if (!monsters[m].alive && !(slain_this_anim && anim.timer < 20)) {
            continue;
        }

        // Damage flashing during impact window
        if (hit_this_anim && anim.timer >= 6 && anim.timer < 20 && ((anim.timer / 2) % 2 == 0)) {
            continue; // Blink
        }

        const auto& mon = monsters[m];
        int mx = mon.screen_x + shake_x;
        int my = mon.screen_y;
        if (is_ws) {
            // Widescreen offset adjustments
            mx = mon.screen_x + 32 + shake_x;
            my = mon.screen_y + 12;
        }

        uint8_t pal_id = formation.palette_id[mon.palette_index % 2];
        std::array<uint8_t, 4> mpal = loader.get_monster_palette(pal_id);

        if (page_data != nullptr) {
            if (mon.size_type == 0) {
                // Small Monster (4x4 tiles = 32x32 px)
                uint8_t start_tile = (mon.graphic_index == 0) ? 0x12 : 0x22;
                for (int ty = 0; ty < 4; ++ty) {
                    for (int tx = 0; tx < 4; ++tx) {
                        size_t tile_off = static_cast<size_t>(start_tile + ty * 4 + tx) * 16;
                        if (tile_off + 16 <= page_len) {
                            PixelBuffer8x8 tile = CHRDecoder::decode_chr_tile(&page_data[tile_off], mpal, false, false, true);
                            UIRenderer::draw_chr_tile(surface, mx + tx * 8, my + ty * 8, tile);
                        }
                    }
                }
            } else if (mon.size_type == 1) {
                // Large Monster (6x6 tiles = 48x48 px)
                uint8_t start_tile = (mon.graphic_index == 0) ? 0x32 : 0x56;
                for (int ty = 0; ty < 6; ++ty) {
                    for (int tx = 0; tx < 6; ++tx) {
                        size_t tile_off = static_cast<size_t>(start_tile + ty * 6 + tx) * 16;
                        if (tile_off + 16 <= page_len) {
                            PixelBuffer8x8 tile = CHRDecoder::decode_chr_tile(&page_data[tile_off], mpal, false, false, true);
                            UIRenderer::draw_chr_tile(surface, mx + tx * 8, my + ty * 8, tile);
                        }
                    }
                }
            } else if (mon.size_type == 2) {
                // Fiend Boss (8x8 tiles = 64x64 px)
                size_t fiend_off = static_cast<size_t>(mon.graphic_index % 4) * 80;
                for (int ty = 0; ty < 8; ++ty) {
                    for (int tx = 0; tx < 8; ++tx) {
                        if (fiend_off + ty * 8 + tx < fiend_tsa.size()) {
                            uint8_t tile_id = fiend_tsa[fiend_off + ty * 8 + tx];
                            size_t tile_off = static_cast<size_t>(tile_id) * 16;
                            if (tile_off + 16 <= page_len) {
                                PixelBuffer8x8 tile = CHRDecoder::decode_chr_tile(&page_data[tile_off], mpal, false, false, true);
                                UIRenderer::draw_chr_tile(surface, mx + tx * 8, my + ty * 8, tile);
                            }
                        }
                    }
                }
            } else if (mon.size_type == 3) {
                // Chaos (14x12 tiles = 112x96 px)
                for (int ty = 0; ty < 12; ++ty) {
                    for (int tx = 0; tx < 14; ++tx) {
                        size_t tsa_idx = ty * 14 + tx;
                        if (tsa_idx < chaos_tsa.size()) {
                            uint8_t tile_id = chaos_tsa[tsa_idx];
                            size_t tile_off = static_cast<size_t>(tile_id) * 16;
                            if (tile_off + 16 <= page_len) {
                                PixelBuffer8x8 tile = CHRDecoder::decode_chr_tile(&page_data[tile_off], mpal, false, false, true);
                                UIRenderer::draw_chr_tile(surface, mx + tx * 8, my + ty * 8, tile);
                            }
                        }
                    }
                }
            }
        }

        // Synchronized Target Cursor indicator over monster
        if (battle.get_state() == BattleState::TARGET_SELECT && !battle.is_targeting_party() && battle.get_target_cursor() == m) {
            int cur_y = my + ((mon.size_type == 3) ? 44 : ((mon.size_type == 2) ? 28 : ((mon.size_type == 1) ? 20 : 12)));
            Font::draw_string_px(surface, mx - 12, cur_y, ">", 0xFFFFD700);
            // Visual bracket highlight
            int bw = (mon.size_type == 3) ? 116 : (mon.size_type == 2) ? 68 : (mon.size_type == 1) ? 52 : 36;
            int bh = (mon.size_type == 3) ? 100 : (mon.size_type == 2) ? 68 : (mon.size_type == 1) ? 52 : 36;
            UIRenderer::draw_rect(surface, mx - 2, my - 2, bw, 1, 0x88FFD700);
            UIRenderer::draw_rect(surface, mx - 2, my + bh + 1, bw, 1, 0x88FFD700);
        }
    }

    // 3. Draw 4 Heroes in Vertical Column
    uint8_t active_hero = battle.get_active_hero();
    static const uint8_t pose_tsa[6][3] = {
        {0x00, 0x02, 0x04}, // 0: STANDING
        {0x00, 0x02, 0x06}, // 1: STEP_FORWARD
        {0x08, 0x0A, 0x0C}, // 2: ATTACK_SWING (Arm Back)
        {0x00, 0x02, 0x06}, // 3: ATTACK_SWING (Arm Forward)
        {0x0E, 0x10, 0x12}, // 4: CAST_SPELL / CHEER
        {0x14, 0x16, 0x18}  // 5: CROUCH / HURT
    };

    for (size_t i = 0; i < 4; ++i) {
        const auto& hero = save_data.party[i];
        HeroPose pose = battle.get_hero_pose(static_cast<uint8_t>(i), save_data);

        // Defender damage flash
        if (anim.active && anim.defender_flash && !anim.is_party_actor && anim.target_idx == i) {
            continue; // Blink
        }

        int hx = is_ws ? (surface.width - 70) : 168;
        int hy = is_ws ? (62 + static_cast<int>(i) * 26) : (48 + static_cast<int>(i) * 24);

        bool is_acting = (bstate == BattleState::HERO_COMMAND_SELECT && active_hero == i) ||
                         (anim.active && anim.is_party_actor && anim.actor_idx == i);

        if (is_acting || pose == HeroPose::STEP_FORWARD || pose == HeroPose::ATTACK_SWING || pose == HeroPose::CAST_SPELL) {
            hx -= (is_ws ? 16 : 16); // Active hero steps forward
        }
        hx += shake_x;

        std::array<uint8_t, 4> hpal = loader.get_battle_sprite_palette(hero.char_class);
        if (hero.status_ailments & Status::STONE) {
            hpal = {0x0F, 0x30, 0x10, 0x00}; // Stone palette
        }

        size_t bat_spr_base = 0x1000;
        size_t class_offset = bat_spr_base + (static_cast<size_t>(hero.char_class) % 12) * 512;

        if (pose == HeroPose::DEAD) {
            int dead_x = hx - 8;
            int dead_y = hy + 8;
            for (int r = 0; r < 2; ++r) {
                for (int c = 0; c < 3; ++c) {
                    uint8_t tile_id = static_cast<uint8_t>(0x1A + r * 3 + c);
                    size_t tile_off = class_offset + static_cast<size_t>(tile_id) * 16;
                    if (tile_off + 16 <= bank_09.size()) {
                        PixelBuffer8x8 tile = CHRDecoder::decode_chr_tile(&bank_09[tile_off], hpal, false, false, true);
                        UIRenderer::draw_chr_tile(surface, dead_x + c * 8, dead_y + r * 8, tile);
                    }
                }
            }
        } else {
            int p_idx = 0;
            if (pose == HeroPose::STEP_FORWARD || is_acting) p_idx = 1;
            if (pose == HeroPose::ATTACK_SWING || (anim.active && anim.is_party_actor && anim.actor_idx == i && anim.action_type == ActionType::ATTACK)) {
                p_idx = (anim.timer < 10) ? 2 : 1;
            } else if (pose == HeroPose::CAST_SPELL || (anim.active && anim.is_party_actor && anim.actor_idx == i && anim.action_type == ActionType::MAGIC)) {
                p_idx = 4;
            } else if (pose == HeroPose::CROUCH) {
                p_idx = 5;
            }

            for (int r = 0; r < 3; ++r) {
                uint8_t base_tile = pose_tsa[p_idx][r];
                size_t off_l = class_offset + static_cast<size_t>(base_tile) * 16;
                size_t off_r = class_offset + static_cast<size_t>(base_tile + 1) * 16;

                if (off_l + 16 <= bank_09.size() && off_r + 16 <= bank_09.size()) {
                    PixelBuffer8x8 tile_l = CHRDecoder::decode_chr_tile(&bank_09[off_l], hpal, false, false, true);
                    PixelBuffer8x8 tile_r = CHRDecoder::decode_chr_tile(&bank_09[off_r], hpal, false, false, true);
                    UIRenderer::draw_chr_tile(surface, hx, hy + r * 8, tile_l);
                    UIRenderer::draw_chr_tile(surface, hx + 8, hy + r * 8, tile_r);
                }
            }
        }

        // Synchronized Target Cursor indicator over hero (during CURE / item target select)
        if (battle.get_state() == BattleState::TARGET_SELECT && battle.is_targeting_party() && battle.get_target_cursor() == i) {
            Font::draw_string_px(surface, hx - 12, hy + 8, ">", 0xFFFFD700);
        }
    }

    // 4. Trigger Billboards & Particle FX on Animation Events
    auto& vis = battle.get_visual_state();
    if (anim.active && anim.timer != vis.last_anim_timer) {
        vis.last_anim_timer = anim.timer;

        if (anim.timer == 6) {
            // Spawn hit billboards and particles
            float target_x = 0.0f, target_y = 0.0f;
            if (anim.is_party_actor && anim.target_idx < monsters.size()) {
                const auto& tm = monsters[anim.target_idx];
                target_x = static_cast<float>(tm.screen_x + (is_ws ? 48 : 16));
                target_y = static_cast<float>(tm.screen_y + (is_ws ? 20 : 16));
            } else if (!anim.is_party_actor && anim.target_idx < 4) {
                target_x = static_cast<float>(is_ws ? (surface.width - 70) : 168);
                target_y = static_cast<float>(is_ws ? (62 + anim.target_idx * 26) : (48 + anim.target_idx * 24));
            }

            if (anim.action_type == ActionType::MAGIC && !anim.target_hits.empty()) {
                const auto& sp = loader.get_spell(anim.spell_id);
                for (const auto& hit : anim.target_hits) {
                    float tx = 0.0f, ty = 0.0f;
                    if (!hit.is_party && hit.idx < monsters.size()) {
                        get_monster_center(monsters[hit.idx], tx, ty);
                    } else if (hit.is_party && hit.idx < 4) {
                        tx = static_cast<float>(is_ws ? (surface.width - 70) : 168) + 8.0f;
                        ty = static_cast<float>(is_ws ? (62 + hit.idx * 26) : (48 + hit.idx * 24)) + 12.0f;
                    } else {
                        continue;
                    }
                    vis.fx_mgr.spawn_magic_vfx(tx, ty, anim.spell_id, sp.element);
                    if (hit.is_ineffective || hit.is_miss) {
                        vis.billboard_mgr.spawn_miss(tx - 16.0f, ty - 8.0f, hit.is_ineffective);
                    } else if (hit.is_heal && hit.damage > 0) {
                        vis.billboard_mgr.spawn_heal(tx - 8.0f, ty - 8.0f, hit.damage);
                    } else if (hit.damage > 0) {
                        vis.billboard_mgr.spawn_damage(tx - 8.0f, ty - 8.0f, hit.damage, 1, false);
                    }
                }
            } else if (anim.is_miss || anim.is_ineffective) {
                vis.billboard_mgr.spawn_miss(target_x, target_y, anim.is_ineffective);
            } else if (anim.action_type == ActionType::ATTACK) {
                vis.billboard_mgr.spawn_damage(target_x, target_y, anim.damage, anim.hits, anim.is_crit);
                vis.fx_mgr.spawn_slash(target_x + 8, target_y + 8);
            } else if (anim.action_type == ActionType::MAGIC) {
                if (anim.damage > 0) {
                    vis.billboard_mgr.spawn_damage(target_x, target_y, anim.damage, 1, false);
                }
                const auto& sp = loader.get_spell(anim.spell_id);
                bool is_aoe = (sp.target == 0x01 || sp.target == 0x08);

                if (anim.is_party_actor) {
                    if (is_aoe) {
                        for (size_t m = 0; m < monsters.size(); ++m) {
                            if (!monsters[m].alive) continue;
                            float mx = 0.0f, my = 0.0f;
                            get_monster_center(monsters[m], mx, my);
                            vis.fx_mgr.spawn_magic_vfx(mx, my, anim.spell_id, sp.element);
                        }
                    } else {
                        vis.fx_mgr.spawn_magic_vfx(target_x + 8, target_y + 8, anim.spell_id, sp.element);
                    }
                } else {
                    // Monster / Enemy Cast
                    if (is_aoe) {
                        for (size_t p = 0; p < 4; ++p) {
                            float hx = static_cast<float>(is_ws ? (surface.width - 70) : 168) + 8;
                            float hy = static_cast<float>(is_ws ? (62 + p * 26) : (48 + p * 24)) + 8;
                            vis.fx_mgr.spawn_magic_vfx(hx, hy, anim.spell_id, sp.element);
                        }
                    } else {
                        vis.fx_mgr.spawn_magic_vfx(target_x + 8, target_y + 8, anim.spell_id, sp.element);
                    }
                }
            }
        }
    }

    vis.billboard_mgr.update();
    vis.fx_mgr.update();
    vis.fx_mgr.render(surface);
    vis.billboard_mgr.render(surface);

    // 5. Top Overhead Action Banner (single-line, badge right-aligned inside border)
    UIRenderer::draw_rect(surface, 6, 4, surface.width - 12, 16, 0xCC161B22);
    UIRenderer::draw_rect(surface, 6, 4, surface.width - 12, 1, 0xFF30363D);
    UIRenderer::draw_rect(surface, 6, 19, surface.width - 12, 1, 0xFF30363D);

    // Speed / Auto-Battle Badge on Top-Right
    const auto* qol = battle.get_qol_settings();
    bool auto_active = (qol != nullptr) ? qol->auto_battle_repeat_turn : false;
    std::string speed_badge = auto_active ? "[AUTO 2x]" : "[1x]";
    int badge_x = surface.width - 10 - static_cast<int>(speed_badge.size()) * 8;
    Font::draw_string_px(surface, badge_x, 8, speed_badge, auto_active ? 0xFFFFD700 : 0xFF8B949E);

    // Top banner shows high-level phase/turn/action headline only (detailed log lives in BATTLE ACTION panel)
    std::string banner_text;
    const std::string hero_name = (active_hero < 4) ? save_data.party[active_hero].name : "HERO";
    switch (bstate) {
        case BattleState::SURPRISE_CHECK:
            if (battle.get_surprise() == SurpriseType::PREEMPTIVE) banner_text = "Preemptive Strike!";
            else if (battle.get_surprise() == SurpriseType::AMBUSH) banner_text = "Monsters Strike First!";
            else banner_text = "Encounter!";
            break;
        case BattleState::HERO_COMMAND_SELECT:
            banner_text = is_ws ? (hero_name + "'s Turn - Choose Command") : (hero_name + "'s Turn");
            break;
        case BattleState::SUBMENU_MAGIC:
            banner_text = is_ws ? (hero_name + "'s Turn - Magic") : (hero_name + ": Magic");
            break;
        case BattleState::SUBMENU_ITEM:
            banner_text = is_ws ? (hero_name + "'s Turn - Items") : (hero_name + ": Items");
            break;
        case BattleState::TARGET_SELECT:
            banner_text = battle.is_targeting_party() ? "Select Ally" : "Select Target";
            break;
        case BattleState::ROUND_EXECUTION:
        case BattleState::ACTION_ANIMATION:
            if (anim.active) {
                std::string actor_name = anim.is_party_actor
                    ? ((anim.actor_idx < 4) ? save_data.party[anim.actor_idx].name : "HERO")
                    : ((anim.actor_idx < monsters.size()) ? monsters[anim.actor_idx].name : "FOE");
                if (anim.action_type == ActionType::MAGIC) {
                    std::string sp_name = (anim.spell_id < 64)
                        ? data_utils::get_spell_name(anim.spell_id)
                        : ((anim.spell_id >= 66 && anim.spell_id < 92)
                            ? data_utils::get_monster_skill_name(static_cast<uint8_t>(anim.spell_id - 66))
                            : "Magic");
                    banner_text = actor_name + " - " + sp_name;
                } else if (anim.action_type == ActionType::ITEM) {
                    banner_text = actor_name + " - Item";
                } else if (anim.action_type == ActionType::DEFEND) {
                    banner_text = actor_name + " - Defend";
                } else if (anim.action_type == ActionType::RUN) {
                    banner_text = "Fleeing...";
                } else {
                    banner_text = actor_name + " - Attack";
                }
            } else {
                banner_text = battle.is_escaped() ? "Escaped!" : "Resolving Round";
            }
            break;
        case BattleState::VICTORY_SUMMARY:
            banner_text = "Victory!";
            break;
        case BattleState::LEVEL_UP:
            banner_text = "Level Up!";
            break;
        case BattleState::GAME_OVER:
            banner_text = "Party Defeated";
            break;
        case BattleState::COMPLETE:
            banner_text = battle.is_escaped() ? "Escaped!" : (battle.is_victory() ? "Victory!" : "Battle Over");
            break;
    }
    int banner_max_chars = std::max(1, (badge_x - 12 - 6) / 8);
    if (static_cast<int>(banner_text.size()) > banner_max_chars) {
        if (banner_max_chars > 2) {
            size_t cut = banner_text.rfind(' ', static_cast<size_t>(banner_max_chars - 2));
            if (cut == std::string::npos || cut == 0) {
                cut = static_cast<size_t>(banner_max_chars - 2);
            }
            banner_text = banner_text.substr(0, cut) + "..";
        } else {
            banner_text.resize(static_cast<size_t>(banner_max_chars));
        }
    }
    Font::draw_string_px(surface, 12, 8, banner_text, 0xFFF0F6FC);

    // 6. Lower Dual-Panel Widescreen HUD ($X=0 \dots 480, Y=175 \dots 268$)
    int hud_y = is_ws ? 175 : 152;
    int hud_h = is_ws ? 91 : 84;
    int mid_x = is_ws ? (surface.width - 232) : 128;

    // Left Panel: Command / Target / Submenu Window
    UIRenderer::draw_rect(surface, 6, hud_y, mid_x - 10, hud_h, 0xFF161B22);
    UIRenderer::draw_rect(surface, 6, hud_y, mid_x - 10, 1, 0xFF30363D);
    UIRenderer::draw_rect(surface, 6, hud_y + hud_h - 1, mid_x - 10, 1, 0xFF30363D);
    UIRenderer::draw_rect(surface, 6, hud_y, 1, hud_h, 0xFF30363D);
    UIRenderer::draw_rect(surface, mid_x - 5, hud_y, 1, hud_h, 0xFF30363D);

    // Right Panel: Persistent 4-Hero Status Dashboard
    UIRenderer::draw_rect(surface, mid_x, hud_y, surface.width - mid_x - 6, hud_h, 0xFF161B22);
    UIRenderer::draw_rect(surface, mid_x, hud_y, surface.width - mid_x - 6, 1, 0xFF30363D);
    UIRenderer::draw_rect(surface, mid_x, hud_y + hud_h - 1, surface.width - mid_x - 6, 1, 0xFF30363D);
    UIRenderer::draw_rect(surface, mid_x, hud_y, 1, hud_h, 0xFF30363D);
    UIRenderer::draw_rect(surface, surface.width - 7, hud_y, 1, hud_h, 0xFF30363D);

    // --- RENDER BOTTOM-LEFT PANEL CONTENT ---
    if (bstate == BattleState::HERO_COMMAND_SELECT) {
        uint8_t cmd = battle.get_command_cursor();
        Font::draw_string_px(surface, 12, hud_y + 6, "COMMANDS", 0xFF58A6FF);

        const char* cmds[5] = {"ATTACK", "MAGIC", "ITEM", "DEFEND", "FLEE"};
        for (int c = 0; c < 5; ++c) {
            int cx = (c < 3) ? 14 : (is_ws ? 68 : 64);
            int cy = hud_y + 20 + (c % 3) * 16;
            bool selected = (cmd == c);
            if (selected) {
                Font::draw_string_px(surface, cx, cy, ">", 0xFFFFD700);
            }
            Font::draw_string_px(surface, cx + 8, cy, cmds[c], selected ? 0xFFFFFFFF : 0xFFC9D1D9);
        }
    } else if (bstate == BattleState::TARGET_SELECT) {
        Font::draw_string_px(surface, 12, hud_y + 6, battle.is_targeting_party() ? "SELECT ALLY" : "SELECT TARGET", 0xFF58A6FF);
        if (battle.is_targeting_party()) {
            for (size_t i = 0; i < 4; ++i) {
                int ty = hud_y + 20 + static_cast<int>(i) * 14;
                bool sel = (battle.get_target_cursor() == i);
                if (sel) Font::draw_string_px(surface, 14, ty, ">", 0xFFFFD700);
                Font::draw_string_px(surface, 22, ty, save_data.party[i].name, sel ? 0xFFFFFFFF : 0xFFC9D1D9);
            }
        } else {
            size_t displayed = 0;
            for (size_t m = 0; m < monsters.size() && displayed < 4; ++m) {
                if (!monsters[m].alive) continue;
                int ty = hud_y + 20 + static_cast<int>(displayed) * 14;
                bool sel = (battle.get_target_cursor() == m);
                if (sel) Font::draw_string_px(surface, 14, ty, ">", 0xFFFFD700);
                std::string mlabel = monsters[m].name;
                int name_max = std::max(1, (mid_x - 28) / 8);
                Font::draw_string_px(surface, 22, ty, mlabel.substr(0, static_cast<size_t>(name_max)), sel ? 0xFFFFFFFF : 0xFFC9D1D9);
                displayed++;
            }
        }
    } else if (bstate == BattleState::SUBMENU_MAGIC) {
        Font::draw_string_px(surface, 12, hud_y + 6, "MAGIC SPELLS", 0xFF58A6FF);
        uint8_t tier = battle.get_magic_tier_cursor();
        uint8_t slot = battle.get_magic_slot_cursor();
        std::string tlabel = "TIER " + std::to_string(tier + 1) + " (MP:" + std::to_string(save_data.party[active_hero].stats.mp[tier]) + ")";
        Font::draw_string_px(surface, 14, hud_y + 20, tlabel, 0xFFE5C07B);

        for (int s = 0; s < 3; ++s) {
            int sy = hud_y + 34 + s * 13;
            uint8_t sp_id = save_data.party[active_hero].spells[tier][s];
            bool sel = (slot == s);
            if (sel) Font::draw_string_px(surface, 14, sy, ">", 0xFFFFD700);
            if (sp_id != 0xFF) {
                Font::draw_string_px(surface, 22, sy, data_utils::get_spell_name(sp_id), sel ? 0xFFFFFFFF : 0xFFC9D1D9);
                if (sel) {
                    std::string t_str = data_utils::get_spell_target_str(sp_id);
                    if (!is_ws) {
                        if (t_str == "ALL ALLIES") t_str = "PARTY";
                        else if (t_str == "ONE ALLY") t_str = "1ALY";
                        else if (t_str == "ALL FOES") t_str = "ALL";
                        else if (t_str == "ONE FOE") t_str = "1FOE";
                        else if (t_str == "CASTER") t_str = "SELF";
                    }
                    std::string t_badge = "[" + t_str + "]";
                    int tbadge_x = std::max(56, (mid_x - 8) - static_cast<int>(t_badge.size()) * 8);
                    Font::draw_string_px(surface, tbadge_x, sy, t_badge, 0xFFE5C07B);
                }
            } else {
                Font::draw_string_px(surface, 22, sy, "---", 0xFF484F58);
            }
        }

        uint8_t sel_sp_id = save_data.party[active_hero].spells[tier][slot];
        if (sel_sp_id != 0xFF) {
            std::string desc = data_utils::get_spell_description(sel_sp_id);
            int max_chars = std::max(1, (mid_x - 20) / 8);
            Font::draw_string_px(surface, 14, hud_y + 73, desc.substr(0, max_chars), 0xFF8B949E);
        }
    } else if (bstate == BattleState::SUBMENU_ITEM) {
        Font::draw_string_px(surface, 12, hud_y + 6, "BATTLE ITEMS", 0xFF58A6FF);
        auto avail_items = battle.get_available_battle_items(active_hero, save_data);
        uint8_t cur = battle.get_item_cursor();
        if (avail_items.empty()) {
            Font::draw_string_px(surface, 22, hud_y + 20, "NO ITEMS", 0xFF8B949E);
        } else {
            int start_idx = 0;
            if (cur >= 4) {
                start_idx = cur - 3;
            }
            for (int it = 0; it < 4 && (start_idx + it) < static_cast<int>(avail_items.size()); ++it) {
                int item_idx = start_idx + it;
                int iy = hud_y + 20 + it * 13;
                bool sel = (cur == item_idx);
                if (sel) Font::draw_string_px(surface, 14, iy, ">", 0xFFFFD700);
                std::string label = avail_items[item_idx].name;
                if (!avail_items[item_idx].count_str.empty()) {
                    label += " " + avail_items[item_idx].count_str;
                }
                int label_max = std::max(1, (mid_x - 28) / 8);
                Font::draw_string_px(surface, 22, iy, label.substr(0, static_cast<size_t>(label_max)), sel ? 0xFFFFFFFF : 0xFFC9D1D9);
            }
            if (cur < avail_items.size()) {
                std::string desc;
                if (avail_items[cur].cast_spell_id != 0xFF) {
                    desc = data_utils::get_spell_description(avail_items[cur].cast_spell_id);
                } else if (avail_items[cur].item_id < 7) {
                    desc = data_utils::get_consumable_description(avail_items[cur].item_id);
                }
                if (!desc.empty()) {
                    int max_chars = std::max(1, (mid_x - 20) / 8);
                    Font::draw_string_px(surface, 14, hud_y + 73, desc.substr(0, max_chars), 0xFF8B949E);
                }
            }
        }
    } else {
        Font::draw_string_px(surface, 12, hud_y + 6, "BATTLE ACTION", 0xFF58A6FF);
        int max_chars = std::max(1, (mid_x - 20) / 8);
        int max_lines = std::max(1, (hud_h - 28) / 10);
        auto wrapped = data_utils::wrap_text(battle.get_current_narrative(), static_cast<size_t>(max_chars));
        for (size_t i = 0; i < wrapped.size() && static_cast<int>(i) < max_lines; ++i) {
            Font::draw_string_px(surface, 14, hud_y + 22 + static_cast<int>(i) * 10, wrapped[i], 0xFFF0F6FC);
        }
    }

    // --- RENDER BOTTOM-RIGHT PANEL: PERSISTENT PARTY STATUS DASHBOARD ---
    int slot_h = is_ws ? 21 : 19;
    for (size_t i = 0; i < 4; ++i) {
        const auto& hero = save_data.party[i];
        int by = hud_y + 4 + static_cast<int>(i) * slot_h;

        // 1. Hero Name with Color Hierarchy
        uint32_t name_col = 0xFFF0F6FC;
        std::string stat_badge = "OK";
        uint32_t badge_col = 0xFF2EA043; // Green

        if (hero.stats.hp == 0 || (hero.status_ailments & Status::DEAD)) {
            name_col = 0xFFFF6B6B;
            stat_badge = is_ws ? "DEAD" : "DED";
            badge_col = 0xFFDA3633;
        } else if (hero.status_ailments & Status::STONE) {
            stat_badge = is_ws ? "STON" : "STN";
            badge_col = 0xFF8B949E;
        } else if (hero.status_ailments & Status::POISON) {
            stat_badge = is_ws ? "POIS" : "PSN";
            badge_col = 0xFFD2A8FF;
        } else if (hero.status_ailments & Status::PARALYSIS) {
            stat_badge = is_ws ? "STUN" : "PAR";
            badge_col = 0xFFE5C07B;
        } else if (hero.status_ailments & Status::BLIND) {
            stat_badge = is_ws ? "BLND" : "BLN";
            badge_col = 0xFF8B949E;
        } else if (hero.status_ailments & Status::SILENCE) {
            stat_badge = is_ws ? "MUTE" : "MUT";
            badge_col = 0xFF58A6FF;
        }

        // Line 1: Hero Name and Status Badge
        Font::draw_string_px(surface, mid_x + 5, by, hero.name.substr(0, 4), name_col);
        Font::draw_string_px(surface, mid_x + 39, by, stat_badge, badge_col);

        // Line 1: Color-Coded Tri-Part HP (Right-Aligned)
        std::string cur_str = std::to_string(hero.stats.hp);
        std::string max_str = std::to_string(hero.stats.max_hp);
        int hp_total_w = static_cast<int>(cur_str.length() + 1 + max_str.length()) * 8;
        int right_edge = surface.width - (is_ws ? 12 : 9);
        int hp_x = right_edge - hp_total_w;

        // Dynamic HP color tiers
        float pct = (hero.stats.max_hp > 0) ? (static_cast<float>(hero.stats.hp) / static_cast<float>(hero.stats.max_hp)) : 0.0f;
        uint32_t cur_hp_col = 0xFF3FB950; // Emerald Green (> 50%)
        if (hero.stats.hp == 0 || (hero.status_ailments & Status::DEAD)) {
            cur_hp_col = 0xFFDA3633; // Muted Crimson
        } else if (pct <= 0.20f) {
            cur_hp_col = 0xFFFF6B6B; // Alarm Coral Red (Critical <= 20%)
        } else if (pct <= 0.50f) {
            cur_hp_col = 0xFFE5C07B; // Warning Amber (Caution <= 50%)
        }

        // Current HP (Prominent Dynamic Status Color)
        Font::draw_string_px(surface, hp_x, by, cur_str, cur_hp_col);
        int cur_x = hp_x + static_cast<int>(cur_str.length()) * 8;

        // Slash (Subdued Delimiter Slate)
        Font::draw_string_px(surface, cur_x, by, "/", 0xFF484F58);
        cur_x += 8;

        // Max HP (Soft Secondary Neutral Slate)
        Font::draw_string_px(surface, cur_x, by, max_str, 0xFF8B949E);

        // Line 2: 8-Tier Spell Charges with Magic Orb Icon & Thin Divider Ticks
        int line2_y = by + 9;
        bool has_magic = false;
        for (int t = 0; t < 8; ++t) {
            if (hero.stats.mp[t] > 0 || hero.spells[t][0] != 0xFF || hero.spells[t][1] != 0xFF || hero.spells[t][2] != 0xFF) {
                has_magic = true;
                break;
            }
        }
        // Also check if class has spellcasting capability
        if (hero.char_class == ClassType::WHITE_MAGE || hero.char_class == ClassType::BLACK_MAGE ||
            hero.char_class == ClassType::RED_MAGE || hero.char_class == ClassType::WHITE_WIZARD ||
            hero.char_class == ClassType::BLACK_WIZARD || hero.char_class == ClassType::RED_WIZARD ||
            hero.char_class == ClassType::KNIGHT || hero.char_class == ClassType::NINJA) {
            has_magic = true;
        }

        if (has_magic) {
            // Magic Orb Glyph in Mana Cyan
            std::string orb_str = std::string(1, Font::GLYPH_MAGIC_ORB);
            Font::draw_string_px(surface, mid_x + 5, line2_y, orb_str, 0xFF58A6FF);

            // 8 Tier Charges with 1px Thin Divider Ticks
            int cur_charge_x = mid_x + 18;
            for (int t = 0; t < 8; ++t) {
                uint8_t charges = hero.stats.mp[t];
                uint32_t charge_col = (charges > 0) ? 0xFFF0F6FC : 0xFF484F58;
                Font::draw_string_px(surface, cur_charge_x, line2_y, std::to_string(charges), charge_col);

                if (t < 7) {
                    // Draw 1px vertical tick separator in border slate
                    UIRenderer::draw_rect(surface, cur_charge_x + 9, line2_y + 1, 1, 6, 0xFF30363D);
                    cur_charge_x += 13;
                }
            }
        }
    }
}

} // namespace ff1
