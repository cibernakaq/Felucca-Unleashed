# Sound Design Cookbook — Vol 3A: Wavetable, Vitalis & Surge (`8` Engines)

Prev: [Vol 2 — FM, PD & Organ](02_fm_pd_organ_cookbook.md) | [Cookbook Hub](00_sound_design_cookbook_hub.md) | Next: [Vol 3B — Vector, Strings & Chip](03b_vector_strings_chip_cookbook.md)

Eight modern spectral, wavetable, hybrid, and morphing synthesizers (`WAVE`, `DWAVE`, `SURGE`, `VITALIS`, `HYBRID`, `WSEQ`, `VECTOR`, `SEEDS`). Use `EDIT > WAVE+`, `EDIT > VITALIS`, and `Sound Lab` to sculpt waveforms directly on screen.

| Engine | Poly | Signature Character | Deep Pages & Highlights |
| --- | --- | --- | --- |
| **`#29 WAVE`** | 32 | 32 tables (PPG + Surge XT) + `PPG-24dB`/`DIODE` | `WAVE+` 3D waterfall, `WaveDraw` (32-pt), `SpecDraw` (16-harm) |
| **`#49 DWAVE`** | 32 | DUELL harmonic wavetable + `USR1..3` | 192 `/data/wavetables/` `.wt`/`.wav` slots, phase warp, sync |
| **`#53 SURGE`** | 16 | Surge XT 6-mode synth (`CLAS`..`WTBL`) | Simper ZDF SVF + `120` built-in Surge XT presets |
| **`#61 VITALIS`** | 16 | 256-pt Real IFFT spectral warp synth | `8` spectral morphs, `9` warps (`FM_OSC`/`RM_OSC`), `Audio → WT` |
| **`#47 HYBRID`** | 16 | Stallion 3-osc × 10 modes + dual filter | 16-slot matrix + 4 macros (`M1..M4`), 33 patches |
| **`#17 WSEQ`** | 32 | Crossfading multi-step wave sequencer | `1/32..BAR` rates, `FWD`/`BACK`/`PING`/`ONCE` loops |
| **`#22 VECTOR`** | 32 | 4-corner `A/B/C/D` XY vector synth | Auto `MOVE` orbit + joystick `X`/`Y` morph |
| **`#57 SEEDS`** | 16 | 4-seed `A→B→C→D` waypoint morph | `ADD`/`RM`/`FM`/`HYBRD` topologies, `SCATTR`, `DUST`, `FEEDB` |

---

## 1. `#29 WAVE` — Super-`WAVE` PPG+ Wavetable (32v)
**`EDIT 1:`** `TABL`, `POS`, `DTN`, `SUB` | **`EDIT 2:`** `CUT`, `RES`, `DRV`, `KTR`

- 🌱 **Simple (Classic PPG Sweep):** Load **`PPG PAD`**; sweep `POS` slowly from `10%` to `85%`, add `DTN = 18 ct`, and warm the highs with `DRV = 24%`.
- 🎛️ **Moderate (Custom `SpecDraw` Choir):** Load **`VOCAL WT`**; open `EDIT > WAVE+`, sculpt 16 harmonic bars in **`SpecDraw`** (or **`WaveDraw`** 32-pt), route `LFO` → `POS`, and add `JUNO (I+II)` + `HALL`.
- 🚀 **Complex (Diode Acid + Stepped PPG):** Load **`DIODE ACID+`**; switch `WAVE+` interpolation to `PPG STEP`, pair `TWIN FLT: DIODE`, map `MOD 40: LFO STEP → E2 (POS)`, and trigger `ARP: INCL`.

## 2. `#49 DWAVE` — DUELL Harmonic + User `.wt` (32v)
**`EDIT 1:`** `TABLE`, `POS`, `BEND`, `SYNC` | **`EDIT 2:`** `STEPS`, `DTN`, `CUT`, `RES`

- 🌱 **Simple (Gritty Sync Growl):** Load **`GROWL BS`** (or any `/data/wavetables/*.wt` slot); push `BEND = 48%` and `SYNC = 36%` over a tight `LP` filter.
- 🎛️ **Moderate (8-Step Digital Arpeggio):** Load **`STEP DIGI`**; set `STEPS = 8`, route `ENV 2 → POS` and `VEL → CUT`, insert `INSERT 1: PHAS8`, and send to `DLY 2 (PING)` + `PLATE`.
- 🚀 **Complex (Dual-Prism Cutoff Warp):** Load **`SX ROTWT`**; layer `ENG B: PRSM` (`LYR`), engage `TWIN FLT: CWARP`, insert `ROTRY`, and drive `MOD 40: KMPX1 → E2 (POS)`.

## 3. `#53 SURGE` — Surge XT Multi-Algo Hybrid (16v)
**`EDIT 1:`** `MODE`, `SHAPE`, `SUB`, `UNIS` | **`EDIT 2:`** `CUT`, `RES`, `DRIVE`, `FLT`

- 🌱 **Simple (Hyper Detuned Lead):** Load **`HYPER SAW`** (`MODE = CLAS`); raise `UNIS = 68%`, `SUB = 32%`, and push `DRIVE = 42%` for mix-ready trance energy.
- 🎛️ **Moderate (Windowed Vocal Pad):** Load **`WINDW VOX`** (`MODE = WINDW`); modulate `SHAPE` with `LFO` (`PERLIN`), add `INSERT 1: TAPE+` → `INSERT 2: WIDE`, and soak in `CLD:ST` reverb.
- 🚀 **Complex (Cutoff-Warp West Coast):** Load **`SX CWARP`** (`MODE = MODRN`); pair `TWIN FLT: CWARP` + `AUDIO FM: FolderADAA (WEST)`, map `MOD 40: ENVF → SHP`, and record `TAPE MOT`.

## 4. `#61 VITALIS` — 256-pt IFFT Spectral Wavetable (16v)
**`EDIT 1:`** `FRAME`, `SPCT M`, `SPCT %`, `WARP M` | **`EDIT 2:`** `WARP %`, `UNISON`, `CUT`, `RES`

- 🌱 **Simple (Shimmering Spectral Glass):** Load **`SPEC GLASS`**; set `SPCT M = HARM`, sweep `FRAME` and `SPCT %` (`35..75%`) with `UNISON = 4` voices.
- 🎛️ **Moderate (Formant Harmonic Designer):** Load **`FORMNT PAD`**; open `EDIT > VITALIS` (or `Sound Lab > VITALIS WT`) to draw **`Wave Lines`** / `64`-bar **`Harmonic Editor`**, set `WARP M = BEND`, add `JUNO (I+II)` + `CLOUD`.
- 🚀 **Complex (Audio-Rate `FM_OSC` Neuro):** Load **`NEURO GRWL`** (or import **`Audio → WT`** into `USR1`); select `WARP M = FM_OSC`, route `MOD 40: MSEG → E1 (FRAME)` + `AFTT → E5 (WARP %)`, and add `OTT`.

## 5. `#47 HYBRID` — 3-Osc × 10-Mode + Dual Filter (16v)
**`EDIT 1:`** `CUT`, `RES`, `FENV`, `PTCH` | **`EDIT 2:`** `M1`, `M2`, `M3`, `M4`

- 🌱 **Simple (Instant Stallion Poly Pad):** Load **`POLY PAD`**; sweep macro `M1` (timbre/detune) and `M2` (brightness) while opening `CUT` smoothly.
- 🎛️ **Moderate (Funky Envelope Bass):** Load **`FUNK BASS`**; dial `FENV = +36`, map `VEL → M1` and `LFO → CUT`, insert `INSERT 1: COMP` + `TDRV`, and keep `REV` tight (`ROOM`).
- 🚀 **Complex (Dual-Filter Matrix Lead):** Load **`LADDR LEAD`**; stack `ENG B: FM2` (`XFM`), engage `TWIN FLT: OBX24` (`PARA`), and route `MOD 40: TIDES 2 (LOOP) → M1..M2`.

## 6. `#17 WSEQ` — Crossfading Wave Sequencer (32v)
**`EDIT 1:`** `SEQ`, `RATE`, `XFADE`, `LOOP` | **`EDIT 2:`** `START`, `PITCH`, `CUT`, `RES`

- 🌱 **Simple (Rhythmic Fifth Stab):** Load **`FIFTH STAB`**; pick `RATE = 1/8`, `XFADE = 24%` for crisp rhythmic steps, or `96%` for smooth evolving swells.
- 🎛️ **Moderate (Ping-Pong Vocal Groove):** Load **`VOX STEPS`**; set `LOOP = PING`, `RATE = 1/16`, add `DLY 3 (RE-201 H1+3)` synced to tempo, and widen with `INSERT 1: CHOR`.
- 🚀 **Complex (Polyrhythmic Step Matrix):** Load **`DORIAN RUN`**; run `WSEQ` at `8T` inside `ARP: POLY` (`1/8`), map `MOD 40: LFO2 → E3 (XFADE)`, and pan via `ORBIT360`.

## 7. `#22 VECTOR` — 4-Corner XY Vector Synth (32v)
**`EDIT 1:`** `A`, `B`, `C`, `D` | **`EDIT 2:`** `X`, `Y`, `MOVE`, `CUT`

- 🌱 **Simple (Living Vector Sweep):** Load **`VS PAD`**; dial `MOVE = 48%` for automatic XY orbiting across waves `A..D`, and open `CUT` gradually.
- 🎛️ **Moderate (Tactile Joystick Choir):** Load **`CHOIR VS`**; map `SAVE > XYZ PAD` (`CC 85/86`) → `X`/`Y` (`E5`/`E6`) in `MOD 40`, add `INSERT 1: PHAS8`, and wash in `SHIMR` reverb.
- 🚀 **Complex (Dual-Orbit Vector Cloud):** Pair `ENG B: WTBL` (`LYR`, `COAR +12`), enable `TWIN FLT: ZPLAN`, link `MOD 40: PADX → CUT2`, and morph corners with `WAYPNTS`.

## 8. `#57 SEEDS` — 4-Seed `A→B→C→D` Waypoint Synth (16v)
**`EDIT 1:`** `MORPH`, `TOPO`, `SCATTR`, `DUST` | **`EDIT 2:`** `TONE`, `RES`, `FEEDB`, `WAVE`

- 🌱 **Simple (Sparkling Waypoint Pad):** Load **`MORP PAD`**; sweep `MORPH` across seeds `S0..S3` with `TOPO = HYBRD` and `DUST = 28%` for organic harmonic shimmer.
- 🎛️ **Moderate (Woody RM Pluck):** Load **`WOOD PLK`**; switch `TOPO = RM`, set `WAVE = TRI`, raise `SCATTR = 36%` for subtle woody spread, and send to `DLY 2 (ANLG)` + `PLATE`.
- 🚀 **Complex (Self-Oscillating Seed Void):** Load **`VOID PAD`**; push `FEEDB = 54%`, route `MOD 40: CYCLE → E1 (MORPH)` + `LFO1 (PERLIN) → E3 (SCATTR)`, and add `CLD:SP` reverb.

---

## Quick Wavetable & Spectral Pairings

| Target Vibe | Layer / Sequence Setup | Key `MOD 40` / `FX` Trick |
| --- | --- | --- |
| **Spectral Glass Cathedral** | `T1: #61 VITALIS` + `T2: #57 SEEDS` (`MORP PAD`) | Route `SPCT M = SHEPRD` + `CLD:SP` reverb |
| **Surge + PPG Bass/Lead** | `T1: #53 SURGE` (`SX REESE`) + `T2: #29 WAVE` | Sync `STEP` pattern on `T2` with `TAPE+` + `SCMP` |
| **Vector Motion Score** | `T1: #22 VECTOR` + `T2: #17 WSEQ` (`VOX STEPS`) | Drive `T1 X/Y` from `XYZ PAD` (`CC 85/86`) |

> **Try this:** In **`VITALIS`** (`Sound Lab > VITALIS WT`), convert any sample via **`Audio → WT`** (`Vocode` mode) into `USR1`, then warp it with **`WARP M = SQUEEZ`**!

---

Prev: [Vol 2 — FM, PD & Organ](02_fm_pd_organ_cookbook.md) | [Cookbook Hub](00_sound_design_cookbook_hub.md) | Next: [Vol 3B — Vector, Strings & Chip](03b_vector_strings_chip_cookbook.md)
