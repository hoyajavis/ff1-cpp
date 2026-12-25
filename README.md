# FF1 C++ Engine (`ff1-cpp`)

> **Legal Notice & Non-Affiliation Disclaimer**: This repository contains **engine source code only** and distributes **no copyrighted game assets, ROMs, graphics, audio, or scripts**. It is an independent open-source engine reimplementation and is not affiliated with, endorsed by, or sponsored by Square Enix Co., Ltd. or Nintendo Co., Ltd. Users must supply their own legally dumped 256 KB iNES (`.nes`) ROM file to run the game.

A modern **C++20** Bring-Your-Own-ROM (BYOR) game engine for the 1987 NES RPG architecture. The engine includes the full game loop, all 64 standard maps + 256x256 Overworld streaming, interactive turn-based combat, 64 spells, vehicle dynamics (Ship, Canoe, Airship), all 4 Elemental Fiends, the 2000-year time loop final dungeon, final boss, and ending sequence.

---

## 🌟 Key Features & Technical Architecture

- **100% NES-Faithful Mechanics & Formulas**:
  - Exact 6502 disassembly parity for physical multi-hit scaling ($1 + \lfloor\frac{\text{Hit\%}}{32}\rfloor$), critical rolls, spell accuracy, elemental weaknesses/resistances ($1.5\times / 0.5\times$), status ailment matrix, and 256-byte RNG sequence (`$F100` / `$FCF1`).
  - Optional authentic bug-fix toggle (`enable_bug_fixes = true`) resolving original NES bugs (e.g. Intelligence stat affecting spell damage, weapon critical rates, and elemental weapon bonuses).
- **Disch 2015 Disassembly Binary Asset Pipeline**:
  - 40 Weapons (`0C_8000_weapondata.bin`)
  - 20 Armors (`0C_8140_armordata.bin`)
  - 64 Magic Spells (`0C_81E0_magicdata.bin`)
  - 128 Enemy Stat Entries (`0C_8520_enemydata.bin` & `0B_94E0_enemynames.bin`)
  - 128 Battle Formations (`0B_8400_battleformations.bin`)
  - 44 Enemy AI Decision Scripts (`0C_9020_aidata.bin`)
  - 48 World Shop Inventories (`0E_8300_shopdata.bin`) with authentic town door mappings and 50% sell pricing
  - 208 NPC Map Objects (`0E_95D5_objectdata.bin`, `bank_00.dat` `$3400`, `lut_MapObjGfx`, `lut_MapObjCHR`)
  - 64 Decompressed Standard Maps ($64 \times 64$ tiles from `bank_04.dat`, `bank_05.dat`, `bank_06.dat`)
  - Full 256x256 Overworld Map stream (`bank_01.bin` / `bank_01_data.bin`)
  - TSA 16x16 macroblock tile definitions (`lut_SMTilesetTSA` at `$9000` in `bank_00.dat`)
  - Complete Overworld and Dungeon Teleport & Entrance/Exit Matrices
  - DTE (Dual Tile Encoding) text compression and dialogue pointer tables (`bank_0A.dat`)
  - Authentic Game Flags table (`lut_InitGameFlags` at `$2F00` in `bank_00.dat`) and 208-entry talk jump table
- **Full Visual Rendering Pipeline (256x240 & 16:9 Widescreen)**:
  - `CHRDecoder` decoding 16-byte 2-bit planar NES CHR tile graphics directly from ROM banks (`bank_02.dat` - `bank_09.dat`).
  - Dynamic Standard Map tileset switching across all 8 tilesets (Town, Castle, Cave/Dungeon, Temple/Fiend Lair, Volcano, Ice Cave, Floating Castle, Sea Shrine) and UI CHR.
  - Smooth palette shimmering for animated ocean waves, rivers, and coastlines.
  - Directional 2-frame walk cycle animations for all 12 player classes, 208 NPC map objects (30 unique NPC graphic sheets from `bank_02.dat`), and vehicles (Ship, Canoe, Airship) with alpha transparency keying.
- **Complete World Exploration & Vehicle Mechanics**:
  - **Walking & Port Traversals**: 4-way movement, collision checks, damaging lava tiles, poison step damage, and teleport triggers.
  - **Authentic NPC & Dialogue Subsystem**: 2x2 composite sprite assembly (`lut_2x2MapObj_*`), multi-page 4-line NES dialogue boxes with word wrapping and blinking advance indicators, dynamic object visibility via RAM `$6200` flags, 208-entry talk handler jump table, NPC turn-to-face player interaction, and wandering AI with collision avoidance.
  - **Ship Sailing & Port Docking**: Boarding at parked ship coordinates and docking exclusively at stone ports (`is_port_tile`).
  - **Canoe River Navigation**: Traversal through rivers, lakes, and streams.
  - **Global Airship Flight**: Raising the Airship in Ryukahn Desert using the `FLOATER` (Levistone), 2x movement speed in the air, global terrain bypass (oceans, mountains, forests), shadow projection, and flat grassland landing restrictions.
  - **Dual-Mode World Map UX & Authentic 1987 Cartography**:
    - **Full Cartography Map (`B + SELECT` or Menu `WORLD MAP`)**: Authentic NES Bank 09 presentation (`minimap_nt.nam`, `minimap_title.chr`, `minimap_decor.chr`, `minimap_sprite.chr`, `lut_MinimapBGPal`) featuring royal deep ocean blue canvas (`#001888`), 4-corner dragon crest medallions with 4-way mirroring, gothic *"FINAL FANTASY"* banner, 128x128 overworld continent map downsampled 2:1 with pulsing light beacons on towns/castles/dungeons, blinking player crosshair, vehicle markers (docked Ship & Airship), and real-time telemetry (coordinates, lit elemental orbs, controls).
    - **Quick HUD Mini-Map (`N` / Controller Back tap)**: Non-intrusive 64x64 transparent radar overlay in the top-right corner (in standard 4:3 or 16:9 widescreen) for real-time field navigation without pausing gameplay.
    - **Title Screen Logo Synergy**: Crowned rows 1–5 of the Title Screen with the authentic gothic *"FINAL FANTASY"* banner logo.
- **Interactive Battle Engine & Sequential Combat Narrative**:
  - **Step-Forward Command Frame**: Active hero steps forward ($16\text{ px}$ left) with `[FIGHT | MAGIC | DRINK | ITEM | RUN]` and sub-menus.
  - **Dynamic Initiative Resolution**: $\text{Initiative} = \text{AGL} - \text{Rand}[0, 50]$, sorting party actions and monster turns into a priority queue.
  - **Surprise Encounters**: Preemptive Strikes and Monster Ambush support.
  - **Ineffective Redirection**: Attacks on previously slain targets display `"Ineffective!"`.
  - **Hero Battle Poses**: Standing, Step-Forward, Attack swing, and Low-HP / Fallen Crouch.
  - **Level-Up Progression**: HP Max gains, stat boosts (STR, AGI, INT, VIT, LUCK), MP tier expansions, and interactive popups.
- **Full Story Progression, Quest State Machines & Bosses**:
  - Rescue Princess Sarah from Garland in the Temple of Fiends $\rightarrow$ Northern Bridge built by the King of Conelia.
  - Defeat Bikke's Pirates in Pravoka $\rightarrow$ Ship granted.
  - Retrieve the Crown from Marsh Cave $\rightarrow$ Defeat King Astos $\rightarrow$ Matoya's Crystal Eye $\rightarrow$ Jolt Tonic / Herb $\rightarrow$ Awaken Elf Prince $\rightarrow$ Mystic Key.
  - Blast open the Canal with Dwarf Nerrick using TNT.
  - Feed Star Ruby to Giant Titan $\rightarrow$ Sarda's Earth Rod $\rightarrow$ Unseal Earth Cave B3.
  - **The Four Elemental Fiends**:
    - **Earth Fiend Lich** (Earth Cave B5) $\rightarrow$ Earth Orb restored.
    - **Fire Fiend Kary / Marilith** (Mt. Gurgu B5) $\rightarrow$ Fire Orb restored.
    - **Water Fiend Kraken** (Sunken Shrine 5F, diving with Oxyale) $\rightarrow$ Water Orb restored.
    - **Wind Fiend Tiamat** (Mirage Tower & Flying Fortress 5F, unsealed with Chime & Cube) $\rightarrow$ Wind Orb restored.
  - Rosetta Stone deciphering by Dr. Unne in Melmond $\rightarrow$ Lufenia Sky Civilization language translated.
  - Bahamut's Trial of Courage $\rightarrow$ Class Promotions (Warrior ➔ Knight, Thief ➔ Ninja, Black Belt ➔ Master, Red Mage ➔ Red Wizard, White Mage ➔ White Wizard, Black Mage ➔ Black Wizard).
  - Smyth forgives Excalibur from Adamantite in Dwarven Cave.
  - **The 2000-Year Time Loop Final Arc**:
    - 4 Orbs restore the Black Crystal in Temple of Fiends 1F.
    - Sarah's LUTE shatters the seal and opens the 2000-year time warp into the past.
    - **Temple of Fiends (Past) 5-Floor Labyrinth**: Rematches against **Lich 2**, **Kary 2**, **Kraken 2**, and **Tiamat 2**.
    - Legendary **Masamune** sword treasure chest.
    - **Final Boss CHAOS**: 2000 HP, 8 hits, elemental AoE spells (`CRACK`, `INFERNO`, `TSUNAMI`, `CYCLONE`, `NUKE`), and emergency full recovery via `CUR4`.
    - **Authentic Epilogue & Ending Sequence**: 4 Light Warriors on the cliff, scrolling story narrative text, developer credits, and final "THE END" screen.
- **Secret 15-Puzzle Mini-Game & Audio Engine**:
  - Interactive 4x4 sliding tile 15-Puzzle Mini-Game triggered aboard the Ship (key `P`), rewarding up to 10,000 GP.
  - Synthesized BGM tracks (Overworld, Town, Castle, Battle, Fanfare, Dungeon, Airship, Game Over) and SFX signals.
  - Native HD Modding directory `./mods/` scanning for optional PNG graphic overrides and WAV/OGG audio streams.

---

## 📁 Project Architecture

```
ff1-cpp/
├── CMakeLists.txt                 # Modern C++20 CMake build configuration & SDL2 FetchContent setup
├── CMakePresets.json              # Ninja Debug / Release / ASan configure, build, and test presets
├── README.md                      # Comprehensive project documentation
├── CONTROLS.md                    # Complete keyboard & gamepad input reference
├── docs/                          # Roadmap, specs, spell/SFX references, architecture lessons & audit
├── src/
│   ├── main.cpp                   # Main game entry point & 60 FPS event loop
│   ├── data/
│   │   ├── nes_constants.hpp      # Centralized ROM bank offsets, map dimensions, formulas & screen constants
│   │   ├── input_types.hpp        # Decoupled InputKey and Direction movement enums
│   │   ├── game_types.hpp         # C++ structs (Party, Character, Weapon, Armor, Spell, Enemy, Formation, EnemyAIData, ShopInventory)
│   │   ├── game_data_utils.hpp/.cpp# Centralized name tables, EXP curves & class lookups
│   │   ├── asset_resolver.hpp/.cpp# Unified asset search path resolver & binary file loader
│   │   ├── map_types.hpp          # TSA tiles, Standard Map structures, Teleport & NPC spawn types
│   │   ├── data_loader.hpp / .cpp # Disassembly binary asset parser & 64 standard map decompressor
│   │   ├── map_loader.hpp / .cpp  # Standard map, overworld, NPC object & teleport loader
│   │   └── text_decoder.hpp / .cpp# NES DTE text decoder with std::span bounds safety
│   ├── engine/
│   │   ├── system.hpp / .cpp      # RAII SDL2 hardware wrapper (unique_ptr deleters, Rule of Five)
│   │   ├── input_manager.hpp/.cpp # Centralized keyboard edge-detection, debouncing & key mapping
│   │   ├── frame_timer.hpp/.cpp   # Microsecond-accurate steady_clock frame accumulator (60.0988 Hz)
│   │   ├── renderer.hpp / .cpp    # Unified facade rasterizer delegating to presentation modules
│   │   ├── ui_renderer.hpp / .cpp # Primitive drawing, dialogue boxes & font windows
│   │   ├── map_renderer.hpp / .cpp# Overworld & standard map tiles, player/vehicle & NPC sprites
│   │   ├── battle_renderer.hpp/.cpp# Backdrops, Small/Large/Fiend/Chaos monsters, spells & battle HUD
│   │   ├── menu_renderer.hpp/.cpp # Main, item, equip, magic, status & bestiary screens
│   │   ├── menu_world_renderer.cpp# Title banner & authentic Bank 09 world map cartography
│   │   ├── menu_shop_renderer.cpp # Shop, Inn, Clinic & spell assignment panels
│   │   ├── config_renderer.cpp    # Tabbed configuration screen renderer
│   │   ├── intro_renderer.hpp/.cpp# Title screen, intro crawl, 2x2 party creation & virtual keyboard
│   │   ├── cutscene_renderer.hpp/.cpp# Opening bridge, airship rising, 15-puzzle, ending credits
│   │   ├── audio_engine.hpp / .cpp# Music tracks and SFX trigger engine (Rule of Five)
│   │   ├── mod_loader.hpp / .cpp  # HD PNG graphics & audio override scanner with in-memory cache
│   │   ├── chr_decoder.hpp / .cpp # NES 2-bit CHR tile graphics decoder with std::span enforcement & RGB palette
│   │   └── rng.hpp / .cpp         # NES 256-byte lookup RNG sequence ($F100/$FCF1) with span safety
│   ├── state/
│   │   ├── game_state.hpp         # Game RAM/SRAM state representation
│   │   └── save_system.hpp / .cpp # Portable little-endian binary stream save system (v4, CRC32, atomic)
│   ├── core/
│   │   ├── game_app.hpp / .cpp    # Application shell, scene state machine & engine coordinator
│   │   ├── combat_formulas.hpp/.cpp# Pure combat math, physical/magic hit/damage calculations & level-ups
│   │   ├── battle_ai.hpp / .cpp   # Enemy AI decision scripts, special skills, morale checks & Chaos CUR4
│   │   ├── battle_turn_queue.hpp/.cpp# Dynamic initiative generation, priority queue sorting & turn iteration
│   │   ├── battle_types.hpp       # Shared battle enums, ActiveMonster & animation state types
│   │   ├── battle_engine.hpp / .cpp# Core combat controller, turn orchestration & rewards
│   │   ├── battle_formation.cpp   # Formation spawning, coordinates & backdrop setup
│   │   ├── battle_menu.cpp        # Interactive combat input & battle item list
│   │   ├── battle_actions.cpp     # Physical attacks, defend, item invocations & run
│   │   ├── battle_magic.cpp       # Player magic & monster skill execution
│   │   ├── map_engine.hpp / .cpp  # Focused map grid manager, vehicle collision, hazard damage & NPC wandering
│   │   ├── quest_engine.hpp / .cpp# 208-entry jump table, 41 TalkHandlers, boss events & chest looting
│   │   ├── teleport_resolver.hpp/.cpp# ROM overworld entrances, dungeon stairs, door transitions & warp stacks
│   │   ├── dialogue_engine.hpp/.cpp# 4-line 26-char word wrapping & dialogue box page advancement
│   │   ├── equipment_manager.hpp/.cpp# Equipment equipping, trading, dropping & stat recalculations
│   │   ├── shop_engine.hpp / .cpp # Shop modal state machine (Buy/Sell/Inn/Clinic/Caravan)
│   │   ├── shop_transactions.cpp  # Shop pricing tables & static transaction helpers
│   │   ├── camping_system.hpp / .cpp# Consumables (Potions, Pure), Tents/Cabins/Houses & field magic
│   │   ├── menu_engine.hpp / .cpp # Focused menu state controller, cursors, lineup swaps & class promotions
│   │   ├── intro_engine.hpp / .cpp# Opening story, Title Screen, 2x2 Party Creation & Virtual Keyboard engine
│   │   ├── cutscene_engine.hpp / .cpp# Opening Bridge, Airship Rising & Ending Credits sequence player
│   │   └── minigame_engine.hpp / .cpp# 15-Puzzle Ship mini-game board & rewards
│   └── ui/
│       ├── pixel_surface.hpp      # Lightweight non-owning 2D raster surface view (std::span<uint32_t>)
│       ├── window_box.hpp / .cpp  # Classic NES border box window renderer
│       ├── font.hpp / .cpp        # 8x8 font character drawing
│       └── hud_widgets.hpp / .cpp # Shared HP/status badges, MP pips, volume sliders & config entries
└── tests/
    └── test_*.cpp                 # 38-suite CTest verification harness (always-on FF1_ASSERT)
```

---

## 🎯 Master Roadmap Milestones (All 20 Phases Complete ✅)

| Phase | Milestone Name | Focus Area | Status |
| :---: | :--- | :--- | :---: |
| **1** | **Foundation & Data Architecture** | Binary loaders, DTE text decoding, PRNG, SRAM persistence | ✅ Completed |
| **2** | **Core Map & Exploration** | 256x240 renderer, 4-way movement, NPC talk, teleports | ✅ Completed |
| **3** | **World Map & Asset Integration** | TSA 16x16 macroblock parsing, NPC object matrix, doors | ✅ Completed |
| **4** | **Battle Engine & Spell Matrix** | 64 spells, combat formulas, status matrix, enemy AI | ✅ Completed |
| **5** | **Menu Engine & Class Upgrade** | Shops, equipment manager, Bahamut class promotions | ✅ Completed |
| **6** | **Audio Engine & HD Modding** | BGM synth/SFX, HD mod directory scanner, cutscene timer | ✅ Completed |
| **7** | **Multi-Platform Verification** | 16-test verification suite, multi-platform CMake builds | ✅ Completed |
| **8** | **Secret Mini-Game & Quests** | 15-Puzzle board logic, Excalibur quest, special events | ✅ Completed |
| **9** | **Core CHR Decoder & Palettes** | Universal BG/Sprite alpha separation, authentic ROM LUTs | ✅ Completed |
| **10** | **Complete Map Visual Pipeline** | 256x256 OW stream, 64 standard maps, sub-pixel camera | ✅ Completed |
| **11** | **Sprite & Entity Animation** | 2-frame walk cycles, 104 NPC CHRs, vehicle sprites | ✅ Completed |
| **12** | **Full Battle Visual Engine** | Monster CHR/TSA, backdrops, 12 hero poses, slash/spell FX | ✅ Completed |
| **13** | **Authentic UI & CHR Font** | 8x8 NES CHR font, authentic border boxes, cursor engine | ✅ Completed |
| **14** | **Cinematics & HD Widescreen** | Bridge cutscene nametable, 1bpp puzzle CHR, 16:9 canvas | ✅ Completed |
| **15** | **Title Screen & Party Creation** | 2x2 character matrix, job sprite walk cycles, virtual keyboard | ✅ Completed |
| **16** | **Field Menu & Sub-Screens** | 4-Orb HUD, 8-tier magic matrix, EQUIP/TRADE/DROP, STATUS | ✅ Completed |
| **17** | **Shop & Town Service Flows** | Weapon/Armor/Magic shops, counter barriers, Inn/Clinic save | ✅ Completed |
| **18** | **Battle Turn & Combat Narrative** | Step-forward lineup, multi-hit narrative log, level-up popup | ✅ Completed |
| **19** | **Airship Flight & Four Fiends** | Floater raising, global flight, Kary/Kraken/Tiamat, 4 Orbs | ✅ Completed |
| **20** | **Temple of Fiends Past & Chaos** | 2000-year time warp, 4 Fiends rematch, Chaos boss, Epilogue | ✅ Completed |

---

## 🎮 Controls

| Key | Action | Context |
| :--- | :--- | :--- |
| **Arrow Keys / WASD** | Walk Player / Navigate Menus & Combat Cursors | Field / Menus / Combat |
| **SPACE / RETURN / Z** | Confirm / Talk / Loot Chest / Advance Multi-Page Dialogue / Attack | General / Menus / Combat |
| **BACKSPACE / ESC / X** | Cancel / Backtrack Party Member / Exit Sub-Menu | Menus / Combat |
| **L** | Land Airship (Flat Grasslands Only) | Aboard Airship on Overworld |
| **M / Gamepad Start / Y** | Toggle Field Menu (Items, Equipment, Magic, Status, Bestiary, Config, Save) | Overworld & Towns |
| **TAB / Gamepad RB** | Turbo Fast-Forward (3x) when held / Cycle Tabs (`SELECT`) | Global / Menus |
| **N / Gamepad Back** | Toggle Quick HUD Mini-Map Overlay | Overworld & Dungeons |
| **B** | Dash Sprint (held) / Full Cartography Map modifier (`B + Space/RShift/Select`) | Overworld & Dungeons |
| **H / Gamepad X** | One-Touch Party Triage (Auto-Heal) | Field |
| **R / Gamepad Y** | Auto-Battle Repeat Turn | Combat |
| **F5** | Quicksave (`quicksave.sav` suspend/persistent bookmark) | Field (Overworld & Dungeons) |
| **F7** | Cycle CRT Shader Preset | Global |
| **F9** | Trigger Area Monster Battle Simulation | Overworld & Dungeons |
| **P** | Trigger Secret 15-Puzzle Mini-Game | Aboard Ship |
| **C** | Trigger Opening Conelia Bridge Cutscene | Field |
| **T** | Warm Reset to Title Screen | General |
| **ESC** | Close active menu (`CANCEL`), or Exit Application on unobstructed Field | Field / Menus |

---

## 🛠️ Building & Running

### Prerequisites
- **CMake** 3.20 or newer
- **C++20 Compatible Compiler** (MSVC 2022/2026, GCC 11+, or Clang 13+)

### 📦 Supplying Your Own ROM (Bring-Your-Own-ROM)

This project contains **zero copyrighted game assets**. To run the engine, supply your own legally dumped 256 KB iNES (`.nes`) ROM (16 × 16 KB PRG banks, CHR-RAM) using any of the following methods:

1. **Interactive GUI Launcher (easiest)**:
   Just double-click `ff1_cpp.exe` — a built-in ROM selector opens automatically where you can click **Browse for ROM...** (native OS file picker) or **drag & drop** a `.nes` file onto the window. Your selection is remembered in `ff1_rom.path`. Pass `--choose-rom` anytime to switch ROMs.
2. **Command-line flag**:
   ```cmd
   ff1_cpp.exe --rom path\to\your_rom.nes
   ```
   *(Or pass the `.nes` path directly as a positional argument.)*
3. **Environment variable**:
   ```cmd
   set FF1_ROM_PATH=path\to\your_rom.nes
   ff1_cpp.exe
   ```
4. **Auto-discovery**:
   Place your `.nes` file next to `ff1_cpp.exe` (or inside a `./rom/` or `./data/` subfolder).

All ROM banks, graphics, maps, tables, music, and intro text are sliced directly from the `.nes` ROM in memory at runtime by `AssetResolver`.

*(For local development with pre-extracted loose asset directories, you can also set the `FF1_ASSET_DIR` environment variable.)*

### Build Instructions

1. Navigate to the `ff1-cpp` directory:
   ```cmd
   cd ff1-cpp
   ```

2. Configure CMake:
   ```cmd
   cmake -B build -S . -DFF1_ENABLE_TESTS=ON
   ```

3. Build the project:
   ```cmd
   cmake --build build --config Release
   ```

### Running Executables & Tests

- **Launch the Game Engine**:
  ```cmd
  .\build-release\ff1_cpp.exe
  ```
  *(On multi-config Visual Studio generators, use `.\build\Release\ff1_cpp.exe`.)*

- **Run Automated Verification Tests**:
  ```cmd
  .\build-release\test_loader.exe
  .\build-release\test_world_map_cartography.exe
  ```

- **Run Full CTest Suite (All 38 Test Suites, 100% Pass)**:
  ```cmd
  ctest --preset release
  ```

---

## 📚 Technical Documentation

Comprehensive architecture guides, engineering roadmaps, and feature specifications are maintained in the [`docs/`](docs/README.md) hub:
- **[Master Project Roadmap](docs/ROADMAP.md)**: Authentic port parity milestones, v2.0 modernization epics, and Gantt timeline.
- **[Quality-of-Life Specification](docs/QOL_SPECIFICATION.md)**: Modernization PRD (`SPEC-FF1-QOL-2026`), presets, and `QoLSettings` schema.
- **[Spell System Reference](docs/SPELLS_REFERENCE.md)**: Complete 64-spell encyclopedia, shop tiers, and in-combat relic invocations.
- **[Sound Effects Reference](docs/SFX_REFERENCE.md)**: APU sound effects disassembly cross-reference.
- **[Architecture & Lessons Learned](docs/ARCHITECTURE_LESSONS.md)**: Memory ownership, decoupled engine patterns, and debugging checklists.
- **[Player Controls Manual](CONTROLS.md)**: Dedicated keyboard and gamepad reference.

---

## 📜 License & Legal Notice

- **Engine Source Code**: Licensed under the [MIT License](LICENSE).
- **No Game Assets Distributed**: This repository and its release artifacts contain **no copyrighted ROMs, graphics, audio, maps, or dialogue text**. Users must supply their own legally obtained `.nes` ROM.
- **Trademarks**: All trademarks, service marks, and game titles remain the property of their respective owners. This project is independent and not affiliated with or endorsed by Square Enix Co., Ltd. or Nintendo Co., Ltd.


