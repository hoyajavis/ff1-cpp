#ifndef QUEST_ENGINE_HPP
#define QUEST_ENGINE_HPP

#include "data/map_types.hpp"
#include "data/game_types.hpp"
#include "state/save_system.hpp"
#include "data/data_loader.hpp"
#include <string>
#include <cstdint>

namespace ff1 {

struct MapNPC;
struct MapChest;

struct QuestEventResult {
    bool triggered = false;
    bool warp_requested = false;
    uint8_t warp_map = 0;
    MapType warp_map_type = MapType::OVERWORLD;
    int warp_x = 0;
    int warp_y = 0;
    int spike_battle_id = -1;
    std::string message;
};

enum class TalkHandler : uint8_t {
    NONE = 0,
    KING_CONERIA,   // 1
    GARLAND,        // 2
    PRINCESS_1,     // 3
    BIKKE,          // 4
    ELF_DOC,        // 5
    ELF_PRINCE,     // 6
    ASTOS,          // 7
    NERRICK,        // 8
    SMITH,          // 9
    MATOYA,         // 10
    UNNE,           // 11
    VAMPIRE,        // 12
    SARDA,          // 13
    BAHAMUT,        // 14
    SUB_ENG,        // 15
    CUBE_BOT,       // 16
    PRINCESS_2,     // 17
    FAIRY,          // 18
    TITAN,          // 19
    CANOE_SAGE,     // 20
    NORM,           // 21
    REPLACE,        // 22
    FIGHT,          // 23
    IF_ITEM,        // 24
    IF_VIS,         // 25
    INVIS_LADY,     // 26
    IF_BRIDGE,      // 27
    IF_EVENT,       // 28
    GO_BRIDGE,      // 29
    FOUR_ORB,       // 30
    IF_CANOE,       // 31
    IF_CANAL,       // 32
    IF_KEY_TNT,     // 33
    IF_EARTH_VAMP,  // 34
    IF_AIRSHIP,     // 35
    IF_EARTH_FIRE,  // 36
    COO_GUY,        // 37
    CHIME,          // 38
    BLACK_ORB,      // 39
    CUBE_BOT_BAD,   // 40
    UNUSED          // 41
};

class QuestEngine {
public:
    static bool check_npc_interaction(MapNPC& npc, GameSaveData& save_data, const DataLoader& loader, std::string& out_message, int& out_shop_id, int& out_battle_id);
    static bool check_chest_interaction(MapChest& chest, GameSaveData& save_data, const DataLoader& loader, std::string& out_message);
    static bool check_chest_interaction(MapChest& chest, GameSaveData& save_data, std::string& out_message);
    static QuestEventResult check_event_triggers(uint8_t current_map_id, MapType map_type, GameSaveData& save_data);

private:
    static bool check_chest_interaction_impl(MapChest& chest, GameSaveData& save_data, const DataLoader* loader, std::string& out_message);
};

} // namespace ff1

#endif // QUEST_ENGINE_HPP
