#ifndef SAVE_SYSTEM_HPP
#define SAVE_SYSTEM_HPP

#include "data/game_types.hpp"
#include <string>
#include <vector>
#include <array>

namespace ff1 {

struct GameSaveData {
    uint32_t gold = 0;
    uint8_t vehicle = static_cast<uint8_t>(VehicleType::WALK);
    uint8_t cur_map = 0;
    uint8_t player_x = 0;
    uint8_t player_y = 0;
    bool in_overworld = true; // true = Overworld (256x256), false = Standard Map (0..63)

    // Vehicle persistence
    uint8_t ship_x = 140;
    uint8_t ship_y = 150;
    bool ship_visible = false;
    bool has_canoe = false;
    uint8_t airship_x = 175;
    uint8_t airship_y = 180;
    bool airship_visible = false;

    // 32-Slot Shared Party Bag (US-5.1)
    struct BagItem {
        uint8_t type = 0; // 0=Empty, 1=Weapon, 2=Armor, 3=Consumable
        uint8_t id = 0xFF;
        uint8_t quantity = 1;
    };
    std::array<BagItem, 32> shared_bag = {};

    // Spell Materia Inventory (US-4.1) — party-wide pool of purchased spell copies
    static constexpr size_t SPELL_INVENTORY_CAP = 128;
    std::array<SpellCopy, SPELL_INVENTORY_CAP> spell_inventory = {};

    std::array<PartyCharacter, 4> party;
    Consumables consumables;
    std::array<bool, 4> orbs_lit = {false, false, false, false};
    std::array<uint8_t, 256> key_items_and_flags = {};
    std::array<uint8_t, 256> opened_chests = {};
    std::array<uint8_t, 256> game_flags = {}; // Authentic NES RAM $6200: bit 0 = visible, bit 1 = event
    std::array<uint16_t, 128> bestiary_kill_counts = {}; // Phase 4 Bestiary Monster Defeat Counts

    static constexpr uint8_t GMFLG_OBJVISIBLE = 0x01;
    static constexpr uint8_t GMFLG_EVENT      = 0x02;
    static constexpr uint8_t GMFLG_TCOPEN     = 0x04;

    bool valid = false;
};

class SaveSystem {
public:
    static bool save_game(const std::string& filepath, const GameSaveData& data);
    static bool load_game(const std::string& filepath, GameSaveData& data);

    // Suspend Quicksave (US-6.3)
    static bool save_suspend(const std::string& filepath, const GameSaveData& data);
    static bool load_and_consume_suspend(const std::string& filepath, GameSaveData& data);
    static bool has_suspend_save(const std::string& filepath);
    static bool delete_suspend(const std::string& filepath);
};

} // namespace ff1

#endif // SAVE_SYSTEM_HPP
