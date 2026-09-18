#include "menu_renderer.hpp"
#include "ui_renderer.hpp"
#include "ui/font.hpp"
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
        float pct = (hero.stats.max_hp > 0)
            ? (static_cast<float>(hero.stats.hp) / static_cast<float>(hero.stats.max_hp))
            : 0.0f;
        uint32_t hp_col = 0xFF3FB950;
        if (hero.stats.hp == 0 || (hero.status_ailments & Status::DEATH)) hp_col = 0xFFDA3633;
        else if (pct <= 0.20f) hp_col = 0xFFFF6B6B;
        else if (pct <= 0.50f) hp_col = 0xFFE5C07B;

        std::string hp_str = "HP " + std::to_string(hero.stats.hp) + "/" + std::to_string(hero.stats.max_hp);
        Font::draw_string(surface, 14, by + 1, hp_str, hp_col);

        // Inline status badge after HP
        if (hero.stats.hp == 0 || (hero.status_ailments & Status::DEATH)) {
            Font::draw_string(surface, 25, by + 1, "DEAD", 0xFFDA3633);
        } else if (hero.status_ailments & Status::STONE) {
            Font::draw_string(surface, 25, by + 1, "STON", 0xFF8B949E);
        } else if (hero.status_ailments & Status::POISON) {
            Font::draw_string(surface, 25, by + 1, "POIS", 0xFF7EE787);
        } else if (hero.status_ailments & Status::PARALYSIS) {
            Font::draw_string(surface, 25, by + 1, "PARA", 0xFFE5C07B);
        } else if (hero.status_ailments & Status::BLIND) {
            Font::draw_string(surface, 25, by + 1, "BLND", 0xFF8B949E);
        } else if (hero.status_ailments & Status::SLEEP) {
            Font::draw_string(surface, 25, by + 1, "SLEP", 0xFF58A6FF);
        } else if (hero.status_ailments & Status::SILENCE) {
            Font::draw_string(surface, 25, by + 1, "MUTE", 0xFFD2A8FF);
        }

        // Row 3: Spell Charges with Magic Orb Icon & Thin Divider Ticks (Battle Screen style)
        if (data_utils::is_caster_class(hero.char_class)) {
            int line_py = (by + 2) * 8;
            int start_px = 14 * 8;

            // Magic Orb Glyph in Mana Cyan
            std::string orb_str = std::string(1, Font::GLYPH_MAGIC_ORB);
            Font::draw_string_px(surface, start_px, line_py, orb_str, 0xFF58A6FF);

            // 8 Tier Charges with 1px Thin Divider Ticks
            int cur_charge_x = start_px + 13;
            for (int t = 0; t < 8; ++t) {
                uint8_t charges = hero.stats.mp[t];
                uint32_t charge_col = (charges > 0) ? 0xFFF0F6FC : 0xFF484F58;
                Font::draw_string_px(surface, cur_charge_x, line_py, std::to_string(charges), charge_col);

                if (t < 7) {
                    UIRenderer::draw_rect(surface, cur_charge_x + 9, line_py + 1, 1, 6, 0xFF30363D);
                    cur_charge_x += 13;
                }
            }
        }
        // Non-casters: row 3 intentionally left blank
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

    // Build item list — track which consumable index each entry maps to
    std::vector<std::string> item_names;
    // 0=HEAL,1=PURE,2=SOFT,3=TENT,4=CABIN,5=HOUSE; item_id matches Consumables struct field order
    struct ItemEntry { std::string name; int consumable_id; KeyItem key_item; bool is_key; };
    std::vector<ItemEntry> item_entries;

    if (tab == ItemTab::ALL || tab == ItemTab::CONSUMABLES) {
        auto push_cons = [&](const std::string& label, uint8_t qty, int cons_id) {
            if (qty > 0 || tab == ItemTab::CONSUMABLES) {
                item_entries.push_back({label + " *" + std::to_string(qty), cons_id, KeyItem::COUNT, false});
            }
        };
        push_cons("HEAL",  save_data.consumables.heal_potions, 0);
        push_cons("PURE",  save_data.consumables.pure_potions, 1);
        push_cons("SOFT",  save_data.consumables.soft_potions, 2);
        push_cons("TENT",  save_data.consumables.tents,        3);
        push_cons("CABIN", save_data.consumables.cabins,       4);
        push_cons("HOUSE", save_data.consumables.houses,       5);
        if (save_data.consumables.mana_crystals > 0 || tab == ItemTab::CONSUMABLES) {
            item_entries.push_back({"MANA  *" + std::to_string(save_data.consumables.mana_crystals), 6, KeyItem::COUNT, false});
        }
    }
    if (tab == ItemTab::ALL || tab == ItemTab::KEY_ITEMS) {
        for (size_t k = 0; k < static_cast<size_t>(KeyItem::COUNT); ++k) {
            if (save_data.key_items_and_flags[k] > 0) {
                KeyItemInfo info = get_key_item_info(static_cast<KeyItem>(k));
                item_entries.push_back({info.name, -1, static_cast<KeyItem>(k), true});
            }
        }
    }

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

namespace {

static const uint8_t lut_MinimapTileset[128] = {
    1,5,5,1,1,1,1,1,1,1,1,1,1,1,6,0,
    1,1,1,1,1,1,0,0,0,1,1,5,5,6,2,3,
    1,3,1,1,1,1,1,0,1,5,5,5,1,1,1,5,
    1,1,5,1,5,5,2,2,5,5,5,1,3,3,3,1,
    0,0,2,2,0,2,4,1,1,5,5,1,5,5,5,1,
    0,0,2,2,1,1,1,5,5,1,5,1,1,5,1,1,
    1,1,1,1,5,5,5,5,5,5,5,3,5,5,5,3,
    1,1,1,1,1,1,1,1,1,2,0,3,3,3,3,3
};

static void draw_2bpp_tile(PixelSurface& surface, const uint8_t* tile_data, int dest_x, int dest_y,
                           const std::array<uint32_t, 4>& pal, bool flip_h = false, bool flip_v = false, bool transparent_zero = true) {
    if (!tile_data) return;
    for (int r = 0; r < 8; ++r) {
        int src_r = flip_v ? (7 - r) : r;
        uint8_t bp0 = tile_data[src_r];
        uint8_t bp1 = tile_data[src_r + 8];
        for (int c = 0; c < 8; ++c) {
            int src_c = flip_h ? c : (7 - c);
            uint8_t col_idx = ((bp0 >> src_c) & 1) | (((bp1 >> src_c) & 1) << 1);
            if (transparent_zero && col_idx == 0) continue;
            int px = dest_x + c;
            int py = dest_y + r;
            if (px >= 0 && px < surface.width && py >= 0 && py < surface.height) {
                surface.set_pixel(px, py, pal[col_idx]);
            }
        }
    }
}

static void draw_dragon_decor(PixelSurface& surface, const uint8_t* decor_data, int dest_x, int dest_y,
                              const std::array<uint32_t, 4>& pal, bool flip_h, bool flip_v) {
    if (!decor_data) return;
    for (int dr = 0; dr < 8; ++dr) {
        int r_idx = flip_v ? (7 - dr) : dr;
        for (int dc = 0; dc < 6; ++dc) {
            int c_idx = flip_h ? (5 - dc) : dc;
            int tile_idx = r_idx * 6 + c_idx;
            const uint8_t* tdata = &decor_data[tile_idx * 16];
            draw_2bpp_tile(surface, tdata, dest_x + dc * 8, dest_y + dr * 8, pal, flip_h, flip_v, true);
        }
    }
}

} // namespace

void MenuRenderer::draw_title_banner(PixelSurface& surface, const DataLoader& loader, int x, int y) {
    const auto& title_chr = loader.get_minimap_title_chr();
    if (title_chr.size() < 640) {
        Font::draw_string(surface, x / 8 + 1, y / 8, "FINAL FANTASY", 0xFFF8D878);
        return;
    }

    std::array<uint32_t, 4> pal = {
        0x00000000, // 0: Transparent
        0xFF201040, // 1: Shadow
        0xFFF8D878, // 2: Pale Gold/Tan
        0xFF000000  // 3: Dark Outline
    };

    // Row 0: tiles 0..7 at x + 16, y + 0
    for (int t = 0; t < 8; ++t) {
        draw_2bpp_tile(surface, &title_chr[t * 16], x + 16 + t * 8, y + 0, pal, false, false, true);
    }
    // Row 1: tiles 8..15 at x + 16, y + 8
    for (int t = 0; t < 8; ++t) {
        draw_2bpp_tile(surface, &title_chr[(8 + t) * 16], x + 16 + t * 8, y + 8, pal, false, false, true);
    }
    // Row 2: tiles 16..27 at x + 0, y + 16
    for (int t = 0; t < 12; ++t) {
        draw_2bpp_tile(surface, &title_chr[(16 + t) * 16], x + t * 8, y + 16, pal, false, false, true);
    }
    // Row 3: tiles 28..39 at x + 0, y + 24
    for (int t = 0; t < 12; ++t) {
        draw_2bpp_tile(surface, &title_chr[(28 + t) * 16], x + t * 8, y + 24, pal, false, false, true);
    }
}

void MenuRenderer::draw_world_map_screen(PixelSurface& surface, uint64_t frame_counter, const DataLoader& loader, int player_x, int player_y) {
    GameSaveData dummy;
    dummy.player_x = player_x;
    dummy.player_y = player_y;
    draw_world_map_screen(surface, frame_counter, loader, dummy);
}

void MenuRenderer::draw_world_map_screen(PixelSurface& surface, uint64_t frame_counter, const DataLoader& loader, const GameSaveData& save_data) {
    // 1. Authentic NES Royal Ocean Blue Canvas (Palette $02)
    UIRenderer::clear(surface, 0xFF001888);

    // 2. Corner Dragon Crest Medallions (minimap_decor.chr)
    const auto& decor_chr = loader.get_minimap_decor_chr();
    if (decor_chr.size() >= 768) {
        std::array<uint32_t, 4> pal_decor = { 0xFF001888, 0xFF201040, 0xFFF8D878, 0xFF000000 };
        // Top-Left (normal)
        draw_dragon_decor(surface, decor_chr.data(), 16, 8, pal_decor, false, false);
        // Top-Right (flip H)
        draw_dragon_decor(surface, decor_chr.data(), 192, 8, pal_decor, true, false);
        // Bottom-Left (flip V)
        draw_dragon_decor(surface, decor_chr.data(), 16, 136, pal_decor, false, true);
        // Bottom-Right (flip H & V)
        draw_dragon_decor(surface, decor_chr.data(), 192, 136, pal_decor, true, true);
    }

    // 3. Authentic Gothic "FINAL FANTASY" Title Banner
    draw_title_banner(surface, loader, 80, 6);

    // 4. Center 128x128 Overworld Continent Map
    int map_origin_x = 64; // X: 64..191
    int map_origin_y = 40; // Y: 40..167

    // Decorative frame border around map
    UIRenderer::draw_rect(surface, map_origin_x - 1, map_origin_y - 1, 130, 130, 0xFF000000);
    UIRenderer::draw_rect(surface, map_origin_x - 2, map_origin_y - 2, 132, 1, 0xFFF8D878);
    UIRenderer::draw_rect(surface, map_origin_x - 2, map_origin_y + 129, 132, 1, 0xFFF8D878);
    UIRenderer::draw_rect(surface, map_origin_x - 2, map_origin_y - 2, 1, 132, 0xFFF8D878);
    UIRenderer::draw_rect(surface, map_origin_x + 129, map_origin_y - 2, 1, 132, 0xFFF8D878);

    const auto& ow_map = loader.get_overworld_map();
    bool town_blink = ((frame_counter / 12) % 2) == 0;

    if (ow_map.size() >= 256 * 256) {
        for (int my = 0; my < 128; ++my) {
            for (int mx = 0; mx < 128; ++mx) {
                uint8_t t0 = ow_map[(my * 2) * 256 + (mx * 2)];
                uint8_t t1 = ow_map[(my * 2) * 256 + (mx * 2 + 1)];
                uint8_t t2 = ow_map[(my * 2 + 1) * 256 + (mx * 2)];
                uint8_t t3 = ow_map[(my * 2 + 1) * 256 + (mx * 2 + 1)];

                uint8_t m0 = (t0 < 128) ? lut_MinimapTileset[t0] : 1;
                uint8_t m1 = (t1 < 128) ? lut_MinimapTileset[t1] : 1;
                uint8_t m2 = (t2 < 128) ? lut_MinimapTileset[t2] : 1;
                uint8_t m3 = (t3 < 128) ? lut_MinimapTileset[t3] : 1;

                uint8_t combined = m0 | m1 | m2 | m3;
                uint8_t col_code = combined & 0x03;
                bool has_marker = (combined & 0x04) != 0;

                uint32_t pcol = 0xFF001888; // Ocean
                if (col_code == 1) pcol = 0xFF008888; // Shallows/Coastlines
                else if (col_code == 2) pcol = 0xFFD8B060; // Desert/Mountains
                else if (col_code == 3) pcol = 0xFF209020; // Grassland/Forest

                if (has_marker && town_blink) {
                    pcol = 0xFFFFF0A0; // Blinking town/dungeon beacon
                }

                int sx = map_origin_x + mx;
                int sy = map_origin_y + my;
                if (sx >= 0 && sx < surface.width && sy >= 0 && sy < surface.height) {
                    surface.set_pixel(sx, sy, pcol);
                }
            }
        }
    } else {
        // Fallback procedural continent
        UIRenderer::draw_rect(surface, map_origin_x, map_origin_y, 128, 128, 0xFF001888);
        UIRenderer::draw_rect(surface, map_origin_x + 30, map_origin_y + 30, 68, 68, 0xFF209020);
    }

    // 5. Vehicle Markers (Ship & Airship)
    if (save_data.ship_visible) {
        int sx = map_origin_x + std::clamp(static_cast<int>(save_data.ship_x / 2), 0, 127);
        int sy = map_origin_y + std::clamp(static_cast<int>(save_data.ship_y / 2), 0, 127);
        UIRenderer::draw_rect(surface, sx - 1, sy - 1, 3, 3, 0xFF00FFFF);
        surface.set_pixel(sx, sy, 0xFFFFFFFF);
    }

    if (save_data.airship_visible) {
        int ax = map_origin_x + std::clamp(static_cast<int>(save_data.airship_x / 2), 0, 127);
        int ay = map_origin_y + std::clamp(static_cast<int>(save_data.airship_y / 2), 0, 127);
        UIRenderer::draw_rect(surface, ax - 2, ay, 5, 1, 0xFFFFD700);
        UIRenderer::draw_rect(surface, ax, ay - 2, 1, 5, 0xFFFFD700);
        surface.set_pixel(ax, ay, 0xFFFFFFFF);
    }

    // 6. Blinking Player Crosshair (+)
    if ((frame_counter / 8) % 2 == 0) {
        int px = map_origin_x + std::clamp(static_cast<int>(save_data.player_x / 2), 0, 127);
        int py = map_origin_y + std::clamp(static_cast<int>(save_data.player_y / 2), 0, 127);
        UIRenderer::draw_rect(surface, px - 2, py, 5, 1, 0xFFFFFFFF);
        UIRenderer::draw_rect(surface, px, py - 2, 1, 5, 0xFFFFFFFF);
        surface.set_pixel(px, py, 0xFFFF3030); // Red core
    }

    // 7. Status Telemetry & Controls Box (Bottom)
    WindowBox::draw_box(surface, 2, 22, 28, 7);

    std::string pos_str = "POS: X:" + std::to_string(save_data.player_x) + " Y:" + std::to_string(save_data.player_y);
    Font::draw_string(surface, 4, 23, pos_str, 0xFFF8D878);

    if (save_data.airship_visible) {
        Font::draw_string(surface, 19, 23, "AIRSHIP", 0xFFFFD700);
    } else if (save_data.ship_visible) {
        Font::draw_string(surface, 21, 23, "SHIP", 0xFF00E5FF);
    }

    // Elemental Orbs
    Font::draw_string(surface, 4, 25, "ORBS:");
    bool earth_lit = save_data.orbs_lit[0] || (save_data.key_items_and_flags[QuestFlag::EARTH_ORB_LIT] != 0);
    bool fire_lit  = save_data.orbs_lit[1] || (save_data.key_items_and_flags[QuestFlag::FIRE_ORB_LIT] != 0);
    bool water_lit = save_data.orbs_lit[2] || (save_data.key_items_and_flags[QuestFlag::WATER_ORB_LIT] != 0);
    bool air_lit   = save_data.orbs_lit[3] || (save_data.key_items_and_flags[QuestFlag::WIND_ORB_LIT] != 0);

    Font::draw_string(surface, 10, 25, "E", earth_lit ? 0xFFFFB020 : 0xFF505050);
    Font::draw_string(surface, 12, 25, earth_lit ? "*" : "-", earth_lit ? 0xFFFFB020 : 0xFF505050);

    Font::draw_string(surface, 15, 25, "F", fire_lit ? 0xFFFF4040 : 0xFF505050);
    Font::draw_string(surface, 17, 25, fire_lit ? "*" : "-", fire_lit ? 0xFFFF4040 : 0xFF505050);

    Font::draw_string(surface, 20, 25, "W", water_lit ? 0xFF30B0FF : 0xFF505050);
    Font::draw_string(surface, 22, 25, water_lit ? "*" : "-", water_lit ? 0xFF30B0FF : 0xFF505050);

    Font::draw_string(surface, 25, 25, "A", air_lit ? 0xFFFFFFFF : 0xFF505050);
    Font::draw_string(surface, 27, 25, air_lit ? "*" : "-", air_lit ? 0xFFFFFFFF : 0xFF505050);

    Font::draw_string(surface, 4, 27, "[B/SELECT/ESC] Return", 0xFFA0A0A0);
}

void MenuRenderer::draw_shop(PixelSurface& surface, const MenuEngine& menu, const GameSaveData& save_data, const DataLoader& loader) {
    (void)loader;
    UIRenderer::clear(surface, 0xFF000000);
    const auto& shop = menu.get_current_shop();
    ShopMode mode = menu.get_shop_mode();
    uint8_t cursor = menu.get_shop_cursor();
    uint8_t sub_cursor = menu.get_shop_sub_cursor();

    // 1. Top-Left Box: Shopkeeper / Counter Area (X=0, Y=0, W=16, H=10)
    WindowBox::draw_box(surface, 0, 0, 16, 10);
    std::string shop_title = "SHOP";
    switch (shop.type) {
        case ShopType::WEAPON: shop_title = "WEAPON SHOP"; break;
        case ShopType::ARMOR: shop_title = "ARMOR SHOP"; break;
        case ShopType::WHITE_MAGIC: shop_title = "WHITE MAGIC"; break;
        case ShopType::BLACK_MAGIC: shop_title = "BLACK MAGIC"; break;
        case ShopType::ITEM: shop_title = "ITEM SHOP"; break;
        case ShopType::CARAVAN: shop_title = "CARAVAN"; break;
        case ShopType::INN: shop_title = "INN"; break;
        case ShopType::CLINIC: shop_title = "CLINIC"; break;
    }
    Font::draw_string(surface, 2, 1, shop_title);

    // Draw Shopkeeper counter and avatar
    UIRenderer::draw_rect(surface, 32, 32, 64, 32, 0xFF402818); // Wooden Counter
    UIRenderer::draw_rect(surface, 56, 16, 16, 16, 0xFF5090D0); // Shopkeeper Sprite Head
    Font::draw_string(surface, 7, 2, "o_o");

    // 2. Top-Right Box: Party GP & Status / Action selection (X=16, Y=0, W=16, H=10)
    WindowBox::draw_box(surface, 16, 0, 16, 10);
    Font::draw_string(surface, 18, 1, "GOLD");
    Font::draw_string(surface, 18, 2, std::to_string(save_data.gold) + " G");

    if (mode == ShopMode::BUY_SELL_EXIT) {
        bool has_sell = (shop.type == ShopType::WEAPON || shop.type == ShopType::ARMOR || shop.type == ShopType::ITEM);
        Font::draw_string(surface, 19, 4, "BUY");
        if (has_sell) {
            Font::draw_string(surface, 19, 5, "SELL");
            Font::draw_string(surface, 19, 6, "EXIT");
            Font::draw_string(surface, 18, 4 + cursor, ">");
        } else {
            Font::draw_string(surface, 19, 5, "EXIT");
            Font::draw_string(surface, 18, 4 + cursor, ">");
        }
    }

    // 3. Bottom-Left Box: Item Inventory / Hero Selector (X=0, Y=10, W=16, H=14)
    WindowBox::draw_box(surface, 0, 10, 16, 14);

    if (mode == ShopMode::BUY_SELECT_ITEM) {
        for (int i = 0; i < 4; ++i) {
            uint8_t item_id = shop.items[i];
            if (item_id != 0xFF) {
                std::string iname = menu.get_item_name(shop.type, item_id);
                uint32_t price = menu.get_item_price(shop.type, item_id);
                Font::draw_string(surface, 2, 12 + i * 2, iname);
                Font::draw_string(surface, 2, 13 + i * 2, std::to_string(price) + " G");
            } else {
                Font::draw_string(surface, 2, 12 + i * 2, "--");
            }
        }
        Font::draw_string(surface, 1, 12 + cursor * 2, ">");
    } else if (mode == ShopMode::BUY_CHOOSE_HERO) {
        uint8_t item_id = menu.get_shop_item_idx();
        for (int i = 0; i < 4; ++i) {
            const auto& hero = save_data.party[i];
            bool can_equip = true;
            if (shop.type == ShopType::WEAPON) {
                can_equip = DataLoader::can_class_equip_weapon(hero.char_class, item_id);
            } else if (shop.type == ShopType::ARMOR) {
                can_equip = DataLoader::can_class_equip_armor(hero.char_class, item_id);
            } else if (shop.type == ShopType::WHITE_MAGIC || shop.type == ShopType::BLACK_MAGIC) {
                can_equip = can_class_learn_spell(hero.char_class, item_id);
            }
            std::string tag = can_equip ? " OK" : " X ";
            std::string hstr = hero.name + " " + tag;
            Font::draw_string(surface, 2, 12 + i * 2, hstr);
        }
        Font::draw_string(surface, 1, 12 + cursor * 2, ">");
    } else if (mode == ShopMode::SELL_CHOOSE_HERO) {
        for (int i = 0; i < 4; ++i) {
            const auto& hero = save_data.party[i];
            std::string hstr = hero.name + " " + std::to_string(hero.stats.hp) + "/" + std::to_string(hero.stats.max_hp);
            Font::draw_string(surface, 2, 12 + i * 2, hstr);
        }
        Font::draw_string(surface, 1, 12 + cursor * 2, ">");
    } else if (mode == ShopMode::CLINIC_SELECT_HERO) {
        std::vector<uint8_t> dead_indices;
        for (uint8_t i = 0; i < 4; ++i) {
            if (save_data.party[i].stats.hp == 0 || (save_data.party[i].status_ailments & (Status::DEATH | Status::STONE))) {
                dead_indices.push_back(i);
            }
        }
        if (dead_indices.empty()) {
            Font::draw_string(surface, 2, 12, "NO DEAD HEROES");
        } else if (dead_indices.size() == 1) {
            const auto& hero = save_data.party[dead_indices[0]];
            std::string tag = (hero.status_ailments & Status::STONE) ? "STON" : "DEAD";
            Font::draw_string(surface, 2, 12, hero.name + " [" + tag + "]");
            Font::draw_string(surface, 2, 13, std::to_string(menu.get_shop_service_cost()) + " G");
            Font::draw_string(surface, 1, 12, ">");
        } else {
            // Option 0: REVIVE ALL (K)
            uint32_t total_cost = menu.get_shop_service_cost() * static_cast<uint32_t>(dead_indices.size());
            Font::draw_string(surface, 2, 11, "REVIVE ALL (" + std::to_string(dead_indices.size()) + ")");
            Font::draw_string(surface, 2, 12, std::to_string(total_cost) + " G", 0xFFFFD700);

            for (size_t i = 0; i < dead_indices.size(); ++i) {
                const auto& hero = save_data.party[dead_indices[i]];
                std::string tag = (hero.status_ailments & Status::STONE) ? "STON" : "DEAD";
                Font::draw_string(surface, 2, 14 + static_cast<int>(i) * 2, hero.name + " [" + tag + "]");
                Font::draw_string(surface, 2, 15 + static_cast<int>(i) * 2, std::to_string(menu.get_shop_service_cost()) + " G");
            }
            if (cursor == 0) {
                Font::draw_string(surface, 1, 11, ">");
            } else {
                Font::draw_string(surface, 1, 14 + (cursor - 1) * 2, ">");
            }
        }
    } else if (mode == ShopMode::SELL_SELECT_ITEM) {
        if (shop.type == ShopType::ITEM) {
            static const char* cnames[6] = {"HEAL", "PURE", "SOFT", "TENT", "CABIN", "HOUSE"};
            const uint8_t counts[6] = {
                save_data.consumables.heal_potions,
                save_data.consumables.pure_potions,
                save_data.consumables.soft_potions,
                save_data.consumables.tents,
                save_data.consumables.cabins,
                save_data.consumables.houses
            };
            for (int i = 0; i < 6; ++i) {
                std::string iname = std::string(cnames[i]) + " x" + std::to_string(counts[i]);
                uint32_t sprice = menu.get_sell_price(shop.type, static_cast<uint8_t>(i));
                Font::draw_string(surface, 2, 11 + i * 2, iname);
                Font::draw_string(surface, 10, 11 + i * 2, std::to_string(sprice) + "G", 0xFFFFD700);
            }
            Font::draw_string(surface, 1, 11 + cursor * 2, ">");
        } else {
            uint8_t target_h = std::min<uint8_t>(menu.get_shop_target_hero(), 3);
            const auto& hero = save_data.party[target_h];
            for (int i = 0; i < 4; ++i) {
                uint8_t item_id = (shop.type == ShopType::WEAPON) ? hero.weapons[i] : hero.armors[i];
                if (item_id != 0xFF) {
                    bool is_eq = (shop.type == ShopType::WEAPON) ? hero.is_weapon_equipped(i) : hero.is_armor_equipped(i);
                    std::string prefix = is_eq ? "E-" : "  ";
                    std::string iname = prefix + menu.get_item_name(shop.type, item_id);
                    uint32_t sprice = menu.get_sell_price(shop.type, item_id);
                    Font::draw_string(surface, 2, 12 + i * 2, iname);
                    Font::draw_string(surface, 2, 13 + i * 2, std::to_string(sprice) + " G");
                } else {
                    Font::draw_string(surface, 2, 12 + i * 2, "--");
                }
            }
            Font::draw_string(surface, 1, 12 + cursor * 2, ">");
        }
    } else if (mode == ShopMode::SPELL_ASSIGN_SELECT_HERO) {
        Font::draw_string(surface, 2, 11, "SELECT HERO:");
        for (int i = 0; i < 4; ++i) {
            const auto& hero = save_data.party[i];
            std::string cname = data_utils::get_class_name(static_cast<uint8_t>(hero.char_class));
            Font::draw_string(surface, 2, 13 + i * 2, hero.name + " " + cname.substr(0, 4));
        }
        Font::draw_string(surface, 1, 13 + cursor * 2, ">");
    } else if (mode == ShopMode::SPELL_ASSIGN_SELECT_SLOT) {
        uint8_t target_h = menu.get_spell_assign_hero();
        const auto& hero = save_data.party[target_h];
        uint8_t cur_tier = cursor / 3;
        uint8_t cur_slot = cursor % 3;
        Font::draw_string(surface, 2, 11, hero.name + " T" + std::to_string(cur_tier + 1) + " SLOTS:");
        for (int s = 0; s < 3; ++s) {
            uint8_t sp = hero.spells[cur_tier][s];
            std::string sname = (sp == 0xFF) ? "[EMPTY]" : data_utils::get_spell_name(sp);
            Font::draw_string(surface, 2, 13 + s * 2, "SLOT " + std::to_string(s + 1) + ": " + sname);
        }
        Font::draw_string(surface, 1, 13 + cur_slot * 2, ">");
        Font::draw_string(surface, 2, 20, "UP/DN: 24 Slots", 0xFF8B949E);
        Font::draw_string(surface, 2, 21, "B: Back", 0xFF8B949E);
    } else if (mode == ShopMode::SPELL_ASSIGN_SELECT_COPY) {
        uint8_t target_h = menu.get_spell_assign_hero();
        uint8_t target_t = menu.get_spell_assign_tier();
        uint8_t target_s = menu.get_spell_assign_slot();
        const auto& hero = save_data.party[target_h];
        uint8_t cur_sp = hero.spells[target_t][target_s];
        bool unassign_mode = (cur_sp != 0xFF);

        auto unassigned = SpellInventory::get_unassigned_copies(save_data);
        std::vector<int> eligible;
        for (int ci : unassigned) {
            uint8_t sid = save_data.spell_inventory[ci].spell_id;
            if (sid != 0xFF && (sid / 8) == target_t && can_class_learn_spell(hero.char_class, sid)) {
                eligible.push_back(ci);
            }
        }
        int lcur = menu.get_spell_assign_list_cursor();
        Font::draw_string(surface, 2, 11, "CHOOSE SPELL:");
        int row = 0;
        if (unassign_mode) {
            Font::draw_string(surface, 2, 13, "[RETURN TO POOL]", 0xFFFF6B6B);
            if (lcur == 0) Font::draw_string(surface, 1, 13, ">");
            row = 1;
        }
        for (size_t i = 0; i < eligible.size() && (row + static_cast<int>(i)) < 5; ++i) {
            uint8_t sid = save_data.spell_inventory[eligible[i]].spell_id;
            std::string sp_name = data_utils::get_spell_name(sid);
            int ypos = 13 + (row + static_cast<int>(i)) * 2;
            Font::draw_string(surface, 2, ypos, sp_name);
            if (lcur == (row + static_cast<int>(i))) Font::draw_string(surface, 1, ypos, ">");
        }
        if (eligible.empty() && !unassign_mode) {
            Font::draw_string(surface, 2, 13, "NO ELIGIBLE SPELLS", 0xFF8B949E);
        }
    }

    // 4. Bottom-Right Box: Shop Dialogue & Confirmation (X=16, Y=10, W=16, H=14)
    WindowBox::draw_box(surface, 16, 10, 16, 14);
    std::string dlg = menu.get_shop_dialogue();

    if (mode == ShopMode::BUY_SELECT_ITEM) {
        uint8_t sel_item_id = (cursor < 4) ? shop.items[cursor] : 0xFF;
        if (sel_item_id != 0xFF) {
            if (shop.type == ShopType::WEAPON) {
                const auto& wdata = loader.get_weapon(sel_item_id);
                Font::draw_string(surface, 17, 11, "ATK:" + std::to_string(wdata.damage) + " HIT:" + std::to_string(wdata.hit_rate) + "%", 0xFFFFFFFF);
                Font::draw_string(surface, 17, 12, "--------------", 0xFF58A6FF);
                for (int h = 0; h < 4; ++h) {
                    const auto& hero = save_data.party[h];
                    bool can_eq = DataLoader::can_class_equip_weapon(hero.char_class, sel_item_id);
                    if (!can_eq) {
                        Font::draw_string(surface, 17, 13 + h, hero.name + ": CANNOT", 0xFF8B949E);
                    } else {
                        int delta = ShopEngine::calculate_shop_weapon_delta(hero, sel_item_id, loader);
                        if (delta > 0) {
                            Font::draw_string(surface, 17, 13 + h, hero.name + ": +" + std::to_string(delta) + " ATK", 0xFF7EE787);
                        } else if (delta < 0) {
                            Font::draw_string(surface, 17, 13 + h, hero.name + ": " + std::to_string(delta) + " ATK", 0xFFF85149);
                        } else {
                            Font::draw_string(surface, 17, 13 + h, hero.name + ": = ATK", 0xFFC9D1D9);
                        }
                    }
                }
                uint8_t cast_sp = data_utils::get_weapon_cast_spell(sel_item_id);
                if (cast_sp != 0xFF) {
                    Font::draw_string(surface, 17, 17, "--------------", 0xFF30363D);
                    Font::draw_string(surface, 17, 18, "CAST: " + data_utils::get_spell_name(cast_sp), 0xFFFFD700);
                    Font::draw_string(surface, 17, 19, "(In Battle)", 0xFF8B949E);
                }
            } else if (shop.type == ShopType::ARMOR) {
                const auto& adata = loader.get_armor(sel_item_id);
                int eva_penalty = -static_cast<int>(adata.evade_penalty);
                Font::draw_string(surface, 17, 11, "DEF:" + std::to_string(adata.absorb) + " EVA:" + std::to_string(eva_penalty) + "%", 0xFFFFFFFF);
                Font::draw_string(surface, 17, 12, "--------------", 0xFF58A6FF);
                for (int h = 0; h < 4; ++h) {
                    const auto& hero = save_data.party[h];
                    bool can_eq = DataLoader::can_class_equip_armor(hero.char_class, sel_item_id);
                    if (!can_eq) {
                        Font::draw_string(surface, 17, 13 + h, hero.name + ": CANNOT", 0xFF8B949E);
                    } else {
                        int delta = ShopEngine::calculate_shop_armor_delta(hero, sel_item_id, loader);
                        if (delta > 0) {
                            Font::draw_string(surface, 17, 13 + h, hero.name + ": +" + std::to_string(delta) + " DEF", 0xFF7EE787);
                        } else if (delta < 0) {
                            Font::draw_string(surface, 17, 13 + h, hero.name + ": " + std::to_string(delta) + " DEF", 0xFFF85149);
                        } else {
                            Font::draw_string(surface, 17, 13 + h, hero.name + ": = DEF", 0xFFC9D1D9);
                        }
                    }
                }
                uint8_t cast_sp = data_utils::get_armor_cast_spell(sel_item_id);
                if (cast_sp != 0xFF) {
                    Font::draw_string(surface, 17, 17, "--------------", 0xFF30363D);
                    Font::draw_string(surface, 17, 18, "CAST: " + data_utils::get_spell_name(cast_sp), 0xFFFFD700);
                    Font::draw_string(surface, 17, 19, "(In Battle)", 0xFF8B949E);
                }
            } else if (shop.type == ShopType::WHITE_MAGIC || shop.type == ShopType::BLACK_MAGIC) {
                std::string starget = "[" + data_utils::get_spell_target_str(sel_item_id) + "]";
                std::string sdesc = data_utils::get_spell_description(sel_item_id);
                std::string eligible = data_utils::get_spell_eligible_classes_str(sel_item_id);

                Font::draw_string(surface, 17, 11, starget, 0xFFFFD700);
                Font::draw_string(surface, 17, 12, "--------------", 0xFF30363D);

                // Clean word-wrapped description
                auto desc_lines = data_utils::wrap_text(sdesc, 14);
                for (size_t i = 0; i < desc_lines.size() && i < 3; ++i) {
                    Font::draw_string(surface, 17, 13 + static_cast<int>(i), desc_lines[i], 0xFFF0F6FC);
                }

                Font::draw_string(surface, 17, 16, "--------------", 0xFF30363D);
                Font::draw_string(surface, 17, 17, "CAN LEARN:", 0xFF58A6FF);
                Font::draw_string(surface, 17, 18, eligible, 0xFF7EE787);
            } else if (shop.type == ShopType::ITEM && sel_item_id < 7) {
                std::string iname = data_utils::get_consumable_name(sel_item_id);
                std::string idesc = data_utils::get_consumable_description(sel_item_id);
                Font::draw_string(surface, 17, 11, iname, 0xFFFFD700);
                Font::draw_string(surface, 17, 12, "--------------", 0xFF30363D);

                auto desc_lines = data_utils::wrap_text(idesc, 14);
                for (size_t i = 0; i < desc_lines.size() && i < 3; ++i) {
                    Font::draw_string(surface, 17, 13 + static_cast<int>(i), desc_lines[i], 0xFFF0F6FC);
                }

                uint8_t owned = 0;
                switch (sel_item_id) {
                    case 0: owned = save_data.consumables.heal_potions; break;
                    case 1: owned = save_data.consumables.pure_potions; break;
                    case 2: owned = save_data.consumables.soft_potions; break;
                    case 3: owned = save_data.consumables.tents; break;
                    case 4: owned = save_data.consumables.cabins; break;
                    case 5: owned = save_data.consumables.houses; break;
                    case 6: owned = save_data.consumables.mana_crystals; break;
                }
                Font::draw_string(surface, 17, 17, "OWNED: x" + std::to_string(owned), 0xFF7EE787);
            } else {
                // Caravan or other shop dialogue
                auto dlg_lines = data_utils::wrap_text(dlg, 14);
                for (size_t i = 0; i < dlg_lines.size() && i < 4; ++i) {
                    Font::draw_string(surface, 18, 12 + static_cast<int>(i), dlg_lines[i]);
                }
            }
        }
    } else {
        // Wrap dialogue text into 14-char lines
        auto dlg_lines = data_utils::wrap_text(dlg, 14);
        for (size_t i = 0; i < dlg_lines.size() && i < 4; ++i) {
            Font::draw_string(surface, 18, 12 + static_cast<int>(i), dlg_lines[i]);
        }
    }

    // Yes/No confirmation options
    if (mode == ShopMode::BUY_CONFIRM || mode == ShopMode::SELL_CONFIRM || mode == ShopMode::INN_PROMPT || mode == ShopMode::CLINIC_CONFIRM) {
        if (mode == ShopMode::BUY_CONFIRM && shop.type == ShopType::ITEM) {
            uint8_t item_id = menu.get_shop_item_idx();
            uint32_t price = menu.get_item_price(shop.type, item_id);
            uint8_t qty = menu.get_buy_quantity();
            Font::draw_string(surface, 17, 11, menu.get_item_name(shop.type, item_id), 0xFF58A6FF);
            Font::draw_string(surface, 17, 12, std::to_string(price) + " GP each", 0xFF8B949E);
            Font::draw_string(surface, 17, 14, "QTY: < " + std::to_string(qty) + " >", 0xFFFFFFFF);
            Font::draw_string(surface, 17, 15, "TOTAL: " + std::to_string(price * qty) + " G", 0xFFFFD700);
            Font::draw_string(surface, 19, 17, "YES");
            Font::draw_string(surface, 19, 19, "NO");
            Font::draw_string(surface, 18, 17 + sub_cursor * 2, ">");
        } else if (mode == ShopMode::SELL_CONFIRM && shop.type == ShopType::ITEM) {
            uint8_t item_id = menu.get_shop_item_idx();
            uint32_t sprice = menu.get_sell_price(shop.type, item_id);
            uint8_t qty = menu.get_buy_quantity();
            Font::draw_string(surface, 17, 11, menu.get_item_name(shop.type, item_id), 0xFF58A6FF);
            Font::draw_string(surface, 17, 12, std::to_string(sprice) + " GP each", 0xFF8B949E);
            Font::draw_string(surface, 17, 14, "QTY: < " + std::to_string(qty) + " >", 0xFFFFFFFF);
            Font::draw_string(surface, 17, 15, "TOTAL: " + std::to_string(sprice * qty) + " G", 0xFFFFD700);
            Font::draw_string(surface, 19, 17, "YES");
            Font::draw_string(surface, 19, 19, "NO");
            Font::draw_string(surface, 18, 17 + sub_cursor * 2, ">");
        } else if (mode == ShopMode::CLINIC_CONFIRM) {
            if (menu.is_clinic_revive_all()) {
                Font::draw_string(surface, 17, 11, "REVIVE ALL", 0xFF58A6FF);
                Font::draw_string(surface, 17, 13, "Cost: " + std::to_string(menu.get_shop_service_cost()) + " G/ea", 0xFF8B949E);
            } else {
                uint8_t target_h = std::min<uint8_t>(menu.get_shop_target_hero(), 3);
                Font::draw_string(surface, 17, 11, "REVIVE " + save_data.party[target_h].name, 0xFF58A6FF);
                Font::draw_string(surface, 17, 13, "Cost: " + std::to_string(menu.get_shop_service_cost()) + " G", 0xFF8B949E);
            }
            Font::draw_string(surface, 19, 18, "YES");
            Font::draw_string(surface, 19, 20, "NO");
            Font::draw_string(surface, 18, 18 + sub_cursor * 2, ">");
        } else {
            Font::draw_string(surface, 19, 18, "YES");
            Font::draw_string(surface, 19, 20, "NO");
            Font::draw_string(surface, 18, 18 + sub_cursor * 2, ">");
        }
    } else if (mode == ShopMode::BUY_DIRECT_EQUIP_CONFIRM) {
        uint8_t item_id = menu.get_shop_item_idx();
        uint8_t target_h = std::min<uint8_t>(menu.get_shop_target_hero(), 3);
        Font::draw_string(surface, 17, 11, "EQUIP NOW?", 0xFF58A6FF);
        Font::draw_string(surface, 17, 13, menu.get_item_name(shop.type, item_id), 0xFFFFFFFF);
        Font::draw_string(surface, 17, 14, "To " + save_data.party[target_h].name, 0xFF8B949E);
        Font::draw_string(surface, 19, 17, "YES");
        Font::draw_string(surface, 19, 19, "NO");
        Font::draw_string(surface, 18, 17 + sub_cursor * 2, ">");
    } else if (mode == ShopMode::SPELL_ASSIGN_SELECT_HERO || mode == ShopMode::SPELL_ASSIGN_SELECT_SLOT || mode == ShopMode::SPELL_ASSIGN_SELECT_COPY) {
        int pool_count = SpellInventory::count_all_unassigned(save_data);
        Font::draw_string(surface, 17, 11, "SPELL MATERIA", 0xFF58A6FF);
        Font::draw_string(surface, 17, 12, "POOL: " + std::to_string(pool_count) + " unassigned", 0xFFE5C07B);
        Font::draw_string(surface, 17, 13, "--------------", 0xFF30363D);

        size_t dpos = 0;
        int line_num = 0;
        while (dpos < dlg.size() && line_num < 4) {
            std::string chunk = dlg.substr(dpos, 14);
            Font::draw_string(surface, 17, 15 + line_num, chunk, 0xFFC9D1D9);
            dpos += 14;
            line_num++;
        }
    }
}

static std::string format_vol_slider(uint8_t vol) {
    int bars = (vol * 5 + 50) / 100;
    if (bars > 5) bars = 5;
    if (bars < 0) bars = 0;
    std::string s = "[";
    for (int i = 0; i < 5; ++i) {
        s += (i < bars) ? '|' : ' ';
    }
    s += "] ";
    if (vol < 10) s += "  ";
    else if (vol < 100) s += " ";
    s += std::to_string(vol) + "%";
    return s;
}

void MenuRenderer::draw_config_menu(PixelSurface& surface, const MenuEngine& menu, const QoLSettings* qol, const InputManager* input) {
    UIRenderer::clear(surface, 0xFF0A1428);

    WindowBox::draw_box(surface, 1, 1, 30, 28);
    Font::draw_string(surface, 5, 2, "GAMEPLAY CONFIGURATION", 0xFF58A6FF);
    Font::draw_string(surface, 2, 3, "----------------------------", 0xFF30363D);

    ConfigTab tab = menu.get_config_tab();
    uint8_t cur = menu.get_config_cursor();

    // Draw Tab Bar at row 4 (inner columns 2..29)
    if (tab == ConfigTab::DISPLAY) {
        Font::draw_string(surface, 3, 4, "[DISP]", 0xFFFFD700);
    } else {
        Font::draw_string(surface, 4, 4, "DISP", 0xFF8B949E);
    }

    if (tab == ConfigTab::AUDIO) {
        Font::draw_string(surface, 10, 4, "[AUDIO]", 0xFFFFD700);
    } else {
        Font::draw_string(surface, 11, 4, "AUDIO", 0xFF8B949E);
    }

    if (tab == ConfigTab::GAMEPLAY) {
        Font::draw_string(surface, 18, 4, "[GAME]", 0xFFFFD700);
    } else {
        Font::draw_string(surface, 19, 4, "GAME", 0xFF8B949E);
    }

    if (tab == ConfigTab::QOL_UI) {
        Font::draw_string(surface, 25, 4, "[QOL]", 0xFFFFD700);
    } else {
        Font::draw_string(surface, 26, 4, "QOL", 0xFF8B949E);
    }

    Font::draw_string(surface, 2, 5, "----------------------------", 0xFF30363D);

    struct OptEntry {
        std::string label;
        std::string val;
    };
    std::vector<OptEntry> entries;

    if (tab == ConfigTab::DISPLAY) {
        std::string crt_str = "[WARM]";
        if (qol) {
            switch (qol->crt_preset) {
                case CRTPreset::CRISP_PIXELS_OFF:   crt_str = "[OFF]"; break;
                case CRTPreset::CUSTOM_CRT:         crt_str = "[WARM]"; break;
                case CRTPreset::CUSTOM_CRT_CURVED:  crt_str = "[WARM CRV]"; break;
                case CRTPreset::CRT_GEOM:           crt_str = "[ARCADE]"; break;
                case CRTPreset::CRT_GEOM_CURVED:    crt_str = "[ARCADE CV]"; break;
                case CRTPreset::CRT_LOTTES:         crt_str = "[TRINITRON]"; break;
                case CRTPreset::CRT_LOTTES_CURVED:  crt_str = "[TRIN CRV]"; break;
            }
        }
        entries.push_back({"CRT Shader", crt_str});
        entries.push_back({"Widescreen", (qol && qol->widescreen_canvas_426x240) ? "[16:9]" : "[4:3]"});
        entries.push_back({"Minimap HUD", (qol && qol->minimap_overlay_enabled) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Hi-Contrast", (qol && qol->high_contrast_ui) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Screen Shake", (qol && qol->screen_shake_enabled) ? "[ON ]" : "[OFF]"});
    } else if (tab == ConfigTab::AUDIO) {
        entries.push_back({"Audio Synth", (qol && qol->audio_mode == AudioMode::AUTHENTIC_CHIPTUNE) ? "[2A03 NES]" : "[VRC6 ENH]"});
        entries.push_back({"SFX Channels", (qol && qol->authentic_channel_stealing) ? "[1987 NES]" : "[POLY 8CH]"});
        entries.push_back({"Master Vol", format_vol_slider(qol ? qol->master_volume : 100)});
        entries.push_back({"BGM Volume", format_vol_slider(qol ? qol->bgm_volume : 100)});
        entries.push_back({"SFX Volume", format_vol_slider(qol ? qol->sfx_volume : 100)});
    } else if (tab == ConfigTab::GAMEPLAY) {
        std::string preset_str = "[MODERN]";
        if (qol) {
            switch (qol->active_preset) {
                case GameplayPreset::MODERN_ENHANCED: preset_str = "[MODERN]"; break;
                case GameplayPreset::PURIST_1987:     preset_str = "[PURIST]"; break;
                case GameplayPreset::FAST_FORWARD:    preset_str = "[TURBO]"; break;
                case GameplayPreset::CUSTOM:          preset_str = "[CUSTOM]"; break;
            }
        }
        entries.push_back({"Preset", preset_str});
        entries.push_back({"Auto Retarget", (qol && qol->retarget_mode == RetargetMode::SMART_RETARGET) ? "[SMART]" : "[INEFFECT]"});
        entries.push_back({"Fast-Forward", (qol && qol->turbo_fast_forward) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Auto-Battle", (qol && qol->auto_battle_repeat_turn) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Dash Sprint", (qol && qol->enable_dash_sprint) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Fix Spell Bug", (qol && qol->fix_nes_spell_bugs) ? "[ON ]" : "[OFF]"});
    } else if (tab == ConfigTab::QOL_UI) {
        entries.push_back({"Shop Slider", (qol && qol->bulk_shop_purchase) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Quick Restock", (qol && qol->quick_restock_shortcut) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Party Triage", (qol && qol->one_touch_party_triage) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Buff Auras", (qol && qol->show_active_buff_auras) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Inline MP", (qol && qol->inline_spell_mp_counters) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Equip Preview", (qol && qol->shop_equip_preview) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Spike Cues", (qol && qol->spike_tile_subtle_cues) ? "[ON ]" : "[OFF]"});
        entries.push_back({"Exit Prompt", (qol && qol->dungeon_exit_prompt) ? "[ON ]" : "[OFF]"});
        std::string prompt_style = "[XBOX]";
        if (qol) {
            switch (qol->controller_prompt_style) {
                case ControllerPromptStyle::XBOX: prompt_style = "[XBOX]"; break;
                case ControllerPromptStyle::PLAYSTATION: prompt_style = "[PS]"; break;
                case ControllerPromptStyle::NINTENDO: prompt_style = "[NINTENDO]"; break;
            }
        }
        entries.push_back({"Prompts", prompt_style});
        std::string quicksave_str = "[SUSPEND]";
        if (qol) {
            switch (qol->quicksave_mode) {
                case QuicksaveMode::SUSPEND: quicksave_str = "[SUSPEND]"; break;
                case QuicksaveMode::PERSISTENT: quicksave_str = "[PERSIST]"; break;
                case QuicksaveMode::OFF: quicksave_str = "[OFF]"; break;
            }
        }
        entries.push_back({"Quicksave", quicksave_str});
    }

    int y_start = (entries.size() <= 6) ? 8 : (entries.size() >= 10 ? 6 : 7);
    int y_spacing = (entries.size() <= 6) ? 3 : 2;

    for (size_t i = 0; i < entries.size(); ++i) {
        int y = y_start + static_cast<int>(i) * y_spacing;
        if (cur == i) {
            Font::draw_string(surface, 2, y, ">", 0xFFFFD700);
            Font::draw_string(surface, 4, y, entries[i].label, 0xFFFFFFFF);
            Font::draw_string(surface, 18, y, entries[i].val, 0xFFFFD700);
        } else {
            Font::draw_string(surface, 4, y, entries[i].label, 0xFFC9D1D9);
            Font::draw_string(surface, 18, y, entries[i].val, 0xFF8B949E);
        }
    }

    Font::draw_string(surface, 2, 25, "----------------------------", 0xFF30363D);

    if (input && input->get_active_device() == InputDevice::GAMEPAD) {
        ControllerPromptStyle style = qol ? qol->controller_prompt_style : ControllerPromptStyle::XBOX;
        std::string footer = "[" + input->get_prompt_minimap(style) + "] Tab  [PAD] Set  [" + input->get_prompt_cancel(style) + "] Back";
        int fx = (footer.length() <= 26) ? 3 : 2;
        Font::draw_string(surface, fx, 27, footer, 0xFF8B949E);
    } else {
        Font::draw_string(surface, 3, 27, "TAB: Page   L/R: Set   B: Back", 0xFF8B949E);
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
