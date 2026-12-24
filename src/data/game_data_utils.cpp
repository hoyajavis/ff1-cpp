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

static const char* lut_WeaponNames[40] = {
    "NUNCHUCK", "SMALL KNIFE", "WOODEN STAFF", "RAPIER", "IRON HAMMER",
    "SHORT SWORD", "HAND AXE", "SCIMITAR", "IRON STAFF", "LARGE DAGGER",
    "IRON SWORD", "IRON NUNCHUCK", "BROADSWORD", "BATTLE AXE", "LONG SWORD",
    "GREAT AXE", "FALCHION", "SILVER KNIFE", "SILVER SWORD", "SILVER HAMMER",
    "SILVER AXE", "FLAME SWORD", "ICE SWORD", "DRAGON SWORD", "GIANT SWORD",
    "SUN SWORD", "CORAL SWORD", "WERE SWORD", "RUNE SWORD", "POWER STAFF",
    "WIZARD STAFF", "LIGHT AXE", "HEAL STAFF", "MAGE STAFF", "DEFENSE",
    "VORPAL", "CATCLAW", "THOR HAMMER", "BANE SWORD", "EXCALIBUR"
};

static const char* lut_ArmorNames[40] = {
    "CLOTH", "WOODEN ARMOR", "CHAIN ARMOR", "IRON ARMOR", "STEEL ARMOR",
    "SILVER ARMOR", "FLAME ARMOR", "ICE ARMOR", "OPAL ARMOR", "DRAGON ARMOR",
    "COPPER GAUNTLET", "IRON GAUNTLET", "SILVER GAUNTLET", "ZEUS GAUNTLET", "POWER GAUNTLET",
    "OPAL GAUNTLET", "HEAL GAUNTLET", "WOODEN SHIELD", "IRON SHIELD", "SILVER SHIELD",
    "FLAME SHIELD", "ICE SHIELD", "OPAL SHIELD", "AEGIS SHIELD", "BUCKLER",
    "PROCAPE", "CAP", "WOODEN HELMET", "IRON HELMET", "SILVER HELMET",
    "OPAL HELMET", "RIBBON", "HEAL HELMET", "PRORING", "WHITE SHIRT",
    "BLACK SHIRT", "GOLDEN ARMOR", "MYSTIC SHIELD", "AEGIS CAPE", "HERO GAUNTLET"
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
    "SWORD","AXE","SCIMITAR","STAFF","DAGGER",        // 5-9
    "SWORD","NUNCHUCK","SWORD","AXE","SWORD",         // 10-14
    "AXE","SWORD","KNIFE","SWORD","HAMMER",           // 15-19
    "AXE","SWORD","SWORD","SWORD","SWORD",            // 20-24
    "SWORD","SWORD","SWORD","SWORD","STAFF",          // 25-29
    "STAFF","AXE","STAFF","STAFF","SWORD",            // 30-34
    "SWORD","CLAW","HAMMER","SWORD","SWORD"           // 35-39
};

std::string get_weapon_type_str(uint8_t weapon_id) {
    if (weapon_id == 0xFF) return "--";
    if (weapon_id < 40) return lut_WeaponTypes[weapon_id];
    return "WEAPON";
}

// ---------------------------------------------------------------------------
// Armor type strings (Body, Shield, Helm, Gauntlet, Robe)
// ---------------------------------------------------------------------------
static const char* lut_ArmorTypes[40] = {
    "ARMOR","ARMOR","ARMOR","ARMOR","ARMOR",          // 0-4  (cloth to steel)
    "ARMOR","ARMOR","ARMOR","ARMOR","ARMOR",          // 5-9  (silver to dragon)
    "GAUNTLET","GAUNTLET","GAUNTLET","GAUNTLET","GAUNTLET", // 10-14
    "GAUNTLET","GAUNTLET","SHIELD","SHIELD","SHIELD", // 15-19
    "SHIELD","SHIELD","SHIELD","SHIELD","SHIELD",     // 20-24
    "ROBE","HELM","HELM","HELM","HELM",               // 25-29
    "HELM","HELM","HELM","RING","SHIRT",              // 30-34
    "SHIRT","ARMOR","SHIELD","ROBE","GAUNTLET"        // 35-39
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
    "A light combat staff.",                          // 0 NUNCHUCK
    "A short blade for quick strikes.",               // 1 SMALL KNIFE
    "A basic wooden fighting staff.",                 // 2 WOODEN STAFF
    "A swift fencing blade.",                         // 3 RAPIER
    "A blunt iron striking hammer.",                  // 4 IRON HAMMER
    "A short iron sword.",                            // 5 SHORT SWORD
    "A balanced throwing axe.",                       // 6 HAND AXE
    "A curved single-edged blade.",                   // 7 SCIMITAR
    "A reinforced iron staff.",                       // 8 IRON STAFF
    "A long iron fighting dagger.",                   // 9 LARGE DAGGER
    "A solid iron longsword.",                        // 10 IRON SWORD
    "A weighted iron nunchuck.",                      // 11 IRON NUNCHUCK
    "A heavy double-edged sword.",                    // 12 BROADSWORD
    "A large heavy battle axe.",                      // 13 BATTLE AXE
    "A well-balanced long sword.",                    // 14 LONG SWORD
    "An enormous two-handed axe.",                    // 15 GREAT AXE
    "A light curved sabre blade.",                    // 16 FALCHION
    "A sharp silver-tipped knife.",                   // 17 SILVER KNIFE
    "A sword of purified silver.",                    // 18 SILVER SWORD
    "A silver-headed war hammer.",                    // 19 SILVER HAMMER
    "A silver-bladed battle axe.",                    // 20 SILVER AXE
    "A blade imbued with fire.",                      // 21 FLAME SWORD
    "A blade sheathed in ice.",                       // 22 ICE SWORD
    "Effective against dragons.",                     // 23 DRAGON SWORD
    "Effective against giants.",                      // 24 GIANT SWORD
    "A blade blessed by light.",                      // 25 SUN SWORD
    "Effective against water foes.",                  // 26 CORAL SWORD
    "Effective against werecreatures.",               // 27 WERE SWORD
    "A blade that casts Slow.",                       // 28 RUNE SWORD
    "A staff that boosts magic power.",               // 29 POWER STAFF
    "A staff favored by wizards.",                    // 30 WIZARD STAFF
    "An axe blessed with holy light.",                // 31 LIGHT AXE
    "A staff that casts Cure.",                       // 32 HEAL STAFF
    "A staff that casts Fire.",                       // 33 MAGE STAFF
    "A blade that casts Safe.",                       // 34 DEFENSE
    "A blade that instantly kills.",                  // 35 VORPAL
    "Sharp claws of a master thief.",                 // 36 CATCLAW
    "Thor's legendary thunder hammer.",               // 37 THOR HAMMER
    "A cursed blade that casts Bane.",                // 38 BANE SWORD
    "The legendary holy sword."                       // 39 EXCALIBUR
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
    "Basic copper hand guard.",                       // 10 COPPER GAUNTLET
    "Solid iron gauntlets.",                          // 11 IRON GAUNTLET
    "Silver alloy gauntlets.",                        // 12 SILVER GAUNTLET
    "Casts Lit2 in battle.",                          // 13 ZEUS GAUNTLET
    "Raises strength by 4.",                          // 14 POWER GAUNTLET
    "Precious opal-inlaid gauntlets.",                // 15 OPAL GAUNTLET
    "Casts Cure in battle.",                          // 16 HEAL GAUNTLET
    "A basic round wooden shield.",                   // 17 WOODEN SHIELD
    "A sturdy iron round shield.",                    // 18 IRON SHIELD
    "A polished silver shield.",                      // 19 SILVER SHIELD
    "Reduces fire damage taken.",                     // 20 FLAME SHIELD
    "Reduces ice damage taken.",                      // 21 ICE SHIELD
    "Precious opal-inlaid shield.",                   // 22 OPAL SHIELD
    "Casts Fast on the bearer.",                      // 23 AEGIS SHIELD
    "A light leather buckler.",                       // 24 BUCKLER
    "A protective traveler's cape.",                  // 25 PROCAPE
    "A simple padded cap.",                           // 26 CAP
    "A carved wooden helmet.",                        // 27 WOODEN HELMET
    "A standard iron helmet.",                        // 28 IRON HELMET
    "A gleaming silver helmet.",                      // 29 SILVER HELMET
    "Precious opal-inlaid helmet.",                   // 30 OPAL HELMET
    "Protects from all ailments.",                    // 31 RIBBON
    "Casts Cure when worn.",                          // 32 HEAL HELMET
    "Raises agility for the wearer.",                 // 33 PRORING
    "A blessed white mage's robe.",                   // 34 WHITE SHIRT
    "A cursed black mage's robe.",                    // 35 BLACK SHIRT
    "Legendary gold-threaded armor.",                 // 36 GOLDEN ARMOR
    "A shield of pure mystic energy.",                // 37 MYSTIC SHIELD
    "A cape woven from aegis thread.",                // 38 AEGIS CAPE
    "Gauntlets worn by true heroes."                  // 39 HERO GAUNTLET
};

std::string get_armor_description(uint8_t armor_id) {
    if (armor_id == 0xFF) return "Empty armor slot.";
    if (armor_id < 40) return lut_ArmorDescriptions[armor_id];
    return "Unknown armor.";
}

uint8_t get_weapon_cast_spell(uint8_t w) {
    if (w == 25) return 1;  // SUN SWORD -> HARM
    if (w == 30) return 30; // WIZARD STAFF -> CONF
    if (w == 31) return 17; // LIGHT AXE -> HRM2
    if (w == 32) return 19; // HEAL STAFF -> HEAL
    if (w == 33) return 20; // MAGE STAFF -> FIR2
    if (w == 34) return 3;  // DEFENSE -> RUSE
    if (w == 37) return 22; // THOR HAMMER -> LIT2
    if (w == 38) return 37; // BANE SWORD -> BANE
    return 0xFF;
}

uint8_t get_armor_cast_spell(uint8_t a) {
    if (a == 13) return 22; // ZEUS GAUNTLET -> LIT2
    if (a == 14) return 54; // POWER GAUNTLET -> SABR
    if (a == 16) return 19; // HEAL GAUNTLET -> HEAL
    if (a == 32) return 19; // HEAL HELMET -> HEAL
    if (a == 34) return 43; // WHITE SHIRT -> INV2
    if (a == 35) return 31; // BLACK SHIRT -> ICE2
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
