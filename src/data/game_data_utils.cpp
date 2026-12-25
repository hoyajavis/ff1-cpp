#include "game_data_utils.hpp"
#include <array>
#include <sstream>

namespace ff1::data_utils {

std::vector<std::string> wrap_text(const std::string& text, size_t max_chars) {
    std::vector<std::string> lines;
    if (text.empty() || max_chars == 0) return lines;

    std::istringstream stream(text);
    std::string word;
    std::string current_line;

    while (stream >> word) {
        if (current_line.empty()) {
            if (word.length() <= max_chars) {
                current_line = word;
            } else {
                size_t pos = 0;
                while (pos < word.length()) {
                    lines.push_back(word.substr(pos, max_chars));
                    pos += max_chars;
                }
            }
        } else {
            if (current_line.length() + 1 + word.length() <= max_chars) {
                current_line += " " + word;
            } else {
                lines.push_back(current_line);
                if (word.length() <= max_chars) {
                    current_line = word;
                } else {
                    size_t pos = 0;
                    while (pos < word.length()) {
                        std::string sub = word.substr(pos, max_chars);
                        if (pos + max_chars < word.length()) {
                            lines.push_back(sub);
                        } else {
                            current_line = sub;
                        }
                        pos += max_chars;
                    }
                }
            }
        }
    }
    if (!current_line.empty()) {
        lines.push_back(current_line);
    }
    return lines;
}

// Authentic NES ROM weapon order (0x1C..0x43, verified against bank_0A.dat $B700)
static const char* lut_WeaponNames[40] = {
    "WOODEN NUNCHUCK", "SMALL KNIFE", "WOODEN STAFF", "RAPIER", "IRON HAMMER",
    "SHORT SWORD", "HAND AXE", "SCIMITAR", "IRON NUNCHUCK", "LARGE KNIFE",
    "IRON STAFF", "SABRE", "LONG SWORD", "GREAT AXE", "FALCHION",
    "SILVER KNIFE", "SILVER SWORD", "SILVER HAMMER", "SILVER AXE", "FLAME SWORD",
    "ICE SWORD", "DRAGON SWORD", "GIANT SWORD", "SUN SWORD", "CORAL SWORD",
    "WERE SWORD", "RUNE SWORD", "POWER STAFF", "LIGHT AXE", "HEAL STAFF",
    "MAGE STAFF", "DEFENSE", "WIZARD STAFF", "VORPAL", "CATCLAW",
    "THOR HAMMER", "BANE SWORD", "KATANA", "EXCALIBUR", "MASAMUNE"
};

// Authentic NES ROM armor order (0x44..0x6B, verified against bank_0A.dat $B700)
static const char* lut_ArmorNames[40] = {
    "CLOTH", "WOODEN ARMOR", "CHAIN ARMOR", "IRON ARMOR", "STEEL ARMOR",
    "SILVER ARMOR", "FLAME ARMOR", "ICE ARMOR", "OPAL ARMOR", "DRAGON ARMOR",
    "COPPER BRACELET", "SILVER BRACELET", "GOLD BRACELET", "OPAL BRACELET", "WHITE SHIRT",
    "BLACK SHIRT", "WOODEN SHIELD", "IRON SHIELD", "SILVER SHIELD", "FLAME SHIELD",
    "ICE SHIELD", "OPAL SHIELD", "AEGIS SHIELD", "BUCKLER", "PROCAPE",
    "CAP", "WOODEN HELMET", "IRON HELMET", "SILVER HELMET", "OPAL HELMET",
    "HEAL HELMET", "RIBBON", "GLOVES", "COPPER GAUNTLET", "IRON GAUNTLET",
    "SILVER GAUNTLET", "ZEUS GAUNTLET", "POWER GAUNTLET", "OPAL GAUNTLET", "PRORING"
};

static const char* lut_SpellNames[64] = {
    "CURE", "HARM", "FOG",  "RUSE", "FIRE", "SLEP", "LOCK", "LIT",  // Tier 1
    "LAMP", "MUTE", "ALIT", "INVS", "ICE",  "DARK", "TMPR", "SLOW", // Tier 2
    "CUR2", "HRM2", "AFIR", "HEAL", "FIR2", "HOLD", "LIT2", "LOK2", // Tier 3
    "PURE", "FEAR", "AICE", "AMUT", "SLP2", "FAST", "CONF", "ICE2", // Tier 4
    "CUR3", "LIFE", "HRM3", "HEL2", "FIR3", "BANE", "WARP", "SLO2", // Tier 5
    "SOFT", "EXIT", "FOG2", "INV2", "LIT3", "RUB",  "QAKE", "STUN", // Tier 6
    "CUR4", "HRM4", "ARUB", "HEL3", "ICE3", "BRAK", "SABR", "BLND", // Tier 7
    "LIF2", "FADE", "WALL", "XFER", "NUKE", "STOP", "ZAP",  "XXXX"  // Tier 8
};

static const char* lut_ConsumableNames[7] = {
    "HEAL", "PURE", "SOFT", "TENT", "CABIN", "HOUSE", "BOTTLE"
};

static const char* lut_MonsterSkillNames[26] = {
    "FROST",     "HEAT",      "GLANCE",    "GAZE",      "FLASH",
    "SCORCH",    "CRACK",     "SQUIRT",    "SNORT",     "STARE",
    "BLAZE",     "CREMATION", "INFERNO",   "TOXIC",     "POISON",
    "DAZZLE",    "POWDER",    "THUNDER",   "INK",       "STINGER",
    "CYCLONE",   "TRANCE",    "POISON_GAS","SWIRL",     "TSUNAMI",
    "NUCLEAR"
};

static const char* lut_ClassNames[12] = {
    "FIGHTER", "THIEF", "Bl.BELT", "RedMAGE", "Wh.MAGE", "Bl.MAGE",
    "KNIGHT", "NINJA", "MASTER", "RedWIZ", "Wh.WIZ", "Bl.WIZ"
};

static const char* lut_StandardMapNames[64] = {
    "Conelia Town",         // 0
    "Pravoka Town",         // 1
    "Elfland Town",         // 2
    "Melmond Town",         // 3
    "Crescent Lake Town",   // 4
    "Gaia Town",            // 5
    "Onrac Town",           // 6
    "Lufenian Town",        // 7
    "Conelia Castle 1F",    // 8
    "Conelia Castle 2F",    // 9
    "Castle Elfland",       // 10
    "Western Keep",         // 11
    "Temple of Fiends 1F",  // 12
    "Earth Cave B1",        // 13
    "Gurgu Volcano 1F",     // 14
    "Ice Cave B1",          // 15
    "Cardia Islands",       // 16
    "Bahamut's Room",       // 17
    "Waterfall Cave",       // 18
    "Dwarven Cave",         // 19
    "Matoya's Cave",        // 20
    "Sarda's Cave",         // 21
    "Marsh Cave 1F",        // 22
    "Mirage Tower 1F",      // 23
    "Castle of Ordeals 1F", // 24
    "Sea Shrine 1F",        // 25
    "Titan's Tunnel",       // 26
    "Earth Cave B2",        // 27
    "Earth Cave B3",        // 28
    "Earth Cave B4",        // 29
    "Earth Cave B5",        // 30
    "Gurgu Volcano B2",     // 31
    "Gurgu Volcano B3",     // 32
    "Gurgu Volcano B4",     // 33
    "Gurgu Volcano B5",     // 34
    "Ice Cave B2",          // 35
    "Ice Cave B3",          // 36
    "Marsh Cave B2",        // 37
    "Marsh Cave B3",        // 38
    "Mirage Tower 2F",      // 39
    "Mirage Tower 3F",      // 40
    "Floating Castle 1F",   // 41
    "Floating Castle 2F",   // 42
    "Floating Castle 3F",   // 43
    "Floating Castle 4F",   // 44
    "Floating Castle 5F",   // 45
    "Castle of Ordeals 2F", // 46
    "Castle of Ordeals 3F", // 47
    "Sea Shrine 2F",        // 48
    "Sea Shrine 3F",        // 49
    "Sea Shrine 4F",        // 50
    "Sea Shrine 5F",        // 51
    "Temple of Fiends Past 1F", // 52
    "Temple of Fiends Past 2F", // 53
    "Temple of Fiends Past 3F", // 54
    "Temple of Fiends Past B1", // 55
    "Temple of Fiends Past B2", // 56
    "Temple of Fiends Past B3", // 57
    "Temple of Fiends Past B4", // 58
    "Chaos Chamber",        // 59
    "Caravan",              // 60
    "Conelia Treasury",     // 61
    "Special Map 2",        // 62
    "Special Map 3"         // 63
};

// Authentic NES Level-Up Experience Table (Levels 1 to 50)
static const uint32_t lut_LevelUpExp[50] = {
    0,       40,      196,     548,     1196,    2240,    3780,    5916,    8748,    12376,
    16899,   22418,   29033,   36843,   45949,   56450,   68446,   82038,   97325,   114407,
    133385,  154358,  177427,  202690,  230249,  260203,  292652,  327697,  365436,  405971,
    449400,  495825,  545344,  598059,  654068,  713473,  776372,  842867,  913056,  987041,
    1064920, 1146795, 1232764, 1322929, 1417388, 1516243, 1619592, 1727537, 1840176, 1957611
};

std::string get_weapon_name(uint8_t item_id) {
    if (item_id == 0xFF) return "--";
    return (item_id < 40) ? lut_WeaponNames[item_id] : ("WEAPON #" + std::to_string(item_id));
}

std::string get_armor_name(uint8_t item_id) {
    if (item_id == 0xFF) return "--";
    return (item_id < 40) ? lut_ArmorNames[item_id] : ("ARMOR #" + std::to_string(item_id));
}

std::string get_spell_name(uint8_t spell_id) {
    if (spell_id == 0xFF) return "--";
    return (spell_id < 64) ? lut_SpellNames[spell_id] : ("SPELL #" + std::to_string(spell_id));
}

std::string get_monster_skill_name(uint8_t raw_skill_id) {
    if (raw_skill_id == 0xFF) return "--";
    return (raw_skill_id < 26) ? lut_MonsterSkillNames[raw_skill_id] : ("SKILL #" + std::to_string(raw_skill_id));
}

std::string get_consumable_name(uint8_t item_id) {
    if (item_id == 0xFF) return "--";
    return (item_id < 7) ? lut_ConsumableNames[item_id] : ("ITEM #" + std::to_string(item_id));
}

const char* get_class_name(uint8_t class_id) {
    if (class_id < 12) return lut_ClassNames[class_id];
    return "UNKNOWN";
}

const char* get_class_name(ClassType class_type) {
    return get_class_name(static_cast<uint8_t>(class_type));
}

std::string get_standard_map_name(uint8_t map_id) {
    if (map_id < 64) return lut_StandardMapNames[map_id];
    return "Map #" + std::to_string(map_id);
}

static const char* lut_SpellDescriptions[64] = {
    // Tier 1
    "Heals 16-32 HP of one ally.",
    "Deals Holy dmg to all Undead.",
    "Raises caster Absorb by 8.",
    "Raises caster Evade by 80.",
    "Deals Fire dmg to one enemy.",
    "Puts all foes to sleep.",
    "Lowers enemy Evade by 20.",
    "Deals Lit dmg to one enemy.",
    // Tier 2
    "Cures Darkness from one ally.",
    "Silences all foes to stop spells.",
    "Halves Lit dmg for party.",
    "Raises ally Evade by 40.",
    "Deals Ice dmg to one enemy.",
    "Lowers enemy Hit% (Blind).",
    "Increases ally Attack by 14.",
    "Halves number of hits for foes.",
    // Tier 3
    "Heals 32-64 HP of one ally.",
    "Deals heavy Holy damage to Undead.",
    "Halves Fire dmg for party.",
    "Heals 12-24 HP for entire party.",
    "Deals Fire dmg to all foes.",
    "Paralyzes a single foe.",
    "Deals Lit dmg to all foes.",
    "Lowers Evade by 20 for all foes.",
    // Tier 4
    "Cures Poison from one ally.",
    "Terrifies foes to make them flee.",
    "Halves Ice dmg for party.",
    "Cures Silence from one ally.",
    "Puts single foe to sleep (acc).",
    "Doubles attack hits of one ally.",
    "Confuses foes to attack allies.",
    "Deals Ice dmg to all foes.",
    // Tier 5
    "Heals 64-128 HP to one ally.",
    "Revives fallen ally with 1 HP.",
    "Deals severe Holy damage to Undead.",
    "Heals 24-48 HP for entire party.",
    "Deals heavy Fire damage to all foes.",
    "Poison gas to instantly slay foes.",
    "Warps party up 1 floor in a dungeon.",
    "Reduces foe to 1 hit (high acc).",
    // Tier 6
    "Cures Stone to restore flesh.",
    "Escapes from dungeon to overworld.",
    "Raises party Absorb by 12.",
    "Raises party Evade by 40.",
    "Deals heavy Lit damage to all foes.",
    "Strikes foe with instant death.",
    "Earthquake to instantly slay foes.",
    "Paralyzes foe having under 300 HP.",
    // Tier 7
    "Fully heals HP and cures status.",
    "Supreme Holy damage to all Undead.",
    "Protects party from Death magic.",
    "Heals 48-96 HP for entire party.",
    "Deals heavy Ice damage to all foes.",
    "Petrifies one enemy into stone.",
    "Boosts caster Atk (+16) and Hit.",
    "Blinds any foe having under 300 HP.",
    // Tier 8
    "Revives fallen ally with max HP.",
    "Supreme Holy light damaging foes.",
    "Grants party immunity to elements.",
    "Removes all resistances from foe.",
    "Unleashes pure arcane blast on foes.",
    "Stops time to paralyze all foes.",
    "Banishes all foes into the void.",
    "Kills any foe having under 300 HP."
};

static const char* lut_SpellTargets[64] = {
    // Tier 1
    "ONE ALLY", "ALL FOES", "CASTER", "CASTER", "ONE FOE", "ALL FOES", "ONE FOE", "ONE FOE",
    // Tier 2
    "ONE ALLY", "ALL FOES", "ALL ALLIES", "ONE ALLY", "ONE FOE", "ALL FOES", "ONE ALLY", "ALL FOES",
    // Tier 3
    "ONE ALLY", "ALL FOES", "ALL ALLIES", "ALL ALLIES", "ALL FOES", "ONE FOE", "ALL FOES", "ALL FOES",
    // Tier 4
    "ONE ALLY", "ALL FOES", "ALL ALLIES", "ONE ALLY", "ONE FOE", "ONE ALLY", "ALL FOES", "ALL FOES",
    // Tier 5
    "ONE ALLY", "ONE ALLY", "ALL FOES", "ALL ALLIES", "ALL FOES", "ALL FOES", "FIELD", "ONE FOE",
    // Tier 6
    "ONE ALLY", "FIELD", "ALL ALLIES", "ALL ALLIES", "ALL FOES", "ONE FOE", "ALL FOES", "ONE FOE",
    // Tier 7
    "ONE ALLY", "ALL FOES", "ALL ALLIES", "ALL ALLIES", "ALL FOES", "ONE FOE", "CASTER", "ONE FOE",
    // Tier 8
    "ONE ALLY", "ALL FOES", "ONE ALLY", "ONE FOE", "ALL FOES", "ALL FOES", "ALL FOES", "ONE FOE"
};

std::string get_spell_description(uint8_t spell_id) {
    if (spell_id == 0xFF) return "Empty spell slot.";
    return (spell_id < 64) ? lut_SpellDescriptions[spell_id] : "Unknown spell.";
}

std::string get_spell_target_str(uint8_t spell_id) {
    if (spell_id == 0xFF) return "--";
    return (spell_id < 64) ? lut_SpellTargets[spell_id] : "--";
}

std::string get_spell_eligible_classes_str(uint8_t spell_id) {
    if (spell_id >= 64) return "--";

    bool wm = can_class_learn_spell(ClassType::WHITE_MAGE, spell_id);
    bool ww = can_class_learn_spell(ClassType::WHITE_WIZARD, spell_id);
    bool bm = can_class_learn_spell(ClassType::BLACK_MAGE, spell_id);
    bool bw = can_class_learn_spell(ClassType::BLACK_WIZARD, spell_id);
    bool rm = can_class_learn_spell(ClassType::RED_MAGE, spell_id);
    bool rw = can_class_learn_spell(ClassType::RED_WIZARD, spell_id);
    bool kn = can_class_learn_spell(ClassType::KNIGHT, spell_id);
    bool nj = can_class_learn_spell(ClassType::NINJA, spell_id);

    std::vector<std::string> classes;
    if (wm) classes.push_back("WM");
    else if (ww) classes.push_back("WW");

    if (bm) classes.push_back("BM");
    else if (bw) classes.push_back("BW");

    if (rm) classes.push_back("RM");
    else if (rw) classes.push_back("RW");

    if (kn) classes.push_back("KN");
    if (nj) classes.push_back("NJ");

    if (classes.empty()) return "NONE";
    if (classes.size() == 1) {
        return classes[0] + " ONLY";
    }

    std::string result;
    for (size_t i = 0; i < classes.size(); ++i) {
        if (i > 0) result += "  ";
        result += classes[i];
    }
    return result;
}

std::string get_spell_element_str(uint8_t spell_id) {
    if (spell_id == 0xFF) return "--";
    switch (spell_id) {
        case 4: case 20: case 36: return "Fire";
        case 7: case 22: case 44: return "Lightning";
        case 12: case 31: case 52: return "Ice";
        case 46: return "Earth";
        case 45: case 63: return "Death";
        case 37: case 53: return "Poison";
        case 61: case 62: return "Time";
        case 5: case 9: case 13: case 15: case 21: case 25: case 30: case 47: case 55: return "Status";
        case 1: case 17: case 33: case 49: return "Holy / Undead";
        default: return "None";
    }
}

uint32_t get_exp_for_level(uint8_t level) {
    if (level == 0) return 0;
    if (level > 50) return lut_LevelUpExp[49];
    return lut_LevelUpExp[level - 1];
}

uint32_t get_exp_needed_for_next_level(uint8_t current_level, uint32_t current_exp) {
    if (current_level >= 50) return 0;
    uint32_t next_exp = lut_LevelUpExp[current_level];
    return (next_exp > current_exp) ? (next_exp - current_exp) : 0;
}

// ---------------------------------------------------------------------------
// Caster class detection
// ---------------------------------------------------------------------------
bool is_caster_class(ClassType ct) {
    switch (ct) {
        case ClassType::WHITE_MAGE:
        case ClassType::BLACK_MAGE:
        case ClassType::RED_MAGE:
        case ClassType::WHITE_WIZARD:
        case ClassType::BLACK_WIZARD:
        case ClassType::RED_WIZARD:
        case ClassType::KNIGHT:   // White magic tiers 1-3
        case ClassType::NINJA:    // Black magic tiers 1-4
            return true;
        default:
            return false;
    }
}

// ---------------------------------------------------------------------------
// Consumable item descriptions (0=HEAL,1=PURE,2=SOFT,3=TENT,4=CABIN,5=HOUSE,6=MANA)
// ---------------------------------------------------------------------------
static const char* lut_ConsumableDescriptions[7] = {
    "Restores 30 HP to one ally.",
    "Cures Poison from one ally.",
    "Cures Stone status from one ally.",
    "Restores 30 HP to party. Save on overworld.",
    "Restores 60 HP to party. Save on overworld.",
    "Fully restores HP and MP. Save on overworld.",
    "Restores 1 spell charge to one tier."
};

std::string get_consumable_description(uint8_t item_id) {
    if (item_id < 7) return lut_ConsumableDescriptions[item_id];
    return "Unknown item.";
}

// ---------------------------------------------------------------------------
// Weapon type strings (derived from name patterns across lut_WeaponNames[40])
// ---------------------------------------------------------------------------
static const char* lut_WeaponTypes[40] = {
    "NUNCHUCK","KNIFE","STAFF","RAPIER","HAMMER",     // 0-4
    "SWORD","AXE","SCIMITAR","NUNCHUCK","KNIFE",      // 5-9
    "STAFF","SWORD","SWORD","AXE","SWORD",            // 10-14
    "KNIFE","SWORD","HAMMER","AXE","SWORD",           // 15-19
    "SWORD","SWORD","SWORD","SWORD","SWORD",          // 20-24
    "SWORD","SWORD","STAFF","AXE","STAFF",            // 25-29
    "STAFF","SWORD","STAFF","SWORD","CLAW",           // 30-34
    "HAMMER","SWORD","KATANA","SWORD","SWORD"         // 35-39
};

std::string get_weapon_type_str(uint8_t weapon_id) {
    if (weapon_id == 0xFF) return "--";
    if (weapon_id < 40) return lut_WeaponTypes[weapon_id];
    return "WEAPON";
}

// ---------------------------------------------------------------------------
// Armor type strings (authentic NES ROM 0x44..0x6B order)
// ---------------------------------------------------------------------------
static const char* lut_ArmorTypes[40] = {
    "ARMOR","ARMOR","ARMOR","ARMOR","ARMOR",          // 0-4  (cloth to steel)
    "ARMOR","ARMOR","ARMOR","ARMOR","ARMOR",          // 5-9  (silver to dragon)
    "BRACELET","BRACELET","BRACELET","BRACELET",      // 10-13
    "SHIRT","SHIRT",                                  // 14-15
    "SHIELD","SHIELD","SHIELD","SHIELD","SHIELD",     // 16-20
    "SHIELD","SHIELD","SHIELD","CAPE",                // 21-24
    "HELM","HELM","HELM","HELM","HELM",               // 25-29
    "HELM","RIBBON",                                  // 30-31
    "GLOVES","GAUNTLET","GAUNTLET","GAUNTLET",        // 32-35
    "GAUNTLET","GAUNTLET","GAUNTLET","RING"           // 36-39
};

std::string get_armor_type_str(uint8_t armor_id) {
    if (armor_id == 0xFF) return "--";
    if (armor_id < 40) return lut_ArmorTypes[armor_id];
    return "ARMOR";
}

// ---------------------------------------------------------------------------
// Weapon descriptions (brief, ≤2 wrap_text lines at 28 chars)
// ---------------------------------------------------------------------------
static const char* lut_WeaponDescriptions[40] = {
    "A light wooden nunchuck.",                       // 0 WOODEN NUNCHUCK
    "A short blade for quick hits.",                  // 1 SMALL KNIFE
    "A basic wooden fighting staff.",                 // 2 WOODEN STAFF
    "A swift fencing blade.",                         // 3 RAPIER
    "A blunt iron striking hammer.",                  // 4 IRON HAMMER
    "A short iron sword.",                            // 5 SHORT SWORD
    "A balanced throwing axe.",                       // 6 HAND AXE
    "A curved single-edged blade.",                   // 7 SCIMITAR
    "A weighted iron nunchuck.",                      // 8 IRON NUNCHUCK
    "A long iron fighting knife.",                    // 9 LARGE KNIFE
    "A reinforced iron staff.",                       // 10 IRON STAFF
    "A light curved sabre blade.",                    // 11 SABRE
    "A well-balanced long sword.",                    // 12 LONG SWORD
    "An enormous two-handed axe.",                    // 13 GREAT AXE
    "A broad curving falchion.",                      // 14 FALCHION
    "A sharp silver-tipped knife.",                   // 15 SILVER KNIFE
    "A sword of purified silver.",                    // 16 SILVER SWORD
    "A silver-headed war hammer.",                    // 17 SILVER HAMMER
    "A silver-bladed battle axe.",                    // 18 SILVER AXE
    "A blade imbued with fire.",                      // 19 FLAME SWORD
    "A blade sheathed in ice.",                       // 20 ICE SWORD
    "Effective against dragons.",                     // 21 DRAGON SWORD
    "Effective against giants.",                      // 22 GIANT SWORD
    "Effective against undead.",                      // 23 SUN SWORD
    "Effective against sea foes.",                    // 24 CORAL SWORD
    "Effective against beasts.",                      // 25 WERE SWORD
    "Effective against magic foes.",                  // 26 RUNE SWORD
    "A heavy enchanted staff.",                       // 27 POWER STAFF
    "Blessed axe that casts HRM2.",                   // 28 LIGHT AXE
    "A staff that casts HEAL.",                       // 29 HEAL STAFF
    "A staff that casts FIR2.",                       // 30 MAGE STAFF
    "A blade that casts RUSE.",                       // 31 DEFENSE
    "A staff that casts CONF.",                       // 32 WIZARD STAFF
    "A razor-sharp vorpal blade.",                    // 33 VORPAL
    "Sharp claws for high speed.",                    // 34 CATCLAW
    "Thunder hammer, casts LIT2.",                    // 35 THOR HAMMER
    "Cursed blade that casts BANE.",                  // 36 BANE SWORD
    "A finely forged curved blade.",                  // 37 KATANA
    "The legendary holy sword.",                      // 38 EXCALIBUR
    "The supreme legendary blade."                    // 39 MASAMUNE
};

std::string get_weapon_description(uint8_t weapon_id) {
    if (weapon_id == 0xFF) return "Empty weapon slot.";
    if (weapon_id < 40) return lut_WeaponDescriptions[weapon_id];
    return "Unknown weapon.";
}

// ---------------------------------------------------------------------------
// Armor descriptions
// ---------------------------------------------------------------------------
static const char* lut_ArmorDescriptions[40] = {
    "Basic cloth, little protection.",                // 0 CLOTH
    "Light wooden body armor.",                       // 1 WOODEN ARMOR
    "Interlocked iron chain mail.",                   // 2 CHAIN ARMOR
    "Solid iron plate armor.",                        // 3 IRON ARMOR
    "Heavy forged steel plate.",                      // 4 STEEL ARMOR
    "Lightweight silver-alloy armor.",                // 5 SILVER ARMOR
    "Reduces fire damage taken.",                     // 6 FLAME ARMOR
    "Reduces ice damage taken.",                      // 7 ICE ARMOR
    "Precious opal-inlaid armor.",                    // 8 OPAL ARMOR
    "Scales from a great dragon.",                    // 9 DRAGON ARMOR
    "Light copper wrist bracelet.",                   // 10 COPPER BRACELET
    "Polished silver bracelet.",                      // 11 SILVER BRACELET
    "Sturdy golden wrist bracelet.",                  // 12 GOLD BRACELET
    "Precious opal wrist bracelet.",                  // 13 OPAL BRACELET
    "White robe that casts INV2.",                    // 14 WHITE SHIRT
    "Black robe that casts ICE2.",                    // 15 BLACK SHIRT
    "A basic round wooden shield.",                   // 16 WOODEN SHIELD
    "A sturdy iron round shield.",                    // 17 IRON SHIELD
    "A polished silver shield.",                      // 18 SILVER SHIELD
    "Reduces fire damage taken.",                     // 19 FLAME SHIELD
    "Reduces ice damage taken.",                      // 20 ICE SHIELD
    "Precious opal-inlaid shield.",                   // 21 OPAL SHIELD
    "Shield that resists ailments.",                  // 22 AEGIS SHIELD
    "A light leather buckler.",                       // 23 BUCKLER
    "A protective traveler's cape.",                  // 24 PROCAPE
    "A simple padded cap.",                           // 25 CAP
    "A carved wooden helmet.",                        // 26 WOODEN HELMET
    "A standard iron helmet.",                        // 27 IRON HELMET
    "A gleaming silver helmet.",                      // 28 SILVER HELMET
    "Precious opal-inlaid helmet.",                   // 29 OPAL HELMET
    "A helmet that casts HEAL.",                      // 30 HEAL HELMET
    "Protects from all ailments.",                    // 31 RIBBON
    "Light protective leather gloves.",               // 32 GLOVES
    "Basic copper hand guard.",                       // 33 COPPER GAUNTLET
    "Solid iron gauntlets.",                          // 34 IRON GAUNTLET
    "Silver alloy gauntlets.",                        // 35 SILVER GAUNTLET
    "Gauntlets that cast LIT2.",                      // 36 ZEUS GAUNTLET
    "Gauntlets that cast SABR.",                      // 37 POWER GAUNTLET
    "Precious opal-inlaid gauntlets.",                // 38 OPAL GAUNTLET
    "Ring that blocks instant KO."                    // 39 PRORING
};

std::string get_armor_description(uint8_t armor_id) {
    if (armor_id == 0xFF) return "Empty armor slot.";
    if (armor_id < 40) return lut_ArmorDescriptions[armor_id];
    return "Unknown armor.";
}

// Authentic NES ROM weapon spell_cast table (0C_8000_weapondata.bin byte +3 minus 1)
uint8_t get_weapon_cast_spell(uint8_t w) {
    if (w == 28) return 17; // LIGHT AXE -> HRM2
    if (w == 29) return 19; // HEAL STAFF -> HEAL
    if (w == 30) return 20; // MAGE STAFF -> FIR2
    if (w == 31) return 3;  // DEFENSE -> RUSE
    if (w == 32) return 30; // WIZARD STAFF -> CONF
    if (w == 35) return 22; // THOR HAMMER -> LIT2
    if (w == 36) return 37; // BANE SWORD -> BANE
    return 0xFF;
}

// Authentic NES ROM armor spell_cast table (0C_8140_armordata.bin byte +3 minus 1)
uint8_t get_armor_cast_spell(uint8_t a) {
    if (a == 14) return 43; // WHITE SHIRT -> INV2
    if (a == 15) return 31; // BLACK SHIRT -> ICE2
    if (a == 30) return 19; // HEAL HELMET -> HEAL
    if (a == 36) return 22; // ZEUS GAUNTLET -> LIT2
    if (a == 37) return 54; // POWER GAUNTLET -> SABR
    return 0xFF;
}

uint32_t get_spell_tier_price(uint8_t tier) {
    static const uint32_t lut_SpellTierPrices[8] = {
        100, 400, 1500, 4000, 8000, 20000, 45000, 60000
    };
    return (tier < 8) ? lut_SpellTierPrices[tier] : 100u;
}

uint8_t* consumable_slot_ptr(Consumables& c, uint8_t item_id) {
    switch (item_id) {
        case 0: return &c.heal_potions;
        case 1: return &c.pure_potions;
        case 2: return &c.soft_potions;
        case 3: return &c.tents;
        case 4: return &c.cabins;
        case 5: return &c.houses;
        case 6: return &c.mana_crystals;
        default: return nullptr;
    }
}

const uint8_t* consumable_slot_ptr(const Consumables& c, uint8_t item_id) {
    switch (item_id) {
        case 0: return &c.heal_potions;
        case 1: return &c.pure_potions;
        case 2: return &c.soft_potions;
        case 3: return &c.tents;
        case 4: return &c.cabins;
        case 5: return &c.houses;
        case 6: return &c.mana_crystals;
        default: return nullptr;
    }
}

} // namespace ff1::data_utils
