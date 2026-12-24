# Final Fantasy I (NES C++ Modern Port) — Player Manual & Controls Reference

Welcome to the definitive modern C++20 port of **Final Fantasy I (NES)**. This manual provides a full breakdown of input controls across Keyboard and Gamepads, interface shortcuts, gameplay mechanics, and customization options.

---

## 🎮 Quick Start & Input Mapping

The engine supports full simultaneous **Keyboard** and **DirectInput / XInput Gamepad** controls with real-time controller prompt glyph switching (Xbox, PlayStation, Nintendo).

### 1. Primary Game Controls

| Action | Keyboard | Xbox Controller | PlayStation | Nintendo Switch |
| :--- | :--- | :--- | :--- | :--- |
| **Move Up** | `W` or `Up Arrow` | `D-Pad Up` / `Left Stick Up` | `D-Pad Up` / `L-Stick Up` | `D-Pad Up` / `L-Stick Up` |
| **Move Down** | `S` or `Down Arrow` | `D-Pad Down` / `Left Stick Down` | `D-Pad Down` / `L-Stick Down` | `D-Pad Down` / `L-Stick Down` |
| **Move Left** | `A` or `Left Arrow` | `D-Pad Left` / `Left Stick Left` | `D-Pad Left` / `L-Stick Left` | `D-Pad Left` / `L-Stick Left` |
| **Move Right** | `D` or `Right Arrow` | `D-Pad Right` / `Left Stick Right` | `D-Pad Right` / `L-Stick Right` | `D-Pad Right` / `L-Stick Right` |
| **Confirm / Talk / Inspect** | `Space` / `Enter` / `Z` | `A` Button | `Cross (X)` Button | `B` Button |
| **Cancel / Back** | `Escape` / `Backspace` / `Delete` / `X` | `B` Button | `Circle` Button | `A` Button |
| **Main Menu / Pause** | `M` | `Start` / `Menu` | `Options` | `+` Button |
| **Turbo Fast-Forward (3x) / Select** | `Tab` | `RB` / `Back` | `R1` / `Share` | `R` / `-` |
| **Quick HUD Mini-Map (Toggle)** | `N` | `Back` / `View` (Tap) | `Touchpad` / `Share` | `-` Button |
| **Full Cartography Map** | Hold `B` + `Space` / `RShift` | Hold `B` + `Back` | Hold `Circle` + `Touchpad` | Hold `A` + `-` Button |
| **Field Quicksave (Hotkey)** | `F5` (`quicksave.sav`) | — | — | — |
| **One-Touch Party Triage (Auto-Heal)** | `H` | `X` Button | `Square` Button | `Y` Button |
| **Dash Sprint (Hold while moving)** | `B` / `Left Shift` / `Right Shift` | Hold `B` Button | Hold `Circle` Button | Hold `A` Button |

---

## 🗺️ Field, Exploration & Vehicle Dynamics

### Movement & Dash
- **On Foot**: 4-directional grid movement. Holding **Dash/Sprint** (`Shift` / Gamepad `B`) doubles movement velocity through towns, dungeons, and the overworld.
- **Harmful Tiles**: Walking across damaging swamp or volcanic lava tiles inflicts authentic 1 HP step hazard damage. A 2-step post-battle grace period prevents accidental hazard damage immediately upon returning from combat.
- **Poison Step Damage**: Poisoned characters lose 1 HP every step until treated with `PURE` magic or `Pure Potion`.

### Vehicles
- **Sailing Ship**: Board by walking onto the parked vessel at sea or stone docks. Traverses ocean waters. Can only dock at stone port tiles.
- **Canoe**: Automatically used when stepping into rivers, lakes, and streams.
- **Airship**: Unlocked via the `FLOATER` (Levistone). Flies at 2x ground velocity over all landforms (mountains, oceans, forests). Can land exclusively on flat open grassland.

---

## ⚔️ Combat & Battle Engine

### Combat Turn Selection
When entering battle, the 4 party members choose actions in formation order:
1. `[FIGHT]`: Physical attack against a selected enemy group or individual monster.
2. `[MAGIC]`: Select spell tier (1–8) and cast prepared charges.
3. `[DRINK]`: Consume Potions, Pure Potions, or Soft Potions directly from the inventory.
4. `[ITEM]`: Use castable combat gear (weapons and armor inscribed with magic spells) with unlimited charges.
5. `[RUN]`: Attempt to flee the encounter based on character luck and encounter escape tables.

### Battle Shortcuts & Quality-of-Life Controls
- **Auto-Battle Repeat Turn (`R`)**: Repeats all party actions chosen in the prior combat round, expediting routine encounters.
- **Turbo Fast-Forward (`Tab` / Right Bumper)**: Speeds up combat animations and message ticks by `3x`.
- **Smart Retargeting**: In Modern Enhanced mode, attacks targeting monsters that are slain before the hero strikes automatically redirect to the next living foe, preventing "Ineffective!" wasted attacks.

---

## 🎒 Menu & Shopping Systems

### Field Menu (`M` / `Start`)
- **ITEM**: View party consumables and key quest items.
- **MAGIC**: Check spell charges, MP slots, and perform field healing (`CURE`, `HEAL`, `LIFE`, `PURE`, `SOFT`).
- **EQUIP**: Inspect and equip weapons (up to 4) and armors (up to 4) per character.
- **STATUS**: Detailed character metrics, level, EXP to next level, hit rate, and resistances.
- **CONFIG**: Live adjust display modes, audio parameters, volume sliders, CRT scanline profiles, and QoL toggles.

### Shops & Clinics
- **Bulk Purchasing**: Weapon, armor, item, and magic shops support quantity sliders (`Left/Right` to adjust quantity, `Confirm` to buy in bulk).
- **Auto-Restock**: Pressing `R` in item shops instantly tops off party healing potions to maximum capacity.
- **Equip Compatibility Preview**: Browsing armaments displays real-time `[E]` (Can Equip) or `[X]` (Cannot Equip) indicators next to each hero.

---

## 🛠️ Global Hotkeys & Debug Utilities

| Hotkey | Description |
| :--- | :--- |
| `F5` | Quicksave (`quicksave.sav`) |
| `F7` | Cycle CRT Shader Preset |
| `F9` | Trigger Area Monster Battle Simulation |
| `L` | Land Airship (Flat Grasslands Only) |
| `T` | Reset to Title Screen |
| `P` | Trigger 15-Puzzle Mini-Game (Easter egg mini-game from ship) |
| `C` | Replay Opening Bridge Cutscene |
| `M` | Open Field Pause Menu |
| `Escape` | Close active sub-menu (`CANCEL`), or exit game on unobstructed Field |

---

## ⚙️ Gameplay Presets

The game offers four tailored gameplay modes selectable from the Title Screen or Config Menu:

1. **Modern Enhanced (Recommended Default)**:
   - 16:9 expanded widescreen viewport.
   - Smooth battle entrance curtain wipes and map fade transitions.
   - Spatial stereo soundstage for directional attacks and spells.
   - Fixed historical NES bugs (weapon crit ratings, TMPR/SABR/LOCK functionality).
   - Smart retargeting, dash sprint, auto-heal triage, and bulk buying.

2. **Purist 1987 NES**:
   - 100% authentic 1987 NES friction and mechanics.
   - 4:3 canvas with curved vintage CRT simulation.
   - Authentic centered mono audio with authentic Pulse 2 channel stealing.
   - Instant scene cuts (no visual wipes or audio fades).
   - Strict target locking ("Ineffective!" missed attacks on slain foes).
   - Original 1x run speed and authentic disassembly bug accuracy.

3. **Fast-Forward / Grinding**:
   - Accelerated combat execution (2x/4x speed).
   - Auto-repeat battle turn enabled by default.
   - Crisp pixel art rendering without scanlines.

4. **Custom...**:
   - Granular, independent toggles for all 25+ gameplay, audio, display, and UI settings.
