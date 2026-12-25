#include "menu_renderer.hpp"
#include "ui_renderer.hpp"
#include "chr_decoder.hpp"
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

    // Shopkeeper portrait & counter (centered cleanly below the shop title)
    uint8_t shop_gfx_id = 10; // Default: Townsperson / Merchant
    switch (shop.type) {
        case ShopType::WEAPON:      shop_gfx_id = (save_data.cur_map == 19) ? 12 : 18; break; // Dwarf in Dwarven Cave, Guard elsewhere
        case ShopType::ARMOR:       shop_gfx_id = 1;  break; // Craftsman / Townsman
        case ShopType::WHITE_MAGIC: shop_gfx_id = 11; break; // Sage / Cleric
        case ShopType::BLACK_MAGIC: shop_gfx_id = 5;  break; // Sorceress / Mage
        case ShopType::ITEM:        shop_gfx_id = 10; break; // Merchant / Townsperson
        case ShopType::CARAVAN:     shop_gfx_id = 19; break; // Traveler / Captain
        case ShopType::INN:         shop_gfx_id = 2;  break; // Townswoman / Innkeeper
        case ShopType::CLINIC:      shop_gfx_id = 24; break; // Healer / Doctor
    }

    // Subtle interior wall backdrop so 0x0F black sprite outlines read clearly in every town
    UIRenderer::draw_rect(surface, 24, 24, 80, 26, 0xFF242234);
    UIRenderer::draw_rect(surface, 24, 24, 80, 1, 0xFF3A3652);

    const int spr_x = 56;
    const int spr_y = 32;
    const uint8_t* npc_chr = loader.get_npc_chr_data(shop_gfx_id);
    if (npc_chr) {
        // Authentic town NPC palettes (top half = sprite pal 2, bottom half = sprite pal 3)
        auto pal_top = loader.get_npc_sprite_palette(0, save_data.cur_map, save_data.in_overworld);
        auto pal_bot = loader.get_npc_sprite_palette(1, save_data.cur_map, save_data.in_overworld);
        // Front-facing standing 2x2 tile indices from lut_2x2MapObj_Down[0]
        PixelBuffer8x8 ul = CHRDecoder::decode_chr_tile(npc_chr + 0x00 * 16, pal_top, false, false, true);
        PixelBuffer8x8 ur = CHRDecoder::decode_chr_tile(npc_chr + 0x01 * 16, pal_top, false, false, true);
        PixelBuffer8x8 dl = CHRDecoder::decode_chr_tile(npc_chr + 0x02 * 16, pal_bot, false, false, true);
        PixelBuffer8x8 dr = CHRDecoder::decode_chr_tile(npc_chr + 0x03 * 16, pal_bot, false, false, true);
        UIRenderer::draw_chr_tile(surface, spr_x, spr_y, ul);
        UIRenderer::draw_chr_tile(surface, spr_x + 8, spr_y, ur);
        UIRenderer::draw_chr_tile(surface, spr_x, spr_y + 8, dl);
        UIRenderer::draw_chr_tile(surface, spr_x + 8, spr_y + 8, dr);
    } else {
        UIRenderer::draw_rect(surface, spr_x, spr_y, 16, 16, 0xFF5090D0);
    }

    // Wooden shop counter in front of the shopkeeper
    UIRenderer::draw_rect(surface, 24, 46, 80, 4, 0xFF8C5A32);  // Countertop
    UIRenderer::draw_rect(surface, 24, 46, 80, 1, 0xFFB07848);  // Top highlight
    UIRenderer::draw_rect(surface, 24, 50, 80, 20, 0xFF5A341C); // Front wood panel
    UIRenderer::draw_rect(surface, 24, 50, 80, 1, 0xFF3E2212);  // Under-lip shadow
    UIRenderer::draw_rect(surface, 24, 69, 80, 1, 0xFF3E2212);  // Bottom shadow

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
                    Font::draw_string(surface, 17, 12 + static_cast<int>(i), dlg_lines[i]);
                }
            }
        }
    } else if (mode != ShopMode::BUY_DIRECT_EQUIP_CONFIRM &&
               mode != ShopMode::CLINIC_CONFIRM &&
               !(mode == ShopMode::BUY_CONFIRM && shop.type == ShopType::ITEM) &&
               !(mode == ShopMode::SELL_CONFIRM && shop.type == ShopType::ITEM) &&
               mode != ShopMode::SPELL_ASSIGN_SELECT_HERO &&
               mode != ShopMode::SPELL_ASSIGN_SELECT_SLOT &&
               mode != ShopMode::SPELL_ASSIGN_SELECT_COPY) {
        // Wrap dialogue text into 14-char lines (only for modes without a custom header panel)
        auto dlg_lines = data_utils::wrap_text(dlg, 14);
        for (size_t i = 0; i < dlg_lines.size() && i < 4; ++i) {
            Font::draw_string(surface, 17, 12 + static_cast<int>(i), dlg_lines[i]);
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


} // namespace ff1
