# Final Fantasy I — Spell System Technical Roadmap & Specification

---

## 1. Executive Summary & Architectural Overview

This document serves as the comprehensive engineering roadmap and complete reference specification for the **Magic & Spell Pipeline** in the Final Fantasy I C++ port.

The spell pipeline spans several interconnected subsystems:
1. **Magic Data & Properties** (`0C_9080_magicdata.bin`): 64 spells (32 White Magic, 32 Black Magic across 8 tiers).
2. **Shop & Learning Subsystem** (`MenuEngine::handle_shop_input`): Purchasing, spell slot allocation (max 3 spells per tier), class permissions, and spell forgetting.
3. **Field Magic System** (`CampingSystem::cast_field_spell`): Out-of-combat HP recovery, status restoration, and dungeon navigation.
4. **Active Combat Magic Engine** (`BattleEngine::execute_magic`): Initiative, MP deduction, elemental affinity, magic defense saves, single vs multi-target routing, and visual/audio playback.
5. **Combat-Usable Equipment Spell Casting** (`BattleEngine::execute_item_use`): Weapons and armors that evoke infinite-use magic charges when selected from the battle `ITEM` command.
6. **Dungeon Teleport Mechanics**: `EXIT` and `WARP` dungeon navigation routines.

---

## 2. Complete 64-Spell Encyclopedia & Reference

### Tier 1 Magic (Cost: 100 GP | Available: Conelia)

| ID | Name | School | Target | Type / Effect | Shop | Class Permissions | In-Game Description | Status |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **0** | **CURE** | White | Single Hero | Heal (16–32 HP) | Conelia | Kn, RM/RW, WM/WW | Restores a small amount of HP to one ally. | **Complete** |
| **1** | **HARM** | White | All Enemies | Undead Dmg (20–40) | Conelia | WM/WW | Smites all Undead foes with holy energy. | **Complete** |
| **2** | **FOG** | White | Caster | Absorb +8 | Conelia | Kn, RM/RW, WM/WW | Hardens skin to increase Absorb by 8. | **Complete** |
| **3** | **RUSE** | White | Caster | Evade +80 | Conelia | Kn, WW | Creates illusory decoys to sharply boost Evade (+80). | **Complete** |
| **4** | **FIRE** | Black | Single Enemy | Fire Dmg (10–20) | Conelia | Ni, RM/RW, BM/BW | Scorches a single foe with a burst of flame. | **Complete** |
| **5** | **SLEP** | Black | All Enemies | Sleep (Status) | Conelia | Ni, RM/RW, BM/BW | Induces magical slumber upon all enemies. | *Needs Status Hook* |
| **6** | **LOCK** | Black | Single Enemy | Evade -20 | Conelia | Ni, RM/RW, BM/BW | Lowers enemy evasion by 20 to make attacks connect. | **Complete (Bugfixable)** |
| **7** | **LIT** | Black | Single Enemy | Bolt Dmg (10–20) | Conelia | Ni, RM/RW, BM/BW | Strikes a single foe with a crack of lightning. | **Complete** |

---

### Tier 2 Magic (Cost: 400 GP | Available: Pravoka)

| ID | Name | School | Target | Type / Effect | Shop | Class Permissions | In-Game Description | Status |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **8** | **LAMP** | White | Single Hero | Cure Darkness | Pravoka | Kn, RM/RW, WM/WW | Removes Darkness (Blindness) from one ally. | *Field Complete, Combat Needs Hook* |
| **9** | **MUTE** | White | All Enemies | Silence (Status) | Pravoka | Kn, RM/RW, WM/WW | Prevents all enemies from casting spells. | *Needs Status Hook* |
| **10** | **ALIT** | White | All Party | Resist Lightning | Pravoka | Kn, RM/RW, WM/WW | Envelops party in aura that halves Lightning damage. | *Needs Element Hook* |
| **11** | **INVS** | White | Single Hero | Evade +40 | Pravoka | Kn, RM/RW, WM/WW | Cloaks one ally to increase Evade by 40. | **Complete** |
| **12** | **ICE** | Black | Single Enemy | Ice Dmg (20–40) | Pravoka | Ni, RM/RW, BM/BW | Blasts a single enemy with chilling frost. | **Complete** |
| **13** | **DARK** | Black | All Enemies | Darkness (Status) | Pravoka | Ni, RM/RW, BM/BW | Blinds all enemies in magical shroud (Hit Rate -40). | *Needs Status Hook* |
| **14** | **TMPR** | Black | Single Hero | Damage +14 | Pravoka | Ni, RM/RW, BM/BW | Tempers weapon steel to increase Attack Power (+14). | **Complete (Bugfixable)** |
| **15** | **SLOW** | Black | All Enemies | Attack Hits / 2 | Pravoka | Ni, RM/RW, BM/BW | Halves the number of attack strikes of all foes. | *Needs Status Hook* |

---

### Tier 3 Magic (Cost: 1,500 GP | Available: Elfland)

| ID | Name | School | Target | Type / Effect | Shop | Class Permissions | In-Game Description | Status |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **16** | **CUR2** | White | Single Hero | Heal (32–64 HP) | Elfland | Kn, RM/RW, WM/WW | Restores a moderate amount of HP to one ally. | **Complete** |
| **17** | **HRM2** | White | All Enemies | Undead Dmg (40–80) | Elfland | WM/WW | Strikes all Undead foes with radiant holy fire. | *Needs Multi-Target Combat* |
| **18** | **AFIR** | White | All Party | Resist Fire | Elfland | Kn, RM/RW, WM/WW | Envelops party in aura that halves Fire damage. | *Needs Element Hook* |
| **19** | **HEAL** | White | All Party | Heal (12–24 HP) | Elfland | WM/WW | Restores a small amount of HP to the entire party. | **Complete** |
| **20** | **FIR2** | Black | All Enemies | Fire Dmg (30–60) | Elfland | Ni, RM/RW, BM/BW | Engulfs all enemies in a raging wall of flames. | *Needs Multi-Target Combat* |
| **21** | **HOLD** | Black | Single Enemy | Paralysis (Status) | Elfland | Ni, RM/RW, BM/BW | Freezes a single enemy in place with paralysis. | *Needs Status Hook* |
| **22** | **LIT2** | Black | All Enemies | Bolt Dmg (30–60) | Elfland | Ni, RM/RW, BM/BW | Discharges lightning bolts across all enemies. | *Needs Multi-Target Combat* |
| **23** | **LOK2** | Black | All Enemies | Evade -20 | Elfland | Ni, RM/RW, BM/BW | Lowers evasion of all enemies by 20. | **Complete (Bugfixable)** |

---

### Tier 4 Magic (Cost: 4,000 GP | Available: Elfland)

| ID | Name | School | Target | Type / Effect | Shop | Class Permissions | In-Game Description | Status |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **24** | **PURE** | White | Single Hero | Cure Poison | Elfland | RM/RW, WM/WW | Purges deadly toxins and cures Poison from one ally. | *Field Complete, Combat Needs Hook* |
| **25** | **FEAR** | White | All Enemies | Lower Morale | Elfland | WM/WW | Terrifies enemies, drastically increasing flee chance. | *Needs Morale Spell Hook* |
| **26** | **AICE** | White | All Party | Resist Ice | Elfland | RM/RW, WM/WW | Envelops party in aura that halves Ice damage. | *Needs Element Hook* |
| **27** | **AMUT** | White | Single Hero | Cure Silence | Elfland | RM/RW, WM/WW | Restores voice to an ally silenced by Mute. | *Needs Combat Hook* |
| **28** | **SLP2** | Black | Single Enemy | Sleep (Accurate) | Elfland | Ni, RM/RW, BM/BW | High-accuracy spell putting a single foe to sleep. | *Needs Status Hook* |
| **29** | **FAST** | Black | Single Hero | Hits x 2 | Elfland | Ni, RM/RW, BM/BW | Haste spell doubling an ally's number of attacks. | **Complete** |
| **30** | **CONF** | Black | All Enemies | Confusion | Elfland | Ni, BM/BW | Confuses enemies, causing them to attack each other. | *Needs Confusion AI* |
| **31** | **ICE2** | Black | All Enemies | Ice Dmg (40–80) | Elfland | Ni, RM/RW, BM/BW | Summons a blizzard of icicles over all enemies. | *Needs Multi-Target Combat* |

---

### Tier 5 Magic (Cost: 8,000 GP | Available: Melmond & Crescent Lake)

| ID | Name | School | Target | Type / Effect | Shop | Class Permissions | In-Game Description | Status |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **32** | **CUR3** | White | Single Hero | Heal (64–128 HP) | Melmond | RM/RW, WM/WW | Restores a large amount of HP to one ally. | **Complete** |
| **33** | **LIFE** | White | Single Hero | Revive (1 HP) | Melmond | RW, WM/WW | Revives a fallen ally with 1 HP. | **Field Complete** |
| **34** | **HRM3** | White | All Enemies | Undead Dmg (60–120) | Melmond | WM/WW | Unleashes holy judgment on all Undead foes. | *Needs Multi-Target Combat* |
| **35** | **HEL2** | White | All Party | Heal (24–48 HP) | Melmond | WM/WW | Restores a moderate amount of HP to entire party. | **Complete** |
| **36** | **FIR3** | Black | All Enemies | Fire Dmg (50–100) | Crescent Lake | RW, BM/BW | Incinerates all enemies with a massive firestorm. | *Needs Multi-Target Combat* |
| **37** | **BANE** | Black | All Enemies | Poison/Death | Crescent Lake | RW, BM/BW | Releases poisonous vapor to instantly slay enemies. | *Needs Death Check Hook* |
| **38** | **WARP** | Black | Party (Field) | Dungeon Warp Up | Crescent Lake | RW, BW | Warps the party up 1 floor in a dungeon. | *Needs Dungeon Hook* |
| **39** | **SLO2** | Black | Single Enemy | Slow (Accurate) | Crescent Lake | RW, BM/BW | High-accuracy spell reducing a foe's attacks to 1. | *Needs Status Hook* |

---

### Tier 6 Magic (Cost: 20,000 GP | Available: Crescent Lake)

| ID | Name | School | Target | Type / Effect | Shop | Class Permissions | In-Game Description | Status |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **40** | **SOFT** | White | Single Hero | Cure Stone | Crescent Lake | WW | Cures petrification (Stone) and restores flesh. | **Field Complete** |
| **41** | **EXIT** | White | Party (Field) | Dungeon Escape | Crescent Lake | RW, WW | Warps the party instantly out of any dungeon. | *Needs Dungeon Hook* |
| **42** | **FOG2** | White | All Party | Absorb +12 | Crescent Lake | RW, WM/WW | Hardens party's skin to increase Absorb by 12. | **Complete** |
| **43** | **INV2** | White | All Party | Evade +40 | Crescent Lake | RW, WM/WW | Shrouds the whole party to boost Evade by 40. | **Complete** |
| **44** | **LIT3** | Black | All Enemies | Bolt Dmg (60–120) | Crescent Lake | RW, BM/BW | Calls down a tempest of lightning on all enemies. | *Needs Multi-Target Combat* |
| **45** | **RUB** | Black | Single Enemy | Instant Death | Crescent Lake | BM/BW | Destroys an enemy's life force with instant death. | *Needs Death Check Hook* |
| **46** | **QAKE** | Black | All Enemies | Earth Death | Crescent Lake | BM/BW | Rips the ground open beneath all enemies to slay them. | *Needs Death Check Hook* |
| **47** | **STUN** | Black | Single Enemy | Paralysis (<=300 HP) | Crescent Lake | BM/BW | Automatically paralyzes any enemy with 300 HP or less. | *Needs HP Check Hook* |

---

### Tier 7 Magic (Cost: 45,000 GP | Available: Onrac)

| ID | Name | School | Target | Type / Effect | Shop | Class Permissions | In-Game Description | Status |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **48** | **CUR4** | White | Single Hero | Full HP + Cure | Onrac | WW | Fully restores HP and cures all status except Stone/Death. | **Complete** |
| **49** | **HRM4** | White | All Enemies | Undead Dmg (160–320)| Onrac | WW | Eradicates all Undead monsters with supreme light. | *Needs Multi-Target Combat* |
| **50** | **ARUB** | White | All Party | Resist Death | Onrac | RW, WW | Shields the party against instant death magic. | *Needs Element Hook* |
| **51** | **HEL3** | White | All Party | Heal (48–96 HP) | Onrac | WW | Restores a large amount of HP to the entire party. | **Complete** |
| **52** | **ICE3** | Black | All Enemies | Ice Dmg (70–140) | Onrac | RW, BM/BW | Summons absolute zero glacier frost on all enemies. | *Needs Multi-Target Combat* |
| **53** | **BRAK** | Black | Single Enemy | Petrification | Onrac | BW | Turns a single enemy permanently into solid stone. | *Needs Stone Check Hook* |
| **54** | **SABR** | Black | Caster | Dmg +16, Hit +40 | Onrac | BW | Enhances caster weapon with +16 Atk and +40 Hit%. | **Complete (Bugfixable)** |
| **55** | **BLND** | Black | Single Enemy | Blind (<=300 HP) | Onrac | BM/BW | Inflicts blindness on any enemy with 300 HP or less. | *Needs HP Check Hook* |

---

### Tier 8 Magic (Cost: 60,000 GP | Available: Gaia)

| ID | Name | School | Target | Type / Effect | Shop | Class Permissions | In-Game Description | Status |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **56** | **LIF2** | White | Single Hero | Revive (Full HP)| Gaia | WW | Resurrects a fallen ally with 100% max HP. | **Field Complete** |
| **57** | **FADE** | White | All Enemies | Holy Dmg (80–160) | Gaia | WW | Unleashes holy wrath damaging all enemies regardless of type. | *Needs Multi-Target Combat* |
| **58** | **WALL** | White | Single Hero | All Elements Resist| Gaia | WW | Grants immunity to all elemental attack categories. | *Needs Element Hook* |
| **59** | **XFER** | White | Single Enemy | Remove Resist | Gaia | WW | Strips all elemental and status resistances from a foe. | *Needs Resist Strip Hook* |
| **60** | **NUKE** | Black | All Enemies | Non-Elem (100–200)| Gaia | BW | Detonates pure arcane destruction across all enemies. | *Needs Multi-Target Combat* |
| **61** | **STOP** | Black | All Enemies | Time Stop (Freeze) | Gaia | BW | Freezes time to paralyze all enemy targets. | *Needs Status Hook* |
| **62** | **ZAP** | Black | All Enemies | Dimensional Rift | Gaia | BW | Banish all enemies into another dimension (Exile). | *Needs Death Check Hook* |
| **63** | **XXXX** | Black | Single Enemy | Annihilate (<=300HP)| Gaia | BW | Smites any enemy with 300 HP or less with instant death. | *Needs HP Check Hook* |

---

## 3. Combat-Usable Equipment (Item Spell Casting)

In Final Fantasy I, selecting **ITEM** in combat allows choosing equipped or unequipped magic weapons/armors to trigger free, infinite spell casts without consuming spell slots or charges:

| Equipment Name | Item Slot | Cast Spell ID | Spell Name | Target | Visual Effect |
| :--- | :--- | :---: | :--- | :--- | :--- |
| **HEAL STAFF** | Weapon (32) | 19 | `HEAL` | All Party | Green wave, heals 12–24 HP |
| **MAGE STAFF** | Weapon (33) | 20 | `FIR2` | All Enemies | Fire burst, deals 30–60 Fire dmg |
| **DEFENSE** | Weapon (34) | 3 | `RUSE` | Caster | Mirror clone aura, +80 Evade |
| **WIZARD STAFF** | Weapon (30) | 30 | `CONF` | All Enemies | Star swirl, causes confusion |
| **LIGHT AXE** | Weapon (31) | 17 | `HRM2` | All Enemies | Holy flash, 40–80 dmg to Undead |
| **THOR HAMMER** | Weapon (37) | 22 | `LIT2` | All Enemies | Lightning bolts, 30–60 Bolt dmg |
| **BANE SWORD** | Weapon (38) | 37 | `BANE` | All Enemies | Poison cloud, chance of instant death |
| **ZEUS GAUNTLET** | Armor (13) | 22 | `LIT2` | All Enemies | Lightning bolts, 30–60 Bolt dmg |
| **POWER GAUNTLET** | Armor (14) | 54 | `SABR` | Caster | Flaming aura, +16 Atk, +40 Hit% |
| **HEAL GAUNTLET** | Armor (16) | 19 | `HEAL` | All Party | Green wave, heals 12–24 HP |
| **HEAL HELMET** | Armor (31) | 19 | `HEAL` | All Party | Green wave, heals 12–24 HP |
| **WHITE SHIRT** | Armor (34) | 43 | `INV2` | All Party | Shimmering aura, +40 party Evade |
| **BLACK SHIRT** | Armor (35) | 31 | `ICE2` | All Enemies | Frost explosion, 40–80 Ice dmg |

---

## 4. Dungeon Teleportation Mechanics

### `EXIT` (Tier 6 White Magic, Spell 41)
- **Casting Location**: Anywhere inside a standard dungeon map (`map_type == MapType::STANDARD_MAP`).
- **Effect**:
  1. Identifies the Overworld entrance teleport coordinates corresponding to the active dungeon.
  2. Reloads the Overworld map (`map_id = 0, MapType::OVERWORLD`).
  3. Places the party immediately outside the dungeon entrance tile facing downward.
  4. Deducts 1 charge from Tier 6 MP.

### `WARP` (Tier 5 Black Magic, Spell 38)
- **Casting Location**: Anywhere inside multi-floor standard dungeon maps.
- **Effect**:
  1. Identifies the previous floor (`floor - 1`) or entrance floor of the current dungeon.
  2. Teleports the player to the stairs/warp entrance on the preceding floor.
  3. If cast on Floor 1 / B1, warps to the entrance.
  4. Deducts 1 charge from Tier 5 MP.

---

## 5. UI Presentation & Tooltip Specification

### Magic Shops (Buy & Learn Dialog)
When highlighting a spell in a Magic Shop:
```
┌──────────────────────────────┐
│ FIR2                 1500 GP │
│ Engulfs all foes in a raging │
│ wall of flames. (All Enemies)│
└──────────────────────────────┘
```

### Party Magic Menu & Battle Action Select
When browsing spells in the field or combat:
```
┌──────────────────────────────┐
│ [LV 3] FIR2      MP: [ 4/4 ] │
│ Tier 3 Fire Magic            │
│ Target: All Enemies          │
└──────────────────────────────┘
```

---

## 6. Implementation Milestones

```mermaid
graph TD
    A[Milestone 1: Complete Multi-Target Spells] --> B[Milestone 2: Status & Death Spell Inflictions]
    B --> C[Milestone 3: Combat-Usable Equipment Casting]
    C --> D[Milestone 4: Dungeon EXIT & WARP Teleports]
    D --> E[Milestone 5: Shop & Menu Description Strings]
```

1. **Milestone 1 — Multi-Target Combat Routing**:
   - Update `BattleEngine::execute_magic` for hero offensive spells with `spell.target == 0x01` or `0x08` to iterate over all active `monsters_` living entries.
2. **Milestone 2 — Status & Instant Death Spell Resolution**:
   - Implement magic defense / status resistance bitmask checks for `SLEP`, `HOLD`, `MUTE`, `STUN`, `RUB`, `BANE`, `QAKE`, `ZAP`, `XXXX`.
3. **Milestone 3 — Battle Item Equipment Casting**:
   - Wire `BattleEngine::execute_item_use` to allow selecting weapons/armors in the inventory and routing through `execute_magic` without MP cost.
4. **Milestone 4 — Dungeon Floor Ascend/Exit Teleports**:
   - Wire `WARP` and `EXIT` in `CampingSystem::cast_field_spell` and `MapEngine`.
5. **Milestone 5 — In-Game Tooltips & Text Lookups**:
   - Add `data_utils::get_spell_description(spell_id)` for display in shops and menus.
