# Top-to-Bottom Code Quality Analysis Report â€” `ff1_cpp` (v1.0.0)

> **Target:** [ff1_cpp](file:///d:/hoyaj/Coding/NES/ff1_cpp) (`main` @ `0f6fe2c`, tag `v1.0.0`)  
> **Scope:** 100% of `src/` (98 files, ~20,027 LOC), `tests/` (35 files, 7,097 LOC), `CMakeLists.txt`, `scripts/`, `resources/`, and `docs/*.md` (27,368 LOC across 135 source/test/script files). *2015 Disch disassembly (`FinalFantasyDisassembly_v1_0/`) and reference archives (`*.zip`) excluded.*  
> **Tooling Environment:** MSVC `19.51.36246.0` (Visual Studio 2026 / `v14.51`), Ninja, LLVM `clang-tidy`, AddressSanitizer (`/fsanitize=address`), CTest (`x64`).

---

## 1. Executive Summary & 8-Dimension Quality Scorecard

Since the archived August 2026 review ([2026-08-24_20-25-13_CODE_REVIEW.md](../archive/2026-08-24_20-25-13_CODE_REVIEW.md)), `ff1_cpp` nearly **tripled** in size from **~9,100 LOC (39 files)** to **27,368 LOC (135 files)** while shipping Phases 17â€“20, QoL Phases 1â€“5, APU audio synthesis, multi-model CRT shaders, bulk shops, magic materia inventory, quicksave, and Bank 09 cartography.

While the core C++20 foundations (`std::span` decoders, RAII in `System`, explicit little-endian `SaveSystem` serialization, zero raw `new`/`delete`/`malloc`, and zero ASan memory errors across the 28 runnable test executables) remain solid, rapid feature growth introduced **three systemic regressions**:
1. **Broken MSVC `v1.0.0` HEAD Build & Masked Test Rot:** `ff1_cpp.exe` and 6 test targets fail to link on MSVC (`LNK2019` from a `struct` vs `class QoLSettings` ABI mismatch), `test_subsystem_integration.cpp` fails to compile, and **19 of the 28 building tests fail Debug `assert()`s**â€”masked in Release because **31 of 35** test files compile out `<cassert>` under `NDEBUG`.
2. **Second-Wave Hotspot Regrowth:** Several modules decomposed in August have regrown into 800â€“1,600 LOC monoliths ([battle_engine.cpp](../src/core/battle_engine.cpp), [menu_renderer.cpp](../src/engine/menu_renderer.cpp), [shop_engine.cpp](../src/core/shop_engine.cpp), [map_engine.cpp](../src/core/map_engine.cpp), [quest_engine.cpp](../src/core/quest_engine.cpp)) with duplicated domain tables and UI-in-view / logic-in-renderer leakage.
3. **Runtime Correctness, Concurrency & Data-Loss Defects:** Unsynchronized audio mixer state, `AudioEngine` destroyed after `SDL_Quit()`, omitted save fields (`shared_bag`, `mana_crystals`), `uint8_t` wraparounds in potions/buffs/skills, broken ROM ship/canoe/undead/skill mechanics, and `GameApp` warm-reset / game-over state leaks.

| Quality Dimension | Aug 2026 Baseline | v1.0.0 Rating | Summary Assessment |
| :--- | :---: | :---: | :--- |
| **1. Build & ABI Portability** | Good | **Critical Gap** | MSVC fails to link `ff1_cpp.exe` + 6 tests (`C4099` -> `LNK2019`); 1 test fails to compile. |
| **2. Memory & Bounds Safety** | Hardened | **Fair** | 0 raw `new`/`delete`, 0 ASan crashes; however `can_class_equip_*` has shift UB and several ROM/save/surface paths lack Release bounds checks. |
| **3. Concurrency & Resource Lifetime** | Good | **Weak** | Non-atomic audio volumes/mode race with SDL callback; `AudioEngine` & `InputManager` copy/move & `SDL_Quit` ordering hazards. |
| **4. Architecture & Modularity** | Decomposed | **Fair (Regrown)** | Clean `PixelSurface`/`InputManager`/`FrameTimer` foundations, but 7 files exceed 800â€“1,600 LOC and `BattleTurnQueue` is dead production code. |
| **5. Gameplay & Domain Correctness** | Verified | **Weak** | Multiple silent logic bugs: `Category::UNDEAD` (`0x01` vs `0x08`), monster status skills (`0`), `0x07` `FAST`/Heal collision, ROM ship/canoe checks, unsolvable 15-puzzle. |
| **6. Persistence & Error Handling** | Hardened | **Fair** | Endian-safe `SaveSystem`, but omits `shared_bag`/`mana_crystals`, truncates in-place without checksums, ignores trailing EOFs, and `DataLoader` swallows missing files. |
| **7. Test Suite Reliability** | 56/56 Pass | **Critical Gap** | 7/35 fail build/link on MSVC; 19/28 fail Debug `assert()`s; 31/35 compile out `assert()` in Release (`NDEBUG`). |
| **8. Repo, Packaging & Docs Hygiene** | Clean | **Weak** | `package_release.ps1` fails on `FinalFantasyDisassembly_v1_0` & multi-config builds; 7 `.obj` files in root; 0-byte `.editorconfig`; broad `docs/` drift. |

---

## 2. Build, Static Analysis & Dynamic Verification Matrix

> [!WARNING]
> **Reproducibility Note:** Under MSVC, `ff1_core.lib` compiles cleanly across all 98 production `.cpp`/`.hpp` files, but `ff1_cpp.exe` + 6 test targets fail to link and 1 test target fails to compile. Dynamic test runs below cover the **28 building test executables**, executed from `d:\hoyaj\Coding\NES` so [AssetResolver](../src/data/asset_resolver.cpp) locates `FinalFantasyDisassembly_v1_0/Final Fantasy Disassembly/bin` (with 1 expected `AssetResolver` notice for `0B_8000_battledomains.bin` which sits at the parent directory).

### 2.1 Toolchain & Verification Summary

| Check | Scope | Result | Key Findings |
| :--- | :--- | :--- | :--- |
| **MSVC Debug Build** (`/W4 /permissive-`) | All 37 targets | **28/35 tests + `ff1_core` built**; `ff1_cpp.exe` + 7 tests failed | `C4099`/`LNK2019` on `QoLSettings` (`ff1_cpp.exe` + 6 tests); `C2838`/`C2065` in `test_subsystem_integration.cpp`. |
| **MSVC `/analyze` + Elevated Warnings** | `ff1_core` (all 98 files) | **69 warnings** (`0` `C6xxx` memory defects) | `35` `C4242` (`int` -> `uint8_t`/`uint16_t` narrowing), `27` `C4244`, `4` `C4099`, `1` `C4267`, `1` `C4189` (`stage_h`), `1` `C6993` (OpenMP ignored by PREfast). |
| **LLVM `clang-tidy`** | 49 `.cpp` files in `src/` | **8,928 diagnostics** | `138` narrowing conversions, `132` swappable params, `96` enum-size (`int` vs `uint8_t`), `44` misplaced widening casts, `38` `(double+0.5)` roundings, `14` branch clones, `10` missing switch defaults, `5` dead stores, `1` empty `catch`. |
| **Debug Test Run** (`/RTC1`, `assert` active) | 28 built test exes | **9 Pass / 19 Fail** (`assert()` aborts) | 19 tests hit real assertion failures (see Â§2.2), popping MSVC CRT Abort/Retry/Ignore dialogs. |
| **Release Test Run** (`/O2 /DNDEBUG`) | 28 built test exes | **28/28 Pass** *(Masked!)* | **31/35** tests lack `#undef NDEBUG`, compiling out ~1,200+ `assert()`s. Only 4 tests (`#undef NDEBUG`) actually enforced assertions in Release. |
| **ASan Run** (`RelWithDebInfo` + `/fsanitize=address`) | 28 built test exes | **28/28 Pass (`0` ASan errors)** | Zero heap/stack OOB or UAF triggered during the 28 runnable tests (`test_crt_pipeline.exe` passed cleanly in ~4.6s when run standalone with >5s timeout). |

### 2.2 Breakdown of All 26 Failing / Unbuilt Tests (Out of 35)

<details>
<summary><strong>7 Targets Failing Compile/Link on MSVC + 19 Debug Assertion Failures (Click to Expand)</strong></summary>

#### A. MSVC Build / Link Failures (7 Test Targets + `ff1_cpp.exe`)
1. **Compile Error (`C2838`/`C2065`):** [test_subsystem_integration.cpp:90,137](../tests/test_subsystem_integration.cpp#L90-L137) â€” references obsolete `ShopMode::MAIN_MENU` and `ShopMode::INN_CONFIRM` (renamed to `BUY_SELL_EXIT` and `INN_PROMPT` in [shop_engine.hpp:32-39](../src/core/shop_engine.hpp#L32-L39)).
2. **Linker Error (`LNK2019` from `C4099` `struct` vs `class QoLSettings`):** `ff1_cpp.exe`, `test_epic1_foundation`, `test_gamepad_and_prompts`, `test_party_menu_redesign`, `test_qol_phase5`, `test_sprint3_battle_ui`, `test_sprint6_world_qol`.

#### B. Debug Assertion Failures Across the 28 Built Tests (19 Failures)
| Test Executable | Failing Assertion & Location | Verified Root Cause |
| :--- | :--- | :--- |
| `test_audio_engine` | [test_audio_engine.cpp:222](../tests/test_audio_engine.cpp#L222): `active_samples > 0` | BGM channel falls silent across 30 post-SFX frames on loaded track data. |
| `test_crt_pipeline` | [test_crt_pipeline.cpp:93](../tests/test_crt_pipeline.cpp#L93): `p_curved.curvature == 1.0f` | Preset value changed without updating test expectation. |
| `test_full_game_progression` | [test_full_game_progression.cpp:126](../tests/test_full_game_progression.cpp#L126): `KeyItem::LUTE == 1` | Sarah throne-room handler expectation drifted from ROM/quest flag logic. |
| `test_gameplay_fixes` | [test_gameplay_fixes.cpp:53](../tests/test_gameplay_fixes.cpp#L53): `battle.is_targeting_party() == true` | Battle menu cursor / magic selection flow changed since test was written. |
| `test_loader` | [test_loader.cpp:79](../tests/test_loader.cpp#L79): `shops.size() == 48` | `DataLoader::load_shops()` loads `71` entries (`1..70` + `0`). |
| `test_magic_shop_ui` | [test_magic_shop_ui.cpp:99](../tests/test_magic_shop_ui.cpp#L99): `get_spell_eligible_classes_str(3) == "WM ONLY"` | Spell eligibility formatting changed (e.g., `WM/WW` vs `WM ONLY`). |
| `test_menu_navigation` | [test_menu_navigation.cpp:196](../tests/test_menu_navigation.cpp#L196): `out_msg.find("Crystal") != npos` | `MenuEngine::ITEM_MENU` index desync (`ALL` tab skips 0-qty items vs fixed offset `6`). |
| `test_phase2_npc_simulation` | [test_phase2_npc_simulation.cpp:170](../tests/test_phase2_npc_simulation.cpp#L170): `talked` at `(11, 7)` | Hardcoded NPC positions in `setup_map_npcs` shifted vs test expectation. |
| `test_phase3_shop_and_magic` | [test_phase3_shop_and_magic.cpp:84](../tests/test_phase3_shop_and_magic.cpp#L84): `knight_wep_delta == 8` | Equipment stat preview / base stats drifted from test expectation. |
| `test_phase4_bestiary` | [test_phase4_bestiary.cpp:158](../tests/test_phase4_bestiary.cpp#L158): `garland.name` | Enemy name table indexing / formatting mismatch. |
| `test_phase5_transitions_and_audio` | [test_phase5_transitions_and_audio.cpp:183](../tests/test_phase5_transitions_and_audio.cpp#L183): `synth.is_bgm_fading()` | Fade state completes or resets differently than test expects. |
| `test_qol_phase3` | [test_qol_phase3.cpp:127](../tests/test_qol_phase3.cpp#L127): `save.cur_map == 0` | Map 12 loaded as 64x64 ROM map; `y = 24` no longer steps onto map border `height_ - 1`. |
| `test_qol_phase4` | [test_qol_phase4.cpp:60](../tests/test_qol_phase4.cpp#L60): `spent == 87215` (got `81590`) | **Real production bug (`C5`):** `static_cast<uint8_t>(save_data.gold / 75)` wraps `1294` -> `14` Pure Potions! |
| `test_qol_ux` | [test_qol_ux.cpp:80](../tests/test_qol_ux.cpp#L80): `qol.widescreen_canvas_426x240 != prev_ws` | Config menu item order/index shifted when new options were inserted. |
| `test_sfx_disassembly_parity` | [test_sfx_disassembly_parity.cpp:119](../tests/test_sfx_disassembly_parity.cpp#L119): `active_samples > 0` | Vehicle ambient noise check failed to emit samples under test setup. |
| `test_sprint2_combat_core` | [test_sprint2_combat_core.cpp:55](../tests/test_sprint2_combat_core.cpp#L55): `!battle.get_monsters()[0].alive` | Combat damage/target setup changed since Sprint 2. |
| `test_sprint4_magic_systems` | [test_sprint4_magic_systems.cpp:41](../tests/test_sprint4_magic_systems.cpp#L41): `blm.spells[0][0] == 0x02` | `SpellInventory` / party initialization slots changed. |
| `test_sprint5_inventory_eco` | [test_sprint5_inventory_eco.cpp:76](../tests/test_sprint5_inventory_eco.cpp#L76): `war.stats.damage == 15` | `recalculate_hero_stats` base damage calculation changed. |
| `test_sprint7_polish_release` | [test_sprint7_polish_release.cpp:188](../tests/test_sprint7_polish_release.cpp#L188): `intro.get_state() == IntroState::CUSTOM_CONFIG` | Config menu navigation cursor count changed (`max_items`). |

**9 Passing Debug Tests:** `test_battle_ui_overhaul`, `test_phase1_spells_and_items`, `test_qol_phase1`, `test_qol_phase2`, `test_quicksave_system` (`#undef NDEBUG`), `test_shop_bulk_and_clinic` (`#undef NDEBUG`), `test_spell_inventory` (`#undef NDEBUG`), `test_standalone_distribution`, `test_world_map_cartography` (`#undef NDEBUG`).

</details>

---

## 3. Architecture, Regrowth & Dependency Analysis

### 3.1 Dependency Topology & Architectural Drift

```mermaid
flowchart TD
    App["GameApp (767 LOC)"] --> Core["Core Engines (battle, map, quest, shop, menu, intro)"]
    App --> Engine["Engine & Renderers (renderer, menu_renderer, battle_renderer, audio_engine, crt_pipeline)"]
    Core --> Data["Data Layer (data_loader, map_loader, game_data_utils, game_types)"]
    Core --> State["State Layer (save_system)"]
    State -->|"Upward coupling"| SpellInv["core/spell_inventory.hpp"]
    SpellInv --> State
    Core -->|"Couples combat to audio/CRT headers"| QoL["engine/qol_settings.hpp"]
    BattleAI["core/battle_ai.cpp + battle_turn_queue.cpp"] -->|"Reverse include for ActiveMonster"| BattleH["core/battle_engine.hpp"]
    BattleRenderer["engine/battle_renderer.cpp"] -->|"Static mutable FX/billboards inside draw()"| SimState["Simulation State Leak"]
```

### 3.2 Complexity Hotspots & Concrete Decomposition Seams

Ten source files exceed 700 lines, led by 5 files between **898 and 1,736 lines** (raw line counts incl. blanks; metric-counted lines in parentheses):

| File | Total LOC | Largest Function | Primary Cause of Regrowth | Recommended Decomposition Seam |
| :--- | ---: | :--- | :--- | :--- |
| [battle_engine.cpp](../src/core/battle_engine.cpp) | 1,736 | `execute_magic` (449) | `BattleTurnQueue` extracted but unused; UI menus, formation layout coords, spell/skill switchers, and animations merged in. | Use `BattleTurnQueue`; extract `BattleMenuController`, `FormationSpawner`, and table-driven `SpellEffectResolver`. |
| [menu_renderer.cpp](../src/engine/menu_renderer.cpp) | 1,542 | `draw_shop` (394) | Rebuilds item/clinic/spell lists in view code; 6x duplicated hero vitals cards; parallel `ConfigMenu` vs `IntroRenderer`. | Extract `src/ui/hud_widgets.{hpp,cpp}`; split into `menu_main_renderer`, `menu_shop_renderer`, `menu_world_renderer`, shared `config_renderer`. |
| [shop_engine.cpp](../src/core/shop_engine.cpp) | 1,287 | `handle_shop_input` (927-LOC switch) | Duplicates static helpers inline; repeats 6-branch consumable switcher 6x and weapon/armor compaction loops. | Split into per-`ShopType` handlers; unify `Consumables` slot accessor helper; delegate to static transaction helpers. |
| [audio_synth.cpp](../src/engine/audio_synth.cpp) | 1,138 | `trigger_sfx` (354) | Hardcoded inline SFX envelope sequences allocating `std::vector` under callback mutex. | Data-drive SFX table (`std::array<SFXNoiseStep, 4>`); decouple main thread via SPSC ring buffer / double-buffer. |
| [crt_pipeline.cpp](../src/engine/crt_pipeline.cpp) | 1,024 | 3 parallel CRT pipelines | Recomputes 512/768-entry `exp`/`exp2` LUTs every frame on stack; per-pixel `std::floor` & `x % 3`. | Cache LUTs by parameter hash; replace `x % 3` with triad counter and `std::floor(pos >= 0)` with `static_cast<int>`. |
| [map_engine.cpp](../src/core/map_engine.cpp) | 949 | `move_player` (260) | ~180 LOC of hardcoded mock shops/NPCs; 5x duplicated `bank_00` tileset lookup; 3x `(dx, dy)` switch. | Extract `get_standard_tile_props()` and `direction_delta()`; split `move_player` into vehicle, hazard, and teleport steps. |
| [quest_engine.cpp](../src/core/quest_engine.cpp) | 839 | `check_npc_interaction` (373) | 243-LOC `if` chain in `check_event_triggers`; duplicated `check_chest_interaction` overloads with diverging bugs. | Merge chest overloads; data-drive `SpikeEncounterTrigger[]` / `OrbAltarTrigger[]` tables; extract `trade_key_item()`. |

---

## 4. Deduplicated, Cross-Verified Findings Ledger

Every finding below was cross-verified directly against the cited source lines and automated tool outputs.

### Critical (Build Breaks, Memory/Thread Safety, Data Loss, Softlocks)

1. **MSVC ABI Link Break (`C4099` -> `LNK2019`) Breaks `ff1_cpp.exe` and 6 Tests** Â· *Scope: Quick Win*  
   [menu_renderer.hpp:25](../src/engine/menu_renderer.hpp#L25), [intro_renderer.hpp:17](../src/engine/intro_renderer.hpp#L17), [qol_settings.hpp:36](../src/engine/qol_settings.hpp#L36), [renderer.cpp:6-7](../src/engine/renderer.cpp#L6-L7)  
   `qol_settings.hpp` declares `struct QoLSettings`, whereas `menu_renderer.hpp` and `intro_renderer.hpp` forward-declare `const class QoLSettings*`. Because `renderer.cpp` includes those renderer headers before `qol_settings.hpp`, MSVC mangles the pointer parameter as `class` (`PEBV`) in callers vs `struct` (`PEBU`) in definitions, breaking `ff1_cpp.exe` and 6 test binaries.  
   **Fix:** Change forward declarations to `struct QoLSettings;` in both renderer headers.

2. **`AudioEngine` Destroyed After `SDL_Quit()` + Broken Move Semantics & Unsynchronized Audio Thread Races** Â· *Scope: Quick Win*  
   [game_app.hpp:124-127](../src/core/game_app.hpp#L124-L127), [audio_engine.hpp:79-105](../src/engine/audio_engine.hpp#L79-L105), [audio_engine.cpp:14-48,189-191,243-247](../src/engine/audio_engine.cpp#L14-L48), [audio_synth.hpp:88-94](../src/engine/audio_synth.hpp#L88-L94)  
   - In `GameApp`, `audio_` (`line 124`) is declared before `sys_` (`line 127`), so `~System()` calls `SDL_Quit()` before `~AudioEngine()` calls `SDL_CloseAudioDevice()`.
   - `AudioEngine` passes `desired.userdata = this` to SDL yet defaults move ops (`= default`), causing dangling `userdata` and double-close if moved.
   - `master_volume_`, `bgm_volume_`, `sfx_volume_`, `audio_mode_`, `vehicle_ambient_`, and `authentic_channel_stealing_` are read concurrently on the SDL audio callback thread without `std::atomic` or locking.  
   **Fix:** Declare `sys_` before `audio_` and `input_`, delete `AudioEngine` move ops (matching `System`), and make mixer parameters `std::atomic<...>`.

3. **Rule of Five Violation (Double-Close on Copy) in `InputManager`** Â· *Scope: Quick Win*  
   [input_manager.hpp:12-17,78](../src/engine/input_manager.hpp#L12-L17), [input_manager.cpp:35-40](../src/engine/input_manager.cpp#L35-L40)  
   `InputManager` owns raw `SDL_GameController* controller_` closed in `~InputManager()`, without deleting or implementing copy/move operations.  
   **Fix:** Delete copy operations and wrap `controller_` in `std::unique_ptr` with custom deleter (or delete move ops).

4. **Save Data Loss: `shared_bag` and `consumables.mana_crystals` Never Serialized** Â· *Scope: Quick Win*  
   [save_system.hpp:29-34](../src/state/save_system.hpp#L29-L34), [game_types.hpp:246](../src/data/game_types.hpp#L246), [save_system.cpp:168-199,280-324](../src/state/save_system.cpp#L168-L199)  
   Neither `data.consumables.mana_crystals` nor `data.shared_bag` (32 slots) is written in `save_game()` or read in `load_game()`. Both are silently wiped on every save/load and quicksave.  
   **Fix:** Bump `SaveSystem` format version to `v4`, serialize `mana_crystals` and `shared_bag`, and preserve `v1..v3` load compatibility.

5. **`ShopEngine::restock_all_potions` Truncates Affordable Quantities via `uint8_t` Cast** Â· *Scope: Quick Win*  
   [shop_engine.cpp:1144-1157](../src/core/shop_engine.cpp#L1144-L1157)  
   `static_cast<uint8_t>(save_data.gold / 75)` wraps modulo 256 (`97,060 / 75 = 1294` -> `14`), buying 14 Pure Potions instead of 89 and directly causing `test_qol_phase4` to fail (`81590` vs `87215`).  
   **Fix:** Clamp to `uint32_t` before casting: `static_cast<uint8_t>(std::min<uint32_t>(needed, save_data.gold / price))`.

6. **Undefined Behavior & Equipment Bypass in `DataLoader::can_class_equip_weapon/armor` & `can_class_learn_spell`** Â· *Scope: Quick Win*  
   [data_loader.cpp:516-526](../src/data/data_loader.cpp#L516-L526), [game_types.hpp:344-383](../src/data/game_types.hpp#L344-L383)  
   - `0x800 >> static_cast<uint8_t>(c)` performs an UB shift >= 32 for `ClassType::NONE` (`255`) and evaluates to `mask == 0` for `12..31`, returning `true` for all gear.
   - `can_class_learn_spell` has no `if (spell_id >= 64) return false;` guard, returning `true` for empty slot `0xFF` on `BLACK_WIZARD` (`255 % 8 == 7`).  
   **Fix:** Guard `if (static_cast<uint8_t>(c) >= 12) return false;` and `if (spell_id >= 64) return false;`.

7. **`GameApp` Warm Reset (`T`) and `GAME_OVER` State Leaks & Unchecked Load Results** Â· *Scope: Targeted Refactor*  
   [game_app.cpp:144-147,215-220,588-598,613-650](../src/core/game_app.cpp#L144-L147)  
   - Pressing `T` resets `intro_engine_` without clearing `in_battle_`, `menu_engine_`, `cutscene_`, `minigame_`, `transition_engine_`, `automap_`, or `timer_.speed_multiplier_`; `transition_engine_` keeps ticking and launches a pending battle on top of the Title Screen.
   - `BattleState::GAME_OVER` sets `in_battle_ = false`, plays field/dungeon BGM, and lets a 0-HP party keep exploring instead of playing `MusicTrack::GAME_OVER` and returning to Title.
   - `load_and_consume_suspend` / `load_game` return values are ignored (`lines 215-220`), entering `FIELD` with stale `game_save_` on failure; `has_save_` is never refreshed after `init()`.  
   **Fix:** Add `GameApp::reset_session_state()`, handle `BattleState::GAME_OVER` with a proper Game Over -> Title flow, check load booleans, and refresh `has_save_`.

8. **`MenuEngine::ITEM_MENU` Cursor Desync with `MenuRenderer`** Â· *Scope: Targeted Refactor*  
   [menu_engine.cpp:305-399](../src/core/menu_engine.cpp#L305-L399), [menu_renderer.cpp:159-185](../src/engine/menu_renderer.cpp#L159-L185)  
   `MenuRenderer::draw_item_menu` in `ItemTab::ALL` filters out `qty == 0` consumables and inserts `mana_crystals` (`id = 6`), whereas `MenuEngine` assumes 6 fixed slots `0..5`, misrouting selections onto wrong consumables or Key Items and making `Mana Crystal` unreachable.  
   **Fix:** Construct a single `ItemMenuEntry` list in `MenuEngine` and pass it to `MenuRenderer`.

9. **Combat Mechanics Broken: `UNDEAD` Bitmask (`0x01` vs `0x08`), Monster Status Skills (`0`), `0x07` `FAST` Collision, Permanent Wrapping Buffs & Dead/Stoned Softlocks** Â· *Scope: Targeted Refactor*  
   - [combat_formulas.cpp:106-110](../src/core/combat_formulas.cpp#L106-L110): `HARM`/`DIA` checks `target_category & 0x01` (`UNKNOWN`) instead of `0x08` (`UNDEAD`).
   - [battle_engine.cpp:1387](../src/core/battle_engine.cpp#L1387) & [combat_formulas.cpp:171-186](../src/core/combat_formulas.cpp#L171-L186): `calculate_status_spell` has no cases for monster skill IDs `66..91`, making all monster status skills apply `Status = 0`.
   - [battle_engine.cpp:978,1000,1153](../src/core/battle_engine.cpp#L978-L1005): `spell.effect == 0x07` hits Healing before `FAST` (shadowing `FAST`); `ALIT`/`AFIR`/`AICE`/`ARUB`/`WALL` and `SLOW` fall through to AoE/offensive magic damage.
   - [battle_engine.cpp:1009-1044](../src/core/battle_engine.cpp#L1009-L1044): Buff spells mutate `save_data.party[i].stats.*` directly (persisting permanently into saves and wrapping `uint8_t` mod 256).
   - [battle_engine.cpp:416-423,1671](../src/core/battle_engine.cpp#L416-L423): `TARGET_SELECT` skips `hp == 0` allies (breaking `LIFE`/`LIF2` in combat); `check_battle_end` ignores `Status::STONE` (softlocking instead of `GAME_OVER`); all-0-HP entry leaves `active_hero_ == 4` (OOB write on `planned_party_actions_[4]`).  
   **Fix:** Fix `0x08` mask & `66..91` skill table, keep temporary battle buffs on `BattleEngine` instead of `save_data`, allow dead targets for `LIFE`/`LIF2`, and treat `STONE` as incapacitated in `check_battle_end` and turn input.

10. **Impure Static State in `BattleRenderer::draw_battle`** Â· *Scope: Targeted Refactor*  
    [battle_renderer.cpp:18-20,291-348](../src/engine/battle_renderer.cpp#L291-L348)  
    `s_billboard_mgr`, `s_fx_mgr`, and `s_last_anim_timer` are function-local `static`s updated inside `draw_battle()`, leaking particles across battles and advancing FX 2x if rendered twice.  
    **Fix:** Move billboard/FX manager ownership into `BattleEngine` and keep `BattleRenderer` stateless.

11. **World/Scene Critical Bugs: Unchecked `bank_00` Teleport Reads, Broken ROM Ship Sailing, Sarah Warp to Map 24, `IntroEngine` Null Deref & Unsolvable 15-Puzzle** Â· *Scope: Quick Win / Targeted Refactor*  
    - [map_engine.cpp:599-623](../src/core/map_engine.cpp#L599-L623): `prop_off + 1 < bank_00.size()` does not guard `bank_00[0x2D80 + tele_id]` (OOB read if `bank_00` is missing/short).
    - [map_engine.cpp:508-513](../src/core/map_engine.cpp#L508-L513): Ship disembark/sailing checks mock tile IDs `3` and `13` instead of ROM water flag `(prop0 & 0x04) == 0`, blocking sailing on real ROM overworld tiles.
    - [quest_engine.cpp:92](../src/core/quest_engine.cpp#L92): Princess Sarah rescue warps to `cur_map = 24` (`Castle of Ordeals 1F`) instead of Map `9` (`Conelia Castle 2F`).
    - [intro_engine.cpp:218-293](../src/core/intro_engine.cpp#L218-L293): `CUSTOM_CONFIG` dereferences `qol_settings_` unconditionally when `nullptr`.
    - [minigame_engine.cpp:21](../src/core/minigame_engine.cpp#L21): Swapping only `board_[14]` and `board_[13]` creates an odd-parity Sam Loyd 14-15 board (mathematically unsolvable).

---

### High (Gameplay, Security/Integrity, Bounds, Audio, UI & Packaging Bugs)

| ID | Finding & Exact Location | Scope | Concrete Summary & Fix |
| :--- | :--- | :---: | :--- |
| **H1** | **`VehicleType` Mismatch in Encounter Domains** ([data_loader.cpp:308-314](../src/data/data_loader.cpp#L308-L314)) | Quick Win | Checks `vehicle == 2` as `SHIP` and `3` as `CANOE`, whereas `VehicleType` uses bitflags `WALK=1, CANOE=2, SHIP=4, AIRSHIP=8`. |
| **H2** | **`get_skill(0xFF)` `uint8_t` Wraparound** ([data_loader.cpp:483-485](../src/data/data_loader.cpp#L483-L485), [battle_engine.cpp:1365](../src/core/battle_engine.cpp#L1365)) | Quick Win | `raw_skill_id + 66` wraps `0xFF` -> `65` (and `>= 190` -> `0..65`). Guard `raw_skill_id >= 26` and widen index arithmetic. |
| **H3** | **Contradictory Map IDs & Armor Type LUTs** ([map_loader.cpp:21-86](../src/data/map_loader.cpp#L21-L86), [data_loader.cpp:380-385,754-764](../src/data/data_loader.cpp#L380-L385), [game_data_utils.cpp:65-74,105-114,394-403](../src/data/game_data_utils.cpp#L65-L74)) | Targeted Refactor | 3 conflicting map-ID tables (e.g. Map 13 = `ToF 2F` vs `Earth Cave B1`) and 2 conflicting armor-type tables (ID `10` = Body vs Gauntlet). Consolidate into 1 canonical ROM-backed source. |
| **H4** | **Non-Atomic Save Writes, Unchecked Trailing Reads & Weak Suspend Check** ([save_system.cpp:118-120,209,299-353](../src/state/save_system.cpp#L118-L120)) | Targeted Refactor | Truncates save in-place before writing; omits checksum; ignores `in.read`/`read_u16`/`read_u8` failures on `game_flags`/bestiary/`spell_inventory`; `has_suspend_save` only checks 4 bytes; `std::remove` unchecked. |
| **H5** | **`QoLSettings` Serialization Omissions & Truncation** ([qol_settings.hpp:85-89](../src/engine/qol_settings.hpp#L85-L89), [qol_settings.cpp:56,67-111](../src/engine/qol_settings.cpp#L67-L111)) | Targeted Refactor | Omits 5 UI flags (incl. `widescreen_canvas_426x240`); no format version; unvalidated `char` -> enum casts; unclamped volumes; silent success on EOF/write error. |
| **H6** | **`AudioSynth::stop_track()` Desyncs `AudioEngine::current_track_` & Audio Callback Allocations** ([audio_engine.cpp:62](../src/engine/audio_engine.cpp#L62), [audio_synth.cpp:153,549,944,962](../src/engine/audio_synth.cpp#L944-L963)) | Targeted Refactor | `stop_track()` on fade-out leaves `AudioEngine::current_track_` stale so replaying the same track no-ops; main thread allocates `std::vector` while holding `recursive_mutex` shared with SDL audio thread. |
| **H7** | **`PixelSurface` Negative `actual_x` Row Wrap & Raw-Pointer Height `240`** ([pixel_surface.hpp:24-45](../src/ui/pixel_surface.hpp#L24-L45), [font.cpp:167,173](../src/ui/font.cpp#L167-L173)) | Quick Win | `actual_x < 0` with `actual_y > 0` aliases onto the previous scanline instead of clipping; raw overloads hardcode height `240` and compute `pitch * 240` as `int`. |
| **H8** | **UI Rendering Bugs: Missing `'|'` Glyph, `BattleFX` Swapped `0x10`/`0x40`, Overlapping Widescreen Sidebars** ([font.cpp:103-105](../src/ui/font.cpp#L103-L105), [battle_fx.cpp:190-230](../src/engine/battle_fx.cpp#L190-L230), [renderer.cpp:119-122,227-401](../src/engine/renderer.cpp#L227-L401), [game_app.cpp:707,747](../src/core/game_app.cpp#L746-L749)) | Quick Win / Targeted | `font_8x8` stops at ASCII `95`, making `'|'` slider bars blank; Fire/Lightning masks swap in `BattleFXManager`; `render_widescreen_sidebars` overlaps 480x270 playfield (`341..367`) and `4:3` HUD passes stride `256` on a `480`-wide buffer. |
| **H9** | **Input Collisions (`ESC`, `B`, `TAB`) & `IntroEngine::CUSTOM_CONFIG` Drift** ([game_app.cpp:118,185,356,512,528](../src/core/game_app.cpp#L118-L121), [intro_engine.cpp:205,222,274](../src/core/intro_engine.cpp#L205-L292)) | Quick Win | `ESC` unconditionally exits app before menus see `CANCEL`; `B` triggers Dash + Battle + World Map; `TAB` triggers Turbo + Menu; `IntroEngine` cycles CRT `% 4` (vs `7`) and omits `controller_prompt_style` and `START`. |
| **H10** | **Combat Gaps: Unchecked Public `execute_*`, Mid-Turn Status Bypass, Unenforced `CONFUSE`/Monster `BLIND`/`SILENCE`, Unarmed `0xFF` 100% Crit, `SpellInventory::assign` Tier Mismatch** ([battle_engine.cpp:715,918,926,1535-1561](../src/core/battle_engine.cpp#L918-L928), [combat_formulas.cpp:49-50,73,78](../src/core/combat_formulas.cpp#L49-L50), [battle_ai.cpp:49,80](../src/core/battle_ai.cpp#L49-L95), [spell_inventory.cpp:26-79](../src/core/spell_inventory.cpp#L26-L79)) | Targeted Refactor | Public `execute_*` lack `< 4` bounds; `MAGIC` casts with 0 MP and ignores `STONE`/`SLEEP`/`PARALYSIS`; `CONFUSE`, monster `BLIND`/`SILENCE`, and boss flee immunity (`id >= 119`) are bypassed; Purist unarmed (`0xFF`) crits 100%; weapon/armor raw IDs `32,34` collide in `execute_item_use`. |
| **H11** | **Shop/Equip Bugs: `shop_id == 0` & `100..113` Fallback, `buy_item` Silent Failure & `uint32_t` Overflow, `calculate_armor_diff` Slot 0 Wipe, `trade_equipment_slots` Dual-Equip** ([shop_engine.cpp:55,380,415,506](../src/core/shop_engine.cpp#L54-L62), [map_engine.cpp:98-149](../src/core/map_engine.cpp#L98-L149), [equipment_manager.cpp:146-180,244-257](../src/core/equipment_manager.cpp#L146-L180)) | Quick Win / Targeted | Out-of-range shop IDs fall back to Weapon Shop; `BUY_CONFIRM` ignores `buy_item() == false` at 99 stock; missing `uint64_t` overflow guard; previewing unequipped armor slot overwrites slot 0 Body Armor; trading allows 2 weapons/armors equipped at once. |
| **H12** | **World/Quest Bugs: `bank_00[0x2CC0 + map_id]` OOB, `tele_id & 0x3F` Overread, Missing Canoe Transitions, Chest Item Wipe/4x Dup, `setup_map_npcs` Ignores `save_data.game_flags`, 5 Missing `TalkHandler`s, `IF_EVENT` Flag Collision** ([map_engine.cpp:89,386,486,536](../src/core/map_engine.cpp#L89-L93), [teleport_resolver.cpp:10-13](../src/core/teleport_resolver.cpp#L10-L13), [quest_engine.cpp:66-405,479-585,331](../src/core/quest_engine.cpp#L479-L585), [camping_system.cpp:173](../src/core/camping_system.cpp#L173-L180)) | Targeted Refactor | `map_id >= 64` OOB; `0x3F` reads Exit table instead of 32 entrances (`0x1F`); chest overload 1 overwrites `NUNCHUCK`/`CLOTH` (`0`) & destroys loot when full while overload 2 duplicates to all 4 heroes & writes `key_items[18..27]`; dead/stoned heroes can cast field spells. |
| **H13** | **`DataLoader::decompress_standard_map` Unbounded Final RLE Run & `package_release.ps1` Broken Paths** ([data_loader.cpp:690-714](../src/data/data_loader.cpp#L690-L714), [package_release.ps1:30-68](../scripts/package_release.ps1#L30-L68)) | Quick Win | Missing `std::min(count, 4096 - out.size())` clamp + 3 MB redundant bank copying; `package_release.ps1` hardcodes `w64devkit`, single-config exe path, and `../FF1Disassembly` instead of `FinalFantasyDisassembly_v1_0`. |

### Medium (Design Regrowth, Performance, Duplication, Coupling & Standards Hygiene)

- **M1 â€” `BattleTurnQueue` Dead Production Code & Reverse Header Coupling:** [battle_turn_queue.hpp](../src/core/battle_turn_queue.hpp) is only called in tests while `BattleEngine::build_initiative_queue` reimplements it; `battle_ai.cpp` and `battle_turn_queue.cpp` include `battle_engine.hpp` for `ActiveMonster`, and `battle_engine.hpp:11` pulls `crt_pipeline.hpp`/`audio_engine.hpp` via `qol_settings.hpp`.
- **M2 â€” `state/` <-> `core/` Circular Dependency & Silent Load Swallowing:** [save_system.cpp:2](../src/state/save_system.cpp#L2) includes `core/spell_inventory.hpp` while `spell_inventory.hpp:4` includes `save_system.hpp`; `DataLoader` and `MapLoader` silently return `true` when banks/tables fail to load ([data_loader.cpp:79,389,789,868](../src/data/data_loader.cpp#L771-L869), [map_loader.cpp:188,225](../src/data/map_loader.cpp#L180-L226)).
- **M3 â€” `CRTPipeline` Frame-Time Waste & Missing Flat Scanlines:** Recomputes `LottesScanLUT`/`LottesPixLUT`/`GeomBeamLUT` (`exp`/`exp2`) every frame, uses `x % 3` division and per-pixel `std::floor` in 6 inner loops, skips scanline gaps in flat modes, and casts `int(width * height)` before `size_t` ([crt_pipeline.cpp:438,456-467,639-706,827-835](../src/engine/crt_pipeline.cpp#L438-L467)). *(All 6 `#pragma omp parallel for` loops are thread-safe.)*
- **M4 â€” Heavy View & Domain Duplication:**
  - 6 diverging party HP/status card implementations across `renderer.cpp`, `battle_renderer.cpp`, and `menu_renderer.cpp`.
  - Parallel `ConfigMenu` state machines (`menu_engine.cpp` vs `intro_engine.cpp`) and renderers (`menu_renderer.cpp` vs `intro_renderer.cpp`).
  - `triage_helper.hpp` ([lines 101,118](../src/core/triage_helper.hpp#L101-L118)) uses `CUR2=48 / CUR3=96` vs `CampingSystem` (`50 / 100`) and skips `STONE`/`SILENCE` checks; `MenuEngine::MAGIC_MENU` checks wrong IDs (`28` `SLP2` / `27` `AMUT`) for `WARP`/`EXIT` ([menu_engine.cpp:491,522](../src/core/menu_engine.cpp#L491-L522)).
  - `ShopEngine` duplicates `lut_SpellTierPrices`, repeats 6-branch consumable switching 6x, and disagrees on Caravan `BOTTLE` price (`50000` vs `40000`).
- **M5 â€” `InputManager` Multi-Binding Edge Bugs, `AudioSynth` Duty/Sawtooth Bugs & `ModLoader` Case Sensitivity:** `InputManager::was_just_pressed(InputKey)` fires falsely when a second alias key is pressed while the first is held ([input_manager.cpp:158-177](../src/engine/input_manager.cpp#L158-L177)); `AudioSynth` restricts `sq2` to duty `0`/`1` and gates VRC6 sawtooth on `tri_.gate` while reading `sq2_` ([audio_synth.cpp:997,1010-1013](../src/engine/audio_synth.cpp#L997-L1013)); `ModLoader` catches `...` and returns `true` with case-sensitive `.png`/`.wav` checks ([mod_loader.cpp:9-42](../src/engine/mod_loader.cpp#L9-L42)).
- **M6 â€” Map/Quest State Edge Cases:** `check_encounter` turns peaceful maps (`rate == 0`) into 8/256 battle zones ([map_engine.cpp:855-863](../src/core/map_engine.cpp#L855-L863)); `pending_exit_prompt_` leaves `player_x/y` desynced ([map_engine.cpp:533,645](../src/core/map_engine.cpp#L645-L653)); `warp_stack_` is lost on Save/Load; bosses clear flags *before* battle outcome and `game_app.cpp:616` checks `cur_map == 60` (Caravan) instead of `59` (Chaos Chamber); `CutsceneEngine` wraps final-frame subtitles back to index `0` ([cutscene_engine.cpp:42](../src/core/cutscene_engine.cpp#L42)); `IntroEngine` gives `RED_MAGE` 0 Tier-1 MP ([intro_engine.cpp:475](../src/core/intro_engine.cpp#L475)).
- **M7 â€” Transitive Header Reliance & Compiler Narrowing:** Missing `<algorithm>`, `<cstdio>`, `<array>`, `<cstdint>` in `save_system.cpp`, `data_loader.{hpp,cpp}`, `map_loader.hpp`; `nes_constants.hpp` unused by `data_loader.cpp` / `map_loader.cpp`; 62 MSVC `C4242`/`C4244` narrowing conversions in `crt_pipeline.cpp`, `map_engine.cpp`, `battle_engine.cpp`, `equipment_manager.cpp`, `game_app.cpp`, `menu_renderer.cpp`.

### Low (Style, Ergonomics, Build Boilerplate & Docs/Repo Polish)

- **L1:** `game_app.cpp:180` sets `dialogue_msg_timer_ = 2.0f` (2 frames / 33ms instead of `120` frames / 2s); `game_app.cpp:573` hardcodes `minigame_.move_tile(14)` on Confirm; gold cap (`999,999`) enforced in shops but omitted in battles and 15-puzzle.
- **L2:** `BattleEngine` resets omit `reward_exp_`, `reward_gp_`, `party_defend_buff_`, `anim_state_` (`start_battle`), and `surprise_` (`process_turn`); `combat_formulas.cpp:240,280` has `luck == 0` un-fleeable bug and `level + 1` pre-guard wrap; `MapEngine` overworld wrap `(x + width_) % width_` fails for `x < -256`.
- **L3:** `AssetResolver` allocates ~37 strings per call, matches directories via `exists()`, and opens `std::string` paths instead of `std::filesystem::path`; `UIRenderer::clear` ignores sub-surface bounds; `FrameTimer::begin_frame` drifts by `now`; `AutoMap::count_visited` can use `std::popcount`; `generate_icon.py` omits 48x48/256x256 icon sizes; `app.manifest` omits UTF-8 `<activeCodePage>`.

---

## 5. Test Suite, Build System & Repo/Docs Hygiene Assessment

### 5.1 Test Suite Quality & Structural Gaps
- **`NDEBUG` Assertion Masking (Critical Process Gap):** All 35 test files rely on `<cassert>`, **31 without `#undef NDEBUG`**, and **0** use explicit runtime checks (`if (...) return 1;`). In Release builds, 31 tests become silent pass-throughs.
- **Test Code Hygiene:** 9 test files re-define `SDL_MAIN_HANDLED` without `#ifndef`, generating `C4005` warnings against `CMakeLists.txt:8`. Several tests write `.sav`/`.dat` artifacts to the current working directory.
- **Untested / Thinly Tested Areas:** Zero dedicated tests exist for `GameApp` scene lifecycle (`T` warm reset, `GAME_OVER`, suspend resume), negative/corrupt `.sav` / `ff1_config.dat` / truncated ROM inputs, `DialogueEngine` pagination edge cases, `BattleAI` chaos/status behavior, or `MiniGameEngine` solvability.

### 5.2 Build System (`CMakeLists.txt`) & Repo Hygiene
- [CMakeLists.txt:170-486](../CMakeLists.txt#L170-L486) repeats ~315 lines of 7-line test-registration boilerplate (and redundantly links `SDL2::SDL2-static` 36 times despite `PUBLIC` linkage on `ff1_core`).
- OpenMP flags (`-fopenmp` on all non-MSVC compilers) and MSVC `/utf-8` are unguarded; `.clang-format` / `.clang-tidy` / `CMakePresets.json` / CI workflows are absent.
- **Repo Root Clutter:** [.editorconfig](../.editorconfig) is 0 bytes; 7 leftover compiler object files (`*.obj`, ~3.2 MB) sit untracked in `ff1_cpp/`; [.gitignore](../.gitignore) omits `ff1_config.dat`.
- **Documentation Drift:** [CONTROLS.md](../CONTROLS.md), [README.md](../README.md), [docs/ROADMAP.md](../docs/ROADMAP.md), [docs/QOL_SPECIFICATION.md](../docs/QOL_SPECIFICATION.md), [docs/SPELLS_REFERENCE.md](../docs/SPELLS_REFERENCE.md), and [docs/SFX_REFERENCE.md](../docs/SFX_REFERENCE.md) contain widespread drift vs `v1.0.0` (wrong `ESC`/`E`/`F`/`Y` bindings, broken `file:///d:/Users/hoyaj/...` links, wrong ROM filenames/IDs, stale `US-8.*` completion claims, and obsolete spell/file inventories).

---

## 6. Phased, Test-Gated Remediation Roadmap

### Phase 0 â€” Unblock MSVC Build & Restore Honest CI Verification *(1â€“2 Days)*
1. Fix `struct QoLSettings` forward declarations in `menu_renderer.hpp` & `intro_renderer.hpp` (`LNK2019` resolved).
2. Update `test_subsystem_integration.cpp` (`ShopMode::BUY_SELL_EXIT`, `ShopMode::INN_PROMPT`) and replace `<cassert>` across all 35 tests with a lightweight always-on `FF1_EXPECT(...)` macro in `tests/test_harness.hpp` so Release builds cannot mask failures.
3. Reconcile or fix all 19 Debug test failures (starting with real bug `test_qol_phase4`!).
4. Add a `ff1_add_test()` CMake helper + GitHub Actions CI matrix running Debug + Release + ASan CTest.

### Phase 1 â€” Crash, UB, Thread-Safety & Data-Loss Quick Wins *(2â€“3 Days)*
1. Fix `GameApp` member order (`sys_` before `audio_`), delete `AudioEngine`/`InputManager` copy/move hazards, and convert audio mixer settings to `std::atomic`.
2. Add `SaveSystem` `v4` serialization for `shared_bag` & `mana_crystals`, atomic temp-file + rename writes, CRC32 checksum, and strict EOF/range checks; upgrade `QoLSettings` with versioning & enum clamping.
3. Guard `can_class_equip_*` (`c < 12`), `can_class_learn_spell` (`< 64`), `get_skill` (`< 26`), `ShopEngine::restock_all_potions` `uint8_t` wraparound, `PixelSurface` negative `actual_x`, `IntroEngine` null `qol_settings_`, and `map_engine.cpp` `bank_00` bounds.

### Phase 2 â€” Gameplay, Combat, World & UI Integrity *(3â€“5 Days)*
1. Fix combat bugs: `Category::UNDEAD` (`0x08`), monster status skills `66..91`, `0x07` `FAST` vs Heal, temporary in-battle buff storage (stop mutating `save_data`), `STONE` `GAME_OVER`, `LIFE`/`LIF2` dead-target selection, `CONFUSE`/monster `BLIND`/`SILENCE`, and Purist unarmed `0xFF` crit rate.
2. Fix world/quest/shop/equip bugs: `VehicleType` domain check, ROM water/canoe flags, Sarah -> Map `9`, `teleport_resolver` `0x1F` mask, `setup_map_npcs` `game_flags` & shop IDs, chest `0xFF` check & single-copy grant, `EquipmentManager` slot 0 diff & trade multi-equip, `MenuEngine::ITEM_MENU` unified list, `GameApp` `reset_session_state()` & `GAME_OVER` handling, and solvable shuffled 15-puzzle.
3. Fix UI/UX bugs: `font_8x8` `'|'` glyph, `BattleFXManager` `0x10`/`0x40` alignment, `renderer.cpp` widescreen sidebar bounds, `ESC`/`B`/`TAB` input disambiguation, and `CRTPipeline` LUT caching + flat scanlines.

### Phase 3 â€” Hotspot Decomposition, Repo Hygiene & Docs Sync *(4â€“6 Days)*
1. Complete the `BattleEngine` decomposition (`BattleTurnQueue`, `BattleMenuController`, `FormationSpawner`, `SpellEffectResolver`, move FX/billboards out of `BattleRenderer`).
2. Extract `src/ui/hud_widgets` and split `menu_renderer.cpp` & `shop_engine.cpp`; unify `IntroEngine`/`MenuEngine` Config menus and `MapEngine`/`QuestEngine` ROM-driven tables.
3. Clean repo root (remove `*.obj`, populate `.editorconfig`, add `.clang-format`/`.clang-tidy`, fix `package_release.ps1`), and synchronize `README.md`, `CONTROLS.md`, and `docs/*.md` to `v1.0.0`.
