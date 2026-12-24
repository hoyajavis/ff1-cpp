#include "save_system.hpp"
#include "core/spell_inventory.hpp"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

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

inline uint32_t decode_u32_le(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

uint32_t compute_crc32(const uint8_t* data, size_t len) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; ++i) {
        crc ^= static_cast<uint32_t>(data[i]);
        for (int b = 0; b < 8; ++b) {
            uint32_t mask = static_cast<uint32_t>(-static_cast<int32_t>(crc & 1u));
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }
    return ~crc;
}

bool read_entire_file(const std::string& filepath, std::string& out_bytes) {
    std::ifstream in(filepath, std::ios::binary | std::ios::ate);
    if (!in.is_open()) return false;
    std::streamsize sz = in.tellg();
    if (sz < 0) return false;
    in.seekg(0, std::ios::beg);
    out_bytes.resize(static_cast<size_t>(sz));
    if (sz > 0 && !in.read(&out_bytes[0], sz)) {
        return false;
    }
    return true;
}

bool atomic_write_file(const std::string& filepath, const std::string& bytes) {
    std::filesystem::path dst_path(filepath);
    std::filesystem::path tmp_path(filepath + ".tmp");
    {
        std::ofstream out(tmp_path, std::ios::binary | std::ios::trunc);
        if (!out.is_open()) return false;
        out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        out.flush();
        if (!out.good()) {
            out.close();
            std::error_code rm_ec;
            std::filesystem::remove(tmp_path, rm_ec);
            return false;
        }
    }
    std::error_code ec;
    std::filesystem::rename(tmp_path, dst_path, ec);
    if (ec) {
        std::error_code rm_ec;
        std::filesystem::remove(tmp_path, rm_ec);
        return false;
    }
    return true;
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
    std::ostringstream out(std::ios::binary);

    // Header magic "FF1SAVE\0" (8 bytes) + version (uint32_t = 4)
    const char magic[8] = "FF1SAVE";
    out.write(magic, 8);
    write_u32(out, 4); // Save format version 4 (shared_bag, mana_crystals, CRC32)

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

    // Consumables (v1..v3 fields)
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
    for (size_t i = 0; i < GameSaveData::SPELL_INVENTORY_CAP; ++i) {
        const auto& sc = data.spell_inventory[i];
        write_u8(out, sc.spell_id);
        write_u8(out, sc.equipped_hero);
        write_u8(out, sc.equipped_tier);
        write_u8(out, sc.equipped_slot);
    }

    // Version 4 additions: mana_crystals + 32-slot shared_bag
    write_u8(out, data.consumables.mana_crystals);
    for (const auto& item : data.shared_bag) {
        write_u8(out, item.type);
        write_u8(out, item.id);
        write_u8(out, item.quantity);
    }

    if (!out.good()) return false;

    std::string payload = out.str();
    uint32_t crc = compute_crc32(reinterpret_cast<const uint8_t*>(payload.data()), payload.size());
    std::ostringstream crc_stream(std::ios::binary);
    write_u32(crc_stream, crc);
    payload.append(crc_stream.str());

    return atomic_write_file(filepath, payload);
}

bool SaveSystem::load_game(const std::string& filepath, GameSaveData& data) {
    std::string raw;
    if (!read_entire_file(filepath, raw)) return false;
    if (raw.size() < 12) return false;
    if (raw.compare(0, 7, "FF1SAVE") != 0 || raw[7] != '\0') return false;

    uint32_t version = decode_u32_le(reinterpret_cast<const uint8_t*>(raw.data() + 8));
    if (version < 1 || version > 4) return false;

    std::string payload_slice;
    if (version >= 4) {
        if (raw.size() < 16) return false;
        size_t payload_len = raw.size() - 4;
        uint32_t stored_crc = decode_u32_le(reinterpret_cast<const uint8_t*>(raw.data() + payload_len));
        uint32_t computed_crc = compute_crc32(reinterpret_cast<const uint8_t*>(raw.data()), payload_len);
        if (stored_crc != computed_crc) return false;
        payload_slice.assign(raw.data() + 12, payload_len - 12);
    } else {
        payload_slice.assign(raw.data() + 12, raw.size() - 12);
    }

    std::istringstream in(payload_slice, std::ios::binary);
    GameSaveData tmp{};

    if (!read_u32(in, tmp.gold)) return false;
    if (!read_u8(in, tmp.vehicle)) return false;
    if (!read_u8(in, tmp.cur_map)) return false;
    if (!read_u8(in, tmp.player_x)) return false;
    if (!read_u8(in, tmp.player_y)) return false;
    if (version >= 2) {
        if (!read_bool(in, tmp.in_overworld)) return false;
    } else {
        // Version 1 backward compatibility:
        // If cur_map == 0 and coordinates are >= 100, it was saved on Overworld.
        // If coordinates are small (< 64), it was saved inside Conelia Town (e.g. at the Inn).
        if (tmp.cur_map == 0) {
            tmp.in_overworld = (tmp.player_x >= 100 && tmp.player_y >= 100);
        } else {
            tmp.in_overworld = false;
        }
    }
    if (!tmp.in_overworld && tmp.cur_map >= 64) return false;

    if (!read_u8(in, tmp.ship_x)) return false;
    if (!read_u8(in, tmp.ship_y)) return false;
    if (!read_bool(in, tmp.ship_visible)) return false;
    if (!read_bool(in, tmp.has_canoe)) return false;
    if (!read_u8(in, tmp.airship_x)) return false;
    if (!read_u8(in, tmp.airship_y)) return false;
    if (!read_bool(in, tmp.airship_visible)) return false;

    for (int i = 0; i < 4; ++i) {
        auto& ch = tmp.party[static_cast<size_t>(i)];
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
        if (ctype >= 12 && ctype != 0xFF) return false;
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
    if (!read_u8(in, tmp.consumables.heal_potions)) return false;
    if (!read_u8(in, tmp.consumables.pure_potions)) return false;
    if (!read_u8(in, tmp.consumables.soft_potions)) return false;
    if (!read_u8(in, tmp.consumables.tents)) return false;
    if (!read_u8(in, tmp.consumables.cabins)) return false;
    if (!read_u8(in, tmp.consumables.houses)) return false;

    // Orbs lit
    for (int o = 0; o < 4; ++o) {
        if (!read_bool(in, tmp.orbs_lit[static_cast<size_t>(o)])) return false;
    }

    // Key items & flags (256 bytes)
    if (!in.read(reinterpret_cast<char*>(tmp.key_items_and_flags.data()), 256)) return false;

    // Opened chests (256 bytes)
    if (!in.read(reinterpret_cast<char*>(tmp.opened_chests.data()), 256)) return false;

    // Game flags (256 bytes)
    if (version >= 4) {
        if (!in.read(reinterpret_cast<char*>(tmp.game_flags.data()), 256)) return false;
    } else if (in.peek() != EOF) {
        if (!in.read(reinterpret_cast<char*>(tmp.game_flags.data()), 256)) return false;
    }

    // Bestiary kill counts (128 * 2 bytes)
    if (version >= 4) {
        for (int m = 0; m < 128; ++m) {
            if (!read_u16(in, tmp.bestiary_kill_counts[static_cast<size_t>(m)])) return false;
        }
    } else {
        for (int m = 0; m < 128; ++m) {
            if (in.peek() == EOF) break;
            if (!read_u16(in, tmp.bestiary_kill_counts[static_cast<size_t>(m)])) return false;
        }
    }

    // Spell Materia Inventory (US-4.1)
    if (version >= 4) {
        for (size_t i = 0; i < GameSaveData::SPELL_INVENTORY_CAP; ++i) {
            auto& sc = tmp.spell_inventory[i];
            if (!read_u8(in, sc.spell_id)) return false;
            if (!read_u8(in, sc.equipped_hero)) return false;
            if (!read_u8(in, sc.equipped_tier)) return false;
            if (!read_u8(in, sc.equipped_slot)) return false;
        }
    } else if (version == 3) {
        for (size_t i = 0; i < GameSaveData::SPELL_INVENTORY_CAP; ++i) {
            if (in.peek() == EOF) break;
            auto& sc = tmp.spell_inventory[i];
            if (!read_u8(in, sc.spell_id)) return false;
            if (!read_u8(in, sc.equipped_hero)) return false;
            if (!read_u8(in, sc.equipped_tier)) return false;
            if (!read_u8(in, sc.equipped_slot)) return false;
        }
    } else {
        // v1/v2 migration: populate inventory from hero.spells[8][3]
        SpellInventory::migrate_from_hero_spells(tmp);
    }

    // Version 4 additions: mana_crystals + 32-slot shared_bag
    if (version >= 4) {
        if (!read_u8(in, tmp.consumables.mana_crystals)) return false;
        for (auto& item : tmp.shared_bag) {
            if (!read_u8(in, item.type)) return false;
            if (!read_u8(in, item.id)) return false;
            if (!read_u8(in, item.quantity)) return false;
        }
    }

    tmp.valid = true;
    data = std::move(tmp);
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
    if (std::remove(filepath.c_str()) != 0) {
        std::cerr << "SaveSystem: Warning: failed to remove suspend file '" << filepath << "'" << std::endl;
    }
    return true;
}

bool SaveSystem::has_suspend_save(const std::string& filepath) {
    std::string raw;
    if (!read_entire_file(filepath, raw)) return false;
    if (raw.size() < 12) return false;
    if (raw.compare(0, 7, "FF1SAVE") != 0 || raw[7] != '\0') return false;
    uint32_t version = decode_u32_le(reinterpret_cast<const uint8_t*>(raw.data() + 8));
    if (version < 1 || version > 4) return false;
    if (version >= 4) {
        if (raw.size() < 16) return false;
        size_t payload_len = raw.size() - 4;
        uint32_t stored_crc = decode_u32_le(reinterpret_cast<const uint8_t*>(raw.data() + payload_len));
        uint32_t computed_crc = compute_crc32(reinterpret_cast<const uint8_t*>(raw.data()), payload_len);
        if (stored_crc != computed_crc) return false;
    }
    return true;
}

bool SaveSystem::delete_suspend(const std::string& filepath) {
    return std::remove(filepath.c_str()) == 0;
}

} // namespace ff1
