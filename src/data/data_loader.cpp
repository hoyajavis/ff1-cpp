#include "data_loader.hpp"
#include "game_data_utils.hpp"
#include "text_decoder.hpp"
#include "asset_resolver.hpp"
#include <iostream>
#include <vector>

namespace ff1 {

DataLoader::DataLoader(const std::string& base_path) : base_path_(base_path) {}

std::vector<uint8_t> DataLoader::read_binary_file(const std::string& filename) {
    return AssetResolver::read_binary_file(base_path_, filename);
}

bool DataLoader::load_all() {
    bool ok = true;
    ok &= load_weapons();
    ok &= load_armors();
    ok &= load_magic();
    ok &= load_enemies();
    ok &= load_formations();
    ok &= load_enemy_ai();
    ok &= load_shops();
    ok &= load_chr_banks();
    ok &= load_palettes_and_overworld();
    ok &= load_npc_graphics();
    ok &= load_dialogue_and_talk_data();
    ok &= load_minimap_assets();
    return ok;
}

bool DataLoader::load_chr_banks() {
    chr_bank_00_ = read_binary_file("bank_00.dat");
    chr_bank_02_ = read_binary_file("bank_02.dat");
    chr_bank_03_ = read_binary_file("bank_03.dat");
    chr_bank_04_ = read_binary_file("bank_04.dat");
    chr_bank_05_ = read_binary_file("bank_05.dat");
    chr_bank_06_ = read_binary_file("bank_06.dat");
    chr_bank_07_ = read_binary_file("bank_07.dat");
    chr_bank_08_ = read_binary_file("bank_08.dat");
    chr_bank_09_ = read_binary_file("bank_09.bin");
    if (chr_bank_09_.empty()) {
        chr_bank_09_ = read_binary_file("bank_09.dat");
    }
    if (chr_bank_09_.empty()) {
        chr_bank_09_ = read_binary_file("bank_09_data.bin");
    }

    fiend_tsa_ = read_binary_file("0B_92E0_fiendtsa.bin");
    chaos_tsa_ = read_binary_file("0B_9420_chaostsa.bin");

    bridge_cutscene_data_ = read_binary_file("0B_A800_endingbridge_chrnt.bin");
    puzzle_chr_ = read_binary_file("0D_9E00_puzzle_1bpp.chr");
    the_end_draw_data_ = read_binary_file("0D_A000_theenddrawdata.bin");
    the_end_luts_ = read_binary_file("0D_A681_theendluts.bin");
    score_data_ = read_binary_file("0D_8000_scoredata.bin");
    if (score_data_.empty()) {
        score_data_ = read_binary_file("bank_0D.bin");
    }

    std::cout << "DataLoader: Loaded CHR Banks 00(" << chr_bank_00_.size()
              << "), 02(" << chr_bank_02_.size()
              << "), 03(" << chr_bank_03_.size()
              << "), 04(" << chr_bank_04_.size()
              << "), 05(" << chr_bank_05_.size()
              << "), 06(" << chr_bank_06_.size()
              << "), 07(" << chr_bank_07_.size()
              << "), 08(" << chr_bank_08_.size()
              << "), 09(" << chr_bank_09_.size() << ") bytes." << std::endl;
    std::cout << "DataLoader: Loaded Cutscenes & Puzzle CHR (" << bridge_cutscene_data_.size()
              << " bridge, " << puzzle_chr_.size() << " puzzle CHR, "
              << the_end_draw_data_.size() << " ending) bytes." << std::endl;
    return !chr_bank_02_.empty();
}

bool DataLoader::load_palettes_and_overworld() {
    auto compressed_ow = read_binary_file("bank_01.bin");
    if (compressed_ow.empty()) {
        compressed_ow = read_binary_file("bank_01_data.bin");
    }
    battle_palettes_ = read_binary_file("0C_8F20_battlepalettes.bin");

    if (compressed_ow.size() >= 512) {
        overworld_map_.assign(256 * 256, 0);

        for (int row = 0; row < 256; ++row) {
            uint16_t ptr = compressed_ow[row * 2] | (compressed_ow[row * 2 + 1] << 8);
            size_t src_offset = (ptr >= 0x8000) ? (ptr - 0x8000) : ptr;

            size_t col = 0;
            while (src_offset < compressed_ow.size() && col < 256) {
                uint8_t byte = compressed_ow[src_offset++];
                if (byte == 0xFF) {
                    break; // End of row
                }
                if (byte & 0x80) { // Run-length encoded
                    uint8_t tile_id = byte & 0x7F;
                    if (src_offset >= compressed_ow.size()) break;
                    uint8_t count = compressed_ow[src_offset++];
                    int run_len = (count == 0) ? 256 : count;
                    for (int k = 0; k < run_len && col < 256; ++k) {
                        overworld_map_[row * 256 + col++] = tile_id;
                    }
                } else { // Single tile
                    overworld_map_[row * 256 + col++] = byte;
                }
            }
        }
    }

    if (chr_bank_00_.size() >= 0x3300) {
        // Mapman palettes at 0x03A0 ($83A0)
        size_t mapman_off = 0x03A0;
        mapman_palettes_.assign(chr_bank_00_.begin() + mapman_off, chr_bank_00_.begin() + mapman_off + 64);

        // SM palettes at 0x2000 ($A000)
        size_t sm_pal_off = 0x2000;
        size_t sm_pal_size = std::min<size_t>(chr_bank_00_.size() - sm_pal_off, 64 * 48);
        sm_palettes_.assign(chr_bank_00_.begin() + sm_pal_off, chr_bank_00_.begin() + sm_pal_off + sm_pal_size);

        // Backdrop palettes at 0x3200 ($B200)
        size_t bd_off = 0x3200;
        size_t bd_size = std::min<size_t>(chr_bank_00_.size() - bd_off, 32);
        backdrop_palettes_.assign(chr_bank_00_.begin() + bd_off, chr_bank_00_.begin() + bd_off + bd_size);

        // Tileset assignments at 0x2CC0 ($ACC0)
        size_t ts_off = 0x2CC0;
        size_t ts_size = std::min<size_t>(chr_bank_00_.size() - ts_off, 64);
        tileset_assignments_.assign(chr_bank_00_.begin() + ts_off, chr_bank_00_.begin() + ts_off + ts_size);
    }
    std::cout << "DataLoader: Decompressed Overworld map (" << overworld_map_.size() << " bytes), "
              << "SM Palettes (" << sm_palettes_.size() << " bytes), "
              << "Mapman Palettes (" << mapman_palettes_.size() << " bytes)." << std::endl;
    return !overworld_map_.empty();
}

bool DataLoader::load_weapons() {
    auto data = read_binary_file("0C_8000_weapondata.bin");
    if (data.size() < 320) return false;

    weapons_.clear();
    for (size_t i = 0; i < 40; ++i) {
        size_t offset = i * 8;
        WeaponData w;
        w.hit_rate   = data[offset + 0];
        w.damage     = data[offset + 1];
        w.crit_rate  = data[offset + 2];
        w.spell_cast = data[offset + 3];
        w.element    = data[offset + 4];
        w.category   = data[offset + 5];
        w.graphic    = data[offset + 6];
        w.palette    = data[offset + 7];
        weapons_.push_back(w);
    }
    return true;
}

bool DataLoader::load_armors() {
    auto data = read_binary_file("0C_8140_armordata.bin");
    if (data.size() < 160) return false;

    armors_.clear();
    for (size_t i = 0; i < 40; ++i) {
        size_t offset = i * 4;
        ArmorData a;
        a.evade_penalty = data[offset + 0];
        a.absorb        = data[offset + 1];
        a.element_def   = data[offset + 2];
        a.spell_cast    = data[offset + 3];
        armors_.push_back(a);
    }
    return true;
}

bool DataLoader::load_magic() {
    auto data = read_binary_file("0C_81E0_magicdata.bin");
    if (data.size() < 512) return false;

    magic_.clear();
    size_t count = data.size() / 8;
    for (size_t i = 0; i < count; ++i) {
        size_t offset = i * 8;
        MagicData m;
        m.hit_rate    = data[offset + 0];
        m.effectivity = data[offset + 1];
        m.element     = data[offset + 2];
        m.target      = data[offset + 3];
        m.effect      = data[offset + 4];
        m.graphic     = data[offset + 5];
        m.palette     = data[offset + 6];
        m.unused      = data[offset + 7];
        magic_.push_back(m);
    }
    return true;
}

bool DataLoader::load_enemies() {
    auto data = read_binary_file("0C_8520_enemydata.bin");
    auto names_data = read_binary_file("0B_94E0_enemynames.bin");
    if (data.size() < 2560) return false;

    enemies_.clear();
    for (size_t i = 0; i < 128; ++i) {
        size_t offset = i * 20;
        EnemyData e;
        e.exp           = data[offset + 0] | (data[offset + 1] << 8);
        e.gp            = data[offset + 2] | (data[offset + 3] << 8);
        e.hp_max        = data[offset + 4] | (data[offset + 5] << 8);
        e.morale        = data[offset + 6];
        e.ai_id         = data[offset + 7];
        e.evade         = data[offset + 8];
        e.absorb        = data[offset + 9];
        e.num_hits      = data[offset + 10];
        e.hit_rate      = data[offset + 11];
        e.damage        = data[offset + 12];
        e.crit_rate     = data[offset + 13];
        e.attack_ailment = data[offset + 15];
        e.category      = data[offset + 16];
        e.mag_def       = data[offset + 17];
        e.elem_weak     = data[offset + 18];
        e.elem_resist   = data[offset + 19];

        if (names_data.size() >= 256 && (i * 2 + 1) < names_data.size()) {
            uint16_t ptr = names_data[i * 2] | (names_data[i * 2 + 1] << 8);
            if (ptr >= 0x94E0 && static_cast<size_t>(ptr - 0x94E0) < names_data.size()) {
                size_t off = ptr - 0x94E0;
                e.name = TextDecoder::decode_null_terminated(names_data.data() + off, names_data.size() - off);
            } else {
                e.name = "ENEM" + std::to_string(i);
            }
        } else {
            e.name = "ENEM" + std::to_string(i);
        }

        enemies_.push_back(e);
    }
    return true;
}

bool DataLoader::load_formations() {
    std::string domains_file = "0B_8000_battledomains.bin";
    if (AssetResolver::resolve_asset_path(base_path_, domains_file).empty()) {
        domains_file = "0B_8000_unknown.bin";
    }
    auto domains_data = read_binary_file(domains_file);
    if (!domains_data.empty()) {
        battle_domains_ = domains_data;
    }

    auto rates_data = read_binary_file("0B_8C00_mapencounterrates.bin");
    if (!rates_data.empty()) {
        map_encounter_rates_ = rates_data;
    }

    auto data = read_binary_file("0B_8400_battleformations.bin");
    if (data.size() < 2048) return false;

    formations_.clear();
    for (size_t i = 0; i < 128; ++i) {
        size_t offset = i * 16;
        BattleFormation f;
        f.battle_type   = (data[offset + 0] >> 4) & 0x0F;
        f.pattern_sel   = data[offset + 0] & 0x0F;
        f.pic_assign    = data[offset + 1];
        f.enemy_ids     = {data[offset + 2], data[offset + 3], data[offset + 4], data[offset + 5]};
        f.min_max_a     = {data[offset + 6], data[offset + 7], data[offset + 8], data[offset + 9]};
        f.palette_id    = {data[offset + 10], data[offset + 11]};
        f.surprised_rate = data[offset + 12];
        f.palette_assign = (data[offset + 13] >> 4) & 0x0F;
        f.no_run        = (data[offset + 13] & 0x01) != 0;
        f.min_max_b     = {data[offset + 14], data[offset + 15]};
        formations_.push_back(f);
    }
    return true;
}

uint8_t DataLoader::get_domain_formation(uint8_t domain_id, uint8_t weight_slot) const {
    if (domain_id < 128 && weight_slot < 8) {
        size_t idx = static_cast<size_t>(domain_id) * 8 + weight_slot;
        if (idx < battle_domains_.size()) {
            return battle_domains_[idx] & 0x7F;
        }
    }
    return 0;
}

uint8_t DataLoader::get_random_encounter_formation(MapType map_type, uint8_t cur_map, int player_x, int player_y, uint8_t vehicle, uint8_t rand_byte) const {
    static constexpr uint8_t lut_FormationWeight[64] = {
        0,0,0,0,0,0, 0,0,0,0,0,0,
        1,1,1,1,1,1, 1,1,1,1,1,1,
        2,2,2,2,2,2, 2,2,2,2,2,2,
        3,3,3,3,3,3, 3,3,3,3,3,3,
        4,4,4,4,4,4,
        5,5,5,5,5,5,
        6,6,6,
        7
    };
    uint8_t slot = lut_FormationWeight[rand_byte & 0x3F];

    uint8_t domain_id = 0;
    if (map_type == MapType::OVERWORLD) {
        if (vehicle == static_cast<uint8_t>(VehicleType::SHIP)) { // SHIP (4)
            domain_id = 0x42; // All ocean uses Domain 0x42 (66)
        } else if (vehicle == static_cast<uint8_t>(VehicleType::CANOE)) { // CANOE (2)
            // River: Upper half 0x40 (64), lower half 0x41 (65)
            domain_id = (player_y < 128) ? 0x40 : 0x41;
        } else {
            // 8x8 grid of 32x32 tiles
            int col = (player_x / 32) & 7;
            int row = (player_y / 32) & 7;
            domain_id = static_cast<uint8_t>((row * 8) + col);
        }
    } else {
        // Standard maps / dungeons: Domain 64 + cur_map
        domain_id = static_cast<uint8_t>(64 + (cur_map & 0x3F));
    }

    return get_domain_formation(domain_id, slot);
}

bool DataLoader::load_enemy_ai() {
    auto data = read_binary_file("0C_9020_aidata.bin");
    if (data.empty()) return false;

    ai_scripts_.clear();
    size_t count = data.size() / 16;
    for (size_t i = 0; i < count; ++i) {
        size_t offset = i * 16;
        EnemyAIData ai;
        ai.spell_chance = data[offset + 0];
        ai.skill_chance = data[offset + 1];

        for (int s = 0; s < 8; ++s) {
            ai.spell_list[s] = data[offset + 2 + s];
        }
        for (int k = 0; k < 4; ++k) {
            ai.skill_list[k] = data[offset + 10 + k];
        }
        ai_scripts_.push_back(ai);
    }
    return true;
}

// Authentic NES Lookup Tables from Bank 0E and Bank 0F
static const uint8_t lut_ShopTypes[] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,                      // 0..9: 10 Weapon shops (0 is unused)
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,                   // 10..20: 11 Armor shops
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2,                      // 21..30: 10 White Magic shops
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3,                      // 31..40: 10 Black Magic shops
    4, 4, 4, 4, 4, 4, 4, 4, 4, 4,                      // 41..50: 10 Clinics
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5,                      // 51..60: 10 Inns
    6, 6, 6, 6, 6, 6, 6, 6, 6, 7                       // 61..70: 9 Item shops + 1 Caravan
};

static const uint16_t lut_WeaponPermissions[40] = {
    0x0DE7, 0x028A, 0x0400, 0x02CB, 0x074D,   0x06CB, 0x07CF, 0x02CB, 0x0DE7, 0x028A,
    0x05C7, 0x02CB, 0x06CB, 0x07CF, 0x02CB,   0x028A, 0x06CB, 0x074D, 0x07CF, 0x06CB,
    0x06CB, 0x02CB, 0x06CB, 0x06CB, 0x02CB,   0x06CB, 0x02CB, 0x0504, 0x07CF, 0x0F6D,
    0x0FAE, 0x0FCB, 0x0FFE, 0x0FCB, 0x0FCA,   0x0FCD, 0x0FCB, 0x0FEF, 0x0FDF, 0x0000
};

static const uint16_t lut_ArmorPermissions[40] = {
    0x0000, 0x00C3, 0x06CB, 0x07CF, 0x07DF,   0x06CB, 0x07CF, 0x07CF, 0x0FDF, 0x0FDF,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0FFD,   0x0FFE, 0x07CF, 0x07CF, 0x07CF, 0x07CF,
    0x07CF, 0x0FDF, 0x0FDF, 0x02CB, 0x0208,   0x0000, 0x07CF, 0x07CF, 0x07CF, 0x0FDF,
    0x0FCF, 0x0000, 0x0000, 0x07CF, 0x07CF,   0x07CB, 0x0FCB, 0x07CB, 0x0FDF, 0x0000
};

static const uint8_t lut_ArmorTypes[40] = {
    0,0,0,0,0, 0,0,0,0,0, 0,0,0,0,0, 0,  // 0..15: 16 Body armors
    1,1,1,1,1, 1,1,1,1,                  // 16..24: 9 Shields
    2,2,2,2,2, 2,2,                      // 25..31: 7 Helmets
    3,3,3,3,3, 3,3,3                     // 32..39: 8 Gauntlets
};

bool DataLoader::load_shops() {
    // 1. Load Item Prices from bank_0D.bin ($BC00 -> offset 0x3C00)
    item_prices_.assign(256, 0);
    auto data_d = read_binary_file("bank_0D.bin");
    if (data_d.empty()) {
        data_d = read_binary_file("bank_0D_data.bin");
    }
    if (data_d.size() >= 0x3C00 + 256 * 2) {
        for (int i = 0; i < 256; ++i) {
            item_prices_[i] = data_d[0x3C00 + i * 2] | (data_d[0x3C00 + i * 2 + 1] << 8);
        }
    }

    // 2. Load Shop Data from 0E_8300_shopdata.bin ($8300 pointer table)
    auto shopdata = read_binary_file("0E_8300_shopdata.bin");
    if (shopdata.empty()) return false;

    shops_.clear();
    shops_.resize(71); // 1-based indexing for authentic shop IDs 1..70

    for (uint8_t id = 1; id <= 70; ++id) {
        ShopInventory s;
        s.shop_id = id;
        s.type = static_cast<ShopType>(lut_ShopTypes[id]);

        if (static_cast<size_t>(id * 2 + 1) < shopdata.size()) {
            uint16_t ptr = static_cast<uint16_t>(shopdata[static_cast<size_t>(id * 2)] | (shopdata[static_cast<size_t>(id * 2 + 1)] << 8));
            if (ptr >= 0x8300 && static_cast<size_t>(ptr - 0x8300) < shopdata.size()) {
                size_t off = static_cast<size_t>(ptr - 0x8300);
                if (s.type == ShopType::INN || s.type == ShopType::CLINIC) {
                    if (off + 1 < shopdata.size()) {
                        uint16_t cost = shopdata[off] | (shopdata[off + 1] << 8);
                        s.prices[0] = cost;
                    }
                } else if (s.type == ShopType::CARAVAN) {
                    s.items[0] = 6; // BOTTLE
                    s.prices[0] = item_prices_[0x0F]; // 50,000 GP
                } else {
                    for (int k = 0; k < 4 && (off + k) < shopdata.size(); ++k) {
                        uint8_t raw = shopdata[off + k];
                        if (raw == 0x00) break; // null terminator

                        if (s.type == ShopType::WEAPON) {
                            uint8_t wep_id = (raw >= 0x1C) ? (raw - 0x1C) : raw;
                            s.items[k] = wep_id;
                            s.prices[k] = (raw < item_prices_.size()) ? item_prices_[raw] : 0;
                        } else if (s.type == ShopType::ARMOR) {
                            uint8_t arm_id = (raw >= 0x44) ? (raw - 0x44) : raw;
                            s.items[k] = arm_id;
                            s.prices[k] = (raw < item_prices_.size()) ? item_prices_[raw] : 0;
                        } else if (s.type == ShopType::WHITE_MAGIC || s.type == ShopType::BLACK_MAGIC) {
                            uint8_t spell_id = (raw >= 0xB0) ? (raw - 0xB0) : raw;
                            uint8_t tier = spell_id / 8;
                            s.items[k] = spell_id;
                            s.prices[k] = static_cast<uint16_t>(data_utils::get_spell_tier_price(tier));
                        } else if (s.type == ShopType::ITEM) {
                            // Map NES consumable items ($16..$1B) to standard consumable indices:
                            // 0: HEAL ($19), 1: PURE ($1A), 2: SOFT ($1B), 3: TENT ($16), 4: CABIN ($17), 5: HOUSE ($18)
                            uint8_t item_id = 0xFF;
                            if (raw == 0x19) item_id = 0;
                            else if (raw == 0x1A) item_id = 1;
                            else if (raw == 0x1B) item_id = 2;
                            else if (raw == 0x16) item_id = 3;
                            else if (raw == 0x17) item_id = 4;
                            else if (raw == 0x18) item_id = 5;
                            else if (raw == 0x0F) item_id = 6;
                            s.items[k] = item_id;
                            s.prices[k] = (raw < item_prices_.size()) ? item_prices_[raw] : 0;
                        }
                    }
                }
            }
        }
        shops_[id] = s;
    }
    return true;
}

const WeaponData& DataLoader::get_weapon(uint8_t id) const {
    static WeaponData empty;
    if (id < weapons_.size()) return weapons_[id];
    return empty;
}

const ArmorData& DataLoader::get_armor(uint8_t id) const {
    static ArmorData empty;
    if (id < armors_.size()) return armors_[id];
    return empty;
}

const MagicData& DataLoader::get_spell(uint8_t id) const {
    static MagicData empty;
    if (id < magic_.size()) return magic_[id];
    return empty;
}

const MagicData& DataLoader::get_skill(uint8_t raw_skill_id) const {
    static MagicData empty;
    if (raw_skill_id >= 26) return empty;
    return get_spell(static_cast<uint8_t>(raw_skill_id + 66));
}

const EnemyData& DataLoader::get_enemy(uint8_t id) const {
    static EnemyData empty;
    if (id < enemies_.size()) return enemies_[id];
    return empty;
}

const BattleFormation& DataLoader::get_formation(uint8_t id) const {
    static BattleFormation empty;
    if (id < formations_.size()) return formations_[id];
    return empty;
}

const EnemyAIData& DataLoader::get_ai_script(uint8_t id) const {
    static EnemyAIData empty;
    if (id < ai_scripts_.size()) return ai_scripts_[id];
    return empty;
}

const ShopInventory& DataLoader::get_shop(uint8_t id) const {
    static ShopInventory empty;
    if (id < shops_.size()) return shops_[id];
    return empty;
}

uint16_t DataLoader::get_item_price(uint8_t raw_id) const {
    if (raw_id < item_prices_.size()) return item_prices_[raw_id];
    return 0;
}

bool DataLoader::can_class_equip_weapon(ClassType c, uint8_t wep_id) {
    uint8_t cid = static_cast<uint8_t>(c);
    if (wep_id >= 40 || cid >= 12) return false;
    uint16_t mask = static_cast<uint16_t>(0x800u >> cid);
    return (lut_WeaponPermissions[wep_id] & mask) == 0;
}

bool DataLoader::can_class_equip_armor(ClassType c, uint8_t arm_id) {
    uint8_t cid = static_cast<uint8_t>(c);
    if (arm_id >= 40 || cid >= 12) return false;
    uint16_t mask = static_cast<uint16_t>(0x800u >> cid);
    return (lut_ArmorPermissions[arm_id] & mask) == 0;
}

uint8_t DataLoader::get_armor_type(uint8_t arm_id) {
    if (arm_id < 40) return lut_ArmorTypes[arm_id];
    return 0;
}

std::array<uint8_t, 4> DataLoader::get_overworld_palette(uint8_t pal_attr) const {
    size_t pal_idx = (pal_attr & 0x03) * 4;
    if (chr_bank_00_.size() >= 0x0380 + pal_idx + 4) {
        return {
            chr_bank_00_[0x0380 + pal_idx + 0],
            chr_bank_00_[0x0380 + pal_idx + 1],
            chr_bank_00_[0x0380 + pal_idx + 2],
            chr_bank_00_[0x0380 + pal_idx + 3]
        };
    }
    switch (pal_attr & 0x03) {
        case 0: return {0x0F, 0x1A, 0x10, 0x30};
        case 1: return {0x0F, 0x1A, 0x27, 0x37};
        case 2: return {0x0F, 0x1A, 0x31, 0x21};
        case 3: return {0x0F, 0x1A, 0x29, 0x19};
        default: return {0x0F, 0x1A, 0x10, 0x30};
    }
}

std::array<uint8_t, 4> DataLoader::get_standard_map_palette(uint8_t map_id, uint8_t pal_attr, bool in_room) const {
    size_t pal_idx = (pal_attr & 0x03) * 4;
    size_t map_off = static_cast<size_t>(map_id) * 48;
    size_t in_room_offset = in_room ? 32 : 0;
    if (map_off + in_room_offset + pal_idx + 4 <= sm_palettes_.size()) {
        return {
            sm_palettes_[map_off + in_room_offset + pal_idx + 0],
            sm_palettes_[map_off + in_room_offset + pal_idx + 1],
            sm_palettes_[map_off + in_room_offset + pal_idx + 2],
            sm_palettes_[map_off + in_room_offset + pal_idx + 3]
        };
    }
    if (in_room) {
        switch (pal_attr & 0x03) {
            case 0: return {0x0F, 0x0F, 0x12, 0x36};
            case 1: return {0x0F, 0x0F, 0x27, 0x36};
            case 2: return {0x0F, 0x0F, 0x27, 0x36};
            case 3: return {0x0F, 0x0F, 0x16, 0x36};
            default: return {0x0F, 0x0F, 0x12, 0x36};
        }
    }
    switch (pal_attr & 0x03) {
        case 0: return {0x0F, 0x30, 0x10, 0x00};
        case 1: return {0x0F, 0x30, 0x16, 0x27};
        case 2: return {0x0F, 0x30, 0x12, 0x22};
        case 3: return {0x0F, 0x30, 0x17, 0x07};
        default: return {0x0F, 0x30, 0x10, 0x00};
    }
}

std::array<uint8_t, 4> DataLoader::get_player_palette(ClassType char_class, uint8_t palette_sub_index, uint8_t map_id, bool is_overworld) const {
    size_t class_idx = static_cast<size_t>(char_class) % 12;
    uint8_t c0 = 0x16;
    uint8_t c1 = 0x16;
    if (mapman_palettes_.size() >= (class_idx * 2 + 2)) {
        c0 = mapman_palettes_[class_idx * 2 + 0];
        c1 = mapman_palettes_[class_idx * 2 + 1];
    } else {
        switch (char_class) {
            case ClassType::WARRIOR:
            case ClassType::KNIGHT:       c0 = 0x16; c1 = 0x16; break;
            case ClassType::THIEF:        c0 = 0x12; c1 = 0x17; break;
            case ClassType::NINJA:        c0 = 0x16; c1 = 0x16; break;
            case ClassType::BLACK_BELT:
            case ClassType::MASTER:       c0 = 0x27; c1 = 0x12; break;
            case ClassType::RED_MAGE:
            case ClassType::RED_WIZARD:   c0 = 0x16; c1 = 0x16; break;
            case ClassType::WHITE_MAGE:   c0 = 0x30; c1 = 0x30; break;
            case ClassType::WHITE_WIZARD: c0 = 0x16; c1 = 0x30; break;
            case ClassType::BLACK_MAGE:   c0 = 0x27; c1 = 0x12; break;
            case ClassType::BLACK_WIZARD: c0 = 0x27; c1 = 0x13; break;
            default:                      c0 = 0x16; c1 = 0x16; break;
        }
    }

    if (is_overworld) {
        if (palette_sub_index == 0) {
            return {0x0F, 0x0F, c0, 0x36};
        } else {
            return {0x0F, 0x0F, c1, 0x36};
        }
    }

    // Standard map: Load authentic Sprite Palette 0 (bytes 16..19) & Sprite Palette 1 (bytes 20..23)
    // from the map's 48-byte palette chunk in Bank 00, with Color 2 overridden by Mapman LUT
    size_t map_off = static_cast<size_t>(map_id) * 48;
    if (map_off + 32 <= sm_palettes_.size()) {
        if (palette_sub_index == 0) {
            return {
                sm_palettes_[map_off + 16],
                sm_palettes_[map_off + 17],
                c0,
                sm_palettes_[map_off + 19]
            };
        } else {
            return {
                sm_palettes_[map_off + 20],
                sm_palettes_[map_off + 21],
                c1,
                sm_palettes_[map_off + 23]
            };
        }
    }

    if (palette_sub_index == 0) {
        return {0x0F, 0x0F, c0, 0x36};
    } else {
        return {0x0F, 0x0F, c1, 0x36};
    }
}

std::array<uint8_t, 4> DataLoader::get_battle_sprite_palette(ClassType char_class) const {
    // Authentic NES LoadBattleSpritePalettes ($EB99 in Bank 0F) & lut_InBattleCharPaletteAssign ($A03C in Bank 0C)
    // Slot 0: {0x0F, 0x28, 0x18, 0x21} (THIEF, BLACK_BELT, BLACK_MAGE, MASTER, BLACK_WIZARD)
    // Slot 1: {0x0F, 0x16, 0x30, 0x36} (WARRIOR, RED_MAGE, WHITE_MAGE, KNIGHT, NINJA, RED_WIZARD, WHITE_WIZARD)
    switch (char_class) {
        case ClassType::WARRIOR:
        case ClassType::KNIGHT:
        case ClassType::NINJA:
        case ClassType::RED_MAGE:
        case ClassType::RED_WIZARD:
        case ClassType::WHITE_MAGE:
        case ClassType::WHITE_WIZARD:
            return {0x0F, 0x16, 0x30, 0x36}; // Palette Slot 1: Red armor/trim, white highlights, skin tone

        case ClassType::THIEF:
        case ClassType::BLACK_BELT:
        case ClassType::MASTER:
        case ClassType::BLACK_MAGE:
        case ClassType::BLACK_WIZARD:
        default:
            return {0x0F, 0x28, 0x18, 0x21}; // Palette Slot 0: Yellow/tan, brown, blue tunic/robe
    }
}

std::array<uint8_t, 4> DataLoader::get_monster_palette(uint8_t palette_id) const {
    size_t off = static_cast<size_t>(palette_id) * 4;
    if (off + 4 <= battle_palettes_.size()) {
        return {
            battle_palettes_[off + 0],
            battle_palettes_[off + 1],
            battle_palettes_[off + 2],
            battle_palettes_[off + 3]
        };
    }
    return {0x0F, 0x16, 0x30, 0x05};
}

std::vector<uint8_t> DataLoader::decompress_standard_map(uint8_t map_id) const {
    if (chr_bank_04_.empty() || map_id >= 64) return {};

    size_t ptr_idx = static_cast<size_t>(map_id) * 2;
    if (ptr_idx + 1 >= chr_bank_04_.size()) return {};

    uint16_t raw_ptr = chr_bank_04_[ptr_idx] | (chr_bank_04_[ptr_idx + 1] << 8);
    uint8_t bank_idx = (raw_ptr >> 14) & 0x03;
    size_t offset = raw_ptr & 0x3FFF;

    // Combine standard map banks 04, 05, 06 into a contiguous address space
    std::vector<uint8_t> map_pool;
    map_pool.reserve(chr_bank_04_.size() + chr_bank_05_.size() + chr_bank_06_.size());
    map_pool.insert(map_pool.end(), chr_bank_04_.begin(), chr_bank_04_.end());
    map_pool.insert(map_pool.end(), chr_bank_05_.begin(), chr_bank_05_.end());
    map_pool.insert(map_pool.end(), chr_bank_06_.begin(), chr_bank_06_.end());

    size_t curr = bank_idx * 0x4000 + offset;
    std::vector<uint8_t> out;
    out.reserve(4096);

    while (curr < map_pool.size() && out.size() < 4096) {
        uint8_t b = map_pool[curr++];
        if (b == 0xFF) break;
        if (b < 0x80) {
            out.push_back(b);
        } else {
            uint8_t tile = b & 0x7F;
            if (curr >= map_pool.size()) break;
            uint8_t len = map_pool[curr++];
            size_t count = (len == 0) ? 256u : static_cast<size_t>(len);
            count = std::min<size_t>(count, 4096u - out.size());
            out.insert(out.end(), count, tile);
        }
    }
    return out;
}

std::array<uint8_t, 4> DataLoader::get_backdrop_palette(uint8_t pal_id) const {
    size_t off = static_cast<size_t>(pal_id & 0x07) * 4;
    if (off + 4 <= backdrop_palettes_.size()) {
        return {
            backdrop_palettes_[off + 0],
            backdrop_palettes_[off + 1],
            backdrop_palettes_[off + 2],
            backdrop_palettes_[off + 3]
        };
    }
    return {0x0F, 0x31, 0x29, 0x30};
}

uint8_t DataLoader::get_battle_backdrop_id(uint8_t last_ow_tile, uint8_t cur_map, MapType map_type) const {
    if (map_type == MapType::OVERWORLD) {
        if (chr_bank_00_.size() >= 0x3380) {
            uint8_t bd_val = chr_bank_00_[0x3300 + (last_ow_tile & 0x7F)];
            return bd_val & 0x0F;
        }
        return 15; // Default Plains/Grass
    }

    // Standard Maps / Dungeons (authentic NES ROM Map IDs matching MapLoader)
    if (cur_map <= 7) return 4;                                     // Towns
    if (cur_map <= 12) return 5;                                    // Castles & ToF 1F
    if (cur_map == 13 || (cur_map >= 27 && cur_map <= 30)) return 6;// Earth Cave
    if (cur_map == 14 || (cur_map >= 31 && cur_map <= 34)) return 13;// Gurgu Volcano
    if (cur_map == 15 || cur_map == 35 || cur_map == 36) return 11; // Ice Cave
    if (cur_map == 16 || cur_map == 17) return 6;                   // Cardia / Bahamut
    if (cur_map >= 18 && cur_map <= 21) return 6;                   // Waterfall/Dwarven/Matoya/Sarda
    if (cur_map == 22 || cur_map == 37 || cur_map == 38) return 6;  // Marsh Cave
    if (cur_map == 23 || cur_map == 39 || cur_map == 40) return 14; // Mirage Tower
    if (cur_map == 24 || cur_map == 46 || cur_map == 47) return 5;  // Castle of Ordeals
    if (cur_map == 25 || (cur_map >= 48 && cur_map <= 51)) return 10;// Sea Shrine
    if (cur_map == 26) return 6;                                    // Titan's Tunnel
    if (cur_map >= 41 && cur_map <= 45) return 7;                   // Floating Castle
    if (cur_map >= 52 && cur_map <= 59) return 5;                   // ToF Past & Chaos Chamber
    if (cur_map == 60) return 4;                                    // Caravan
    return 6; // Default Dungeon Cave
}

// ==========================================
// NPC Graphics Loading (Phase 1)
// ==========================================

bool DataLoader::load_npc_graphics() {
    // Load lut_MapObjGfx from bank_00 at offset 0x2E00 (208 bytes: obj_id -> gfx_id)
    if (chr_bank_00_.size() > 0x2E00 + 208) {
        npc_obj_gfx_.assign(chr_bank_00_.begin() + 0x2E00, chr_bank_00_.begin() + 0x2E00 + 208);
    } else {
        npc_obj_gfx_.resize(208, 0);
    }

    // Load lut_MapObjCHR from bank_02 at offset 0x2200 (30 graphics * 256 bytes = 7680 bytes)
    constexpr size_t NPC_CHR_OFFSET = 0x2200;
    constexpr size_t NPC_CHR_SIZE = 30 * 256; // 30 unique NPC graphics, 256 bytes (16 tiles) each
    if (chr_bank_02_.size() >= NPC_CHR_OFFSET + NPC_CHR_SIZE) {
        npc_chr_data_.assign(chr_bank_02_.begin() + NPC_CHR_OFFSET,
                             chr_bank_02_.begin() + NPC_CHR_OFFSET + NPC_CHR_SIZE);
    } else {
        npc_chr_data_.resize(NPC_CHR_SIZE, 0);
    }

    return true;
}

uint8_t DataLoader::get_npc_gfx_id(uint8_t obj_id) const {
    if (obj_id < npc_obj_gfx_.size()) {
        return npc_obj_gfx_[obj_id];
    }
    return 0;
}

const uint8_t* DataLoader::get_npc_chr_data(uint8_t gfx_id) const {
    size_t offset = static_cast<size_t>(gfx_id) * 256;
    if (offset + 256 <= npc_chr_data_.size()) {
        return &npc_chr_data_[offset];
    }
    return nullptr;
}

std::array<uint8_t, 4> DataLoader::get_npc_sprite_palette(uint8_t pal_sub_index, uint8_t map_id, bool is_overworld) const {
    if (is_overworld) {
        if (pal_sub_index == 0) {
            return {0x0F, 0x0F, 0x27, 0x30};
        } else {
            return {0x0F, 0x0F, 0x30, 0x1A};
        }
    }

    // Standard map: load authentic Sprite Palette 2 (bytes 24..27) for NPC Upper Half
    // and Sprite Palette 3 (bytes 28..31) for NPC Lower Half
    size_t map_off = static_cast<size_t>(map_id) * 48;
    if (map_off + 32 <= sm_palettes_.size()) {
        if (pal_sub_index == 0) {
            return {
                sm_palettes_[map_off + 24],
                sm_palettes_[map_off + 25],
                sm_palettes_[map_off + 26],
                sm_palettes_[map_off + 27]
            };
        } else {
            return {
                sm_palettes_[map_off + 28],
                sm_palettes_[map_off + 29],
                sm_palettes_[map_off + 30],
                sm_palettes_[map_off + 31]
            };
        }
    }

    if (pal_sub_index == 0) {
        return {0x0F, 0x0F, 0x27, 0x36};
    } else {
        return {0x0F, 0x0F, 0x16, 0x36};
    }
}

// ==========================================
// NPC Dialogue & Talk Data (Phase 2)
// ==========================================

bool DataLoader::load_dialogue_and_talk_data() {
    bank_0A_ = read_binary_file("bank_0A.dat");
    if (bank_0A_.empty()) {
        bank_0A_ = read_binary_file("bank_0A.bin");
    }

    auto talk_bytes = read_binary_file("0E_95D5_objectdata.bin");
    if (talk_bytes.size() >= 832) {
        talk_data_ = std::move(talk_bytes);
    } else {
        talk_data_.resize(832, 0);
    }

    // Load lut_InitGameFlags from bank_00 at offset 0x2F00 (256 bytes)
    if (chr_bank_00_.size() >= 0x2F00 + 256) {
        init_game_flags_.assign(chr_bank_00_.begin() + 0x2F00, chr_bank_00_.begin() + 0x2F00 + 256);
    } else {
        init_game_flags_.resize(256, 1);
    }

    // Load opening intro story text from Bank 0D ($BF20, 224 bytes)
    intro_story_lines_.clear();
    auto intro_bytes = read_binary_file("0D_BF20_introtext.bin");
    if (!intro_bytes.empty()) {
        std::string decoded = TextDecoder::decode_null_terminated(intro_bytes.data(), intro_bytes.size());
        size_t pos = 0;
        while (pos <= decoded.size()) {
            size_t nl = decoded.find('\n', pos);
            if (nl == std::string::npos) {
                intro_story_lines_.push_back(decoded.substr(pos));
                break;
            }
            intro_story_lines_.push_back(decoded.substr(pos, nl - pos));
            pos = nl + 1;
        }
    }

    return true;
}

std::string DataLoader::get_dialogue(uint8_t string_id) const {
    if (bank_0A_.size() < 512) return "";
    size_t ptr_off = static_cast<size_t>(string_id) * 2;
    if (ptr_off + 1 >= bank_0A_.size()) return "";

    uint16_t ptr = static_cast<uint16_t>(bank_0A_[ptr_off]) | (static_cast<uint16_t>(bank_0A_[ptr_off + 1]) << 8);
    if (ptr < 0x8000) return "";

    size_t str_off = static_cast<size_t>(ptr - 0x8000);
    if (str_off >= bank_0A_.size()) return "";

    return TextDecoder::decode_null_terminated(&bank_0A_[str_off], bank_0A_.size() - str_off);
}

std::array<uint8_t, 4> DataLoader::get_talk_data(uint8_t obj_id) const {
    size_t off = static_cast<size_t>(obj_id) * 4;
    if (off + 3 < talk_data_.size()) {
        return {talk_data_[off + 0], talk_data_[off + 1], talk_data_[off + 2], talk_data_[off + 3]};
    }
    return {0, 0, 0, 0};
}

bool DataLoader::load_minimap_assets() {
    minimap_title_chr_ = read_binary_file("minimap_title.chr");
    minimap_decor_chr_ = read_binary_file("minimap_decor.chr");
    minimap_nt_ = read_binary_file("minimap_nt.nam");
    minimap_sprite_chr_ = read_binary_file("minimap_sprite.chr");

    if (!minimap_title_chr_.empty() || !minimap_decor_chr_.empty()) {
        std::cout << "DataLoader: Loaded Minimap assets (Title: " << minimap_title_chr_.size()
                  << " B, Decor: " << minimap_decor_chr_.size()
                  << " B, NT: " << minimap_nt_.size() << " B)" << std::endl;
        return true;
    }
    std::cout << "DataLoader: Notice - minimap CHR/NT files not found, will use procedural fallback." << std::endl;
    return true; // Not a fatal error if files missing
}

} // namespace ff1

