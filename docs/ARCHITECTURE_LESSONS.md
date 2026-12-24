# Final Fantasy I NES C++ Port - Technical Reference & Lessons Learned

This comprehensive document captures the architectural insights, ROM ground truth data structures, disassembly patterns, and debugging lessons learned while building the 100% authentic NES Final Fantasy I C++ engine.

---

## Table of Contents

- [Part I: Core Principles & Diagnostic Methodology](#part-i-core-principles--diagnostic-methodology)
  - [1. Core Engineering Principles](#1-core-engineering-principles)
  - [2. Engine Debugging & Verification Checklist](#2-engine-debugging--verification-checklist)
- [Part II: Modern C++ Engine Architecture & Subsystems](#part-ii-modern-c-engine-architecture--subsystems)
  - [3. Strict Memory Ownership, RAII & Buffer-Safe std::span Decoders](#3-strict-memory-ownership-raii--buffer-safe-stdspan-decoders)
  - [4. Decoupled Architecture, Clean Headers & Constant Management](#4-decoupled-architecture-clean-headers--constant-management)
  - [5. Portable Little-Endian Binary Stream Serialization (v4 Save Protocol)](#5-portable-little-endian-binary-stream-serialization-v4-save-protocol)
  - [6. Application Shell Architecture & Scene State Machines (GameApp)](#6-application-shell-architecture--scene-state-machines-gameapp)
  - [7. Hardware Input Edge-Detection, Debouncing & Priority Resolution (InputManager)](#7-hardware-input-edge-detection-debouncing--priority-resolution-inputmanager)
  - [8. Microsecond-Precision Fixed Timestep Accumulator (FrameTimer)](#8-microsecond-precision-fixed-timestep-accumulator-frametimer)
  - [9. Presentation Decomposition & Non-Owning PixelSurface Architecture](#9-presentation-decomposition--non-owning-pixelsurface-architecture)
- [Part III: World & Standard Map Exploration Engine](#part-iii-world--standard-map-exploration-engine)
  - [10. World & Standard Map Architecture](#10-world--standard-map-architecture)
  - [11. Map Initialization, Spawn Points & Teleport Retention (TeleportResolver)](#11-map-initialization-spawn-points--teleport-retention-teleportresolver)
  - [12. Door Transitions, Background Palettes & Dual-Layer Room Occlusion](#12-door-transitions-background-palettes--dual-layer-room-occlusion)
- [Part IV: NPC, Dialogue & Quest Event Subsystems](#part-iv-npc-dialogue--quest-event-subsystems)
  - [13. NPC Graphics, CHR Banking & 2x2 Composite Sprites](#13-npc-graphics-chr-banking--2x2-composite-sprites)
  - [14. Dialogue Decoding, DTE, 4-Line Pagination & Dismissal (DialogueEngine)](#14-dialogue-decoding-dte-4-line-pagination--dismissal-dialogueengine)
  - [15. Game Flags, Dynamic Object Visibility & 208-Entry Talk Jump Table (QuestEngine)](#15-game-flags-dynamic-object-visibility--208-entry-talk-jump-table-questengine)
  - [16. NPC Movement, Wandering AI & Collision Detection](#16-npc-movement-wandering-ai--collision-detection)
- [Part V: Battle Engine, Graphics & Combat Formulas](#part-v-battle-engine-graphics--combat-formulas)
  - [17. Monster Visuals, CHR Banking (07/08) & Formations](#17-monster-visuals-chr-banking-0708--formations)
  - [18. Battle Screen Layout, Backdrops & Hero Pose Sprites (Bank 09)](#18-battle-screen-layout-backdrops--hero-pose-sprites-bank-09)
  - [19. Visual Effects, Weapon Swings, Spell Flashes & Color Cycling](#19-visual-effects-weapon-swings-spell-flashes--color-cycling)
  - [20. Combat Formulas, Turn Queue & Enemy Intelligence (CombatFormulas, BattleAI, BattleTurnQueue)](#20-combat-formulas-turn-queue--enemy-intelligence-combatformulas-battleai-battleturnqueue)
- [Part VI: Menus, Shops & Equipment Subsystems](#part-vi-menus-shops--equipment-subsystems)
  - [21. Town Shops, Inventories & Pricing Calculations (ShopEngine)](#21-town-shops-inventories--pricing-calculations-shopengine)
  - [22. Equipment Management & Stat Recalculation (EquipmentManager)](#22-equipment-management--stat-recalculation-equipmentmanager)
  - [23. Camping Pipeline & Field Magic (CampingSystem)](#23-camping-pipeline--field-magic-campingsystem)
  - [24. Menu Navigation & Lineup Reordering (MenuEngine)](#24-menu-navigation--lineup-reordering-menuengine)

---

# Part I: Core Principles & Diagnostic Methodology

## 1. Core Engineering Principles

### Principle 1: Direct ROM & Disassembly Ground Truth Over Hardcoded Hacks
- **Anti-Pattern**: Creating manual coordinate override tables (e.g. `authentic_entr_maps[32]`) or coordinate bounding-box hacks (`if (x >= 150 && x <= 155...)`) to force gameplay routing.
- **Best Practice**: Read directly from the authentic NES ROM binary banks (`bank_00.dat`, `bank_09.bin`, `0B_*.bin`, `0C_*.bin`). Reading offsets directly from ROM (e.g., teleport matrices at `$AC00`, `$AC20`, `$AC40`) guarantees 100% authenticity and eliminates manual transcription errors.

### Principle 2: Verify Data Stride and Memory Offsets in Disassembly
- **Anti-Pattern**: Guessing byte strides (1-byte vs 2-byte vs 16-byte structs).
- **Best Practice**: Check the 6502 assembly indexing routines:
  - `GetOWTile` using `ASL A` indicates a **2-byte stride per tile** (`bank_00[tile_idx * 2 + 1]`).
  - `lut_BatSprCHR` at `$9000` (offset `0x1000` in `bank_09.bin`) indicates 512 bytes (`0x0200`) per character class.
  - `0B_94E0_enemynames.bin` uses a **16-bit little-endian pointer table** (not fixed-width records).

### Principle 3: Standalone Diagnostic Tools for Rapid Verification
- Construct lightweight, single-focus test executables (`scratch/test_*.cpp`) that test exact isolated state transitions before integrating into the main game loop.

---

## 2. Engine Debugging & Verification Checklist

When diagnosing map transitions, collisions, or battle mechanics:

1. **Map Exploration & Teleport Verification**:
   - Check decompressed tile ID at player coordinates $(X, Y)$.
   - Check tile properties in `bank_00[tile * 2 + 0]` (movement flags) and `bank_00[tile * 2 + 1]` (teleport/battle attributes).
   - High bit set (`prop & 0x80`) indicates a teleport trigger; lower 6 bits (`prop & 0x3F`) index into `lut_EntrTele_*` or `lut_NormTele_*`.
2. **Battle Visuals & Banking**:
   - Verify monster nametable tile generation against CHR Banks 07 and 08.
   - Verify hero sprite sheets from Bank 09 starting at offset `0x1000` (`$9000`).
   - Verify weapon overlays from Bank 09 offset `0x2800` (`$A800`).
3. **Turn Execution & AI Flow**:
   - Confirm both party members and active monsters are sorted into `turn_queue_` by initiative.
   - Verify enemy targeting follows the authentic weighted distribution ($50\% / 25\% / 12.5\% / 12.5\%$).

---

# Part II: Modern C++ Engine Architecture & Subsystems

## 3. Strict Memory Ownership, RAII & Buffer-Safe std::span Decoders

### Problem: Accidental Deep Copies & Leaky State
- Large engine instances holding megabyte vectors, reference members, or SDL hardware handles must have well-defined lifetime and ownership semantics.
- Allowing implicit copy constructors on engine instances causes accidental deep copies of the 240KB pixel framebuffer (`Renderer`) or 150KB ROM asset vectors (`DataLoader`).
- Storing references (`T&`) in classes without explicitly deleting assignment operators leads to compilation errors or dangling reference bugs.

### Solution: Explicit Rule of Five / Zero & Non-Owning View Spans
1. **Hardware Resource Wrappers (`System`)**:
   - `std::unique_ptr` with custom SDL deleters (`SDLWindowDeleter`, `SDLRendererDeleter`, `SDLTextureDeleter`).
   - Explicitly deleted copy and move operations (`= delete`) to ensure unique hardware ownership.
   - `sdl_initialized_` tracking flag to ensure `SDL_Quit()` only executes if `SDL_Init()` succeeded.
2. **Stateful Game Engines (`BattleEngine`, `MapEngine`, `MenuEngine`)**:
   - Explicitly deleted copy/move operations (`= delete`) because they hold non-rebindable references (`const DataLoader&`, `RNG&`).
3. **Data & Texture Managers (`DataLoader`, `MapLoader`, `Renderer`, `ModLoader`, `AudioEngine`)**:
   - Move-enabled (`noexcept = default`) and copy-disabled (`= delete`) to support `std::move` across initialization paths while preventing accidental duplication.
4. **Elimination of Mutable Static Dummy References**:
   - **Anti-Pattern**: Returning `static PartyCreationSlot dummy` or `static StandardMapData empty` from getter functions.
   - **Best Practice**: Use `static const` immutable fallback objects or pointer/optional accessors with assertions (`assert(index < 4)`).
5. **Fixed-Extent Span Decoding (`std::span<const uint8_t, 16>`)**:
   - `CHRDecoder::decode_chr_tile` accepts `std::span<const uint8_t, 16>` guaranteeing at compile-time that exactly 16 bytes of planar 2bpp NES tile data are supplied.
   - 1bpp decoders accept `std::span<const uint8_t, 8>`.
6. **Surface Raster Views (`PixelSurface`)**:
   - `PixelSurface` (`src/ui/pixel_surface.hpp`) wraps `std::span<uint32_t>`, `width`, and `height`.
   - `Font::draw_string` and `WindowBox::draw_box` blit via `surface.set_pixel(x, y, color)`, automatically enforcing 2D bounding checks on every pixel write.

---

## 4. Decoupled Architecture, Clean Headers & Constant Management

### Problem: Header Pollution & False Dependency Cascades
- `renderer.hpp` including every engine header caused full recompilations across the entire codebase whenever a single engine changed.
- `battle_engine.hpp` including `intro_engine.hpp` solely to access `InputKey`.
- Magic numbers scattered across 15+ files for ROM offsets (`0x2C00`, `0x2C20`, `0x2C40`) and combat balance formulas (`168`, `148`, `-40`).

### Solution: Modular Utility Layers
1. **Centralized Constants (`src/data/nes_constants.hpp`)**:
   - Strongly-typed `constexpr` constants in `namespace ff1::constants` for screen metrics, map bounds, starting gold/coordinates, and combat hit chances.
2. **Dedicated Input Header (`src/data/input_types.hpp`)**:
   - Standalone definition of `InputKey` and `Direction` decoupling input dispatchers from engine classes.
3. **Centralized Data Lookups (`src/data/game_data_utils.hpp` / `.cpp`)**:
   - Lookup functions in `namespace ff1::data_utils` (`get_spell_name`, `get_weapon_name`, `get_armor_name`, `get_item_name`, `get_class_name`, `get_exp_for_level`).
   - Breaks tight coupling between `BattleEngine` and `MenuEngine`.
4. **Unified Asset Resolver (`src/data/asset_resolver.hpp` / `.cpp`)**:
   - Eliminates over 100 lines of duplicate path searching and binary file loading between `DataLoader` and `MapLoader`.
5. **Forward Declarations in Headers**:
   - Forward declaring engine classes in `renderer.hpp` and moving concrete includes into `renderer.cpp` slashes compile times and prevents circular dependencies.

---

## 5. Portable Little-Endian Binary Stream Serialization (v4 Save Protocol)

### Problem: Undefined Behavior in Struct Bitcasting
- Using `reinterpret_cast<const char*>(&stats)` or binary dumping structs directly to disk is undefined behavior in C++ due to memory padding, byte alignment differences across compilers, and non-standard `bool` representations.

### Solution: Explicit Primitive Serialization Pipeline
- **Format Header**: Magic string (`"FF1SAVE\0"`) + `uint32_t version = 4` (with `v1..v3` load compatibility, IEEE 802.3 CRC32 trailer, and atomic temp-file + rename writes).
- **Field-by-Field Primitive Serializers**:
  - `write_u8`, `write_u16`, `write_u32`, `read_u8`, `read_u16`, `read_u32` enforcing little-endian layout.
  - Booleans serialized as explicit 1-byte integers (`0` or `1`) eliminating `bool` UB.
  - Length-prefixed hero names, weapons, armors, spells (8 tiers $\times$ 3 slots), and 256-byte quest flag arrays.
- **Stream Integrity Verification**: Every section is checked with `.good()` and verified against unexpected EOF before marking `GameSaveData::valid = true`.

---

## 6. Application Shell Architecture & Scene State Machines (GameApp)

### Problem: Procedural Main Loop God Functions
- Embedding subsystem construction, state initialization, input debouncing, scene transitions, and multi-branch rendering cascades directly inside `main()` creates an unmaintainable, non-reentrant monolith.
- Scenes cannot be reset, isolated, or tested without running the entire operating system window loop.

### Solution: Object-Oriented Application Shell (`GameApp`)
- **Single Responsibility Lifecycle**:
  - `init()`: Constructs subsystems, scans assets, and loads initial state.
  - `run()`: Clean loop delegating each iteration to `step_frame()`.
  - `step_frame()`: Sequential pipeline of `process_input()`, `update(dt)`, `render()`, texture presentation, and frame pacing.
- **Scene State Machine**:
  - `get_current_scene()` maps underlying engine states into cohesive high-level scenes (`INTRO`, `FIELD`, `BATTLE`, `MENU`, `SHOP`, `CUTSCENE`, `PUZZLE`).
  - Input routing and rendering dispatch are broken down into dedicated per-scene private member functions (`handle_field_input()`, `render_field()`, etc.).
- **Minimal Entry Point**:
  - `src/main.cpp` is reduced to 19 lines whose sole purpose is instantiating `GameApp`, calling `.init()`, and launching `.run()`.

---

## 7. Hardware Input Edge-Detection, Debouncing & Priority Resolution (InputManager)

### Problem: Leaky Static State & Scancode Collisions
- Scattered `static bool key_prev` variables inside loops create hidden mutable state across function calls that cannot be reset when switching scenes.
- Mapping `SDL_SCANCODE_TAB` simultaneously to both `kStartCodes` (`InputKey::START`) and `kSelectCodes` (`InputKey::SELECT`) created priority collisions: because `START` was evaluated before `SELECT` in `get_just_pressed_key()`, pressing TAB returned `START`, silently breaking tab-switching in the Equipment menu.

### Solution: Centralized Input Manager & Disambiguated Scancodes
1. **Double-Buffered State**:
   - Stores `current_state_` and `previous_state_` (`std::array<uint8_t, SDL_NUM_SCANCODES>`).
   - `update()` captures exact transition edges once per frame.
2. **Edge-Detection APIs**:
   - `was_just_pressed()`: True only on the leading edge ($0 \rightarrow 1$).
   - `is_held()`: True throughout continuous key down ($1$).
   - `was_just_released()`: True on the trailing edge ($1 \rightarrow 0$).
3. **Disambiguated Scancode Mapping**:
   - `kStartCodes`: Exclusively `SDL_SCANCODE_M` (Menu / Start).
   - `kSelectCodes`: Exclusively `SDL_SCANCODE_TAB`, `SDL_SCANCODE_RSHIFT`, `SDL_SCANCODE_LSHIFT`, `SDL_SCANCODE_T`.
4. **Logical Key Abstraction**:
   - Transparently maps physical keyboard variants (`WASD`, arrow keys, Space, Enter, Z, X, Esc, Tab, M) to `InputKey` enum values.
   - `get_just_pressed_key()` enables single-statement dispatch in menu and combat scenes.
5. **Movement Cooldown Management**:
   - Encapsulates grid step autorepeat timers (`tick_move_cooldown()`, `can_move()`, `set_move_cooldown()`), adapting automatically to vehicle speed (4 ticks for Airship, 8 ticks for Walking).

---

## 8. Microsecond-Precision Fixed Timestep Accumulator (FrameTimer)

### Problem: Jittery Frame Timing with `SDL_Delay`
- Calling `SDL_Delay(16)` yields inconsistent frame rates ($55\text{--}63\text{ FPS}$) due to OS thread scheduler quantizations ($\sim 15.6\text{ ms}$ default Windows timer interrupt resolution).
- NES hardware operates at an authentic master clock of $60.0988\text{ Hz}$ ($16,639.29\text{ \mu s}$ per frame).

### Solution: High-Resolution Steady Clock Accumulator (`FrameTimer`)
- Uses `std::chrono::steady_clock` measuring microsecond elapsed intervals.
- Two-stage sleep strategy:
  1. `std::this_thread::sleep_for()` for coarse wait when $> 2\text{ ms}$ remain to minimize CPU power draw.
  2. High-precision `std::this_thread::yield()` spin-wait for the exact final microsecond edge.
- Delta time clamping ($dt \le 0.1\text{ s}$) to protect physics calculations from frame spikes when moving or resizing the window.
- Integrated rolling average FPS tracker updated once per second.

---

## 9. Presentation Decomposition & Non-Owning PixelSurface Architecture

### Problem: Monolithic 1,700-Line Renderer God Classes
- Housing all presentation logic (Overworld streaming, monster TSA decoding, battle HUD, shop transactions, cutscenes, and 2x2 party creation) in a single file results in massive cognitive load, slow compile times, and tight coupling between unrelated visual pipelines.
- Direct pointer manipulation on raw `uint32_t*` arrays risks coordinate out-of-bounds corruption.

### Solution: Focused Presentation Sub-Renderers & Non-Owning Surface Views
- **Lightweight Non-Owning `PixelSurface`**:
  - `PixelSurface(std::span<uint32_t> px, int w, int h)` wraps the backbuffer without taking ownership.
  - Safe pixel getters and setters with coordinate range validation (`0 <= x < width && 0 <= y < height`).
- **Decomposed Presentation Modules**:
  1. `UIRenderer`: Fundamental raster primitives (`clear`, `draw_rect`, `draw_chr_tile`, `draw_dialogue_box`).
  2. `MapRenderer`: Overworld streaming, standard map TSA, 2-frame walking cycles, vehicle overrides, 2x2 NPC tile assembly, and room occlusion.
  3. `BattleRenderer`: 8 NES window frames, backdrop scenery, Small/Large/Fiend/Chaos monster TSA decoding, 12 hero poses, weapon swings, elemental spell particle FX, and battle HUD.
  4. `MenuRenderer`: Main menu, equipment tabs (EQUIP/TRADE/DROP), magic grid (8 tiers $\times$ 3 slots), status attributes, world map downsampling, and shopkeeper UIs.
  5. `IntroRenderer`: Prologue story crawl, title screen, 2x2 party creation matrix, and 7x10 virtual keyboard name entry.
  6. `CutsceneRenderer`: Opening Bridge silhouette, Epilogue sunrise with "THE END", and 15-Puzzle mini-game board.
- **Backward-Compatible `Renderer` Facade**:
  - `Renderer` retains the public interface expected by `GameApp` and tests, creating transient `PixelSurface` views and delegating calls directly to the appropriate sub-renderer.

---

# Part III: World & Standard Map Exploration Engine

## 10. World & Standard Map Architecture

### Standard Map Indexing (0–63)
| Map IDs | Category | Tileset ID | Locations Included |
| :--- | :--- | :--- | :--- |
| **0 – 7** | Towns | Tileset 0 | 0: Conelia, 1: Pravoka, 2: Elfland, 3: Melmond, 4: Crescent Lake, 5: Gaia, 6: Onrac, 7: Lufenia |
| **8 – 11** | Castles | Tileset 1 | 8: Conelia Castle 1F, 9: Conelia Castle 2F, 10: Castle Elfland, 11: Western Keep (Astos) |
| **12** | Temple of Fiends | Tileset 5 | 12: Temple of Fiends 1F |
| **13 – 60** | Dungeons / Shrines / Caves | Tileset 2..7 | Earth Cave, Mt. Gurgu, Ice Cave, Sea Shrine, Mirage Tower, Floating Castle, ToF Past, Caravan (60) |

### ROM Teleport Lookup Tables (`bank_00.dat`)
- **Overworld Entrance Teleports** (32 entries):
  - `Target X`: `$AC00` (offset `0x2C00`, 32 bytes)
  - `Target Y`: `$AC20` (offset `0x2C20`, 32 bytes)
  - `Target Map`: `$AC40` (offset `0x2C40`, 32 bytes)
- **In-Dungeon Normal Teleports** (64 entries):
  - `Target X`: `$AD00` (offset `0x2D00`, 64 bytes)
  - `Target Y`: `$AD40` (offset `0x2D40`, 64 bytes)
  - `Target Map`: `$AD80` (offset `0x2D80`, 64 bytes)
- **Overworld Exit Teleports** (16 entries):
  - `Exit X`: `$AC60` (offset `0x2C60`, 16 bytes)
  - `Exit Y`: `$AC70` (offset `0x2C70`, 16 bytes)

---

## 11. Map Initialization, Spawn Points & Teleport Retention (TeleportResolver)

### Starting State & Spawn Points
- **Authentic Player Spawn**: Coordinates `(153, 163)` on Overworld (`cur_map = 0`, `vehicle = WALK`).
- **Initial Terrain**: Tile `0x3D` (`prop1 = 0x00`, passable green plains south of Castle Conelia).
- **Starting Gold**: 500 GP.
- **Default Party**: Warrior, Thief, White Mage, Black Mage (Level 1, default stats and spells).

### Problem: Overwriting World Map Coordinates with Destination Spawns
- When entering a standard map (e.g. Conelia Town at Overworld `(154, 160)`), reading ROM entrance teleports yields `out_x = 16`, `out_y = 23`, `target_map = 0`.
- Erroneously assigning `last_overworld_x_ = out_x` and `last_overworld_y_ = out_y` overwrote the entrance tile with internal standard map coordinates. When the player subsequently stepped on an exit tile, they were teleported to Overworld `(16, 23)` (an ocean tile near the northwest continent).

### Solution: TeleportResolver Extraction & Origin State Preservation
1. **Dedicated TeleportResolver Subsystem (`src/core/teleport_resolver.hpp` / `.cpp`)**:
   - Encapsulates `warp_stack_` (multi-floor dungeon stairs and magic warp returns) and `last_overworld_pos`.
2. **Strict Separation of Origin and Destination**:
   - `TeleportResolver::resolve_overworld_entrance` strictly reads destination map parameters (`out_x`, `out_y`, `out_target_map`).
   - `MapEngine::move_player` explicitly calls `teleport_resolver_.set_last_overworld_pos(save_data.player_x, save_data.player_y)` *before* mutating player coordinates to the internal spawn point.
3. **Verified Round-Trip Teleportation**:
   - Stepping into Conelia from `(154, 160)` spawns the player at `(16, 23)` in town; walking down to the south exit at `(16, 63)` seamlessly returns the player to `(154, 160)` outside Conelia on the world map.

---

## 12. Door Transitions, Background Palettes & Dual-Layer Room Occlusion

### Authentic Room Architecture
In NES FF1, interior rooms (such as throne rooms and treasure vaults) are embedded directly in the 64×64 standard map grid. Occlusion is achieved via a hardware palette swap and NPC flag filtering:

```
[Outside of Room] ────────────────────────► [Step on Door] ────────────────────────► [Inside Room]
• in_room_ = false                           • Check Mystic Key if locked           • in_room_ = true
• BG Palette: Darkened/blacked interior     • Play SFX_DOOR & screen flash timer   • BG Palette: Illuminated interior
• NPC Culling: (flags & 0x80) == 0 (Shown)   • Replace Closed Door (0x36) with      • NPC Culling: (flags & 0x80) != 0 (Shown)
               (flags & 0x80) != 0 (Hidden)    Open Door (0x37)                                    (flags & 0x80) == 0 (Hidden)
```

### Town Shop Doors vs Interior Room Doorways
- **Town Shop Doors (Tileset 0)**:
  - Special attribute `TP_SPEC_DOOR` (`prop0 & 0x1E == 0x02`) with `prop1 != 0` indicates a shop.
  - `prop1` contains `shop_id + 1` (1-based index).
  - Walking into the doorway sets `out_shop_id = prop1 - 1`, flashes the screen, and launches the shop menu directly.
- **Castle & Dungeon Interior Doorways (Tilesets 1–7)**:
  - Door tiles with `prop1 == 0` (or `tileset_id != 0`) trigger the interior room sequence:
    - Sets `in_room_ = true`.
    - Swaps background palette from `outroom_pal` (bytes 0..15 of `sm_palettes_`) to `inroom_pal` (bytes 16..31 of `sm_palettes_` at `$A000`), illuminating the interior room while darkening the exterior.
    - Replaces closed door tile (`MAPTILE_CLOSEDDOOR = 0x36`) with open door tile (`MAPTILE_OPENDOOR = 0x37`).
    - Triggers door transition flash timer (`door_transition_timer_ = 6`).
- **Locked Doors (`TP_SPEC_LOCKED` / `0x04`)**:
  - In ROM, locked doors (tile `0x3B`) have `prop1 = 0xBF`.
  - **Gotcha**: Do NOT check `prop1 == 0` for locked doors (`TP_SPEC_LOCKED` is always an interior room door).
  - Blocks entry if the Mystic Key is missing; unlocks, illuminates room, and opens to `0x37` if present.
- **Room Exit Boundary Tiles (`TP_SPEC_CLOSEROOM` / `0x06`)**:
  - Located on tiles directly below doorways (tile `0x3A` in castles).
  - Stepping onto them sets `in_room_ = false`, restores `outroom_pal`, flashes the screen, and reverts the doorway tile above to `0x36` (`MAPTILE_CLOSEDDOOR`).

### Dual-Layer NPC Room Occlusion
- **ROM In-Room Bit (`raw_x & 0x80`)**:
  - Each NPC in `0E_95D5_objectdata.bin` has bit 7 set if they reside inside an enclosed room (e.g. Queen Jane, Princess's sister).
- **Culling in Renderer & Interactions**:
  - `GameApp::render_field` draws standard map NPCs if and only if `(npc.move_type & 0x80) != 0` matches `map_engine.is_in_room()`.
  - `MapEngine::check_interaction` enforces the same check, preventing talking to NPCs through closed room walls.
  - `MapEngine::update_npcs` freezes outdoor NPC wandering while the player is inside a room, matching NES behavior.

---

# Part IV: NPC, Dialogue & Quest Event Subsystems

## 13. NPC Graphics, CHR Banking & 2x2 Composite Sprites

### ROM Layout & Graphics Bank Mapping
- **Graphic ID Assignment Table (`lut_MapObjGfx`)**: `bank_00.dat` offset `0x2E00` (`$AE00`, 208 bytes). Maps each `obj_id` (0..207) to a `graphic_id` (0..29).
- **Sprite Tile Data (`lut_MapObjCHR`)**: `bank_02.dat` offset `0x2200` (`$A200`, 7,680 bytes = 30 graphics $\times$ 256 bytes). Each graphic contains 16 tiles (4 frames $\times$ 4 sub-tiles of 16 bytes each).
- **Sprite Palette Assignment (`lut_MapObjPal`)**: `bank_00.dat` offset `0x2EC0` (`$AEC0`, 30 bytes). Maps each `graphic_id` to a 2-bit sprite palette index (0..3).

### Authentic 2x2 Sprite Assembly (`bank_0F.asm` lines 9406–9421)
In the NES PPU, NPCs are constructed from four 8x8 hardware sprites arranged in a 2x2 16x16 pixel block:
- **`lut_2x2MapObj_Right`**:
  - Standing: `[0x00, 0x01, 0x02, 0x03]` (Attributes: Normal)
  - Walking: `[0x08, 0x09, 0x0A, 0x0B]` (Attributes: Normal)
- **`lut_2x2MapObj_Left`**:
  - Standing: `[0x01, 0x00, 0x03, 0x02]` (Attributes: Horizontal Flip `0x40`)
  - Walking: `[0x09, 0x08, 0x0B, 0x0A]` (Attributes: Horizontal Flip `0x40`)
- **`lut_2x2MapObj_Up`**:
  - Standing: `[0x04, 0x05, 0x06, 0x07]` (Attributes: Normal)
  - Walking: `[0x05, 0x04, 0x07, 0x06]` (Attributes: Horizontal Flip `0x40`)
- **`lut_2x2MapObj_Down`**:
  - Standing: `[0x00, 0x01, 0x02, 0x03]` (Attributes: Normal)
  - Walking: `[0x01, 0x00, 0x03, 0x02]` (Attributes: Horizontal Flip `0x40`)

---

## 14. Dialogue Decoding, DTE, 4-Line Pagination & Dismissal (DialogueEngine)

### ROM Dialogue Pointer Table & Dual Tile Encoding
- **String Bank (`bank_0A.dat`)**: 16KB bank holding the DTE table at `$8000` and dialogue text.
- **Pointer Resolution**: 16-bit little-endian pointers at offset `string_id * 2` point to strings at `ptr - 0x8000`.
- **Talk Data Table (`0E_95D5_objectdata.bin`)**: 832 bytes (208 objects $\times$ 4 bytes `[tmp0, tmp1, tmp2, tmp3]`).
  - `tmp1`: Default dialogue string index.
  - `tmp0`, `tmp2`, `tmp3`: Conditional parameters, alternative string indices, or battle IDs.

### 4-Line Dialogue Box & Word Wrapping (`DialogueEngine`)
- **NES Formatting Dimensions**: 26 characters per line, 4 lines per page.
- **Word Boundary Wrapping**: Lines are broken on spaces to avoid splitting words across lines.
- **Page Advance State Machine**:
  - Multi-page text displays a blinking down-arrow indicator on the bottom right.
  - Modal dialogue encapsulates `is_active`, `advance_dialogue`, and `close_dialogue`.

### NES-Authentic Multi-Button Dismissal Loop (`bank_0F.asm` lines 5208–5248)
- **No Automatic Timeout for Story Dialogue**: Modal NPC text never expires on a timer, giving players infinite time to read.
- **Dismissal Triggers**:
  - **`CONFIRM` (`A` / `SPACE` / `ENTER`)**: Advances to next page or closes dialogue on the last page.
  - **`CANCEL` (`X` / `ESC` / `BACKSPACE` / `DELETE`)**: Immediately closes modal dialogue.
  - **`D-Pad Directions` (`UP` / `DOWN` / `LEFT` / `RIGHT`)**: Immediately closes the dialogue box with the downward sweep SFX, allowing the player to walk away smoothly.
- **Transient Field Notices**: Movement notifications (e.g. `"Entered room"`, `"Warped to Conelia"`) auto-fade after a 3-second timer (`180 frames`) or clear immediately on the player's next step.

---

## 15. Game Flags, Dynamic Object Visibility & 208-Entry Talk Jump Table (QuestEngine)

### Authentic Game Flags (`lut_InitGameFlags` in `bank_00.dat` offset `$2F00`)
- 256 bytes stored in NES RAM at `$6200`:
  - Bit 0 (`GMFLG_OBJVISIBLE = 0x01`): Object is visible and active on the map.
  - Bit 1 (`GMFLG_EVENT = 0x02`): Quest event flag triggered.
- **Initialization**: Rescued Sarah (Obj `0x12`) is initially invisible (`flag & 1 == 0`), while kidnapped Sarah (Obj 3) and Garland (Obj 2) are initially visible (`flag & 1 == 1`).

### QuestEngine Extraction & 208-Entry Dispatcher (`src/core/quest_engine.hpp` / `.cpp`)
- Encapsulates the 208-entry `lut_MapObjTalkJumpTbl` and 41 `TalkHandler` routines:
  - **`Talk_KingConeria` (Obj 1)**: If Sarah rescued, checks bridge state; builds Northern Bridge, plays fanfare, and sets `BRIDGE_BUILT`.
  - **`Talk_Garland` (Obj 2)**: Triggers Garland boss battle (`0x7F`), sets Garland invisible.
  - **`Talk_Princess1` (Obj 3)**: Rescues Sarah, hides Obj 3, unhides Obj `0x12` in Conelia Castle, warps party to throne room.
  - **`Talk_Bikke` (Obj 4)**: 1st talk triggers pirate battle (`0x7E`); 2nd talk grants Ship and makes Pravoka townspeople visible.
  - **`Talk_ElfDoc` & `Talk_ElfPrince` (Objs 5 & 6)**: Herb wakes Prince $\rightarrow$ Prince bestows Mystic Key.
  - **`Talk_Astos` (Obj 7)**: Crown triggers Astos fight (`0x7D`) and grants Crystal Eye.
  - **`Talk_Nerrick` (Obj 8)**: TNT demolishes canal and removes Nerrick from Dwarf Cave.
  - **`Talk_Smith` (Obj 9)**: Adamantite used to forge Excalibur.
  - **`Talk_Matoya` (Obj 10)**: Crystal Eye exchanged for Jolt Tonic (Herb).
  - **`Talk_Unne` (Obj 11)**: Slab translated $\rightarrow$ unlocks Lefeinish dialogue.
  - **`Talk_Vampire` (Obj 12)**: Earth Cave boss battle.
  - **`Talk_Sarda` (Obj 13)**: Grants Earth Rod to unseal Earth Cave B3.
  - **`Talk_Bahamut` (Obj 14)**: Rat Tail upgrades party classes to Knight, Ninja, Red Wizard, White Wizard, Black Wizard, Master.
  - **Chest & Event Triggers**: Encapsulates chest loot (GP, items, Masamune) and coordinate triggers (Desert Floater airship raise, Fiend altar warps).

---

## 16. NPC Movement, Wandering AI & Collision Detection

### Stationary vs Wandering Classification
- **Spawn Attributes**: Bit 6 of spawn byte 1 indicates stationary behavior (`npc.move_type & 0x40`).
- **Stationary NPCs**: Shopkeepers, guards, kings, and special story NPCs never move from their spawn coordinates.
- **Wandering NPCs**: Townsfolk and wandering dungeon creatures execute random step routines (~3% chance per frame).

### Collision Validation Matrix
When an NPC attempts to step into a new tile $(x+dx, y+dy)$:
1. **Map Boundaries**: NPC cannot step outside map dimensions ($0 \le x < W, 0 \le y < H$).
2. **Player Collision**: NPC cannot step onto the tile currently occupied by the player.
3. **NPC Collision**: NPC cannot step onto a tile occupied by another active NPC.
4. **Tile Solid Properties**: Reads `bank_00` tile properties:
   - Blocks solid wall tiles (`prop0 & 0x01 != 0`).
   - Blocks door, chest, and special action tiles (`prop0 & 0x1E != 0`).
   - Blocks map teleport and exit tiles (`prop0 & 0xC0 != 0`).
5. **Interactive Facing**: When the player talks to an NPC, the NPC immediately rotates to face the player.

---

# Part V: Battle Engine, Graphics & Combat Formulas

## 17. Monster Visuals, CHR Banking (07/08) & Formations

### Monsters are Nametable Background Tiles
- In NES FF1 battles, monsters are rendered directly into the **background nametable**, not as hardware sprites. This overcomes the NES hardware limit of 8 sprites per scanline for massive monsters (up to 14x12 tiles).
- Hardware sprites are reserved for the 4 Light Warriors, weapon swings, and spell particles.

### Enemy Name Pointer Table
- `0B_94E0_enemynames.bin` starts with a **128-entry 16-bit little-endian pointer table** (`ptr - 0x94E0`) pointing to null-terminated strings.
- Always decode through the pointer table rather than treating the file as fixed-size records.

### Formation Structure & CHR Banking
- `0B_8400_battleformations.bin` (16 bytes per formation):
  - Byte 0: `(battle_type << 4) | pattern_sel` (`pattern_sel` = `chr_page_id`, 0..15).
  - Byte 1: `pic_assign` (graphic selection: 2 bits per enemy group; bit 1 = `is_large`, bit 0 = `image_idx`).
  - Byte 13: `palette_assign` (palette bits for groups 0..3).
  - Bytes 6..9: `min_max_a` (Enemy quantity min/max: high nibble = min count, low nibble = max count).
- **CHR Pattern Pages**:
  - Pages 0..7: Located in `bank_07` at offset `pattern_sel * 2048`.
  - Pages 8..15: Located in `bank_08` at offset `(pattern_sel - 8) * 2048`.
- **Dimensions & Slotting Coordinates**:
  - **Type 0 (9Small)**: 3 columns $\times$ 3 rows of 4x4 tiles: Left `(16, 80/48/112)`, Center `(48, 80/48/112)`, Right `(80, 80/48/112)`.
  - **Type 1 (4Large)**: 2 columns $\times$ 2 rows of 6x6 tiles: Left `(16, 48/96)`, Right `(80, 48/96)`.
  - **Type 2 (Mix)**: 2 Large `(16, 48/96)` + up to 6 Small `(64/96, 80/48/112)`.
  - **Type 3 (Fiend Boss)**: 1 Fiend at `(32, 64)` (8x8 tiles mapped via `data_FiendTSA`).
  - **Type 4 (Chaos Boss)**: 1 Chaos at `(16, 48)` (14x12 tiles mapped via `data_ChaosTSA`).

---

## 18. Battle Screen Layout, Backdrops & Hero Pose Sprites (Bank 09)

### The 8 Authentic NES Battle Window Boxes
1. **Enemy Arena Box** (`x = 1, y = 1, w = 16, h = 18`): `(8, 8)` to `(135, 151)`.
2. **Player Arena Box** (`x = 17, y = 1, w = 8, h = 18`): `(136, 8)` to `(199, 151)`.
3. **4 Stacked Player Stats Boxes** (`x = 25, y = 3 + i*6, w = 6, h = 7`): `(200, 24..223)`.
4. **Enemy Target / Roster Box** (`x = 1, y = 19, w = 11, h = 10`): `(8, 152)` to `(95, 231)`.
5. **Battle Command Box** (`x = 12, y = 19, w = 13, h = 10`): `(96, 152)` to `(199, 231)`.

### Backdrop Mapping & CHR Banking
- **Mapping Table (`lut_BtlBackdrops`)**: `bank_00.dat` offset `0x3300` (`$B300`, 128 bytes). Maps terrain tiles to Backdrop IDs (0..15).
- **Backdrop Palettes**: `bank_00.dat` offset `0x3200` (`$B200`, 32 bytes). Indexed by `backdrop_id & 0x07`.
- **Backdrop CHR**: Pages 0..7 in `bank_07`; Pages 8..15 in `bank_08` at `(backdrop_id - 8) * 2048`.

### Bank 09 Hero Battle Sprites & Pose TSA (`lut_BatSprCHR = $9000`)
- Starts at **offset `0x1000` (4096 bytes)** in `bank_09.bin`. 32 tiles (512 bytes) per class:
  $$\text{class\_offset} = 0\text{x}1000 + (\text{class\_id} \bmod 12) \times 512$$
- **Pose TSA (3 rows of 2 tiles = 16x24 px)**:
  - Standing (`$00..$05`), Walk/Step (`$00..$03, $06, $07`), Attack Back-swing (`$08..$0D`), Cast/Cheer (`$0E..$13`), Hurt/Critical (`$14..$19`).
  - Dead / Fallen: 24x16 px using tiles `$1A..$1F`, shifted $(X - 8, Y + 8)$.
  - Stone Ailment: Forced into crouch pose with gray palette `{0x0F, 0x30, 0x10, 0x00}`.
- **Vertical Slotting**: Hero 0 ($Y=48$), Hero 1 ($Y=80$), Hero 2 ($Y=112$), Hero 3 ($Y=144$). Standing at $X=168$; Step-Forward at $X=152$.

---

## 19. Visual Effects, Weapon Swings, Spell Flashes & Color Cycling

### Physical Attack Sequence (`WalkForwardAndStrike`)
- **Step Forward**: Attacking hero steps forward 16px ($X=168 \rightarrow X=152$).
- **Weapon Swing Multi-Frame Animation (`lut_WeaponSwingTSA`)**:
  - **Frame B (Back-swing)**: Hero in `CHARPOSE_ATTACK_B` with weapon graphic above head at $(X+8, Y-8)$.
  - **Frame A (Forward Slash)**: Hero in `CHARPOSE_ATTACK_F` with weapon slashed forward at $(X-16, Y)$.
  - Weapon tiles decoded from `lut_BatObjCHR` ($A800$, offset `0x2800` in Bank 09).
- **Hit Sparks & Explosions (`DoExplosionEffect`)**: Multi-point expanding star particles rendered on target coordinates $(tx, ty)$ with `SoundEffect::HIT`.
- **Defender Flashing & Screen Shake**: Defender blinks on damage frames. Critical hits trigger horizontal arena oscillation ($X \pm 3\text{px}$).

### Magic Spell Casting & Elemental Particles
- **Caster Cheer Pose**: Assumes `CHARPOSE_CHEER`.
- **Screen Flash Palette**: Directly from ROM `spell.palette` field:
  - Fire series: `0x26` (Red/Orange) | Lit series: `0x28` (Yellow) | Ice series: `0x21` (Cyan/Blue) | Cure series: `0x29`/`0x1A` (Green).
- **Elemental Particles**: Rising flame bursts (Fire), falling ice shards (Ice), vertical lightning bolts (Lit), and rising cross sparkles (Cure).

---

## 20. Combat Formulas, Turn Queue & Enemy Intelligence (CombatFormulas, BattleAI, BattleTurnQueue)

### Domain Extraction: CombatFormulas (`src/core/combat_formulas.hpp` / `.cpp`)
- **Physical Multi-Hits**:
  $$\text{Hits} = 1 + \left\lfloor\frac{\text{Hit\%}}{32}\right\rfloor$$
- **Physical Hit Rate & Damage**:
  - Hit chance vs Evade: $\text{HitRoll} = \text{Rand}[0..200] + \text{Hit\%} - \text{Evade}$. If $\text{HitRoll} \ge 168$ or $\text{Rand} == 0$, strike connects.
  - Critical Hit: $\text{Rand}[0..200] < \text{CritRate}$ deals an extra $1\times$ base damage roll.
  - Base damage: $\text{Damage} = \text{Rand}[\text{BaseDamage}, 2 \times \text{BaseDamage}] - \text{Absorb}$.
- **Magic Formulas**:
  - Hit chance vs MagDef: $148 + \text{SpellHitRate} - \text{TargetMagDef}$.
  - Weakness ($1.5\times$ damage / $+40$ hit rate) and Resistance ($0.5\times$ damage / $-40$ hit rate).
- **Initiative Rolls**:
  - Hero: $\text{Agility} - \text{Rand}[0..50]$ | Monster: $\text{Evade} - \text{Rand}[0..50]$.
- **Run Success Formula**:
  $$\text{Success} \iff \text{Luck} > \text{Rand}[0..255] \pmod{\text{Level} + 16}$$
- **Authentic Weighted Hero Targeting (`GetRandomPlayerTarget`)**:
  - Slot 0 (Leader): **50% ($4/8$)** | Slot 1: **25% ($2/8$)** | Slot 2: **12.5% ($1/8$)** | Slot 3: **12.5% ($1/8$)**.
- **Enemy Morale Check**:
  $$V = \text{Rand}[0..50] + \text{morale} - 2 \times \text{PartyLeaderLevel}$$
  If $V < 80$ ($0x50$) and `!no_run`, non-boss enemies flee, yielding no EXP/GP.

### Domain Extraction: BattleAI & BattleTurnQueue
- **`BattleAI` (`src/core/battle_ai.hpp` / `.cpp`)**:
  - Handles monster status ticks (paralysis/sleep recovery).
  - Chaos emergency full heal via `CUR4` when $\text{HP} \le 500$.
  - Executes cyclic AI spell and skill scripts from ROM (`0C_9020_aidata.bin`).
- **`BattleTurnQueue` (`src/core/battle_turn_queue.hpp` / `.cpp`)**:
  - Builds and sorts descending round initiative queues for all living heroes and monsters.
- **Focused `BattleEngine` (`src/core/battle_engine.hpp` / `.cpp`)**:
  - Reduced from 1,184 lines to ~470 lines, managing command input, animation timers, audio cues, and victory rewards.

---

# Part VI: Menus, Shops & Equipment Subsystems

## 21. Town Shops, Inventories & Pricing Calculations (ShopEngine)

### Shop Mapping & Types
- **Tileset 0 (Towns)**: Door property `prop1` holds 1-based authentic shop ID ($1 \dots 70$).
- **Authentic Categories (`lut_ShopTypes`)**:
  - `1..10`: Weapon Shops | `11..21`: Armor Shops | `22..31`: White Magic Shops | `32..41`: Black Magic Shops | `42..51`: Clinics | `52..61`: Inns | `62..70`: Item Shops & Caravan (Shop 70, Fairy Bottle 50,000G).

### Pricing Formulas (`lut_ItemPrices` at `bank_0D.bin` `$BC00`)
- **Selling Price**: $\text{Sell\_Price} = \text{Base\_Price} \gg 1$ ($50\%$ base price).
- **Spell Tier Prices**: Tier 1 (100G), Tier 2 (400G), Tier 3 (1,500G), Tier 4 (4,000G), Tier 5 (8,000G), Tier 6 (20,000G), Tier 7 (45,000G), Tier 8 (60,000G).

### ShopEngine Extraction (`src/core/shop_engine.hpp` / `.cpp`)
- Encapsulates modal transactions:
  - `BUY`: Adds to first open inventory slot if gold is sufficient.
  - `SELL`: Credits 50% base price, removes item, and automatically compacts remaining inventory forward.
  - `INN`: Fully restores HP and MP, triggering game save.
  - `CLINIC`: Revives fallen party members with 1 HP.

---

## 22. Equipment Management & Stat Recalculation (EquipmentManager)

### EquipmentManager Subsystem (`src/core/equipment_manager.hpp` / `.cpp`)
- **Bitmask Permissions (`lut_WeaponPermissions` & `lut_ArmorPermissions`)**:
  - Class bitmask `(0x0800 >> class_id)`. If set, item cannot be equipped by that class.
- **Armor Types**: `0` Body Armor, `1` Shield, `2` Helmet, `3` Gauntlet.
- **Constraints**:
  - **Single Weapon Limit**: Equipping a weapon auto-unequips any other equipped weapon.
  - **Single Armor Per Category**: Equipping a shield auto-unequips the previous shield, leaving body/helm/gauntlet intact.
  - **Black Belt / Master Mechanics**: Unarmed $\text{Damage} = \text{Level} \times 2$, $\text{Crit} = \text{Level} \times 2$, Unarmored $\text{Absorb} = \text{Level}$.

### Screen Modes & Input Flow (EQUIP / TRADE / DROP)
- **`EQUIP` Mode**: `CONFIRM` toggles `E-` equipped status, updating DMG, HIT%, ABS, EVA%.
- **`TRADE` Mode**: 2-stage transfer:
  1. Select source item on current hero (`trade_stage = 1`, marked with `*`).
  2. Use `LEFT`/`RIGHT` to switch hero and `UP`/`DOWN` to pick destination slot; press `CONFIRM` to swap items between heroes with automatic unequip fallback if recipient cannot equip.
- **`DROP` Mode**: Select item and press `CONFIRM` to permanently discard it.
- **Mode Switching**: Press **`TAB`** (or `SELECT`) to cycle `EQUIP` $\to$ `TRADE` $\to$ `DROP`.

---

## 23. Camping Pipeline & Field Magic (CampingSystem)

### Camping Rest & Overworld Saves (`CampingSystem`)
- **`use_consumable_potion(...)`**:
  - Potion (+30 HP), Pure Potion (cures poison), Soft Potion (cures stone).
- **`execute_camping_rest(...)`**:
  - Tent (+30 HP + Save), Cabin (+60 HP + 3 MP + Save), House (Full HP/MP + Save).
- **`cast_field_spell(...)`**:
  - Supports field spells (CURE, HEAL, CUR2, PURE, HEL2, CUR3, LIFE, HEL3, CUR4, LIF2, SOFT, EXIT, WARP), deducting caster tier MP and updating party HP/status.

---

## 24. Menu Navigation & Lineup Reordering (MenuEngine)

### MenuEngine Subsystem (`src/core/menu_engine.hpp` / `.cpp`)
- Reduced from 1,592 lines to ~320 lines, acting as coordinator between `EquipmentManager`, `ShopEngine`, and `CampingSystem`.
- **State Machine Transitions**:
  - `MAIN_MENU` $\leftrightarrow$ `ITEM_MENU` $\leftrightarrow$ `MAGIC_MENU` $\leftrightarrow$ `EQUIP_MENU` $\leftrightarrow$ `STATUS_MENU` $\leftrightarrow$ `LINEUP_SELECT` $\leftrightarrow$ `WORLD_MAP_SCREEN`.
- **Bahamut Class Promotion (`promote_party_classes`)**:
  - Upgrades Fighter $\rightarrow$ Knight, Thief $\rightarrow$ Ninja, Black Belt $\rightarrow$ Master, Red Mage $\rightarrow$ Red Wizard, White Mage $\rightarrow$ White Wizard, Black Mage $\rightarrow$ Black Wizard.
- **Party Lineup Reordering (`reorder_party_lineup`)**:
  - Pressing `SELECT` on the Main Menu enters `LINEUP_SELECT`. Selecting two heroes swaps their formation positions, directly altering combat target probabilities ($50\% \leftrightarrow 25\% \dots$).

