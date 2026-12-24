# NES Final Fantasy 1 - Sound Effects (SFX) Disassembly Reference (`SFX_REFERENCE.md`)

This document is a comprehensive compilation of all sound effect (SFX) routines, APU register configurations, timing data, memory flags, and source code comments found across the authentic NES Final Fantasy 1 disassembly (`bank_09.asm`, `bank_0C.asm`, `bank_0E.asm`, `bank_0F.asm`, `variables.inc`).

---

## 1. Executive Summary of Authentic NES SFX Architecture

In NES Final Fantasy 1:
1. **Audio Driver Ownership**: The music driver lives in `BANK_MUSIC` and executes via `CallMusicPlay` once per frame (60 Hz NTSC / 50 Hz PAL).
2. **Channel Sharing & SFX Priority**:
   - The music engine plays on **Square 1 ($4000–$4003)**, **Square 2 ($4004–$4007)**, **Triangle ($4008–$400B)**, and **Noise ($400C–$400F)**.
   - When a sound effect triggers, the game writes the duration in frames to the variable `sq2_sfx` (RAM `$7E`) or `btlsfx_framectr` (RAM `$94`).
   - The music engine checks `sq2_sfx` / `btlsfx_framectr`: while non-zero, it **suppresses music note updates on Square 2 and Noise**, allowing the SFX to play without interference.

---

## 2. Battle Sound Effects (`bank_0C.asm`)

Battle sound effects are driven by `PlayBattleSFX` (`$BEB8` / `0x33EC8`), updated every frame by `UpdateBattleSFX` (`$BF13` / `0x33F23`), and defined in `data_BattleSoundEffects` (`$BFA4` / `0x33FB4`).

### Battle SFX Dispatch Table
| ID | Label | Disassembly Routine / Trigger | Description & Acoustic Character |
|:---|:---|:---|:---|
| **`$00`** | `@sfx_Magic` | `PreparePlayerMagAttack` (`bank_0C.asm:7817`), `BtlMag_LoadPlayerDefenderStats` | Rising bleeps heard for spell casting, field magic, and healing spells. |
| **`$01`** | `@sfx_EnemyAttack` | `@EnemyAttackingPlayer` (`bank_0C.asm:4444`) | The heavy "boom bash" noise heard when a monster attacks a player physically. |
| **`$02`** | `@sfx_PlayerAttack` | `DoExplosionEffect` (`bank_0C.asm:9128`), `DrawEnemyEffect` | The crisp "chuh" / "cha" slash/impact noise when a player attacks an enemy or when a player is struck with offensive magic. |

### Battle SFX Data & APU Formats
Each entry starts with a 3-byte header:
- `byte 0`: Overall length in frames.
- `byte 1`: Number of 8-byte blocks for Square 2 channel.
- `byte 2`: Number of 8-byte blocks for Noise channel.

Followed by 8-byte frame sequence chunks:
- `bytes 0..4`: Square 2 settings (`$4004` Volume/Duty, `$4005` Sweep, `$4006` Freq Lo, `$4007` Freq Hi + Len, Duration in frames).
- `bytes 5..7`: Noise settings (`$400C` Volume, `$400E` Noise Frequency/Period, Duration in frames).

#### Disassembly Code:
```assembly
data_BattleSoundEffects:
  .WORD @sfx_Magic          ; SFX 0
  .WORD @sfx_EnemyAttack    ; SFX 1
  .WORD @sfx_PlayerAttack   ; SFX 2

@sfx_Magic:
  .BYTE $3C, $01, $01       ; Length: 60 frames ($3C), 1 Sq2 block, 1 Noise block
  .BYTE $FF, $FB, $00, $FB, $32,     $00, $00, $1E
  ;; Square 2: Duty 11 (50%), Vol 15 ($F), Sweep $FB (Upward fast), Freq $FB00, Duration 50 frames ($32)
  ;; Noise: Silenced ($00) for 30 frames ($1E)

@sfx_EnemyAttack:
  .BYTE $0F, $01, $04       ; Length: 15 frames ($0F), 1 Sq2 block, 4 Noise blocks
  .BYTE $00, $00, $00, $00, $01,     $2F, $0E, $03  ; Frame 0..2:   Vol $F ($2F), Freq $0E (Low 'boom')
  .BYTE $00, $00, $00, $00, $01,     $2F, $0A, $06  ; Frame 3..8:   Vol $F ($2F), Freq $0A (Mid impact)
  .BYTE $00, $00, $00, $00, $01,     $2F, $04, $06  ; Frame 9..14:  Vol $F ($2F), Freq $04 (High crunch)
  .BYTE $00, $00, $00, $00, $01,     $00, $00, $01  ; Silence

@sfx_PlayerAttack:
  .BYTE $0C, $01, $04       ; Length: 12 frames ($0C), 1 Sq2 block, 4 Noise blocks
  .BYTE $00, $00, $00, $00, $01,     $2F, $07, $03  ; Frame 0..2:   Vol $F ($2F), Freq $07 ('cha' slice)
  .BYTE $00, $00, $00, $00, $01,     $2F, $0C, $05  ; Frame 3..7:   Vol $F ($2F), Freq $0C ('cha' release)
  .BYTE $00, $00, $00, $00, $01,     $2F, $07, $04  ; Frame 8..11:  Vol $F ($2F), Freq $07 ('cha' tail)
  .BYTE $00, $00, $00, $00, $01,     $00, $00, $01  ; Silence
```

---

## 3. Menu & UI Sound Effects (`bank_0E.asm`, `bank_0F.asm`)

### 1. Menu Confirm / Selection (`PlaySFX_MenuSel` - `bank_0E.asm:6112`)
- **Channel**: Square 2
- **Registers**:
  - `$4004 = %10111010` ($50\%$ duty, decay disabled, fixed volume $10$ / `$0A`)
  - `$4005 = %10111010` (Sweep pitch upward, period 3, shift 2)
  - `$4006 = $40` (Starting pitch frequency $F = \$040$)
  - `$4007 = $00` (High frequency 0)
- **Duration**: `sq2_sfx = $1F` (31 frames = ~516 ms)
- **Used by**: Confirming menu selections, buying items in shops, equipping gear.

### 2. Menu Move / Cursor (`PlaySFX_MenuMove` - `bank_0E.asm:6137`)
- **Channel**: Square 2
- **Registers**:
  - `$4004 = %01111010` ($25\%$ duty, decay disabled, volume $10$ / `$0A`)
  - `$4005 = %10011011` (Sweep pitch upward, period 1, shift 3)
  - `$4006 = $20` (Starting pitch frequency $F = \$020$)
  - `$4007 = $10`
- **Duration**: `sq2_sfx = $10` (16 frames = ~266 ms)
- **Used by**: Moving cursor up/down/left/right in menus, shop catalog navigation.

### 3. Error / Invalid Action Buzzer (`PlaySFX_Error` - `bank_0F.asm:6597`)
- **Channel**: Square 2
- **Operation**: 16-frame synchronous loop (`@Loop`, 1 tone per frame for 16 frames). Silences Square 1 and Noise during execution.
- **Registers per Frame**:
  - `$4004 = %10001100` ($50\%$ duty, decay speed 12, length enabled)
  - `$4005 = %10001001` (Sweep upward pitch, speed 0 / fastest, shift 1 / large steps)
  - `$4006 = $80` (Starting frequency $F = \$080$)
  - `$4007 = $00`
- **Duration**: 16 frames blocking execution (~266 ms).
- **Used by**: Cannot equip item, shop inventory full, insufficient gold, cannot cast spell, empty slot drop.

---

## 4. Dialogue Box & Treasure Chest Sound Effects (`bank_0F.asm`)

### 1. Dialogue Box Opening Sweep (`DialogueBox_Sfx` with `A=$8E` - `bank_0F.asm:5363`)
- **Channel**: Square 2
- **Registers**:
  - `$4004 = $38` ($12.5\%$ duty, volume 8)
  - `$4005 = $8E` (Sweep upward in pitch, speed 0 / fastest, shift 6 / shallow steps)
  - `$4006 = $DC` (Starting frequency $F = \$0DC$)
  - `$4007 = $00`
- **Duration**: `sq2_sfx = 53` frames (~883 ms)

### 2. Dialogue Box Closing Sweep (`DialogueBox_Sfx` with `A=$95` - `bank_0F.asm:5363`)
- **Channel**: Square 2
- **Registers**:
  - `$4004 = $38` ($12.5\%$ duty, volume 8)
  - `$4005 = $95` (Sweep downward in pitch, speed 1, shift 5)
  - `$4006 = $35` (Starting frequency $F = \$035$)
  - `$4007 = $00`
- **Duration**: `sq2_sfx = 37` frames (~616 ms)

### 3. Dialogue Fanfare & Jingle Triggers (`dlgsfx` Flag - `bank_0F.asm:5200`)
- **`dlgsfx = 1`**: Key Item Acquisition Fanfare (Plays Music Track `$54` - "Fanfare / Item Fanfare").
- **`dlgsfx = 2`**: Treasure Chest Open Ditty (Plays Music Track `$58` - "Treasure Chest Ditty").
- **Restore Logic**: When the jingle completes, `music_track` is set to `$81` (done), and the engine restores the previous background music track from `dlgmusic_backup`.

---

## 5. Vehicle & Environmental Sound Effects (`bank_0F.asm`)

### 1. Ship Ocean Waves (`bank_0F.asm:260–277`)
- **Channel**: Noise Channel (`$400C`, `$400E`, `$400F`)
- **Mechanism**: Modulates the noise channel volume according to a triangle waveform derived from `framecounter`:
  $$\text{Volume} = \$30 \mid (\text{triangle\_wave}(0 \dots 7 \dots 0))$$
- **Frequency**: Fixed `$400E = $0A`.
- **Acoustic Character**: Slowly rises and falls, mimicking ocean waves washing against the ship hull.

### 2. Airship Propeller Engine (`bank_0F.asm:253–259`)
- **Channel**: Noise Channel (`$400C`, `$400E`, `$400F`)
- **Mechanism**: Similar to ship waves, but `framecounter` is doubled (`ASL A`), causing the noise modulation to cycle twice as fast.
- **Acoustic Character**: Rapid whirring / droning propeller engine.

### 3. Airship Takeoff / Landing Whoosh (`bank_0F.asm:8163–8175`)
- **Channel**: Noise Channel
- **Registers**: `$400C = $08`, `$400E` sweeps pitch from high to low over the 64-frame ascension/descension animation.

---

## 6. World Map Minimap & Screen Wipe SFX

### 1. Minimap Drawing Buzzer (`Minimap_DrawSFX` - `bank_09.asm:4771`)
- **Channel**: Square 2
- **Registers**:
  - `$4015 = $02` (Silences all channels except Square 2)
  - `$4004 = %00110110` ($12.5\%$ duty, volume 6)
  - `$4005 = $7F` (Sweep disabled)
  - `$4006 = $60` (Fixed pitch frequency $F = \$060$)
  - `$4007 = $00`
- **Acoustic Character**: Re-triggered every frame while drawing the 256x256 minimap tiles; phase resets each frame create a rapid buzzing hum.

### 2. Screen Wipe Sound Effect (`bank_0F.asm:5590–5668`)
- **Channel**: Square 1 (`$4000`, `$4002`, `$4003`)
- **Frequency**: Dynamically updated each frame as $F = -N \times 8$, where $N$ is the number of currently visible scanlines during curtain wipe transitions.

---

## 7. Complete Music & Jingle Track ID Table (`music_track` / `$4B`)

| Track ID (Hex) | Title / Scene | Disassembly References |
|:---|:---|:---|
| **`$00`** | Silence / Stop Music | Everywhere |
| **`$40`** | Prelude / Crystal Theme | Title screen, Intro story |
| **`$41`** | Opening / Bridge Theme | Crossing the bridge north of Conelia |
| **`$42`** | Town Theme | Conelia, Pravoka, Elfland, Melmond, Crescent Lake, Gaia, Onrac |
| **`$43`** | Castle Theme | Conelia Castle, Elfland Castle, Northwest Castle |
| **`$44`** | Overworld / Main Theme | Walking on overworld map |
| **`$45`** | Ship Theme | Sailing the oceans on the Ship |
| **`$46`** | Airship Theme | Flying the Airship |
| **`$47`** | Dungeon Theme | Earth Cave, Ice Cave, Waterfall, Marsh Cave |
| **`$48`** | Volcano / Mt. Gurgu Theme | Mt. Gurgu |
| **`$49`** | Sunken Shrine / Sea Shrine | Sunken Shrine |
| **`$4A`** | Floating Castle / Flying Fortress | Flying Fortress |
| **`$4B`** | Temple of Fiends | Temple of Fiends (Present & Past) |
| **`$4C`** | Standard Battle Theme | Normal battle encounters |
| **`$4D`** | Boss Battle Theme | Fiends (Lich, Kary, Kraken, Tiamat), Garland |
| **`$4E`** | Victory Fanfare | Battle victory screen |
| **`$4F`** | Game Over / Requiem | All heroes slain in battle |
| **`$50`** | Ending Theme (Epilogue) | Final epilogue scroll |
| **`$51`** | Menu Theme | Party Main Menu (`EnterMainMenu`) |
| **`$52`** | Shop Theme | Weapon, Armor, Item, and Magic shops |
| **`$53`** | Clinic / Revive Jingle | Church / Clinic revival |
| **`$54`** | Fanfare / Key Item Fanfare | Key Item chest, Bahamut promotion, Lute, Crown |
| **`$55`** | Inn Rest / Sleep Jingle | Sleeping at the Inn |
| **`$56`** | Save / Tent / Cabin Jingle | Camping with Tent/Cabin/House on Overworld |
| **`$57`** | Level Up Jingle | Hero gains a level |
| **`$58`** | Treasure Chest Ditty | Opening standard treasure chest |
| **`$59`** | Chaos Final Boss Theme | Final battle against Chaos |
| **`$81`** | Jingle Complete Signal | Set by music engine when one-shot jingle finishes |

---

## 8. Summary of Audio Disassembly Quirks & Known Bugs

1. **Battle Screen Shake SFX Duration Quirk (`bank_0C.asm:9992–9994`)**:
   - The enemy physical attack sound (`@sfx_EnemyAttack`) defines 3 frames of low pitch, 6 frames of mid pitch, and 6 frames of high pitch.
   - *However*, because the authentic NES game does not call `UpdateBattleSFX` while executing the blocking `BattleScreenShake` loop, the low pitch noise ($400E = \$0E$) sustains longer on real hardware than the data table indicates, creating the classic deep bass thud.
2. **Player Spell Casting SFX Delay Quirk (`bank_0C.asm:7816–7818`)**:
   - In NES FF1, `PlayBattleSFX` for magic is called immediately when the command begins, playing before the character walks forward to cast.
3. **Triangle Linear Counter Silence Quirk (`bank_0F.asm:6619–6620`)**:
   - When silencing audio for `PlaySFX_Error`, the game writes `$30` to `$4008` (linear counter reload) but omits writing to `$400B`, which on NES hardware causes the triangle channel to take up to 12 frames to fully decay rather than cutting off immediately.
