# Sound Design Cookbook — Vol 2: FM, Phase Distortion & Organ (`7` Engines)

Prev: [Vol 1B — VA Bass & Acid](01b_va_bass_acid_cookbook.md) | [Cookbook Hub](00_sound_design_cookbook_hub.md) | Next: [Vol 3A — Wavetable, Vitalis & Surge](03a_wavetable_vitalis_surge_cookbook.md)

Seven glassy, percussive, and soulful engines spanning 6-op DX7 FM, 8-op hybrid morphing, Casio phase distortion, and B3 tonewheels (`FM6`, `FMX`, `HYPER8`, `TONE`, `CZ`, `PHASE`, `WHEEL`).

| Engine | Poly | Signature Character | Deep Pages & Highlights |
| --- | --- | --- | --- |
| **`#12 FM6`** | 16 | DX7-compatible 6-op FM (`msfa`) + `.syx` | `OPERATOR`, `OP ENV`, `OP2`, `ALL OPS` + `ZEN-1` |
| **`#46 FMX`** | 16 | Stallion 6-op 10-wave `PM`/`FM`/`RING` | 40 algorithms, 26 factory patches |
| **`#55 HYPER8`** | 16 | 8-op `FM/PM/PW/Sync/PD1..3` + `Algo Morph` | `H8 MACRO` (`K-FOLD`/`K-HYPR`), `8×8` Matrix, `DAHDSR` |
| **`#31 TONE`** | 32 | Clean 3-op macro FM (`T1..T8`) | Fast harmonic ratio sculpting (`C`, `A`, `B`) |
| **`#27 CZ`** | 32 | Casio CZ-101 / uPD933 dual-line PD | `LINE` (`1`, `2`, `1+1'`, `1+2'`) + `RING`/`NOISE` |
| **`#2 PHASE`** | 32 | Resonant phase-shaped synth + wavefold | `WAVE`/`WAVE2` (`RSAW`, `RTRI`, `RTRP`) + `SUB`/`FOLD` |
| **`#7 WHEEL`** | 32 | OrganVave B3 (9 drawbars, 32 registrations) | Staggered key-click, `V1..V3`/`C1..C3` Scanner, dual Leslie |

---

## 1. `#12 FM6` — 6-Operator DX7 FM Synthesis (16v)
**`EDIT 1:`** `ALG`, `FB`, `MLVL`, `MRAT` | **`EDIT 2:`** `MEG`, `VMOD`, `DTUN`, `SLOT`

- 🌱 **Simple (Glassy DX Tine EP):** Load **`TINE EP`** (`SLOT = F1`); pull `MLVL` down (`-12`) for mellow warmth or push `+16` for bell bark, and add `DTUN = 12` for stereo shimmer.
- 🎛️ **Moderate (Expressive Zen Bell):** Load **`ZEN BELL`** (or **`BELL`**); dial `VMOD = +3` so soft notes stay pure and hard strikes ring bright, add `INSERT 1: JUNO (I)` + `DLY 2 (PING)` + `SHIMR`.
- 🚀 **Complex (Custom Operator Matrix Stack):** Open `EDIT > ALL OPS` to reshape modulator ratios, pair `ENG B: PRSM` (`LYR`, `COAR +12`), add `TWIN FLT: OBX12`, and strum with `ARP: STRUM`.

## 2. `#46 FMX` — Multi-Wave `PM / FM / RING` Synth (16v)
**`EDIT 1:`** `PTCH`, `ALG`, `MOD`, `FB` | **`EDIT 2:`** `TIME`, `DTN`, `VEL`, `KTRK`

- 🌱 **Simple (Punchy House FM Bass):** Load **`HOUSE BASS`** (or **`SAW FM BASS`**); adjust `MOD = 74%`, `TIME = -18` for snappy decay, and keep `FB = +12`.
- 🎛️ **Moderate (Dynamic Clavinet Funk):** Load **`PULSE CLAV`**; crank `VEL = +42` and `KTRK = +24`, insert `INSERT 1: TAPE+` → `INSERT 2: PHAS6`, and send to `SPRING` reverb.
- 🚀 **Complex (MSEG Warps Pluck):** Load **`UL WARP F`**; cross-modulate `ENG B: PLCK` (`WRPS`, `XMOD 48%`), map `MOD 40: MSEG → EBXMD`, and add `TWIN FLT: K35` (`SX FMWSH` style).

## 3. `#55 HYPER8` — 8-Operator FM / PW / Sync / PD (16v)
**`EDIT 1:`** `MODEL`, `MORPH`, `MOD`, `FB` | **`EDIT 2:`** `PW/PD`, `E.LVL`, `E.TIM`, `DETUN`

- 🌱 **Simple (Morphing Dyno Keys):** Load **`DYNO TINE`**; sweep `PW/PD` and `MOD` for crystalline upper harmonics, with `DETUN = 14%` for lush width.
- 🎛️ **Moderate (Looping DAHDSR Nebula):** Load **`NEBULA PD`**; set `MORPH = 64%`, open `EDIT > H8 MACRO` for `K-FOLD`, enable per-op `DAHDSR` `STAGE` loop, and send to `CLOUD` reverb.
- 🚀 **Complex (Industrial Kernel Matrix):** Load **`METL IND 8`**; push `H8 MACRO > K-HYPR` + `BITE/FB`, quantize operator `DAHDSR` (`Quantize = 6`), add `TWIN FLT: 8P-48`, and trigger `ARP: TURING`.

## 4. `#31 TONE` — Clean 3-Op Macro FM (32v)
**`EDIT 1:`** `ALG`, `C`, `A`, `B` | **`EDIT 2:`** `A LEV`, `B LEV`, `FDBK`, `MIX`

- 🌱 **Simple (Crisp Metallic Marimba):** Load **`TONE BELL`**; pick `ALG = T3`, set `C = 1`, `A = 3`, `B = 7`, and dial `A LEV = 48%` for woody, tuned percussion.
- 🎛️ **Moderate (Growling Bass Motion):** Load **`TONE GROWL`**; sweep `FDBK` with `LFO` (`SHAP`) → `E7` and `ENV 2 → E5 (A LEV)`, insert `TDRV` + `COMP`, add short `ROOM`.
- 🚀 **Complex (Audio-Rate Wavefold FM):** Pair `ENG B: VA` (`XFM`), add `AUDIO FM: OSC` + `FolderADAA: CHEB`, route `MOD 40: PADX → E6 (B LEV)`, and record 4 bars in `TAPE MOT`.

## 5. `#27 CZ` — Casio CZ-101 Phase Distortion (32v)
**`EDIT 1:`** `TONE`, `DCW`, `W.TIM`, `DTN` | **`EDIT 2:`** `A.TIM`, `LINE`, `MOD`, `VIB`

- 🌱 **Simple (Classic Resonant PD Sweep):** Load **`RESO SWEEP`**; sweep `DCW = +28` and `W.TIM = +14` with `LINE = 1+1'` for unmistakable 1980s digital bite.
- 🎛️ **Moderate (Breath & Ring Choir):** Load **`NOISE BREATH`** (or **`SOFT PAD`**); set `MOD = RING`, add slow `VIB = 24`, insert `JUNO (I+II)`, and send to `DLY 3 (RE-201 H2+3)` + `HALL`.
- 🚀 **Complex (Dual-Line Binaural Keys):** Load **`GLASS BELL`**; stack `ENG B: WTBL` (`VLKY`), add `TWIN FLT: VOWEL` modulated by `MOD 40: LFO2 → CUT2`, and pan with `ORBIT360`.

## 6. `#2 PHASE` — Resonant Phase-Shaped Synth (32v)
**`EDIT 1:`** `WAVE`, `WAVE2`, `DCW`, `ENV` | **`EDIT 2:`** `DTN`, `LINE`, `SUB`, `FOLD`

- 🌱 **Simple (Punchy Wire Brass):** Load **`BRASS`**; pick `WAVE = RSAW`, `WAVE2 = PLS`, `DCW = 72%`, and add `SUB = 32%` for solid low-mid weight.
- 🎛️ **Moderate (Ring-Modded Bell Pluck):** Load **`BELL`**; set `LINE = RING`, boost `FOLD = 42%`, map `VEL → DCW` (`E3`), and add `DLY 2 (PING)` + `PLATE`.
- 🚀 **Complex (Twin-Comb Phased Pad):** Load **`STRING`**; switch `TWIN FLT: COMB` (`SERI`), cross-mod `MOD 40: LFO1 (PERLIN) → CUT2` + `ENVF → E8 (FOLD)`, and run `ARP: CHORD`.

## 7. `#7 WHEEL` — OrganVave B3 Tonewheel Organ (32v)
**`EDIT 1:`** `REG`, `SUB`, `BODY`, `TOP` | **`EDIT 2:`** `PERC`, `CLICK`, `DRV`, `ROTR`

- 🌱 **Simple (Jimmy Smith Jazz 888):** Load **`JAZZ 888`**; select `PERC = 3RD`, `CLICK = 56%`, `DRV = 14%`, and toggle `ROTR = SLOW` → `FAST` with the mod wheel.
- 🎛️ **Moderate (Booker T / Rock Drive):** Load **`GREEN ON`** or **`ROCK DRV`**; push `DRV = 88%`, boost `BODY = +2` / `TOP = +2`, add `INSERT 1: TAPE+` → `SPRING` reverb.
- 🚀 **Complex (Prog Cathedral Stack):** Load **`PROG 88`** or **`CATHEDRL`**; add `ENG B: SAWS` (`LYR`, `-12 st` pedal bass), insert `ROTRY` + `EXCIT`, and swell `EXPR` → `LEVEL` into `FDN8`.

---

## Quick FM, PD & Organ Pairings

| Target Vibe | Layer / Split Setup | Key `MOD 40` / `FX` Trick |
| --- | --- | --- |
| **Dreamy DX + Analog Pad** | `T1: #12 FM6` (`TINE EP`) + `T2: #55 HYPER8` (`NEBULA PD`) | `JUNO (I+II)` on `T1` + `CLOUD` send on `T2` |
| **Gospel & Soul Stack** | `T1: #7 WHEEL` (`GOSPEL`) + `T2: #46 FMX` (`FMX EP`) | Assign `MODW` → `ROTR` speed & `SPRING` reverb |
| **80s Digital Metallic** | `T1: #27 CZ` (`GLASS BELL`) + `T2: #2 PHASE` (`WIRE`) | `ARP: STRUM` + `DLY 3 (RE-201 H1+3)` |

> **Try this:** On **`#7 WHEEL`**, `PERC` mutes the `1'` drawbar just like a real Hammond B3; switch `PERC = OFF` when you want full 9-drawbar brilliance on **`FULL B3`** or **`SHIMMER`**.

---

Prev: [Vol 1B — VA Bass & Acid](01b_va_bass_acid_cookbook.md) | [Cookbook Hub](00_sound_design_cookbook_hub.md) | Next: [Vol 3A — Wavetable, Vitalis & Surge](03a_wavetable_vitalis_surge_cookbook.md)
