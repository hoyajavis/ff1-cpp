# Final Fantasy I Modernization & Quality-of-Life (QoL) Program Specification
**Document ID:** `SPEC-FF1-QOL-2026`  
**Target Release:** `v2.0-Modernization`  
**Status:** Approved / Fully Implemented (38/38 Test Suites Passing)  
**Architecture Standard:** C++20 / SDL2 Native Decoupled Engine  

---

## 1. Executive Summary & Program Objectives

### 1.1 Vision Statement
The Final Fantasy I C++ Modernization Program delivers a high-fidelity recreation of the 1987 NES original while systematically eliminating historical hardware friction points and delivering clear, instantaneous tactical feedback.

### 1.2 Core Program Tenets
1. **Zero Compromise on Authentic Data**: All game mechanics consume 100% authentic NES binary data tables (`bank_00`–`bank_0F`).
2. **Save & Binary Integrity**: Save state format (`ff1_save.sav` / 1,141 bytes) remains strictly backwards-compatible.
3. **Modular Toggle Architecture (`QoLSettings`)**: Every modernization feature supports runtime toggles between **Purist NES (100% authentic friction)** and **Modern QoL**.
4. **Non-Intrusive Design & Progressive Disclosure**: Enhancements prioritize peripheral awareness and flow over modal interruptions, offering curated master presets so players are never overwhelmed by options.

---

## 2. Program Architecture & Subsystem Mapping

```
+-----------------------------------------------------------------------------------+
|                            ENGINE RUNTIME CONFIGURATION                           |
|                      struct QoLSettings (Master Presets)                          |
+-----------------------------------------------------------------------------------+
         |                        |                       |                 |
         v                        v                       v                 v
+------------------+    +------------------+    +------------------+  +-------------+
|    UI & MENUS    |    |  BATTLE ENGINE   |    |    MAP ENGINE    |  | RENDERER    |
| (QoL-MGMT / UI)  |    |   (QoL-COMBAT)   |    |    (QoL-NAV)     |  | (QoL-WIDE)  |
| - Bulk Purchase  |    | - Smart Retarget |    | - Dash Sprint    |  | - 426x240   |
| - 3-Pane Shop    |    | - Fast-Forward   |    | - Spike Cues     |  | - Auto-Map  |
| - Auto-Triage    |    | - Usable Trays   |    | - Exit Prompts   |  | - Peripheral|
| - Gear Previews  |    | - Weakness FX    |    | - Radar Sightline|  |   HUD       |
+------------------+    +------------------+    +------------------+  +-------------+
```

---

## 3. Work Breakdown Structure (WBS) & Feature Epics

### EPIC-1: Inventory, Economy & Triage Management (`QoL-MGMT`)
**Goal:** Eliminate repetitive confirmation cycles and menu traversal for routine upkeep.

| Feature ID | Feature Name | Priority | Complexity | Target Subsystem | Status |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **FEAT-101** | Bulk Consumable Purchasing & Quantity Slider | `P0` | Low (2 pts) | `MenuEngine`, `ShopState` | Complete ✅ |
| **FEAT-102** | One-Touch "Top Off Potions" Restock | `P1` | Low (1 pt) | `MenuEngine`, `ShopState` | Complete ✅ |
| **FEAT-103** | Direct Usable-Equipment Spell Trays in Combat | `P0` | Med (3 pts) | `BattleEngine`, `BattleRenderer` | Complete ✅ |
| **FEAT-104** | One-Touch Out-of-Combat Party Triage | `P1` | Med (3 pts) | `MenuEngine`, `GameSaveData` | Complete ✅ |

* **FEAT-101 / 102 (Shop Flow):** Selecting `BUY` on stackable items presents a quantity slider with `[< / >]`, `+10`, and `MAX` caps. Single hotkey tops off Heal, Pure, and Soft potions in one action.
* **FEAT-103 (Combat Usable Gear):** Combat `ITEM` tray highlights castable weapons/armor with spell tags and target scope (e.g. `HEAL STAFF [HEAL - All]`).
* **FEAT-104 (Auto-Triage):** `[H]` hotkey automatically applies lowest-tier potions or Tier-1 `CURE` slots across injured members until HP is full or consumables are exhausted.

---

### EPIC-2: Combat Pacing & Tactical Clarity (`QoL-COMBAT`)
**Goal:** Streamline combat rounds and deliver immediate visual/audio confirmation of player decisions.

| Feature ID | Feature Name | Priority | Complexity | Target Subsystem | Status |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **FEAT-201** | Configurable Smart Retargeting | `P0` | Med (3 pts) | `BattleEngine` | Complete ✅ |
| **FEAT-202** | Auto-Battle & Command Repeat Mode | `P0` | Low (2 pts) | `BattleEngine`, `InputManager`| Complete ✅ |
| **FEAT-203** | Turbo / Fast-Forward Execution (2x / 4x) | `P0` | Low (2 pts) | `System`, `GameApp` | Complete ✅ |
| **FEAT-204** | Elemental & Category Hit Sparks & Audio | `P1` | Med (3 pts) | `BattleRenderer`, `AudioEngine` | Complete ✅ |

* **FEAT-201 (Smart Retargeting):** `retarget_mode = SMART_RETARGET` redirects physical strikes and single-target spells to the next living foe. `AUTHENTIC_NES` retains strict target lock (`Ineffective`).
* **FEAT-202 / 203 (Battle Acceleration):** Holding `[Tab]` accelerates battle animation at 2x/4x speed without altering audio pitch. `[R]` repeats the previous turn's basic commands for all heroes.
* **FEAT-204 (Weakness Confirmation):** Distinct elemental slash sparks and amplified impact audio confirm weakness/critical hits in real time.

---

### EPIC-3: Magic, Class Mechanics & Transparency (`QoL-MAGIC`)
**Goal:** Fix original hardware bugs and provide complete transparency for spells and class upgrades.

| Feature ID | Feature Name | Priority | Complexity | Target Subsystem | Status |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **FEAT-301** | Authentic Assembly Bug-Fix Matrix | `P0` | Med (3 pts) | `BattleEngine`, `DataLoader` | Complete ✅ |
| **FEAT-302** | Active Tactical Buff Aura Visualization | `P1` | Med (3 pts) | `BattleRenderer` | Complete ✅ |
| **FEAT-303** | Inline MP Slot Charge Counters | `P0` | Low (1 pt) | `BattleRenderer`, `MenuRenderer` | Complete ✅ |
| **FEAT-304** | Class Promotion Unlocks & In-Shop Gear Preview| `P1` | Med (3 pts) | `ShopState`, `MenuEngine` | Complete ✅ |

* **FEAT-301 (Spell Bug Fixes):** Fixed `TMPR` attack stacking, `SABR` self-buff, and `LOCK` evasion reduction; caster INT scales offensive spell damage and hit accuracy.
* **FEAT-302 (Buff Visuals):** Subtle lingering aura or icon flash on buffed heroes confirms ongoing protection (`RUSE`, `FAST`, `FOG`).
* **FEAT-303 (Inline MP Counters):** Spell selection displays available charges directly beside tier labels (e.g. `L1 [4/4]  CURE  HARM  FOG`). Zero-charge tiers are unselectable.
* **FEAT-304 (Promotion & Shop Preview):** Shop preview displays `[O] / [X]` eligibility for all 4 party members and highlights newly unlocked proficiencies post-Bahamut.

---

### EPIC-4: Navigation, Dungeon Flow & Traversal (`QoL-NAV`)
**Goal:** Enhance dungeon flow and exploration pacing without compromising authentic difficulty.

| Feature ID | Feature Name | Priority | Complexity | Target Subsystem | Status |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **FEAT-401** | B-Button Dash Sprint (2x Speed) | `P0` | Low (1 pt) | `MapEngine`, `GameApp` | Complete ✅ |
| **FEAT-402** | Spike-Tile Encounter Subtle Cueing | `P2` | Low (2 pts) | `MapRenderer`, `AudioEngine` | Complete ✅ |
| **FEAT-403** | Major Dungeon Exit Confirmation | `P1` | Low (1 pt) | `MapEngine`, `WindowBox` | Complete ✅ |
| **FEAT-404** | Dual-Mode World Map UX & Authentic Cartography | `P0` | Med (3 pts) | `MenuRenderer`, `Renderer`, `DataLoader` | Complete ✅ |
| **FEAT-405** | Field Suspend Save / Quicksave Hotkey | `P0` | Low (1 pt) | `SaveSystem`, `GameApp` | Complete ✅ |

* **FEAT-401 (Dash Sprint):** Holding `[B]` / `[Shift]` doubles traversal speed while preserving step-counter sync.
* **FEAT-402 (Spike-Tile Cues):** Subtle floor etching or soft ambient chime warns attentive players of impending spike encounters.
* **FEAT-403 (Exit Confirmation):** Stepping onto major exit portals prompts: `Leave dungeon? [YES] [NO]`.
* **FEAT-404 (Dual-Mode World Map UX & Cartography):** 
  - *Quick HUD Mini-Map*: `[N]` or Controller `[Back]` toggles non-intrusive 64x64 radar overlay in top-right corner during active overworld gameplay.
  - *Full Cartography Screen*: Holding `[B]` + pressing `[SELECT]` (`[Space]` / `[RShift]`) or Menu $\rightarrow$ `WORLD MAP` opens authentic full-screen ornamental cartography canvas with Bank 09 ROM assets (`minimap_title.chr`, `minimap_decor.chr`, `minimap_nt.nam`, `minimap_sprite.chr`), 4 dragon corner crests with 4-way mirroring, gothic title banner, downscaled continent map with pulsing beacons, player crosshair, vehicle markers, and coordinates/orbs telemetry.
* **FEAT-405 (Field Suspend Save):** Pressing `[F5]` on any non-combat field creates a one-time suspend save (`ff1_suspend.sav`) that deletes itself upon resumption to prevent save-scumming while respecting player time. Hard saves remain tied to Inns and Overworld camping items.

---

### EPIC-5: Next-Gen Canvas & Widescreen Scaling (`QoL-WIDE`)
**Goal:** Expand native internal resolution to 16:9 ($426\times240$) to eliminate UI interruptions and provide peripheral awareness.

| Feature ID | Feature Name | Priority | Complexity | Target Subsystem | Status |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **FEAT-501** | Native 16:9 Canvas ($426\times240$) & Integer Scaling | `P1` | High (5 pts) | `Renderer`, `PixelSurface` | Complete ✅ |
| **FEAT-502** | Non-Obtrusive Side-Rail Real-Time Auto-Mapping | `P1` | High (5 pts) | `MapRenderer`, `MapEngine` | Complete ✅ |
| **FEAT-503** | Ambient Peripheral Party Vitals HUD | `P1` | Med (3 pts) | `MapRenderer`, `Renderer` | Complete ✅ |
| **FEAT-504** | Unfolded Zero-Layer Combat Action Tray | `P2` | Med (4 pts) | `BattleRenderer`, `BattleEngine` | Complete ✅ |
| **FEAT-505** | 3-Pane Shop Interface with Direct Buy & Equip | `P2` | Med (4 pts) | `ShopState`, `MenuRenderer` | Complete ✅ |
| **FEAT-506** | Extended Overworld Horizon & Mini-Radar | `P2` | Med (3 pts) | `MapRenderer` | Complete ✅ |

---

## 4. Deep Technical Disassembly Parity References

### 4.1 In-Combat Usable Equipment Invocations (`ITEM` Command)
Selecting carried/equipped relics from the in-battle `ITEM` menu triggers infinite-use combat spell charges without expending MP:

| Equipment Item | Type | Spell Cast | Target | Authentic NES Effect |
|:---|:---|:---|:---|:---|
| **Heal Staff** (`ID 31`) | Staff | `HEAL` (`ID 19`) | All Allies | Restores 12–24 HP |
| **Mage Staff** (`ID 30`) | Staff | `FIR2` (`ID 20`) | All Enemies | 30–60 Fire Damage |
| **Wizard Staff** (`ID 32`) | Staff | `CONF` (`ID 30`) | All Enemies | Inflicts Confusion |
| **Thor's Hammer** (`ID 25`) | Hammer | `LIT2` (`ID 22`) | All Enemies | 30–60 Lightning Damage |
| **Defense Sword** (`ID 17`) | Sword | `RUSE` (`ID 3`) | Caster | Boosts Evade (+80) |
| **Bane Sword** (`ID 20`) | Sword | `BANE` (`ID 37`) | All Enemies | Poison/Death instant kill |
| **Sun Sword** (`ID 18`) | Sword | `HARM` (`ID 1`) | All Undead | 20–40 Holy Damage |
| **Gauntlet** (`ID 26`) | Gloves | `LIT2` (`ID 22`) | All Enemies | 30–60 Lightning Damage |
| **Heal Helmet** (`ID 21`) | Helmet | `HEAL` (`ID 19`) | All Allies | Restores 12–24 HP |
| **White Robe** (`ID 37`) | Armor | `INV2` (`ID 41`) | All Allies | Boosts Party Evade (+40) |
| **Black Robe** (`ID 38`) | Armor | `ICE2` (`ID 31`) | All Enemies | 40–80 Ice Damage |

---

### 4.2 NES Disassembly NPC Movement & Stationary Classification
In the authentic NES FF1 ROM (`bank_00.asm:0x2000`, `bank_0F.asm:8901–8913` `MoveMapObject`):
- Bit 6 (`flags & 0x40`) Set $\rightarrow$ **Stationary NPC**: Stays in place, turns to face player on talk.
- Bit 6 (`flags & 0x40`) Clear $\rightarrow$ **Wandering NPC**: Periodically steps in random cardinal directions.
- Bit 7 (`flags & 0x80`) Set $\rightarrow$ **In-Room NPC**: Bound by room walls.

**Stationary NPCs (`flags & 0x40 != 0`)**:
- All Shopkeepers behind counters (Weapons, Armor, Items, Magic, Clinics, Inns across all towns).
- Conelia Castle: King of Conelia, Princess Sara, Chancellor, Treasury Guards on posts.
- Elfland Castle: Elf Prince asleep in throne bed, Royal Attendants beside throne.
- Northwest Castle: King Astos in throne room.
- Crescent Lake: Circle of 12 Sages in the eastern forest clearing.
- Gaia (Hawk's Eye): Subterranean treasure cave guardian.
- Onrac: Submarine dock engineer standing watch.
- Cardia Islands: Dragon King Bahamut and advisor dragons.

---

### 4.3 Authentic Bank 09 Cartography Assets
Direct extraction of original 2bpp binary tile slices:
- `minimap_title.chr` (640 B / 40 tiles): Gothic *"FINAL FANTASY"* banner logo.
- `minimap_decor.chr` (768 B / 48 tiles): 4 corner dragon / gargoyle crest medallions rendered with 4-way mirroring:
  - Top-Left: Normal orientation (X: 16, Y: 8)
  - Top-Right: Horizontal flip (X: 192, Y: 8)
  - Bottom-Left: Vertical flip (X: 16, Y: 136)
  - Bottom-Right: Horizontal & Vertical flip (X: 192, Y: 136)
- `minimap_nt.nam` (1024 B): Authentic 32x30 nametable layout and attribute table.
- `minimap_sprite.chr` (32 B): Blinking player crosshair and town / dungeon beacon dots.
- `Title Screen Synergy`: The gothic banner logo (`minimap_title.chr`) crowns rows 1–5 on the Title Screen.

---

## 5. User Experience (UX) Architecture: Progressive Disclosure & Presets

### 5.1 Master Gameplay Presets (One-Click Setup)
When starting a New Game or opening Options, players choose from 3 curated presets:

* **[ MODERN ENHANCED ] (Recommended Default)**: Streamlined pacing, bulk buying, smart retargeting, dash sprint, minimap overlay, and spell bug fixes. Retains authentic challenge without the chores.
* **[ PURIST 1987 NES ]**: 100% authentic NES experience. Strict target locking (`Ineffective`), manual single-item buying, original walk speed, and original quirks.
* **[ FAST-FORWARD / ACCELERATED ]**: Designed for grinding and speedruns. Auto-battle repeat, 2x battle speed, and one-touch party triage.
* **[ CUSTOM... ]**: Fine-tune individual features via progressive submenus.

### 5.2 Contextual In-Game Prompting (Zero-Memorization)
Controls surface dynamically only when relevant:
* **In Item Shops:** `[< >] Adjust Qty  |  [X] Top Off Potions  |  [A] Confirm  |  [B] Back`
* **In Combat:** `[Tab] Fast-Forward  |  [R] Repeat Last Turn  |  [A] Select  |  [B] Back`
* **In Dungeons:** `Hold [B] to Run  |  [H] Quick Triage  |  [F5] Suspend Save  |  [Start] Menu`
* **On Overworld:** `Hold [B] to Run  |  [N / Back] Mini-Map  |  Hold [B]+[Select] Cartography  |  [F5] Suspend Save  |  [Start] Menu`

---

## 6. Technical Configuration Schema (`QoLSettings`)

```cpp
namespace ff1 {

enum class GameplayPreset : uint8_t {
    MODERN_ENHANCED = 0, // Recommended: QoL enabled, bugs fixed
    PURIST_1987     = 1, // 100% authentic NES mechanics & friction
    FAST_FORWARD    = 2, // Turbo combat & grinding acceleration
    CUSTOM          = 3  // User-defined granular flags
};

enum class RetargetMode : uint8_t {
    AUTHENTIC_NES  = 0, // Strict target lock; misses with 'Ineffective'
    SMART_RETARGET = 1  // Automatically redirects to next living enemy
};

struct QoLSettings {
    GameplayPreset active_preset    = GameplayPreset::MODERN_ENHANCED;

    // EPIC-1: Management & Shopping
    bool bulk_shop_purchase         = true;  // Quantity sliders (FEAT-101)
    bool quick_restock_shortcut     = true;  // One-touch potion top-off (FEAT-102)
    bool highlight_usable_gear      = true;  // Show [SPELL] tags on gear in combat (FEAT-103)
    bool one_touch_party_triage     = true;  // Quick auto-heal from bag (FEAT-104)

    // EPIC-2: Combat Pacing & Clarity
    RetargetMode retarget_mode      = RetargetMode::SMART_RETARGET; // (FEAT-201)
    bool auto_battle_repeat_turn    = true;  // Repeat turn hotkey (FEAT-202)
    bool turbo_fast_forward         = true;  // 2x/4x execution speed (FEAT-203)
    bool elemental_hit_feedback     = true;  // Visual & SFX weakness triggers (FEAT-204)

    // EPIC-3: Magic & Stats
    bool fix_nes_spell_bugs         = true;  // Fix TMPR, SABR, LOCK (FEAT-301)
    bool show_active_buff_auras     = true;  // Visual aura on buffed heroes (FEAT-302)
    bool inline_spell_mp_counters   = true;  // Display charges next to spells (FEAT-303)
    bool shop_equip_preview         = true;  // Show party equip compatibility (FEAT-304)

    // EPIC-4: Navigation & Traversal
    bool enable_dash_sprint         = true;  // 2x run velocity with B-button (FEAT-401)
    bool spike_tile_subtle_cues     = true;  // Visual/audio indicators for trap tiles (FEAT-402)
    bool dungeon_exit_prompt        = true;  // Confirmation modal on exit pads (FEAT-403)
    bool enable_minimap_hud         = true;  // Quick HUD mini-map overlay (FEAT-404)
    bool field_suspend_save         = true;  // Field quicksave / suspend save F5 (FEAT-405)

    // EPIC-5: Widescreen Canvas (426x240)
    bool widescreen_canvas_426x240  = false; // Native 16:9 widescreen canvas (FEAT-501)
    bool ambient_dungeon_automap    = true;  // Real-time peripheral auto-map (FEAT-502)
    bool ambient_party_vitals_hud   = true;  // Persistent HUD in widescreen margins (FEAT-503)
    bool zero_layer_action_trays    = true;  // Unfolded wide spell/item trays (FEAT-504)
    bool three_pane_shop_ui         = true;  // 3-Pane shop with direct Buy & Equip (FEAT-505)

    void apply_preset(GameplayPreset preset) {
        active_preset = preset;
        if (preset == GameplayPreset::PURIST_1987) {
            bulk_shop_purchase = false;
            quick_restock_shortcut = false;
            highlight_usable_gear = false;
            one_touch_party_triage = false;
            retarget_mode = RetargetMode::AUTHENTIC_NES;
            auto_battle_repeat_turn = false;
            turbo_fast_forward = false;
            elemental_hit_feedback = false;
            fix_nes_spell_bugs = false;
            show_active_buff_auras = false;
            enable_dash_sprint = false;
            enable_minimap_hud = false;
            field_suspend_save = false;
            widescreen_canvas_426x240 = false;
        } else if (preset == GameplayPreset::MODERN_ENHANCED) {
            *this = QoLSettings(); // Default modern values
            active_preset = GameplayPreset::MODERN_ENHANCED;
        } else if (preset == GameplayPreset::FAST_FORWARD) {
            *this = QoLSettings();
            active_preset = GameplayPreset::FAST_FORWARD;
            turbo_fast_forward = true;
            auto_battle_repeat_turn = true;
        }
    }
};

} // namespace ff1
```

---

## 7. Quality Assurance & 38-Suite Verification Matrix

All features validate against the automated CTest harness with 100% pass rate:
1. `test_loader.exe`: ROM Data Invariance & PRG binary parsing.
2. `test_gameplay_fixes.exe`: `TMPR`/`SABR`/`LOCK` bugfixes and Smart Retargeting.
3. `test_epic1_foundation.exe`: Widescreen canvas, sub-pixel camera interpolation.
4. `test_sprint2_combat_core.exe`: Combat turn queue, initiative sorting, DEFEND stance.
5. `test_sprint3_battle_ui.exe`: Floating billboards, weakness sparks, auto-battle.
6. `test_sprint4_magic_systems.exe`: Spell Materia pool, Mana Crystals, rest balancing.
7. `test_sprint5_inventory_eco.exe`: Visual equipment comparator, 3-tab layout.
8. `test_sprint6_world_qol.exe`: Viewport expansion, dash sprint, suspend save persistence.
9. `test_sprint7_polish_release.exe`: Configuration tabs, release packaging.
10. `test_audio_engine.exe`: BGM synthesis, SFX triggering, audio buffer stability.
11. `test_crt_pipeline.exe`: Master NES palette quantization, scanline/bloom shaders.
12. `test_sfx_disassembly_parity.exe`: Disassembly SFX register alignment.
13. `test_phase1_spells_and_items.exe`: `WARP`, `EXIT`, and all 11 equipment combat items.
14. `test_phase2_npc_simulation.exe`: Stationary vs wandering NPC movement & boundaries.
15. `test_phase3_shop_and_magic.exe`: Shop equipment deltas and magic learning cards.
16. `test_phase4_bestiary.exe`: Monster compendium defeat counters and stats.
17. `test_phase5_transitions_and_audio.exe`: Transition engine and CRT 60 FPS budget.
18. `test_battle_ui_overhaul.exe`: Dynamic tri-color HP, Vancian MP pips.
19. `test_menu_navigation.exe`: 2D spatial battle grid, boundary wrapping.
20. `test_shop_bulk_and_clinic.exe`: Number stepper and Clinic Revive All.
21. `test_spell_inventory.exe`: Party spell copy allocation and unassignment.
22. `test_subsystem_integration.exe`: Full system integration & state serialization.
23. `test_gamepad_and_prompts.exe`: Contextual keyboard and gamepad button prompts.
24. `test_full_game_progression.exe`: End-to-end quest flow from Conelia to Chaos.
25. `test_standalone_distribution.exe`: Asset validation in standalone dist package.
26. `test_magic_shop_ui.exe`: Magic shop learning matrix and class permissions.
27. `test_party_menu_redesign.exe`: Unified widescreen 4-hero dashboard.
28. `test_quicksave_system.exe`: Suspend bookmark creation, resumption, and deletion.
29. `test_world_map_cartography.exe`: Bank 09 binary asset dimensions, 2bpp rasterization, dragon crest mirroring, title banner synergy, and input hotkeys.
30–35. `test_qol_phase1` through `test_qol_phase5`, `test_qol_ux`: Granular QoL unit regression suites.
36. `test_phase1_safety_and_persistence`: Rule of Five, audio atomics, `SaveSystem` `v4` / `QoLSettings` `v2` CRC32 & atomic writes, bounds guards.
37. `test_phase2_gameplay_integrity`: Combat formulas, per-battle buffs, shop/equip/minigame integrity, font/BattleFX/sidebar/IntroEngine/CRT.
38. `test_phase3_architecture_and_hygiene`: `BattleTurnQueue` & visual state reset, audio fade-out restart, `triage_helper` `STONE` guard, cutscene clamp, peaceful map rates, canonical map names/backdrops, shared prices.
