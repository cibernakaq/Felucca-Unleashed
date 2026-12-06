# Sound Design Cookbook — Vol 3B: Vector, Strings, Additive & Chip (`7` Engines)

Prev: [Vol 3A — Wavetable, Vitalis & Surge](03a_wavetable_vitalis_surge_cookbook.md) | [Cookbook Hub](00_sound_design_cookbook_hub.md) | Next: [Vol 4 — MI & Physical Modeling](04_mutable_physical_fauna_cookbook.md)

Seven characterful engines covering phase-shaping formants, 2D wave terrains, divide-down string ensembles, additive partials, and C64/8-bit chiptunes (`VPS`, `TERRAIN`, `STRINGS`, `ENSEMB`, `ADDTV`, `SID`, `LOFI`).

| Engine | Poly | Signature Character | Deep Highlights |
| --- | --- | --- | --- |
| **`#15 VPS`** | 32 | Vector phase-shaping oscillator | `D`/`V` inflection points + `VENV` + `OSC2`/`SUB` |
| **`#21 TERRAIN`** | 32 | 2D wave-terrain orbital scanner | `TERR` surfaces + `RAD`/`ORB` + `X`/`Y` coordinates |
| **`#16 STRINGS`** | 32 | 1970s divide-down string machine | `16'`/`8'`/`4'` registers + lush `ENS` chorus |
| **`#43 ENSEMB`** | 16 | String/Choir/Dark morph + 6-tap ensemble | `MORPH`, `DRIFT`, `TEXT`, 14 presets |
| **`#33 ADDTV`** | 32 | Quantum 8-partial additive synth | `SPCT`, `TILT`, per-partial `DECY`, inharmonic `STRC` |
| **`#23 SID`** | 12 | reSID `6581` / `8580` C64 voice | Combined waves, `SYNC`/`RING`, multi-mode SID VCF |
| **`#3 LOFI`** | 32 | 4-bit/8-bit `WRAM` chip wavetables | `CRSH`, `SWP`, hardware chip `ARP` (`OCT`/`MAJ`/`MIN`) |

---

## 1. `#15 VPS` — Vector Phase Shaping (32v)
**`EDIT 1:`** `D`, `V`, `VENV`, `OSC2` | **`EDIT 2:`** `CUT`, `RES`, `DTN`, `SUB`

- 🌱 **Simple (Vocal Formant Sweep):** Load **`FORMANT PAD`**; sweep `D` (horizontal inflection) and `V` (vertical inflection) for smooth vowel resonances, plus `SUB = 32%`.
- 🎛️ **Moderate (Expressive Sync Lead):** Load **`VPS LEAD`**; raise `VENV = +38` for envelope-driven phase sweep, add `LFO` (`PERLIN`) → `D` (`E1`), and insert `TAPE+` + `DLY (1/8D)`.
- 🚀 **Complex (Dual-Filter Formant Choir):** Load **`VPS CHOIR`**; engage `TWIN FLT: VOWEL` (`PARA`), layer `ENG B: PRSM` (`LYR`, `+12 st`), and route `MOD 40: MSEG → E2 (V)` into `CLOUD`.

## 2. `#21 TERRAIN` — 2D Wave-Terrain Orbital Scanner (32v)
**`EDIT 1:`** `TERR`, `RAD`, `X`, `Y` | **`EDIT 2:`** `ORB`, `DRIFT`, `CUT`, `RES`

- 🌱 **Simple (Orbital Crystal Keys):** Load **`CRYSTAL`**; adjust orbit radius `RAD = 54%` and `ORB = 68%` to trace shimmering harmonic ridges across the terrain.
- 🎛️ **Moderate (Drifting Saddle Pad):** Load **`RIPPLE PAD`**; map `SAVE > XYZ PAD` → `X`/`Y` (`E3`/`E4`), set `DRIFT = 42%`, insert `JUNO (I+II)`, and wash in `BDS:VN` reverb.
- 🚀 **Complex (Folded Terrain Chaos):** Load **`TWISTER`**; engage `AUDIO FM: FolderADAA (FOLD)` + `TWIN FLT: COMBB`, map `MOD 40: KOMPLEX → E2 (RAD)`, and capture motion in `TAPE MOT`.

## 3. `#16 STRINGS` — Divide-Down Analog String Machine (32v)
**`EDIT 1:`** `16'`, `8'`, `4'`, `ENS` | **`EDIT 2:`** `CUT`, `RATE`, `SHP`, `RES`

- 🌱 **Simple (Instant 70s Solina):** Load **`SOLINA`**; balance `16' = 48%`, `8' = 100%`, `4' = 72%`, and push `ENS = 96%` for iconic three-oscillator chorus swirl.
- 🎛️ **Moderate (Tape-Aged Cinema Strings):** Load **`TAPE STR`**; soften highs with `CUT = 76`, insert `INSERT 1: VINYL` → `INSERT 2: TAPE+`, and send to `DLY 3 (RE-201 H1+2)` + `HALL`.
- 🚀 **Complex (Layered Brass-String Split):** Run `STRINGS` on `T1` (`PARTS > SPLIT` above `C4`) layered with `ENG B: SAWS` (`VLKY`) and `TWIN FLT: OBX12`, sweeping `CUT` via `AFTT`.

## 4. `#43 ENSEMB` — String / Choir / Dark 6-Tap Ensemble (16v)
**`EDIT 1:`** `REG`, `MORPH`, `TONE`, `DRIFT` | **`EDIT 2:`** `ENS`, `RATE`, `TEXT`, `MIX`

- 🌱 **Simple (Glassy Chamber Choir):** Load **`GLASS CHOIR`**; sweep `MORPH` between string and choir formants, set `DRIFT = 34%`, and dial `ENS = 78%`.
- 🎛️ **Moderate (Slow Dusk Swell):** Load **`DUSK ORCH`**; set `ENV: ATK 56 / REL 84`, route `LFO 2` (`PERLIN`) → `MORPH` (`E2`), insert `ORBIT360`, and send to `FDN8` reverb.
- 🚀 **Complex (Abyssal Afterburner Pad):** Load **`ABYSS PAD`**; add `ENG B: WTBL` (`LYR`, `-12 st`), engage `TWIN FLT: 8P-48` (`SERI`), and latch `FX > AFTER` (30 s FDN tail).

## 5. `#33 ADDTV` — 8-Partial Quantum Additive (32v)
**`EDIT 1:`** `SPCT`, `TILT`, `DECY`, `STRC` | **`EDIT 2:`** `CUT`, `RES`, `DRV`, `SUB`

- 🌱 **Simple (Bell-Like Inharmonic Strike):** Load **`GLASS BELL`**; nudge `STRC = 28%` to stretch partials out of harmonic alignment, with `DECY = 46%` so upper partials fade first.
- 🎛️ **Moderate (Spectral Organ Sweep):** Load **`DRAW ORGAN`**; map `LFO` (`SHAP`) → `TILT` (`E2`) and `VEL → SPCT` (`E1`), add `INSERT 1: ROTRY`, and send to `PLATE` reverb.
- 🚀 **Complex (Wavefolded Additive Harp):** Load **`PLUCK HARP`**; enable `AUDIO FM: FolderADAA (SIN)`, layer `ENG B: PLCK` (`LYR`), and run `ARP: EUCLID` into `DLY 2 (PITCH +12 st)`.

## 6. `#23 SID` — C64 MOS 6581 / 8580 Chiptune (12v)
**`EDIT 1:`** `WAVE`, `PW`, `MOD`, `RATIO` | **`EDIT 2:`** `MODE`, `CUT`, `RES`, `MODEL`

- 🌱 **Simple (Classic 6581 Growl):** Load **`6581 GROWL`**; pick `WAVE = PULSE`, `MODEL = 6581`, sweep `PW` and `CUT` with `MODE = LP` for warm Commodore crunch.
- 🎛️ **Moderate (Ring-Sync Chiptune Lead):** Load **`SYNC LEAD`**; set `MOD = SYN+RNG`, `RATIO = +7 st`, add `LFO` (`16T` rate) → `PW` (`E2`), and run `DLY (1/16)` slapback.
- 🚀 **Complex (Multi-Mode C64 Arp Machine):** Load **`C64 ARP`**; engage `ARP: UP+8` (`1/16`, `GATE 45%`), map `MOD 40: LFO STEP (SEMI) → PITCH`, and crunch with `INSERT 1: DSTR` + `SCMP`.

## 7. `#3 LOFI` — 8-Bit / 4-Bit Wavetable & Chip Arp (32v)
**`EDIT 1:`** `CHIP`, `WAVE`, `DUTY`, `CRSH` | **`EDIT 2:`** `SWP`, `VIB`, `ARP`, `TONE`

- 🌱 **Simple (Game Boy WRAM Bass):** Load **`WAVE BASS`**; set `CHIP = 4BIT`, `WAVE = WRAM`, step `DUTY` through `BAS1`/`SQ25`, and dial `CRSH = 24%`.
- 🎛️ **Moderate (Hardware Chip Arp):** Load **`ARP 8BIT`**; switch `ARP = MAJ` or `MIN`, add `VIB = 36%` and `SWP` upward, then widen with `INSERT 1: JUNO (I)` + `DLY (1/8D)`.
- 🚀 **Complex (Bit-Crushed Dual-Engine Glitch):** Load **`STEP LEAD`**; pair `ENG B: NOIS` (`WRPS`), engage `TWIN FLT: COMB`, trigger `FX > SLICER` (`PAT #17 USER`), and punch `HOLD = FX` `REVERSE`.

---

## Quick Vector, Strings & Chip Pairings

| Target Vibe | Layer / Split Setup | Key `MOD 40` / `FX` Trick |
| --- | --- | --- |
| **Retro Synthwave + Chip** | `T1: #16 STRINGS` (`SOLINA`) + `T2: #23 SID` (`C64 ARP`) | Add `T3: #3 LOFI` (`WAVE BASS`) + `TAPE+` on `T1` |
| **Deep Orchestral Choir** | `T1: #43 ENSEMB` (`ABYSS PAD`) + `T2: #15 VPS` | Send both to `FDN8` + `FX > AFTER` (`30s` hold) |
| **Organic Orbital Chimes** | `T1: #21 TERRAIN` (`CRYSTAL`) + `T2: #33 ADDTV` | `ARP: EUCLID` + `DLY 2 (PITCH +12 st)` |

> **Try this:** Switch **`#23 SID`** between `MODEL = 6581` (warm nonlinear grit) and `8580` (clean tight resonance) on **`6581 GROWL`** while sweeping `CUT`!

---

Prev: [Vol 3A — Wavetable, Vitalis & Surge](03a_wavetable_vitalis_surge_cookbook.md) | [Cookbook Hub](00_sound_design_cookbook_hub.md) | Next: [Vol 4 — MI & Physical Modeling](04_mutable_physical_fauna_cookbook.md)
