# Final Fantasy I (NES) C++ Port — Master Project Roadmap

This document serves as the single authoritative engineering roadmap for the **Final Fantasy I C++ Port (`ff1_cpp`)**, tracking both the completed 1987 NES port parity milestones and the active C++20 modernization program.

---

## 🏗️ NES Architecture & Native C++ Port Philosophy

Rewriting an 8-bit NES title natively in modern C++20 introduces distinct technical challenges compared to cycle-emulating 6502 assembly or porting 16/32-bit titles. Our decoupled architecture addresses these challenges directly while unlocking modern PC execution advantages:

### ⚡ Technical Challenge Resolutions

1. **Cartridge Mapper Handling (MMC1 / Mapper 1)**
   - *Challenge*: The original NES FF1 relies on an MMC1 mapper chip to swap 16 KB PRG-ROM banks (`BANK_00` through `BANK_0F`) into the 6502's `$8000–$BFFF` address space.
   - *Port Solution*: **Flattened Asset Data Abstraction**. Rather than simulating 6502 bank-switching hardware registers (`$9000` bit shifts), all ROM tables, monster stats, spell definitions, and map structures are parsed into unified memory arrays (`DataLoader`) accessible instantly by C++ subsystems without bank latency. Cross-bank jump routines (`DoCrossPageJump`) are replaced with typed C++ method dispatches.

2. **Hardware-Driven Logic & Cycle Accuracy**
   - *Challenge*: NES games tied frame updates to PPU/VBLANK cycles (1.79 MHz NTSC) and hardware status polling (e.g. Sprite 0 Hit for status bar screen splits).
   - *Port Solution*: **Fixed-Timestep Loop & Layered Rasterizer**. Hardware cycle polling is replaced with a clean 60 FPS event loop (`System::poll_events` and microsecond `FrameTimer`). Screen splits (combat text boxes, dialogue windows, HUD bars) are rendered as decoupled UI composite layers over the tile camera canvas.

3. **Memory Pointer Emulation & Zero-Page RAM Mapping**
   - *Challenge*: NES assembly relied heavily on zero-page pointers (`$00–$FF` RAM), indirect Y-indexed addressing `(tmp), Y`, and runtime memory mutation.
   - *Port Solution*: **Strongly-Typed State Encapsulation**. Zero-page variables listed in `variables.inc` (`ch_stats`, `cur_map`, `vehicle`, `party_gold`) are encapsulated within `GameSaveData` and `PartyCharacter` structs, preserving original NES RAM layouts while providing type safety and memory stability.

---

### 🚀 Key Advantages of Native C++ Execution

1. **Widescreen (16:9) & High-Resolution Viewports**: Decouples tile rendering from the fixed $256 \times 240$ NES pixel budget, enabling optional 16:9 widescreen expansion ($426 \times 240$ / $480 \times 270$) without sprite distortion.
2. **High Framerate Motion Interpolation**: Supports 60 FPS+ locked frame rates with sub-pixel camera scrolling and smooth sprite movement.
3. **Native HD Modding & Asset Swapping**: Allows drop-in replacement of 2-bit CHR tiles and APU audio streams with standard PNG images, custom HD sprites, and WAV/OGG high-fidelity audio tracks via `ModLoader`.
4. **Cross-Platform Portability**: Single C++20 codebase compiles natively across Windows (MSVC/MinGW), Linux, and macOS via CMake.

---

## 🎯 Part 1: Authentic 1987 NES Port Parity [100% COMPLETE]

The foundational phase brought the disassembly into full functional equivalence with the 1987 Famicom/NES release.

| Phase | Milestone Name | Subsystems & Focus | Status |
| :---: | :--- | :--- | :---: |
| **P1** | **Foundation & Data Architecture** | Binary loaders, DTE text decoding, PRNG, SRAM persistence | ✅ Completed |
| **P2** | **Core Map & Exploration** | 256x240 renderer, 4-way movement, NPC talk, teleports | ✅ Completed |
| **P3** | **World Map & Asset Integration** | TSA 16x16 macroblock parsing, NPC object matrix, doors | ✅ Completed |
| **P4** | **Battle Engine & Spell Matrix** | 64 spells, combat formulas, status matrix, enemy AI | ✅ Completed |
| **P5** | **Menu Engine & Class Upgrade** | Shops, equipment manager, Bahamut class promotions | ✅ Completed |
| **P6** | **Audio Engine & HD Modding** | BGM synth/SFX, HD mod directory scanner, cutscene timer | ✅ Completed |
| **P7** | **Multi-Platform Verification** | 16-test verification suite, multi-platform CMake builds | ✅ Completed |
| **P8** | **Secret Mini-Game & Quests** | 15-Puzzle board logic, Excalibur quest, special events | ✅ Completed |
| **P9** | **Core CHR Decoder & Palettes** | Universal BG/Sprite alpha separation, authentic ROM LUTs | ✅ Completed |
| **P10** | **Complete Map Visual Pipeline** | 256x256 OW stream, 64 standard maps, sub-pixel camera | ✅ Completed |
| **P11** | **Sprite & Entity Animation** | 2-frame walk cycles, 104 NPC CHRs, vehicle sprites | ✅ Completed |
| **P12** | **Full Battle Visual Engine** | Monster CHR/TSA, backdrops, 12 hero poses, slash/spell FX | ✅ Completed |
| **P13** | **Authentic UI & CHR Font** | 8x8 NES CHR font, authentic border boxes, cursor engine | ✅ Completed |
| **P14** | **Cinematics & HD Widescreen** | Bridge cutscene nametable, 1bpp puzzle CHR, 16:9 canvas | ✅ Completed |
| **P15** | **Title Screen & Party Creation** | 2x2 character matrix, job sprite walk cycles, virtual keyboard | ✅ Completed |
| **P16** | **Field Menu & Sub-Screens** | 4-Orb HUD, 8-tier magic matrix, EQUIP/TRADE/DROP, STATUS | ✅ Completed |
| **P17** | **Shop & Town Service Flows** | Weapon/Armor/Magic shops, counter barriers, Inn/Clinic save | ✅ Completed |
| **P18** | **Battle Turn & Combat Narrative** | Step-forward lineup, multi-hit narrative log, level-up popup | ✅ Completed |
| **P19** | **Airship Flight & Four Fiends** | Floater raising, global flight, Kary/Kraken/Tiamat, 4 Orbs | ✅ Completed |
| **P20** | **Temple of Fiends Past & Chaos** | 2000-year time warp, 4 Fiends rematch, Chaos boss, Epilogue | ✅ Completed |

---

## ⚡ Part 2: v2.0 Modernization & Quality-of-Life Program

Structured as Agile Epics, eliminating historical hardware friction while preserving authentic game balance.

### Epic 1: Core Engine & Multi-Platform Presentation (`FOUNDATION`) — [100% COMPLETE]
* **US-1.1 (Widescreen Render Pipeline)**: Integer-scaled $426 \times 240$ / $480 \times 270$ native viewports; sub-pixel camera interpolation; letterboxing on non-16:9 displays. *(Verified via `test_epic1_foundation`)*
* **US-1.2 (NES Aesthetic Shader Pipeline)**: Master 54-color NES palette; 3-color+alpha tile rules; toggleable CRT scanline & bloom post-processing. *(Verified via `test_crt_pipeline`)*
* **US-1.3 (Dual Audio Engine)**: Runtime switching between authentic 2A03 chiptune synthesis and orchestrated/OGG audio streams. *(Verified via `test_audio_engine`)*

### Epic 2: Combat Gameplay Engine & Rules Logic (`COMBAT-CORE`) — [100% COMPLETE]
* **US-2.1 (Smart Auto-Retargeting)**: Configurable runtime toggle between Modern Smart Retargeting (redirects attacks to nearest living enemy) and Authentic NES 1987 (`Ineffective`). *(Verified via `test_gameplay_fixes`)*
* **US-2.2 (Formula Bug Remediation & INT Scaling)**: Fixed `TMPR` attack stacking, `SABR` self-buff, and `LOCK` evasion reduction; caster INT scaling; authentic enemy-family weapon multiplier flags. *(Verified via `test_gameplay_fixes`)*
* **US-2.3 (Combat Turn Queue & Action Initiative)**: Dynamic per-round initiative sorting (Agility + RNG); status ailment skip without queue stalls. *(Verified via `test_sprint2_combat_core`)*
* **US-2.4 (DEFEND Stance Mechanics)**: High-priority (255) stance halving incoming physical damage for the turn. *(Verified via `test_menu_navigation`)*

### Epic 3: Battle Presentation, FX & Combat UI (`BAT-UI`) — [100% COMPLETE]
* **US-3.1 (Upper Arena Staging & Enemy Formations)**: Dynamic spacing for 1–9 monsters; step-forward animations for active heroes. *(Verified via `test_sprint3_battle_ui`)*
* **US-3.2 (Persistent Party Status Dashboard)**: 4-row layout in bottom-right panel; tri-color dynamic HP; 8-tier Vancian MP charge pips (`GLYPH_MAGIC_ORB`). *(Verified via `test_battle_ui_overhaul`)*
* **US-3.3 (Hierarchical 2D Command Grid)**: Spatial navigation across `ATTACK`, `DEFEND`, `MAGIC`, `FLEE`, `ITEM` with cycling. *(Verified via `test_menu_navigation`)*
* **US-3.4 (Floating Combat Billboards)**: Parabolic floating text for Damage, Criticals ($1.25\times$), Heals, and Misses with multi-hit counters. *(Verified via `test_sprint3_battle_ui`)*
* **US-3.5 (Attack Animations & Particle Overlays)**: Weapon slash animations, screen shudder, and additive particle spell effects. *(Verified via `test_sprint3_battle_ui`)*
* **US-3.6 (Combat Acceleration & Auto-Battle)**: Auto-battle repeating previous commands at $2\times$ speed with `[AUTO 2x]` HUD badge. *(Verified via `test_sprint3_battle_ui`)*
* **US-3.7 (In-Combat Usable Equipment Invocations)**: All 11 authentic magical weapons and armor (*Heal Staff*, *Mage Staff*, *Thor's Hammer*, *Defense Sword*, etc.) evoke infinite-use spells from `ITEM`. *(Verified via `test_phase1_spells_and_items`)*

### Epic 4: Magic Architecture & Resource Economy (`SYSTEMS`) — [100% COMPLETE]
* **US-4.1 (Spell Materia System & Discrete Copy Inventory)**: 128-slot party spell pool; multiple heroes can learn the same spell; unassignable at rest points (Inns, Tents, Cabins). *(Verified via `test_spell_inventory`)*
* **US-4.2 (Mid-Dungeon Consumables)**: Rare, non-purchasable Mana Crystals restore 1 spell charge of choice. *(Verified via `test_sprint4_magic_systems`)*
* **US-4.3 (Dungeon Traversal Magic: WARP & EXIT)**: `WARP` (Tier 5 Black) pops 1 level from dungeon warp stack; `EXIT` (Tier 6 White) evacuates directly to overworld entrance. *(Verified via `test_phase1_spells_and_items`)*

### Epic 5: Exploration, Navigation & World State (`WORLD`) — [100% COMPLETE]
* **US-5.1 (Expanded Viewport & Dash Sprint)**: Smooth 8-way movement; hold B-button dash sprint ($2\times$ traversal velocity). *(Verified via `test_sprint6_world_qol`)*
* **US-5.2 (Quick HUD Mini-Map Radar)**: Non-intrusive 64x64 radar overlay in top-right of 4:3 field or 16:9 margin; toggled via `N` or Controller `Back` tap. *(Verified via `test_world_map_cartography`)*
* **US-5.3 (Field Suspend Quicksave)**: One-time suspend save (`quicksave.sav`) via `F5` hotkey; deletes upon resumption to prevent save-scumming. *(Verified via `test_quicksave_system`)*
* **US-5.4 (Dynamic NPC World Simulation)**: Disassembly-faithful stationary vs. wandering NPC classification (`flags & 0x40`), collision boundaries, and talk facing. *(Verified via `test_phase2_npc_simulation`)*
* **US-5.5 (Dual-Mode World Map & Authentic Cartography)**: Full-screen cartography map (`B + SELECT` or Menu `WORLD MAP`) with authentic Bank 09 ROM assets (`minimap_title.chr`, `minimap_decor.chr`, `minimap_nt.nam`, `minimap_sprite.chr`), 4-way mirrored dragon crests, gothic banner, 128x128 map downscaling, pulsing beacons, blinking player crosshair, vehicle markers, and coordinates/orbs telemetry. *(Verified via `test_world_map_cartography`)*

### Epic 6: Modernized Menu & Inventory Architecture (`MENU`) — [100% COMPLETE]
* **US-6.1 (Unified Widescreen Party Dashboard)**: 4-hero status screen displaying sprites, tri-color HP, 8-tier MP charges, combat stats, and equipment. *(Verified via `test_subsystem_integration`)*
* **US-6.2 (Shared Bag & Item Stacking)**: Consumables stack to $\times 99$; categorized tabs (`[ALL]`, `[ITEMS]`, `[KEYS]`). *(Verified via `test_subsystem_integration`)*
* **US-6.3 (Visual Equipment Comparator)**: Live stat deltas (`DMG`, `HIT%`, `ABS`, `EVA%`), 3-tab layout (`EQUIP`, `TRADE`, `DROP`), and cross-hero swapping. *(Verified via `test_sprint5_inventory_eco`)*
* **US-6.4 (Field Magic & Target Interface)**: Out-of-combat 8-tier magic matrix for healing and dungeon traversal. *(Verified via `test_sprint4_magic_systems`)*
* **US-6.5 (Monster Compendium & Bestiary)**: 128-monster encyclopedia tracking defeat counts, stats, weaknesses, and drops. *(Verified via `test_phase4_bestiary`)*
* **US-6.6 (Tabbed Configuration Menu)**: 4-tab interface (`DISPLAY`, `AUDIO`, `GAMEPLAY`, `QOL_UI`) for CRT shaders, volume, dash sprint, smart retargeting, and minimap settings. *(Verified via `test_sprint7_polish_release`)*

### Epic 7: Streamlined Shop & Merchant Systems (`SHOP`) — [100% COMPLETE]
* **US-7.1 (Multi-Item Quantity Stepper & Direct Sell Tab)**: Buy sliders ($1–99$ or max affordable); direct 50% value `SELL` tab in all shops. *(Verified via `test_shop_bulk_and_clinic`)*
* **US-7.2 (In-Shop Equipment Comparison & Direct Equip)**: Real-time stat deltas (`+X`, `-Y`, `=`) and class compatibility (`OK` / `CANNOT`) across all 4 party members; post-purchase "Direct Equip" prompt. *(Verified via `test_phase3_shop_and_magic`)*
* **US-7.3 (Magic Shop Spell Cards)**: Target scope, concise 2-line effect descriptions, and eligible class tags (`WM`, `BM`, `RM`, `KN`, `NJ`). *(Verified via `test_phase3_shop_and_magic`)*
* **US-7.4 (Clinic "Revive All" & Inn Consolidation)**: One-click revival of all fallen heroes with aggregate cost; Inn full-heal + save + spell prep prompt. *(Verified via `test_shop_bulk_and_clinic`)*
* **US-7.5 (Inn Spell Assignment Screen)**: Visual grid for assigning unassigned party spell copies post-rest. *(Verified via `test_subsystem_integration`)*

### Epic 8: Title Screen & Onboarding Experience Modernization (`TITLE-UX`) — [100% COMPLETE]
* **US-8.1 (Intelligent Cursor Default & Feedback)**: Defaults cursor to `CONTINUE` when save exists; audio/visual toast if continue attempted with no save data. *(Completed ✅)*
* **US-8.2 (Interactive Save Data Preview Card)**: Hovering over `CONTINUE` renders party class badges, average level, location, GP, orbs, and save-type badge (`[SUSPEND BOOKMARK]` vs `[SAVED AT INN]`). *(Completed ✅)*
* **US-8.3 (Direct Title Screen Config Access)**: Dedicated `SETTINGS` option opens full 4-tab configuration menu without needing to load in-game; integrates Respond Rate / message speed. *(Completed ✅)*
* **US-8.4 (Authentic Title Banner & Attract Loop)**: Authentic 40-tile gothic banner logo (`minimap_title.chr`) across top rows; active gameplay preset subtitle badge; 25-second attract loop timeout. *(Completed ✅)*

---

## 📅 Sprint Delivery Timeline

```mermaid
gantt
    title Final Fantasy I C++ Development Timeline
    dateFormat  YYYY-MM-DD
    section Foundation & Engine
    426x240 / 480x270 Viewport (US-1.1)         :done, s1_1, 2026-08-25, 1d
    NES Palette & CRT Post-Processing (US-1.2)  :done, s1_2, 2026-08-25, 1d
    Dual Audio Engine (US-1.3)                  :done, s1_3, 2026-08-25, 1d

    section Combat Core & Rules
    Smart Retargeting & Turn Queue (US-2.1, 2.3):done, s2_1, 2026-08-26, 2d
    Formula Bug Remediation & Multipliers (US-2.2):done, s2_2, after s2_1, 2d
    DEFEND Stance Mechanics (US-2.4)            :done, s2_3, after s2_2, 1d

    section Battle UI & FX
    Upper Arena Staging & Formations (US-3.1)   :done, s3_1, 2026-08-30, 2d
    Persistent 4-Row Status Dashboard (US-3.2)  :done, s3_2, after s3_1, 2d
    Hierarchical Command Overlay (US-3.3)       :done, s3_3, after s3_2, 2d
    Floating Damage Billboards (US-3.4)         :done, s3_4, after s3_3, 2d
    Combat Velocity & Auto-Battle (US-3.6)      :done, s3_6, after s3_4, 1d
    In-Combat Equipment Invocations (US-3.7)    :done, s3_7, after s3_6, 2d

    section Magic & Resource Economy
    Spell Materia Discrete Inventory (US-4.1)   :done, s4_1, 2026-09-12, 3d
    Mana Crystals & Rest Balancing (US-4.2)     :done, s4_2, after s4_1, 2d
    Dungeon Traversal Magic: WARP & EXIT (US-4.3):done, s4_3, after s4_2, 1d

    section World & Exploration
    Expanded Viewport & Dash Sprint (US-5.1)    :done, s5_1, 2026-09-14, 2d
    Quick HUD Mini-Map Radar (US-5.2)           :done, s5_2, after s5_1, 1d
    Suspend Quicksave Persistence (US-5.3)      :done, s5_3, after s5_2, 1d
    Dynamic NPC World Simulation (US-5.4)       :done, s5_4, after s5_3, 2d
    Dual-Mode World Map & Cartography (US-5.5)  :done, s5_5, after s5_4, 2d

    section Shops & Services
    Bulk Purchasing Slider & Sell Tab (US-7.1)  :done, s6_1, 2026-09-15, 2d
    In-Shop Equipment Deltas & Cards (US-7.2, 7.3):done, s6_2, after s6_1, 2d
    Clinic Revive All & Inn Consolidation (US-7.4):done, s6_3, after s6_2, 1d
    Inn Spell Assignment Visual Screen (US-7.5) :done, s6_4, after s6_3, 1d

    section Menus & Inventory
    Visual Equipment Comparator & Bestiary (US-6.3, 6.5):done, s7_1, 2026-09-16, 2d
    Tabbed Configuration Menu (US-6.6)          :done, s7_2, after s7_1, 1d
    Unified 4-Hero Status Dashboard (US-6.1)    :done, s7_3, 2026-09-17, 2d
    Shared Bag Categorized Tabs (US-6.2)        :done, s7_4, after s7_3, 1d

    section Title Screen & Onboarding
    Cursor Initialization & Feedback (US-8.1)   :done, s8_1, 2026-09-18, 1d
    Interactive Save Preview Card (US-8.2)      :done, s8_2, after s8_1, 1d
    Title Screen Settings Access (US-8.3)       :done, s8_3, after s8_2, 1d
    Gothic Title Banner & Synergy (US-8.4)      :done, s8_4, after s8_3, 1d
```

---

## 📚 Technical Documentation Index

Detailed specifications and architectural guides are organized in the `docs/` directory:

- [Quality-of-Life Specification (`QOL_SPECIFICATION.md`)](QOL_SPECIFICATION.md) — Complete PRD, master presets, and `QoLSettings` schema.
- [Spell Encyclopedia & Reference (`SPELLS_REFERENCE.md`)](SPELLS_REFERENCE.md) — 64-spell encyclopedia and combat relic invocations.
- [Sound Effects & APU Reference (`SFX_REFERENCE.md`)](SFX_REFERENCE.md) — Sound effects ROM addresses and disassembly cross-reference.
- [Engine Architecture & Lessons Learned (`ARCHITECTURE_LESSONS.md`)](ARCHITECTURE_LESSONS.md) — Deep architectural patterns, memory ownership, and diagnostic checklists.
- [Controls Manual (`../CONTROLS.md`)](../CONTROLS.md) — Complete keyboard and gamepad input mapping.
