# Sound Design Cookbook — Vol 1A: VA Polysynths (`8` Engines)

Prev: [Cookbook Hub](00_sound_design_cookbook_hub.md) | [Cookbook Hub](00_sound_design_cookbook_hub.md) | Next: [Vol 1B — VA Bass & Acid](01b_va_bass_acid_cookbook.md)

Eight classic and nonlinear virtual-analog polysynths from `VA/PLY` (`ANALOG`, `VA PRO`, `P5 REV4`, `P600`, `PROPHET`, `RODEO`, `MARE`, `JUNO`). Watch the live Bode plot on `EDIT > FILTER` as you sweep `EDIT 1` / `EDIT 2`.

| Engine | Poly | Signature Character | Deep Pages & Highlights |
| --- | --- | --- | --- |
| **`#0 ANALOG`** | 32 | Dual VA osc + sub/PWM + 6-mode VCF | `EDIT > FILTER` (`LP`/`BP`/`HP`), 48 OSS presets |
| **`#56 VA PRO`** | 16 | Nonlinear WDF/TPT Tri-VCO VA + 8 filter models | `VA PRO+` **`PG 1..4`** (`1:WDF`, `2:FLT`, `3:VCO3`, `4:TRIO`), **36 presets** |
| **`#32 P5 REV4`** | 16 | Switchable `SSI` (Rev 1/2) vs `CURTIS` (Rev 3/4) | `P5 OSC`, `P5 FLT`, `P5 ENV`, `P5 MOD` |
| **`#48 P600`** | 8 | Dual CEM3340 + Curtis CEM3372 ladder | `OSC2`, `POLYMOD` (`PM D2`), `LFO B`, `EXTRAS 2` (`12/24 dB`) |
| **`#24 PROPHET`** | 16 | Dual-osc Poly-Mod + hard sync | Curtis 4-pole ladder, 14 presets |
| **`#44 RODEO`** | 32 | OB-Xa/OB-8 dual-VCO + 6-mode Simper SVF | Sync/X-Mod, `MORPH` SVF, 35 presets |
| **`#45 MARE`** | 16 | 4-VCO Matriarch + dual stereo TPT ladder | `STER`/`PARA`/`SERI`/`SPLT`, 33 presets |
| **`#26 JUNO`** | 16 | Calibrated DCO + sub + IR3109 OTA + HPF | `Sound Lab > JN-80` (`VCA`, `VCF INV`, Dual-BBD `I/II/I+II`) |

---

## 1. `#0 ANALOG` — Dual-Oscillator VA (32v)
**`EDIT 1:`** `WAVE`, `DTN`, `MIX`, `NOIS` | **`EDIT 2:`** `CUT`, `RES`, `DRV`, `KTR`

- 🌱 **Simple (Tape Synth Brass):** Load **`BRASS`**; set `WAVE = SAW`, `DTN = 16 ct`, `CUT = 68`, and `DRV = 28%` for instant warm poly brass.
- 🎛️ **Moderate (Breathing PWM Pad):** Load **`PWM STR`**; raise `ENV: ATK 34 / REL 76`, route `LFO` (`PERLIN`, `LFO DELAY TIME = 35%`) → `CUT`, add `INSERT 1: JUNO (I+II)` and `HALL` reverb.
- 🚀 **Complex (Dual-Slope Bode Stack):** Layer `ENG B: SAWS` (`LYR`, `COAR +12`), enable `TWIN FLT: OBX24` (`PARA`, `LINK TWIN`), map `MOD 40: MSEG → CUT2`, and latch `ARP: STRUM`.

## 2. `#56 VA PRO` — Nonlinear WDF / TPT Tri-VCO VA (16v)
**`EDIT 1:`** `SHAPE`, `OSC2`, `DET/SY`, `SUB/NZ` | **`EDIT 2:`** `CUT`, `RES`, `DRIVE`, `MODEL` | **`VA PRO+` (`PG 1..4`):** `1:WDF`, `2:FLT`, `3:VCO3`, `4:TRIO`

- 🌱 **Simple (Thick 3-Osc Mono Bass):** Load **`MINI 3X`**; keep `MODEL = WDF-LAD`, nudge `VA PRO+ > 2:FLT > BASS` (`68`) and `1:WDF > WDFDRV` (`32`), and sweep `CUT` for weighty Minimoog-style three-oscillator punch.
- 🎛️ **Moderate (Liquid Morph Tri-Pad):** Load **`OB TRIAD`** (`MODEL = ST-MRPH`); in `VA PRO+` set `1:WDF > MORPH = -48`, `4:TRIO > V2 SHP = 88`, `3:VCO3 > V3 ST = +12` (`V3 DTN = +10`), route `LFO 2` (`PERLIN`) → `CUT` in `MOD 40`, and add `INSERT 1: JUNO (I+II)` + `HALL`.
- 🚀 **Complex (Ring-Mod WDF Bell Matrix):** Load **`RING WDF`** (`MODEL = K35-SK`, `4:TRIO > X-MOD = RM 52`, `3:VCO3 > V3 ST = +19`); stack `TWIN FLT: COMBB` (`SERI`), map `MOD 40: AFTT → WDFDRV` and `VCA (LFO1 × VEL) → E1`, and record 2 bars in `TAPE MOT`.

## 3. `#32 P5 REV4` — Saadet Prophet-5 Rev 4 (16v)
**`EDIT 1:`** `CUT`, `RES`, `TUNA`, `TUNB` | **`EDIT 2:`** `PWA`, `PWB`, `MIXA`, `MIXB`

- 🌱 **Simple (Classic Rev 4 Brass):** Load **`REV4 BRASS`**; nudge `CUT` to `+8`, raise `P5 FLT > VINTG` to `38`, and play wide fifths.
- 🎛️ **Moderate (SSI Rev 2 Sync Sweep):** Load **`SYNC LEAD`**; switch `P5 FLT > MODEL = SSI`, enable `VEL F` & `AT F`, add `INSERT 1: PHAS8` and `DLY 3 (RE-201 H1+2)`.
- 🚀 **Complex (Poly-Mod Bell Arp):** Load **`POLYMOD LEAD`**; engage `P5 MOD > P FRQ` + `P FLT` with `PM ENV`, add `TWIN FLT: OBX12` (`ESC`), and run `ARP: OROSHI` into `BDS:VN`.

## 4. `#48 P600` — Guru-600 Dual CEM3340 (8v)
**`EDIT 1:`** `A WAV`, `A FRQ`, `B WAV`, `B FRQ` | **`EDIT 2:`** `CUT`, `RES`, `MIX`, `FENV`

- 🌱 **Simple (GliGli Power Comp):** Load **`7 POWERSYNTH`**; set `A WAV = SAW+P`, `B WAV = TRI+P`, `CUT = 72`, and `FENV = 48`.
- 🎛️ **Moderate (12 dB Shimmer Strings):** Load **`3 STRINGS`**; set `EXTRAS 2 > SLOPE = 12 dB`, raise `HPF` & `SUB`, route `LFO B → PW A`, and add `JUNO (II)` + `PLATE` reverb.
- 🚀 **Complex (Secondary PM D2 Hoover):** Load **`252 RAVE HOOVER`**; target `POLYMOD > PM D2 = RES+B`, enable `ENG B: VA` (`XFM`), and drive `INSERT 1: TDRV` → `INSERT 2: ORBIT360`.

## 5. `#24 PROPHET` — Dual-Osc Poly-Mod Synth (16v)
**`EDIT 1:`** `A`, `B`, `B FRQ`, `MIX` | **`EDIT 2:`** `CUT`, `RES`, `PMOD`, `PW`

- 🌱 **Simple (Punchy Sync Hook):** Load **`P5 SYNC LEAD`**; sweep `B FRQ` to `+7 st`, set `A = SAW.S`, and open `CUT` for biting sync harmonics.
- 🎛️ **Moderate (Velocity Wah Pad):** Load **`P5 PAD`**; raise `PMOD` gently, route `ENV 2 → PW`, add `INSERT 1: CHOR` + `INSERT 2: OTT`, and send to `DLY 2 (ANLG)`.
- 🚀 **Complex (Audio-Rate Tides Swarm):** Load **`UL TIDES P`**; tune `TIDES 2 = AUDI` (`AUDIO FM`), apply `FolderADAA: WEST`, map `MOD 40: SWM1 → CUT`, and morph via `WAYPNTS`.

## 6. `#44 RODEO` — OB-Xa / OB-8 Dual-VCO (32v)
**`EDIT 1:`** `W1`, `W2`, `OSC2`, `DT/XM` | **`EDIT 2:`** `MIX`, `CUT`, `RES`, `MODE`

- 🌱 **Simple (80s Jump Brass):** Load **`BRASS ENSMBL`**; pick `MODE = LP12`, `W1 = SAW`, `W2 = PLS`, and `DT/XM = +18` for classic Oberheim sizzle.
- 🎛️ **Moderate (Cross-Mod Rhodes Keys):** Load **`XMOD KEYS`**; set `MODE = MORPH`, map `VEL → CUT` and `LFO` (`PERLIN`) → `OSC2`, add `INSERT 1: TAPE+` + `INSERT 2: ROTRY`.
- 🚀 **Complex (Cutoff-Warp Z-Plane Pad):** Load **`SX CWARP`**; pair `TWIN FLT: CWARP` with `MOD 40: ALT → CUT2`, add `ENG B: WTBL` (`LYR`), and animate with `ARP: HOLLOW`.

## 7. `#45 MARE` — 4-VCO Paraphonic Matriarch (16v)
**`EDIT 1:`** `WAVE`, `VCO2`, `DTUNE`, `SY/FM` | **`EDIT 2:`** `CUT`, `RES`, `SPACE`, `MODE`

- 🌱 **Simple (Thick Stereo Pad):** Load **`FAT HUG PAD`**; set `MODE = STER`, `WAVE = T>SAW`, `DTUNE = 44%`, and `SPACE = 72%`.
- 🎛️ **Moderate (Paraphonic Pluck Echo):** Load **`TRAVEL PARA`**; switch `MODE = PARA`, push `SY/FM` to `+16`, and route into `DLY 3 (RE-201 H123)` + `HALL`.
- 🚀 **Complex (Tape-Rotor Dual Saws):** Load **`SX TAPRTR`**; stack `ENG B: SAWS` (`LYR`), chain `TAPE+ → ROTRY → EXCIT` across `INSERT 1..3`, and sequence `STEP` mod lanes (`ML1..2`).

## 8. `#26 JUNO` — Calibrated DCO + Dual-BBD (16v)
**`EDIT 1:`** `WAVE`, `PW`, `SUB`, `NOIS` | **`EDIT 2:`** `CUT`, `RES`, `KEY`, `HPF`

- 🌱 **Simple (Classic Lush String Pad):** Load **`JUNO STRNG`**; set `WAVE = BOTH`, `SUB = 48%`, `HPF = FLAT`, and enable `Sound Lab > Chorus = I+II`.
- 🎛️ **Moderate (Punchy Gate Pluck):** Load **`JUNO HOLLOW`**; set `Sound Lab > VCA = GATE`, toggle `VCF INV = ON`, add `LFO Delay = 40%`, and send to `DLY 2 (PING)` + `PLATE`.
- 🚀 **Complex (Dual-BBD Warps Hybrid):** Load **`UL DUAL JN`**; run `ENG B: SAWS` (`WRPS`, `COAR +12`), insert `MAXM`, and map `MOD 40: POLY AT → CUT2` (`TWIN FLT: ZPLAN`).

---

## Quick VA Polysynth Pairings & Performance Combos

| Target Vibe | Layer / Split Setup | Recommended `MOD 40` / `FX` Move |
| --- | --- | --- |
| **80s Stadium Brass** | `T1: #32 P5 REV4` + `T2: #44 RODEO` (`LAYER`) | Pan `T1/T2` slightly L/R, add `TAPE+` + `PLATE` |
| **Lush Dual-Chorus Bed** | `T1: #26 JUNO` + `T2: #45 MARE` (`SPACE DRIFT`) | `LFO` (`PERLIN`) → `PW` + `DLY 2 (A+PP)` |
| **Filter Shootout Arp** | `T1: #0 ANALOG` / `T2: #56 VA PRO` (`R-RBN`) | `ARP: UPDN` + live `VA PRO` `MODEL` switching |

> **Try this:** Switch `VOICE SPREAD` to `45%` in `Sound Lab` and compare **`SSI`** vs **`CURTIS`** on `#32 P5 REV4` while sweeping `RES` near self-oscillation.

---

Prev: [Cookbook Hub](00_sound_design_cookbook_hub.md) | [Cookbook Hub](00_sound_design_cookbook_hub.md) | Next: [Vol 1B — VA Bass & Acid](01b_va_bass_acid_cookbook.md)
