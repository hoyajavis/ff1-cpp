#include "save_system.hpp"
#include "core/spell_inventory.hpp"
#include <fstream>
#include <iostream>

namespace ff1 {

namespace {

inline void write_u8(std::ostream& os, uint8_t val) {
    os.put(static_cast<char>(val));
}

inline void write_u16(std::ostream& os, uint16_t val) {
    uint8_t buf[2] = {
        static_cast<uint8_t>(val & 0xFF),
        static_cast<uint8_t>((val >> 8) & 0xFF)
    };
    os.write(reinterpret_cast<const char*>(buf), 2);
}

inline void write_u32(std::ostream& os, uint32_t val) {
    uint8_t buf[4] = {
        static_cast<uint8_t>(val & 0xFF),
        static_cast<uint8_t>((val >> 8) & 0xFF),
        static_cast<uint8_t>((val >> 16) & 0xFF),
        static_cast<uint8_t>((val >> 24) & 0xFF)
    };
    os.write(reinterpret_cast<const char*>(buf), 4);
}

inline void write_bool(std::ostream& os, bool val) {
    write_u8(os, val ? 1 : 0);
}

inline bool read_u8(std::istream& is, uint8_t& val) {
    char c;
    if (is.get(c)) {
        val = static_cast<uint8_t>(c);
        return true;
    }
    return false;
}

inline bool read_u16(std::istream& is, uint16_t& val) {
    uint8_t buf[2];
    if (is.read(reinterpret_cast<char*>(buf), 2)) {
        val = static_cast<uint16_t>(buf[0] | (static_cast<uint16_t>(buf[1]) << 8));
        return true;
    }
    return false;
}

inline bool read_u32(std::istream& is, uint32_t& val) {
    uint8_t buf[4];
    if (is.read(reinterpret_cast<char*>(buf), 4)) {
        val = static_cast<uint32_t>(buf[0]) |
              (static_cast<uint32_t>(buf[1]) << 8) |
              (static_cast<uint32_t>(buf[2]) << 16) |
              (static_cast<uint32_t>(buf[3]) << 24);
        return true;
    }
    return false;
}

inline bool read_bool(std::istream& is, bool& val) {
    uint8_t b = 0;
    if (read_u8(is, b)) {
        val = (b != 0);
        return true;
    }
    return false;
}

inline void write_stats(std::ostream& os, const CharacterStats& s) {
    write_u16(os, s.hp);
    write_u16(os, s.max_hp);
    for (int i = 0; i < 8; ++i) write_u8(os, s.mp[static_cast<size_t>(i)]);
    for (int i = 0; i < 8; ++i) write_u8(os, s.max_mp[static_cast<size_t>(i)]);
    write_u8(os, s.strength);
    write_u8(os, s.agility);
    write_u8(os, s.intelligence);
    write_u8(os, s.vitality);
    write_u8(os, s.luck);
    write_u8(os, s.hit_rate);
    write_u8(os, s.evade);
    write_u8(os, s.absorb);
    write_u8(os, s.damage);
    write_u8(os, s.mag_def);
    write_u8(os, s.crit_rate);
}

inline bool read_stats(std::istream& is, CharacterStats& s) {
    if (!read_u16(is, s.hp)) return false;
    if (!read_u16(is, s.max_hp)) return false;
    for (int i = 0; i < 8; ++i) {
        if (!read_u8(is, s.mp[static_cast<size_t>(i)])) return false;
    }
    for (int i = 0; i < 8; ++i) {
        if (!read_u8(is, s.max_mp[static_cast<size_t>(i)])) return false;
    }
    if (!read_u8(is, s.strength)) return false;
    if (!read_u8(is, s.agility)) return false;
    if (!read_u8(is, s.intelligence)) return false;
    if (!read_u8(is, s.vitality)) return false;
    if (!read_u8(is, s.luck)) return false;
    if (!read_u8(is, s.hit_rate)) return false;
    if (!read_u8(is, s.evade)) return false;
    if (!read_u8(is, s.absorb)) return false;
    if (!read_u8(is, s.damage)) return false;
    if (!read_u8(is, s.mag_def)) return false;
    if (!read_u8(is, s.crit_rate)) return false;
    return true;
}

} // anonymous namespace

bool SaveSystem::save_game(const std::string& filepath, const GameSaveData& data) {
    std::ofstream out(filepath, std::ios::binary);
    if (!out) return false;

    // Header magic "FF1SAVE" (8 bytes) + version (uint32_t = 3)
    const char magic[8] = "FF1SAVE";
    out.write(magic, 8);
    write_u32(out, 3); // Save format version 3 (US-4.1 Spell Materia)

    write_u32(out, data.gold);
    write_u8(out, data.vehicle);
    write_u8(out, data.cur_map);
    write_u8(out, data.player_x);
    write_u8(out, data.player_y);
    write_bool(out, data.in_overworld);
    write_u8(out, data.ship_x);
    write_u8(out, data.ship_y);
    write_bool(out, data.ship_visible);
    write_bool(out, data.has_canoe);
    write_u8(out, data.airship_x);
    write_u8(out, data.airship_y);
    write_bool(out, data.airship_visible);

    for (int i = 0; i < 4; ++i) {
        const auto& ch = data.party[static_cast<size_t>(i)];
        uint8_t name_len = static_cast<uint8_t>(std::min<size_t>(ch.name.size(), 255));
        write_u8(out, name_len);
        if (name_len > 0) {
            out.write(ch.name.data(), name_len);
        }

        uint8_t ctype = static_cast<uint8_t>(ch.char_class);
        write_u8(out, ctype);
        write_u8(out, ch.level);
        write_u32(out, ch.exp);
        write_stats(out, ch.stats);

        for (int w = 0; w < 4; ++w) write_u8(out, ch.weapons[static_cast<size_t>(w)]);
        for (int a = 0; a < 4; ++a) write_u8(out, ch.armors[static_cast<size_t>(a)]);
        for (int t = 0; t < 8; ++t) {
            for (int s = 0; s < 3; ++s) {
                write_u8(out, ch.spells[static_cast<size_t>(t)][static_cast<size_t>(s)]);
            }
        }
        for (int w = 0; w < 4; ++w) write_bool(out, ch.weapon_equipped[static_cast<size_t>(w)]);
        for (int a = 0; a < 4; ++a) write_bool(out, ch.armor_equipped[static_cast<size_t>(a)]);
        write_u8(out, ch.status_ailments);
    }

    // Consumables
    write_u8(out, data.consumables.heal_potions);
    write_u8(out, data.consumables.pure_potions);
    write_u8(out, data.consumables.soft_potions);
    write_u8(out, data.consumables.tents);
    write_u8(out, data.consumables.cabins);
    write_u8(out, data.consumables.houses);

    // Orbs lit
    for (int o = 0; o < 4; ++o) {
        write_bool(out, data.orbs_lit[static_cast<size_t>(o)]);
    }

    // Key items & quest flags
    out.write(reinterpret_cast<const char*>(data.key_items_and_flags.data()), 256);
    // Opened chests
    out.write(reinterpret_cast<const char*>(data.opened_chests.data()), 256);
    // Game flags
    out.write(reinterpret_cast<const char*>(data.game_flags.data()), 256);
    // Bestiary kill counts (128 * 2 = 256 bytes)
    for (int m = 0; m < 128; ++m) {
        write_u16(out, data.bestiary_kill_counts[static_cast<size_t>(m)]);
    }

    // Spell Materia Inventory (US-4.1) — 128 copies * 4 bytes = 512 bytes
    for (int i = 0; i < (int)GameSaveData::SPELL_INVENTORY_CAP; ++i) {
        const auto& sc = data.spell_inventory[static_cast<size_t>(i)];
        write_u8(out, sc.spell_id);
        write_u8(out, sc.equipped_hero);
        write_u8(out, sc.equipped_tier);
        write_u8(out, sc.equipped_slot);
    }

    return out.good();
}

bool SaveSystem::load_game(const std::string& filepath, GameSaveData& data) {
    std::ifstream in(filepath, std::ios::binary);
    if (!in) return false;

    char magic[8];
    if (!in.read(magic, 8)) return false;
    if (std::string(magic, 7) != "FF1SAVE") return false;

    uint32_t version = 0;
    if (!read_u32(in, version)) return false;
    if (version < 1 || version > 3) return false;

    if (!read_u32(in, data.gold)) return false;
    if (!read_u8(in, data.vehicle)) return false;
    if (!read_u8(in, data.cur_map)) return false;
    if (!read_u8(in, data.player_x)) return false;
    if (!read_u8(in, data.player_y)) return false;
    if (version >= 2) {
        if (!read_bool(in, data.in_overworld)) return false;
    } else {
        // Version 1 backward compatibility:
        // If cur_map == 0 and coordinates are >= 100, it was saved on Overworld.
        // If coordinates are small (< 64), it was saved inside Conelia Town (e.g. at the Inn).
        if (data.cur_map == 0) {
            data.in_overworld = (data.player_x >= 100 && data.player_y >= 100);
        } else {
            data.in_overworld = false;
        }
    }
    if (!read_u8(in, data.ship_x)) return false;
    if (!read_u8(in, data.ship_y)) return false;
    if (!read_bool(in, data.ship_visible)) return false;
    if (!read_bool(in, data.has_canoe)) return false;
    if (!read_u8(in, data.airship_x)) return false;
    if (!read_u8(in, data.airship_y)) return false;
    if (!read_bool(in, data.airship_visible)) return false;

    for (int i = 0; i < 4; ++i) {
        auto& ch = data.party[static_cast<size_t>(i)];
        uint8_t name_len = 0;
        if (!read_u8(in, name_len)) return false;
        if (name_len > 0) {
            ch.name.resize(name_len);
            if (!in.read(&ch.name[0], name_len)) return false;
        } else {
            ch.name.clear();
        }

        uint8_t ctype = 0;
        if (!read_u8(in, ctype)) return false;
        ch.char_class = static_cast<ClassType>(ctype);

        if (!read_u8(in, ch.level)) return false;
        if (!read_u32(in, ch.exp)) return false;
        if (!read_stats(in, ch.stats)) return false;

        for (int w = 0; w < 4; ++w) {
            if (!read_u8(in, ch.weapons[static_cast<size_t>(w)])) return false;
        }
        for (int a = 0; a < 4; ++a) {
            if (!read_u8(in, ch.armors[static_cast<size_t>(a)])) return false;
        }
        for (int t = 0; t < 8; ++t) {
            for (int s = 0; s < 3; ++s) {
                if (!read_u8(in, ch.spells[static_cast<size_t>(t)][static_cast<size_t>(s)])) return false;
            }
        }
        for (int w = 0; w < 4; ++w) {
            if (!read_bool(in, ch.weapon_equipped[static_cast<size_t>(w)])) return false;
        }
        for (int a = 0; a < 4; ++a) {
            if (!read_bool(in, ch.armor_equipped[static_cast<size_t>(a)])) return false;
        }
        if (!read_u8(in, ch.status_ailments)) return false;
    }

    // Consumables
    if (!read_u8(in, data.consumables.heal_potions)) return false;
    if (!read_u8(in, data.consumables.pure_potions)) return false;
    if (!read_u8(in, data.consumables.soft_potions)) return false;
    if (!read_u8(in, data.consumables.tents)) return false;
    if (!read_u8(in, data.consumables.cabins)) return false;
    if (!read_u8(in, data.consumables.houses)) return false;

    // Orbs lit
    for (int o = 0; o < 4; ++o) {
        if (!read_bool(in, data.orbs_lit[static_cast<size_t>(o)])) return false;
    }

    // Key items & flags (256 bytes)
    if (!in.read(reinterpret_cast<char*>(data.key_items_and_flags.data()), 256)) return false;

    // Opened chests (256 bytes)
    if (!in.read(reinterpret_cast<char*>(data.opened_chests.data()), 256)) return false;

    // Game flags (256 bytes)
    if (in.peek() != EOF) {
        in.read(reinterpret_cast<char*>(data.game_flags.data()), 256);
    }

    // Bestiary kill counts (128 * 2 bytes)
    for (int m = 0; m < 128; ++m) {
        if (in.peek() != EOF) {
            read_u16(in, data.bestiary_kill_counts[static_cast<size_t>(m)]);
        }
    }

    // Spell Materia Inventory (US-4.1)
    if (version >= 3) {
        // Native v3 format: 128 copies * 4 bytes each
        for (int i = 0; i < (int)GameSaveData::SPELL_INVENTORY_CAP; ++i) {
            if (in.peek() == EOF) break;
            auto& sc = data.spell_inventory[static_cast<size_t>(i)];
            read_u8(in, sc.spell_id);
            read_u8(in, sc.equipped_hero);
            read_u8(in, sc.equipped_tier);
            read_u8(in, sc.equipped_slot);
        }
    } else {
        // v1/v2 migration: populate inventory from hero.spells[8][3]
        SpellInventory::migrate_from_hero_spells(data);
    }

    data.valid = true;
    return true;
}

bool SaveSystem::save_suspend(const std::string& filepath, const GameSaveData& data) {
    return save_game(filepath, data);
}

bool SaveSystem::load_and_consume_suspend(const std::string& filepath, GameSaveData& data) {
    if (!load_game(filepath, data)) {
        return false;
    }
    // Delete the suspend file after loading to prevent save-scumming (US-6.3)
    std::remove(filepath.c_str());
    return true;
}

bool SaveSystem::has_suspend_save(const std::string& filepath) {
    std::ifstream in(filepath, std::ios::binary);
    if (!in.is_open()) return false;
    char magic[4];
    if (!in.read(magic, 4)) return false;
    return (magic[0] == 'F' && magic[1] == 'F' && magic[2] == '1' && magic[3] == 'S');
}

bool SaveSystem::delete_suspend(const std::string& filepath) {
    return std::remove(filepath.c_str()) == 0;
}

} // namespace ff1
