#include "menu_renderer.hpp"
#include "ui_renderer.hpp"
#include "ui/font.hpp"
#include "ui/hud_widgets.hpp"
#include "ui/window_box.hpp"
#include "core/menu_engine.hpp"
#include "core/spell_inventory.hpp"
#include "data/data_loader.hpp"
#include "data/game_data_utils.hpp"
#include "engine/qol_settings.hpp"
#include "engine/input_manager.hpp"
#include "core/equipment_manager.hpp"
#include <algorithm>
#include <vector>
#include <string>

namespace ff1 {

void MenuRenderer::draw_main_menu(PixelSurface& surface, const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader) {
    (void)loader;
    UIRenderer::clear(surface, 0xFF0A1428);

    // 1. Orbs Box (X=1, Y=1, W=11, H=7)
    WindowBox::draw_box(surface, 1, 1, 11, 7);
    Font::draw_string(surface, 2, 2, "ORBS");

    uint32_t c_earth = save_data.orbs_lit[0] ? 0xFFE0C020 : 0xFF606060;
    uint32_t c_fire  = save_data.orbs_lit[1] ? 0xFFE04040 : 0xFF606060;
    uint32_t c_water = save_data.orbs_lit[2] ? 0xFF4080E0 : 0xFF606060;
    uint32_t c_wind  = save_data.orbs_lit[3] ? 0xFF60E0E0 : 0xFF606060;

    Font::draw_string(surface, 2, 3, "EARTH", c_earth);
    Font::draw_string(surface, 2, 4, "FIRE",  c_fire);
    Font::draw_string(surface, 2, 5, "WATER", c_water);
    Font::draw_string(surface, 2, 6, "WIND",  c_wind);

    // 2. Gold Box (X=1, Y=8, W=11, H=4)
    WindowBox::draw_box(surface, 1, 8, 11, 4);
    Font::draw_string(surface, 2, 9, "GOLD");
    Font::draw_string(surface, 2, 10, std::to_string(save_data.gold) + " G");

    // 3. Command Menu Box (X=1, Y=12, W=11, H=17)
    WindowBox::draw_box(surface, 1, 12, 11, 17);
    const char* options[7] = {"ITEM", "MAGIC", "EQUIP", "STATUS", "BESTIARY", "CONFIG", "SAVE"};
    const QoLSettings* qol = menu.get_qol_settings();
    for (int i = 0; i < 7; ++i) {
        uint32_t col = 0xFFFFFFFF;
        if (i == 6 && qol && qol->quicksave_mode == QuicksaveMode::OFF) {
            col = 0xFF606060;
        }
        Font::draw_string(surface, 3, 14 + i * 2, options[i], col);
    }
    Font::draw_string(surface, 2, 14 + menu.get_main_cursor() * 2, ">");

    // 4. Quicksave Prompt Modal (when active)
    if (menu.get_state() == MenuState::QUICKSAVE_PROMPT) {
        WindowBox::draw_box(surface, 6, 9, 20, 9);
        if (qol && qol->quicksave_mode == QuicksaveMode::PERSISTENT) {
            Font::draw_string(surface, 8, 11, "Quicksave Game?");
            Font::draw_string(surface, 8, 12, "(Persistent)", 0xFF8B949E);
        } else {
            Font::draw_string(surface, 8, 11, "Suspend Game?");
            Font::draw_string(surface, 8, 12, "(Exit to title)", 0xFF8B949E);
        }
        uint8_t qcur = menu.get_quicksave_confirm_cursor();
        Font::draw_string(surface, 10, 15, "YES", (qcur == 0 ? 0xFFFFD700 : 0xFFFFFFFF));
        Font::draw_string(surface, 18, 15, "NO",  (qcur == 1 ? 0xFFFFD700 : 0xFFFFFFFF));
        Font::draw_string(surface, (qcur == 0 ? 9 : 17), 15, ">", 0xFFFFD700);
    }

    // 4. Party Cards (X=12, Y=1, W=19, H=28)
    WindowBox::draw_box(surface, 12, 1, 19, 28);
    for (int i = 0; i < 4; ++i) {
        const auto& hero = save_data.party[i];
        int by = 2 + i * 7;

        if (menu.get_state() == MenuState::LINEUP_SELECT && menu.get_char_cursor() == i) {
            Font::draw_string(surface, 13, by, ">");
        }

        // Row 1: Name + abbreviated class + level
        std::string class_str = data_utils::get_class_name(static_cast<uint8_t>(hero.char_class));
        Font::draw_string(surface, 14, by, hero.name + " " + class_str + " L" + std::to_string(hero.level));

        // Row 2: HP current/max with tri-color + inline status badge
        uint32_t hp_col = hud_widgets::get_hp_color(hero.stats.hp, hero.stats.max_hp, hero.status_ailments);

        std::string hp_str = "HP " + std::to_string(hero.stats.hp) + "/" + std::to_string(hero.stats.max_hp);
        Font::draw_string(surface, 14, by + 1, hp_str, hp_col);

        // Inline status badge after HP
        auto badge = hud_widgets::get_status_badge(hero.stats.hp, hero.status_ailments, false, false);
        if (badge.text[0] != '\0') {
            Font::draw_string(surface, 25, by + 1, badge.text, badge.color);
        }

        // Row 3: Spell Charges with Magic Orb Icon & Thin Divider Ticks (Battle Screen style)
        hud_widgets::draw_mp_charges(surface, 14 * 8, (by + 2) * 8, hero);
    }
}


void MenuRenderer::draw_item_menu(PixelSurface& surface, const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader) {
    (void)loader;
    UIRenderer::clear(surface, 0xFF0A1428);

    // Left Items Box (X=1, Y=1, W=19, H=22)
    WindowBox::draw_box(surface, 1, 1, 19, 22);

    ItemTab tab = menu.get_item_tab();
    uint32_t c_all = (tab == ItemTab::ALL)         ? 0xFFFFD700 : 0xFF8B949E;
    uint32_t c_itm = (tab == ItemTab::CONSUMABLES) ? 0xFFFFD700 : 0xFF8B949E;
    uint32_t c_key = (tab == ItemTab::KEY_ITEMS)   ? 0xFFFFD700 : 0xFF8B949E;

    Font::draw_string(surface, 3, 2, "ALL",   c_all);
    Font::draw_string(surface, 8, 2, "ITEMS", c_itm);
    Font::draw_string(surface, 15, 2, "KEYS", c_key);

    auto item_entries = MenuEngine::build_item_menu_entries(save_data, tab);

    int offset = menu.get_item_scroll_offset();
    int cur    = menu.get_item_cursor();
    for (size_t i = 0; i < 8 && (offset + static_cast<int>(i)) < static_cast<int>(item_entries.size()); ++i) {
        Font::draw_string(surface, 4, 4 + static_cast<int>(i) * 2, item_entries[offset + i].name);
    }
    int rel_cur = cur - offset;
    if (rel_cur >= 0 && rel_cur < 8 && !item_entries.empty()) {
        Font::draw_string(surface, 2, 4 + rel_cur * 2, ">");
    }
    if (offset > 0) {
        Font::draw_string(surface, 18, 3, "^", 0xFF58A6FF);
    }
    if (offset + 8 < static_cast<int>(item_entries.size())) {
        Font::draw_string(surface, 18, 20, "v", 0xFF58A6FF);
    }
    if (item_entries.empty()) {
        Font::draw_string(surface, 4, 6, "(NONE)", 0xFF8B949E);
    }

    // Right Party Target Box (X=20, Y=1, W=11, H=22)
    WindowBox::draw_box(surface, 20, 1, 11, 22);
    Font::draw_string(surface, 22, 2, "PARTY");
    for (int i = 0; i < 4; ++i) {
        const auto& hero = save_data.party[i];
        int by = 4 + i * 4;
        if (menu.get_state() == MenuState::ITEM_TARGET_SELECT && menu.get_target_char_cursor() == i) {
            Font::draw_string(surface, 21, by, ">");
        }
        Font::draw_string(surface, 22, by, hero.name);
        // HP current/max with tri-color
        float pct = (hero.stats.max_hp > 0)
            ? (static_cast<float>(hero.stats.hp) / static_cast<float>(hero.stats.max_hp))
            : 0.0f;
        uint32_t hp_col = 0xFF3FB950;
        if (hero.stats.hp == 0 || (hero.status_ailments & Status::DEATH)) hp_col = 0xFFDA3633;
        else if (pct <= 0.20f) hp_col = 0xFFFF6B6B;
        else if (pct <= 0.50f) hp_col = 0xFFE5C07B;
        Font::draw_string(surface, 22, by + 1, std::to_string(hero.stats.hp) + "/" + std::to_string(hero.stats.max_hp), hp_col);
        // Status badge
        if (hero.stats.hp == 0 || (hero.status_ailments & Status::DEATH)) {
            Font::draw_string(surface, 22, by + 2, "DEAD", 0xFFDA3633);
        } else if (hero.status_ailments & Status::STONE) {
            Font::draw_string(surface, 22, by + 2, "STON", 0xFF8B949E);
        } else if (hero.status_ailments & Status::POISON) {
            Font::draw_string(surface, 22, by + 2, "POIS", 0xFF7EE787);
        } else if (hero.status_ailments & Status::PARALYSIS) {
            Font::draw_string(surface, 22, by + 2, "PARA", 0xFFE5C07B);
        }
    }

    // Bottom Box (X=1, Y=24, W=30, H=5)
    WindowBox::draw_box(surface, 1, 24, 30, 5);
    if (menu.get_state() == MenuState::CAMPING_SAVE_PROMPT) {
        Font::draw_string(surface, 2, 25, "Rest & Save on Overworld?");
        Font::draw_string(surface, 4, 27, "YES");
        Font::draw_string(surface, 14, 27, "NO");
        Font::draw_string(surface, (menu.get_camping_confirm_cursor() == 0 ? 3 : 13), 27, ">");
    } else if (!item_entries.empty() && cur >= 0 && cur < static_cast<int>(item_entries.size())) {
        // Item Inspector Card
        const auto& entry = item_entries[static_cast<size_t>(cur)];
        std::string card_line1;
        std::string card_desc;
        if (!entry.is_key) {
            // Consumable
            static const char* cons_targets[] = {"ONE", "ONE", "ONE", "PARTY", "PARTY", "PARTY", "ONE"};
            std::string target_badge = (entry.consumable_id >= 0 && entry.consumable_id < 7)
                ? cons_targets[entry.consumable_id] : "ONE";
            card_line1 = data_utils::get_consumable_name(static_cast<uint8_t>(entry.consumable_id))
                + " [CONSUMABLE] [" + target_badge + "]";
            card_desc = data_utils::get_consumable_description(static_cast<uint8_t>(entry.consumable_id));
        } else {
            KeyItemInfo info = get_key_item_info(entry.key_item);
            card_line1 = info.name + " [KEY ITEM]";
            card_desc  = info.description;
        }
        Font::draw_string(surface, 2, 25, card_line1, 0xFFFFD700);
        Font::draw_string(surface, 2, 26, "------------------------------", 0xFF30363D);
        auto desc_lines = data_utils::wrap_text(card_desc, 28);
        for (size_t dl = 0; dl < desc_lines.size() && dl < 2; ++dl) {
            Font::draw_string(surface, 2, 27 + static_cast<int>(dl), desc_lines[dl]);
        }
    } else {
        Font::draw_string(surface, 2, 25, "SELECT AN ITEM", 0xFF8B949E);
    }
}

void MenuRenderer::draw_equip_menu(PixelSurface& surface, const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader) {
    UIRenderer::clear(surface, 0xFF0A1428);

    uint8_t c_idx = std::min<uint8_t>(menu.get_char_cursor(), 3);
    const auto& hero = save_data.party[c_idx];

    // Top Header Window (X=1, Y=1, W=30, H=4)
    WindowBox::draw_box(surface, 1, 1, 30, 4);
    std::string title = hero.name + "  " + data_utils::get_class_name(static_cast<uint8_t>(hero.char_class))
        + "  LV " + std::to_string(hero.level);
    Font::draw_string(surface, 2, 2, title, 0xFFFFD700);

    // Row 3: Tabs (separated from title on row 2 to eliminate overlap)
    int tab_idx = static_cast<int>(menu.get_equip_tab());
    Font::draw_string(surface, 3, 3, "EQUIP", tab_idx == 0 ? 0xFFFFD700 : 0xFF8B949E);
    Font::draw_string(surface, 11, 3, "TRADE", tab_idx == 1 ? 0xFFFFD700 : 0xFF8B949E);
    Font::draw_string(surface, 19, 3, "DROP",  tab_idx == 2 ? 0xFFFFD700 : 0xFF8B949E);
    if (tab_idx == 0)      Font::draw_string(surface, 2, 3, ">", 0xFFFFD700);
    else if (tab_idx == 1) Font::draw_string(surface, 10, 3, ">", 0xFFFFD700);
    else if (tab_idx == 2) Font::draw_string(surface, 18, 3, ">", 0xFFFFD700);

    // Left Slots Window (X=1, Y=5, W=16, H=18)
    WindowBox::draw_box(surface, 1, 5, 16, 18);
    Font::draw_string(surface, 2, 6, "WEAPONS", 0xFF58A6FF);
    for (int i = 0; i < 4; ++i) {
        uint8_t wid = hero.weapons[i];
        std::string prefix = hero.is_weapon_equipped(i) ? "E-" : "  ";
        std::string wname = (wid == 0xFF) ? "---" : (prefix + data_utils::get_weapon_name(wid));
        Font::draw_string(surface, 4, 7 + i, wname);
    }
    Font::draw_string(surface, 2, 12, "ARMORS", 0xFF58A6FF);
    for (int i = 0; i < 4; ++i) {
        uint8_t aid = hero.armors[i];
        std::string prefix = hero.is_armor_equipped(i) ? "E-" : "  ";
        std::string aname = (aid == 0xFF) ? "---" : (prefix + data_utils::get_armor_name(aid));
        Font::draw_string(surface, 4, 13 + i, aname);
    }

    // Trade source indicator
    if (menu.get_trade_stage() == 1 && menu.get_trade_src_char() == c_idx) {
        uint8_t t_src = menu.get_trade_src_slot();
        if (t_src < 4) Font::draw_string(surface, 3, 7 + t_src, "*", 0xFFFFD700);
        else           Font::draw_string(surface, 3, 13 + (t_src - 4), "*", 0xFFFFD700);
    }

    // Draw slot cursor
    uint8_t sc = menu.get_equip_slot_cursor();
    if (sc < 4) Font::draw_string(surface, 2, 7 + sc, ">");
    else        Font::draw_string(surface, 2, 13 + (sc - 4), ">");

    // Right Stats Window (X=17, Y=5, W=14, H=18) — with inline deltas cleanly fitting in 12 inner tiles
    WindowBox::draw_box(surface, 17, 5, 14, 18);
    Font::draw_string(surface, 18, 6, "STATS", 0xFF58A6FF);

    // Compute deltas for the currently highlighted slot
    uint8_t highlighted_item = 0xFF;
    bool is_weapon_slot = (sc < 4);
    if (is_weapon_slot) highlighted_item = hero.weapons[sc];
    else                highlighted_item = hero.armors[sc - 4];

    int dmg_delta = 0, hit_delta = 0, abs_delta = 0, eva_delta = 0;
    if (highlighted_item != 0xFF) {
        EquipStatDiff diff = is_weapon_slot
            ? EquipmentManager::calculate_weapon_diff(hero, highlighted_item, loader)
            : EquipmentManager::calculate_armor_diff(hero, highlighted_item, loader);
        dmg_delta = diff.atk_delta;
        hit_delta = diff.hit_delta;
        abs_delta = diff.def_delta;
        eva_delta = diff.eva_delta;
    }

    auto fmt_delta = [](int d, std::string& out) {
        if (d > 0)      out = "(+" + std::to_string(d) + ")";
        else if (d < 0) out = "(" + std::to_string(d) + ")";
        else            out = "";
    };
    auto delta_color = [](int d) -> uint32_t {
        if (d > 0) return 0xFF7EE787;
        if (d < 0) return 0xFFFF6B6B;
        return 0xFFF0F6FC;
    };

    std::string ddelta, hdelta, adelta, edeltastr;
    fmt_delta(dmg_delta, ddelta);
    fmt_delta(hit_delta, hdelta);
    fmt_delta(abs_delta, adelta);
    fmt_delta(eva_delta, edeltastr);

    Font::draw_string(surface, 18, 8,  "DMG  " + std::to_string(hero.stats.damage));
    if (!ddelta.empty()) Font::draw_string(surface, 25, 8,  ddelta, delta_color(dmg_delta));
    Font::draw_string(surface, 18, 10, "HIT% " + std::to_string(hero.stats.hit_rate));
    if (!hdelta.empty()) Font::draw_string(surface, 25, 10, hdelta, delta_color(hit_delta));
    Font::draw_string(surface, 18, 12, "ABS  " + std::to_string(hero.stats.absorb));
    if (!adelta.empty()) Font::draw_string(surface, 25, 12, adelta, delta_color(abs_delta));
    Font::draw_string(surface, 18, 14, "EVA% " + std::to_string(hero.stats.evade));
    if (!edeltastr.empty()) Font::draw_string(surface, 25, 14, edeltastr, delta_color(eva_delta));

    // Bottom Box — Equipment Inspector Card (or trade prompt)
    WindowBox::draw_box(surface, 1, 24, 30, 5);
    if (menu.get_trade_stage() == 1) {
        Font::draw_string(surface, 2, 25, "SELECT TARGET HERO & SLOT");
    } else if (highlighted_item != 0xFF) {
        // Inspector Card
        std::string item_name, type_badge, item_desc;
        if (is_weapon_slot) {
            item_name  = data_utils::get_weapon_name(highlighted_item);
            type_badge = "[" + data_utils::get_weapon_type_str(highlighted_item) + "]";
            item_desc  = data_utils::get_weapon_description(highlighted_item);
        } else {
            item_name  = data_utils::get_armor_name(highlighted_item);
            type_badge = "[" + data_utils::get_armor_type_str(highlighted_item) + "]";
            item_desc  = data_utils::get_armor_description(highlighted_item);
        }
        Font::draw_string(surface, 2, 25, item_name + "  " + type_badge, 0xFFFFD700);
        Font::draw_string(surface, 2, 26, "------------------------------", 0xFF30363D);
        auto desc_lines = data_utils::wrap_text(item_desc, 28);
        for (size_t dl = 0; dl < desc_lines.size() && dl < 2; ++dl) {
            Font::draw_string(surface, 2, 27 + static_cast<int>(dl), desc_lines[dl]);
        }
    } else {
        Font::draw_string(surface, 2, 25, "EMPTY SLOT", 0xFF8B949E);
    }
}


void MenuRenderer::draw_magic_menu(PixelSurface& surface, const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader) {
    (void)loader;
    UIRenderer::clear(surface, 0xFF0A1428);

    uint8_t c_idx = std::min<uint8_t>(menu.get_char_cursor(), 3);
    const auto& hero = save_data.party[c_idx];

    // Top Header Window: Name  Class  LV N
    WindowBox::draw_box(surface, 1, 1, 30, 4);
    std::string title = hero.name + "  " + data_utils::get_class_name(static_cast<uint8_t>(hero.char_class))
        + "  LV " + std::to_string(hero.level);
    Font::draw_string(surface, 2, 2, title, 0xFFFFD700);

    // 8-Tier Magic Grid Box (X=1, Y=5, W=21, H=18)
    WindowBox::draw_box(surface, 1, 5, 21, 18);

    uint8_t cur      = menu.get_magic_cursor();
    int     cur_tier = cur / 3;
    int     cur_slot = cur % 3;

    for (int t = 0; t < 8; ++t) {
        int ty = 6 + t * 2;
        // Tier charges: L1 4 in neutral white (cols 2..5)
        std::string tier_hdr = "L" + std::to_string(t + 1) + " "
            + std::to_string(hero.stats.mp[t]);
        Font::draw_string(surface, 2, ty, tier_hdr, 0xFFF0F6FC);

        // Slot 0 (cursor col 6, name cols 7..10)
        // Slot 1 (cursor col 11, name cols 12..15)
        // Slot 2 (cursor col 16, name cols 17..20)
        for (int s = 0; s < 3; ++s) {
            int slot_col = 7 + s * 5;
            int curs_col = slot_col - 1;

            if (cur_tier == t && cur_slot == s) {
                Font::draw_string(surface, curs_col, ty, ">");
            }

            uint8_t sp_id = hero.spells[t][s];
            if (sp_id == 0xFF) {
                Font::draw_string(surface, slot_col, ty, "---", 0xFF484F58);
            } else {
                bool is_white = ((sp_id % 8) < 4);
                uint32_t sp_col = is_white ? 0xFFE0F0FF : 0xFFFFB060;
                Font::draw_string(surface, slot_col, ty, data_utils::get_spell_name(sp_id), sp_col);
            }
        }
    }

    // Right Target Box (X=21, Y=5, W=10, H=18)
    WindowBox::draw_box(surface, 21, 5, 10, 18);
    Font::draw_string(surface, 23, 6, "PARTY");
    for (int i = 0; i < 4; ++i) {
        const auto& h = save_data.party[i];
        int by = 8 + i * 3;
        if (menu.get_state() == MenuState::MAGIC_TARGET_SELECT && menu.get_target_char_cursor() == i) {
            Font::draw_string(surface, 22, by, ">");
        }
        Font::draw_string(surface, 23, by, h.name);
        // HP current/max with tri-color
        float pct = (h.stats.max_hp > 0)
            ? (static_cast<float>(h.stats.hp) / static_cast<float>(h.stats.max_hp))
            : 0.0f;
        uint32_t hp_col = 0xFF3FB950;
        if (h.stats.hp == 0 || (h.status_ailments & Status::DEATH)) hp_col = 0xFFDA3633;
        else if (pct <= 0.20f) hp_col = 0xFFFF6B6B;
        else if (pct <= 0.50f) hp_col = 0xFFE5C07B;
        Font::draw_string(surface, 23, by + 1,
            std::to_string(h.stats.hp) + "/" + std::to_string(h.stats.max_hp), hp_col);
        // Status badge
        if (h.stats.hp == 0 || (h.status_ailments & Status::DEATH)) {
            Font::draw_string(surface, 23, by + 2, "DEAD", 0xFFDA3633);
        } else if (h.status_ailments & Status::STONE) {
            Font::draw_string(surface, 23, by + 2, "STON", 0xFF8B949E);
        } else if (h.status_ailments & Status::POISON) {
            Font::draw_string(surface, 23, by + 2, "POIS", 0xFF7EE787);
        }
    }

    // Bottom Inspector Card (X=1, Y=24, W=30, H=5)
    WindowBox::draw_box(surface, 1, 24, 30, 5);
    uint8_t sel_sp = hero.spells[cur_tier][cur_slot];
    if (sel_sp != 0xFF) {
        // Line 1: Spell name [TARGET] and optionally concise [ELEMENT]
        std::string card_title = data_utils::get_spell_name(sel_sp)
            + " [" + data_utils::get_spell_target_str(sel_sp) + "]";
        std::string elem_str = data_utils::get_spell_element_str(sel_sp);
        if (elem_str != "None") {
            std::string elem_badge;
            if (elem_str == "Fire")          elem_badge = "FIRE";
            else if (elem_str == "Ice")      elem_badge = "ICE";
            else if (elem_str == "Lightning")elem_badge = "LIT";
            else if (elem_str == "Earth")    elem_badge = "EARTH";
            else if (elem_str == "Death")    elem_badge = "DEATH";
            else if (elem_str == "Poison")   elem_badge = "PSN";
            else if (elem_str == "Time")     elem_badge = "TIME";
            else if (elem_str == "Status")   elem_badge = "STATUS";
            else if (elem_str.find("Holy") != std::string::npos || elem_str.find("Undead") != std::string::npos) elem_badge = "UNDEAD";
            if (!elem_badge.empty()) {
                card_title += " [" + elem_badge + "]";
            }
        }
        Font::draw_string(surface, 2, 25, card_title, 0xFFFFD700);
        Font::draw_string(surface, 2, 26, "------------------------------", 0xFF30363D);
        std::string desc = data_utils::get_spell_description(sel_sp);
        auto desc_lines = data_utils::wrap_text(desc, 28);
        for (size_t i = 0; i < desc_lines.size() && i < 2; ++i) {
            Font::draw_string(surface, 2, 27 + static_cast<int>(i), desc_lines[i]);
        }
    } else {
        Font::draw_string(surface, 2, 25, "EMPTY SPELL SLOT", 0xFF8B949E);
    }
}



void MenuRenderer::draw_status_menu(PixelSurface& surface, const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader) {
    (void)loader;
    UIRenderer::clear(surface, 0xFF0A1428);

    bool is_ws = (surface.width >= 426);
    if (is_ws) {
        // --- US-6.1: UNIFIED WIDESCREEN 4-HERO STATUS DASHBOARD ---
        for (int h = 0; h < 4; ++h) {
            const auto& hero = save_data.party[h];
            int bx = 1 + h * 15;
            WindowBox::draw_box(surface, bx, 1, 14, 27);

            // 1. Header: Name & Class
            std::string cname = data_utils::get_class_name(static_cast<uint8_t>(hero.char_class));
            Font::draw_string(surface, bx + 1, 2, hero.name + " " + cname.substr(0, 4), 0xFF58A6FF);

            // 2. Level & Status Badge
            std::string sbadge = "OK";
            uint32_t scolor = 0xFF2EA043;
            if (hero.stats.hp == 0 || (hero.status_ailments & Status::DEATH)) {
                sbadge = "DEAD"; scolor = 0xFFDA3633;
            } else if (hero.status_ailments & Status::STONE) {
                sbadge = "STON"; scolor = 0xFF8B949E;
            } else if (hero.status_ailments & Status::POISON) {
                sbadge = "POIS"; scolor = 0xFFD2A8FF;
            }
            Font::draw_string(surface, bx + 1, 3, "LV " + std::to_string(hero.level) + "  " + sbadge, scolor);
            Font::draw_string(surface, bx + 1, 4, "------------", 0xFF30363D);

            // 3. Dynamic Tri-Color HP
            float pct = (hero.stats.max_hp > 0) ? (static_cast<float>(hero.stats.hp) / static_cast<float>(hero.stats.max_hp)) : 0.0f;
            uint32_t cur_hp_col = 0xFF3FB950;
            if (hero.stats.hp == 0 || (hero.status_ailments & Status::DEATH)) cur_hp_col = 0xFFDA3633;
            else if (pct <= 0.20f) cur_hp_col = 0xFFFF6B6B;
            else if (pct <= 0.50f) cur_hp_col = 0xFFE5C07B;

            Font::draw_string(surface, bx + 1, 5, "HP " + std::to_string(hero.stats.hp) + "/" + std::to_string(hero.stats.max_hp), cur_hp_col);

            // 4. Vancian MP Counters
            std::string mp1 = "M1:" + std::to_string(hero.stats.mp[0]) + "/" + std::to_string(hero.stats.mp[1]) + "/" + std::to_string(hero.stats.mp[2]) + "/" + std::to_string(hero.stats.mp[3]);
            std::string mp2 = "M2:" + std::to_string(hero.stats.mp[4]) + "/" + std::to_string(hero.stats.mp[5]) + "/" + std::to_string(hero.stats.mp[6]) + "/" + std::to_string(hero.stats.mp[7]);
            Font::draw_string(surface, bx + 1, 6, mp1, 0xFF8B949E);
            Font::draw_string(surface, bx + 1, 7, mp2, 0xFF8B949E);
            Font::draw_string(surface, bx + 1, 8, "------------", 0xFF30363D);

            // 5. Base Attributes
            Font::draw_string(surface, bx + 1, 9,  "STR " + std::to_string(hero.stats.strength));
            Font::draw_string(surface, bx + 1, 10, "AGI " + std::to_string(hero.stats.agility));
            Font::draw_string(surface, bx + 1, 11, "INT " + std::to_string(hero.stats.intelligence));
            Font::draw_string(surface, bx + 1, 12, "VIT " + std::to_string(hero.stats.vitality));
            Font::draw_string(surface, bx + 1, 13, "LUK " + std::to_string(hero.stats.luck));
            Font::draw_string(surface, bx + 1, 14, "------------", 0xFF30363D);

            // 6. Combat Parameters
            Font::draw_string(surface, bx + 1, 15, "DMG  " + std::to_string(hero.stats.damage), 0xFFE5C07B);
            Font::draw_string(surface, bx + 1, 16, "HIT% " + std::to_string(hero.stats.hit_rate));
            Font::draw_string(surface, bx + 1, 17, "ABS  " + std::to_string(hero.stats.absorb), 0xFF58A6FF);
            Font::draw_string(surface, bx + 1, 18, "EVA% " + std::to_string(hero.stats.evade));
            Font::draw_string(surface, bx + 1, 19, "------------", 0xFF30363D);

            // 7. EXP Progress
            uint32_t needed = data_utils::get_exp_needed_for_next_level(hero.level, hero.exp);
            Font::draw_string(surface, bx + 1, 20, "EXP:" + std::to_string(hero.exp).substr(0, 7));
            Font::draw_string(surface, bx + 1, 21, "NXT:" + std::to_string(needed).substr(0, 7));
            Font::draw_string(surface, bx + 1, 22, "------------", 0xFF30363D);

            // 8. Equipped Weapon & Armor
            std::string eq_w = "---";
            for (int w = 0; w < 4; ++w) {
                if (hero.is_weapon_equipped(w) && hero.weapons[w] != 0xFF) {
                    eq_w = data_utils::get_weapon_name(hero.weapons[w]);
                    break;
                }
            }
            std::string eq_a = "---";
            for (int a = 0; a < 4; ++a) {
                if (hero.is_armor_equipped(a) && hero.armors[a] != 0xFF) {
                    eq_a = data_utils::get_armor_name(hero.armors[a]);
                    break;
                }
            }
            Font::draw_string(surface, bx + 1, 23, "W:" + eq_w.substr(0, 10));
            Font::draw_string(surface, bx + 1, 24, "A:" + eq_a.substr(0, 10));
        }

        // Bottom Help Banner
        WindowBox::draw_box(surface, 1, 28, 59, 4);
        Font::draw_string(surface, 2, 29, "PARTY STATUS DASHBOARD  |  CONFIRM/CANCEL: Back to Menu", 0xFF58A6FF);
    } else {
        // --- 4:3 CLASSIC SINGLE-HERO STATUS VIEW ---
        uint8_t c_idx = std::min<uint8_t>(menu.get_char_cursor(), 3);
        const auto& hero = save_data.party[c_idx];

        // Top Header (X=1, Y=1, W=30, H=4)
        WindowBox::draw_box(surface, 1, 1, 30, 4);
        std::string title = hero.name + " " + data_utils::get_class_name(static_cast<uint8_t>(hero.char_class)) + "  LEV " + std::to_string(hero.level);
        Font::draw_string(surface, 2, 2, title);

        // EXP Box (X=1, Y=5, W=30, H=5)
        WindowBox::draw_box(surface, 1, 5, 30, 5);
        Font::draw_string(surface, 2, 6, "EXP. POINTS: " + std::to_string(hero.exp));
        uint32_t needed = data_utils::get_exp_needed_for_next_level(hero.level, hero.exp);
        Font::draw_string(surface, 2, 7, "FOR LEV UP:  " + std::to_string(needed));

        // Base Attributes Panel (X=1, Y=11, W=15, H=12)
        WindowBox::draw_box(surface, 1, 11, 15, 12);
        Font::draw_string(surface, 2, 12, "ATTRIBUTES");
        Font::draw_string(surface, 2, 14, "STR.  " + std::to_string(hero.stats.strength));
        Font::draw_string(surface, 2, 16, "AGI.  " + std::to_string(hero.stats.agility));
        Font::draw_string(surface, 2, 18, "INT.  " + std::to_string(hero.stats.intelligence));
        Font::draw_string(surface, 2, 20, "VIT.  " + std::to_string(hero.stats.vitality));
        Font::draw_string(surface, 2, 21, "LUCK  " + std::to_string(hero.stats.luck));

        // Combat Parameters Panel (X=17, Y=11, W=14, H=12)
        WindowBox::draw_box(surface, 17, 11, 14, 12);
        Font::draw_string(surface, 18, 12, "COMBAT STATS");
        Font::draw_string(surface, 18, 14, "DAMAGE  " + std::to_string(hero.stats.damage));
        Font::draw_string(surface, 18, 16, "HIT %   " + std::to_string(hero.stats.hit_rate));
        Font::draw_string(surface, 18, 18, "ABSORB  " + std::to_string(hero.stats.absorb));
        Font::draw_string(surface, 18, 20, "EVADE % " + std::to_string(hero.stats.evade));

        // Bottom Box (X=1, Y=24, W=30, H=5)
        WindowBox::draw_box(surface, 1, 24, 30, 5);
        Font::draw_string(surface, 2, 25, "LEFT/RIGHT: Switch Hero");
        Font::draw_string(surface, 2, 26, "CONFIRM/CANCEL: Back to Menu");
    }
}

void MenuRenderer::draw_bestiary_screen(PixelSurface& surface, const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader) {
    UIRenderer::clear(surface, 0xFF0A1428); // Classic dark blue backdrop

    uint8_t total_discovered = MenuEngine::get_total_discovered_monsters(save_data);
    float pct = (total_discovered * 100.0f) / 128.0f;
    char pct_buf[32];
    std::snprintf(pct_buf, sizeof(pct_buf), "(%.1f%%)", pct);

    // 1. Top Header Box (X=0, Y=0, W=32, H=4)
    WindowBox::draw_box(surface, 0, 0, 32, 4);
    Font::draw_string(surface, 8, 1, "MONSTER BESTIARY", 0xFF58A6FF);
    std::string header_str = "DEFEATED: " + std::to_string(total_discovered) + " / 128 " + std::string(pct_buf);
    Font::draw_string(surface, 4, 2, header_str, 0xFFFFD700);

    // 2. Left Monster List Box (X=0, Y=4, W=14, H=24)
    WindowBox::draw_box(surface, 0, 4, 14, 24);
    uint8_t cur = menu.get_bestiary_cursor();
    uint8_t offset = menu.get_bestiary_scroll_offset();

    for (int i = 0; i < 10; ++i) {
        int idx = offset + i;
        if (idx >= 128) break;
        uint16_t kills = save_data.bestiary_kill_counts[static_cast<size_t>(idx)];

        char num_buf[8];
        std::snprintf(num_buf, sizeof(num_buf), "%03d.", idx + 1);
        std::string entry = std::string(num_buf);
        if (kills > 0) {
            const auto& em = loader.get_enemy(idx);
            entry += em.name.substr(0, 8);
        } else {
            entry += "???????";
        }
        Font::draw_string(surface, 2, 6 + i * 2, entry);
    }
    // Cursor
    int rel_y = cur - offset;
    if (rel_y >= 0 && rel_y < 10) {
        Font::draw_string(surface, 1, 6 + rel_y * 2, ">");
    }
    // Scroll indicators
    if (offset > 0) {
        Font::draw_string(surface, 12, 5, "^", 0xFF58A6FF);
    }
    if (offset + 10 < 128) {
        Font::draw_string(surface, 12, 26, "v", 0xFF58A6FF);
    }

    // 3. Right Monster Detail Box (X=14, Y=4, W=18, H=24)
    WindowBox::draw_box(surface, 14, 4, 18, 24);
    uint16_t cur_kills = save_data.bestiary_kill_counts[static_cast<size_t>(cur)];
    char cur_num_buf[16];
    std::snprintf(cur_num_buf, sizeof(cur_num_buf), "No.%03d ", cur + 1);

    if (cur_kills > 0) {
        const auto& em = loader.get_enemy(cur);
        Font::draw_string(surface, 15, 5, std::string(cur_num_buf) + em.name, 0xFF58A6FF);
        Font::draw_string(surface, 15, 6, "DEFEATED: " + std::to_string(cur_kills), 0xFF7EE787);
        Font::draw_string(surface, 15, 7, "----------------", 0xFF8B949E);

        // Stats Column 1 & 2
        Font::draw_string(surface, 15, 9, "HP:   " + std::to_string(em.hp_max));
        Font::draw_string(surface, 24, 9, "EXP: " + std::to_string(em.exp));

        Font::draw_string(surface, 15, 11, "ATK:  " + std::to_string(em.damage));
        Font::draw_string(surface, 24, 11, "GP:  " + std::to_string(em.gp));

        Font::draw_string(surface, 15, 13, "HIT:  " + std::to_string(em.hit_rate) + "%");
        Font::draw_string(surface, 24, 13, "DEF: " + std::to_string(em.absorb));

        Font::draw_string(surface, 15, 15, "EVA:  " + std::to_string(em.evade) + "%");
        Font::draw_string(surface, 24, 15, "CRT: " + std::to_string(em.crit_rate) + "%");

        Font::draw_string(surface, 15, 17, "----------------", 0xFF8B949E);

        // Weakness string
        std::string weak_str = "WEAK: ";
        if (em.elem_weak == 0) weak_str += "None";
        else {
            if (em.elem_weak & Element::FIRE) weak_str += "Fire ";
            if (em.elem_weak & Element::ICE) weak_str += "Ice ";
            if (em.elem_weak & Element::LIGHTNING) weak_str += "Lit ";
            if (em.elem_weak & Element::EARTH) weak_str += "Earth ";
            if (em.elem_weak & Element::DEATH) weak_str += "Death ";
            if (em.elem_weak & Element::POISON) weak_str += "Psn ";
            if (em.elem_weak & Element::TIME) weak_str += "Time ";
            if (em.elem_weak & Element::STATUS) weak_str += "Status ";
        }
        Font::draw_string(surface, 15, 19, weak_str.substr(0, 16), 0xFFF85149);

        // Resistance string
        std::string res_str = "RES:  ";
        if (em.elem_resist == 0) res_str += "None";
        else {
            if (em.elem_resist & Element::FIRE) res_str += "Fire ";
            if (em.elem_resist & Element::ICE) res_str += "Ice ";
            if (em.elem_resist & Element::LIGHTNING) res_str += "Lit ";
            if (em.elem_resist & Element::EARTH) res_str += "Earth ";
            if (em.elem_resist & Element::DEATH) res_str += "Death ";
            if (em.elem_resist & Element::POISON) res_str += "Psn ";
            if (em.elem_resist & Element::TIME) res_str += "Time ";
            if (em.elem_resist & Element::STATUS) res_str += "Status ";
        }
        Font::draw_string(surface, 15, 21, res_str.substr(0, 16), 0xFF58A6FF);

        // Family / Category type
        std::string fam_str = "TYPE: ";
        if (em.category == 0) fam_str += "Normal";
        else {
            if (em.category & 0x08) fam_str += "Undead ";
            if (em.category & 0x10) fam_str += "Giant ";
            if (em.category & 0x20) fam_str += "Aquatic ";
            if (em.category & 0x40) fam_str += "Mage ";
            if (em.category & 0x80) fam_str += "Dragon";
        }
        Font::draw_string(surface, 15, 23, fam_str.substr(0, 16), 0xFFE5C07B);
        Font::draw_string(surface, 15, 25, "MORALE: " + std::to_string(em.morale), 0xFFC9D1D9);
    } else {
        Font::draw_string(surface, 15, 5, std::string(cur_num_buf) + "???????", 0xFF8B949E);
        Font::draw_string(surface, 15, 7, "----------------", 0xFF8B949E);
        Font::draw_string(surface, 15, 10, "Not yet defeated", 0xFF8B949E);
        Font::draw_string(surface, 15, 12, "in battle.", 0xFF8B949E);
        Font::draw_string(surface, 15, 16, "HP:   ???", 0xFF606060);
        Font::draw_string(surface, 15, 18, "ATK:  ???", 0xFF606060);
        Font::draw_string(surface, 15, 20, "DEF:  ???", 0xFF606060);
        Font::draw_string(surface, 15, 22, "EXP:  ???", 0xFF606060);
        Font::draw_string(surface, 15, 24, "GOLD: ???", 0xFF606060);
    }
}


} // namespace ff1
