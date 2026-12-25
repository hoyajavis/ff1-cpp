#ifndef DATA_LOADER_HPP
#define DATA_LOADER_HPP

#include "game_types.hpp"
#include "map_types.hpp"
#include <string>
#include <vector>

namespace ff1 {

class DataLoader {
public:
    explicit DataLoader(const std::string& base_path = "");
    ~DataLoader() = default;

    DataLoader(const DataLoader&) = delete;
    DataLoader& operator=(const DataLoader&) = delete;
    DataLoader(DataLoader&&) noexcept = default;
    DataLoader& operator=(DataLoader&&) noexcept = default;

    bool load_all();

    const std::vector<WeaponData>& get_weapons() const { return weapons_; }
    const std::vector<ArmorData>& get_armors() const { return armors_; }
    const std::vector<MagicData>& get_magic() const { return magic_; }
    const std::vector<EnemyData>& get_enemies() const { return enemies_; }
    const std::vector<BattleFormation>& get_formations() const { return formations_; }
    const std::vector<EnemyAIData>& get_ai_scripts() const { return ai_scripts_; }
    const std::vector<ShopInventory>& get_shops() const { return shops_; }

    const std::vector<uint8_t>& get_chr_bank_00() const { return chr_bank_00_; }
    const std::vector<uint8_t>& get_chr_bank_02() const { return chr_bank_02_; }
    const std::vector<uint8_t>& get_chr_bank_03() const { return chr_bank_03_; }
    const std::vector<uint8_t>& get_chr_bank_04() const { return chr_bank_04_; }
    const std::vector<uint8_t>& get_chr_bank_05() const { return chr_bank_05_; }
    const std::vector<uint8_t>& get_chr_bank_06() const { return chr_bank_06_; }
    const std::vector<uint8_t>& get_chr_bank_07() const { return chr_bank_07_; }
    const std::vector<uint8_t>& get_chr_bank_08() const { return chr_bank_08_; }
    const std::vector<uint8_t>& get_chr_bank_09() const { return chr_bank_09_; }

    std::vector<uint8_t> decompress_standard_map(uint8_t map_id) const;

    const std::vector<uint8_t>& get_fiend_tsa() const { return fiend_tsa_; }
    const std::vector<uint8_t>& get_chaos_tsa() const { return chaos_tsa_; }

    const std::vector<uint8_t>& get_bridge_cutscene_data() const { return bridge_cutscene_data_; }
    const std::vector<uint8_t>& get_puzzle_chr() const { return puzzle_chr_; }
    const std::vector<uint8_t>& get_ending_draw_data() const { return the_end_draw_data_; }
    const std::vector<uint8_t>& get_ending_luts() const { return the_end_luts_; }
    const std::vector<uint8_t>& get_score_data() const { return score_data_; }

    const std::vector<uint8_t>& get_minimap_title_chr() const { return minimap_title_chr_; }
    const std::vector<uint8_t>& get_minimap_decor_chr() const { return minimap_decor_chr_; }
    const std::vector<uint8_t>& get_minimap_nt() const { return minimap_nt_; }
    const std::vector<uint8_t>& get_minimap_sprite_chr() const { return minimap_sprite_chr_; }

    const std::vector<uint8_t>& get_overworld_map() const { return overworld_map_; }
    const std::vector<uint8_t>& get_sm_palettes() const { return sm_palettes_; }
    const std::vector<uint8_t>& get_mapman_palettes() const { return mapman_palettes_; }
    const std::vector<uint8_t>& get_backdrop_palettes() const { return backdrop_palettes_; }
    const std::vector<uint8_t>& get_battle_palettes() const { return battle_palettes_; }
    const std::vector<uint8_t>& get_tileset_assignments() const { return tileset_assignments_; }

    std::array<uint8_t, 4> get_overworld_palette(uint8_t pal_attr) const;
    std::array<uint8_t, 4> get_standard_map_palette(uint8_t map_id, uint8_t pal_attr, bool in_room = false) const;
    std::array<uint8_t, 4> get_player_palette(ClassType char_class, uint8_t palette_sub_index = 0, uint8_t map_id = 0, bool is_overworld = false) const;
    std::array<uint8_t, 4> get_battle_sprite_palette(ClassType char_class) const;
    std::array<uint8_t, 4> get_monster_palette(uint8_t palette_id) const;
    std::array<uint8_t, 4> get_backdrop_palette(uint8_t pal_id) const;
    uint8_t get_battle_backdrop_id(uint8_t last_ow_tile, uint8_t cur_map, MapType map_type) const;

    const WeaponData& get_weapon(uint8_t id) const;
    const ArmorData& get_armor(uint8_t id) const;
    const MagicData& get_spell(uint8_t id) const;
    const MagicData& get_skill(uint8_t raw_skill_id) const;
    const EnemyData& get_enemy(uint8_t id) const;
    const BattleFormation& get_formation(uint8_t id) const;
    const EnemyAIData& get_ai_script(uint8_t id) const;
    const ShopInventory& get_shop(uint8_t id) const;
    uint16_t get_item_price(uint8_t raw_id) const;
    const std::vector<uint16_t>& get_item_prices() const { return item_prices_; }
    static bool can_class_equip_weapon(ClassType c, uint8_t wep_id);
    static bool can_class_equip_armor(ClassType c, uint8_t arm_id);
    static uint8_t get_armor_type(uint8_t arm_id);

    // NPC Graphics (Phase 1)
    uint8_t get_npc_gfx_id(uint8_t obj_id) const;
    const uint8_t* get_npc_chr_data(uint8_t gfx_id) const;
    std::array<uint8_t, 4> get_npc_sprite_palette(uint8_t pal_sub_index = 0, uint8_t map_id = 0, bool is_overworld = false) const;

    // NPC Dialogue & Talk Data (Phase 2 & 4)
    std::string get_dialogue(uint8_t string_id) const;
    std::array<uint8_t, 4> get_talk_data(uint8_t obj_id) const;
    const std::vector<std::string>& get_intro_story_lines() const { return intro_story_lines_; }
    const std::vector<uint8_t>& get_bank_0A() const { return bank_0A_; }
    const std::vector<uint8_t>& get_init_game_flags() const { return init_game_flags_; }
    // Battle Domains & Random Encounter Formation Selection
    uint8_t get_domain_formation(uint8_t domain_id, uint8_t weight_slot) const;
    uint8_t get_random_encounter_formation(MapType map_type, uint8_t cur_map, int player_x, int player_y, uint8_t vehicle, uint8_t rand_byte) const;
    const std::vector<uint8_t>& get_battle_domains() const { return battle_domains_; }
    const std::vector<uint8_t>& get_map_encounter_rates() const { return map_encounter_rates_; }

    // Treasure & Item Prices (Phase 5 / Authentic ROM chests)
    uint8_t get_treasure_content(uint8_t chest_id) const {
        size_t off = 0x3100 + static_cast<size_t>(chest_id);
        return (off < chr_bank_00_.size()) ? chr_bank_00_[off] : 0;
    }

private:
    std::string base_path_;

    std::vector<WeaponData> weapons_;
    std::vector<ArmorData> armors_;
    std::vector<MagicData> magic_;
    std::vector<EnemyData> enemies_;
    std::vector<BattleFormation> formations_;
    std::vector<uint8_t> battle_domains_;
    std::vector<uint8_t> map_encounter_rates_;
    std::vector<EnemyAIData> ai_scripts_;
    std::vector<ShopInventory> shops_;
    std::vector<uint16_t> item_prices_;

    std::vector<uint8_t> chr_bank_00_;
    std::vector<uint8_t> chr_bank_02_;
    std::vector<uint8_t> chr_bank_03_;
    std::vector<uint8_t> chr_bank_04_;
    std::vector<uint8_t> chr_bank_05_;
    std::vector<uint8_t> chr_bank_06_;
    std::vector<uint8_t> chr_bank_07_;
    std::vector<uint8_t> chr_bank_08_;
    std::vector<uint8_t> chr_bank_09_;

    std::vector<uint8_t> fiend_tsa_;
    std::vector<uint8_t> chaos_tsa_;

    std::vector<uint8_t> bridge_cutscene_data_;
    std::vector<uint8_t> puzzle_chr_;
    std::vector<uint8_t> the_end_draw_data_;
    std::vector<uint8_t> the_end_luts_;
    std::vector<uint8_t> score_data_;

    std::vector<uint8_t> overworld_map_;
    std::vector<uint8_t> sm_palettes_;
    std::vector<uint8_t> mapman_palettes_;
    std::vector<uint8_t> backdrop_palettes_;
    std::vector<uint8_t> battle_palettes_;
    std::vector<uint8_t> tileset_assignments_;

    bool load_weapons();
    bool load_armors();
    bool load_magic();
    bool load_enemies();
    bool load_formations();
    bool load_enemy_ai();
    bool load_shops();
    bool load_chr_banks();
    bool load_palettes_and_overworld();
    bool load_npc_graphics();
    bool load_dialogue_and_talk_data();
    bool load_minimap_assets();

    std::vector<uint8_t> minimap_title_chr_;
    std::vector<uint8_t> minimap_decor_chr_;
    std::vector<uint8_t> minimap_nt_;
    std::vector<uint8_t> minimap_sprite_chr_;

    std::vector<uint8_t> npc_obj_gfx_;     // lut_MapObjGfx: 208 bytes (obj_id -> gfx_id)
    std::vector<uint8_t> npc_chr_data_;    // lut_MapObjCHR: 30 gfx * 256 bytes CHR tiles
    std::vector<uint8_t> bank_0A_;         // bank_0A.dat (16KB, dialogue ptrs and strings)
    std::vector<uint8_t> talk_data_;       // 0E_95D5_objectdata.bin (832 bytes: 208 x 4)
    std::vector<uint8_t> init_game_flags_; // lut_InitGameFlags: 256 bytes from bank_00 offset 0x2F00
    std::vector<std::string> intro_story_lines_; // Decoded from 0D_BF20_introtext.bin

    std::vector<uint8_t> read_binary_file(const std::string& filename);
};

} // namespace ff1

#endif // DATA_LOADER_HPP
