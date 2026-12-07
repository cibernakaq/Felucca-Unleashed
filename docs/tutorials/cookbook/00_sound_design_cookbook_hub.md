# Sound Design Cookbook — Hub & Volume Guide

[Manual Hub](../../MANUAL.md) | **Cookbook Hub** | Next: [Vol 1A — VA Polysynths](01a_va_polysynths_cookbook.md)

Welcome to the **FrankenLucca Unleashed Sound Design Cookbook**—201 progressive recipes across **all `67` selectable engines (`68` total incl. `#1 DIGITAL`)** and **2,005 built-in browsable presets**, including **`#56 VA PRO` Tri-VCO (`36` presets)**, **`#63 USER DSP`**, **`#64 NOISE PRO`**, **`#65 PULSAR`**, **`#66 SCANNED`**, and **`#67 NEURAL`**. Every engine section builds from a 10-second musical patch to studio-polished modulation and flagship multi-engine architectures.

> **Try this right now:** Pick any track (`T1..T4`), load a starting preset in `SAVE > PRESETS` (or `< ENG | ENGINE | ENG >`), and toggle **`Compare A/B`** (`op 114`) anytime while sculpting—press **`[ENV] + [HOME]`** (`RST`) to reset the active page cleanly.

---

## 1. All 9 Cookbook Volumes (`67` Engines × `3` Levels = `201` Recipes)

| Volume | Sonic Family & Focus | Engines Covered |
| --- | --- | --- |
| **[Vol 1A — VA Polysynths](01a_va_polysynths_cookbook.md)** | `VA/PLY` Classic & WDF Polysynths (**8**) | `ANALOG`, `VA PRO` (Tri-VCO · `36` presets), `P5 REV4`, `P600`, `PROPHET`, `RODEO`, `MARE`, `JUNO` |
| **[Vol 1B — VA Bass & Acid](01b_va_bass_acid_cookbook.md)** | `VA/PLY` Mono/Poly Bass, Acid & Supers (**7**) | `SEM`, `HADES`, `CS80`, `ACID`, `BS-MONO`, `SUPER`, `TRIO` |
| **[Vol 2 — FM, PD & Organ](02_fm_pd_organ_cookbook.md)** | `FM/ORG` FM, Phase Distortion & B3 (**7**) | `FM6`, `FMX`, `HYPER8`, `TONE`, `CZ`, `PHASE`, `WHEEL` |
| **[Vol 3A — Wavetable, Vitalis & Surge](03a_wavetable_vitalis_surge_cookbook.md)** | `WT/VEC` Spectral & Hybrid Wavetables (**8**) | `WAVE`, `DWAVE`, `SURGE`, `VITALIS`, `HYBRID`, `WSEQ`, `VECTOR`, `SEEDS` |
| **[Vol 3B — Vector, Strings & Chip](03b_vector_strings_chip_cookbook.md)** | `WT/VEC` Terrain, Strings, Additive & Chip (**7**) | `VPS`, `TERRAIN`, `STRINGS`, `ENSEMB`, `ADDTV`, `SID`, `LOFI` |
| **[Vol 4 — MI & Physical Modeling](04_mutable_physical_fauna_cookbook.md)** | `MI/PHY` Macro, Resonators, Keys & Bio (**11**) | `PRISM`, `MACRO`, `ELEM`, `RINGS`, `BEADS`, `PLAITS`, `PHYS`, `PHYS 2`, `FRODHES`, `FAUNA`, **`SCANNED` (`#66`)** |
| **[Vol 5A — Samples, Granular & Slicer](05a_samples_granular_slicer_cookbook.md)** | `SMP/VX` Multi-Sample, Slice & Clouds (**6**) | `SAMPLE`, `ADPCM`, `SLICE`, `GRAIN`, `STRETCH`, `GRNSM` |
| **[Vol 5B — Vocal, Drone, Noise Pro, Pulsar, Neural & User DSP](05b_vocal_drone_grimm_noise_cookbook.md)** | `SMP/VX` Formants, Singing, Dark Ambient, `#63 USER DSP`, `#64 NOISE PRO`, `#65 PULSAR` & `#67 NEURAL` (**10**) | `VOICE`, `VOX PRO`, `VOX SING`, `DRONE`, `GRIMM`, `NOISE`, **`#63 USER DSP`**, **`#64 NOISE PRO`**, **`#65 PULSAR`**, **`#67 NEURAL`** |
| **[Vol 6 — Drums & Percussion](06_drums_percussion_cookbook.md)** | `DRUMS` 8-Lane Kits & Morph Percussion (**3**) | `DRUM`, `DRUM-X`, `HEX` |

> **Companion Reference Guides:** [Complete User Manual](../../MANUAL.md) | [Engines Part 1](../02_synthesis_engines_guide.md) | [Sound Sculpting](../03_sound_sculpting_filters_mod.md) | [Effects Signal Chain](../04_effects_audio_chain.md)

---

## 2. Anatomy of the 3 Progressive Levels

| Level | Goal | Core Controls & Pages |
| --- | --- | --- |
| 🌱 **Simple** | **Instant musical sound** | Curated factory preset (`first_showcase_preset()`), `EDIT 1` (`K1..K4`), and `EDIT 2` (`K5..K8` / `[ARP]+K1..K4`). |
| 🎛️ **Moderate & Expressive** | **Playable studio polish** | Adds `ENV` (`ENV 2`, `CYCLE`, `ESYNC`), `LFO` / `LFO 2` (`PERLIN`, `CHAO`, `SHAP`, `LFO DELAY TIME`), `SHAPER`, `VEL`/`AFTT`/`CC74`, and tailored `FX`. |
| 🚀 **Complex & Fascinating** | **Flagship sound design** | Stacks `TWIN FLT` (`19` modes) + `DRAW FLT`, `VITALIS` Dual-Warp (`WARP B`), `LORENZ`/`ROSSLER`/`PATH 2D`, `SMAT 40` (`MOD 40`), `ENG B`, `ARP` (`26` modes), `SCENE MATRIX 4×4`, `WAYPNTS`, and `TAPE MOT`. |

---

## 3. Quick Cheatsheet of Favorite `FX` Chains

Recall any of these chains in **`FX > INSERT 1 → 2 → 3`** (`50` algorithms incl. `CONVL`, `MBSPLT`, `NNTUBE`, `USER`) plus global **`DLY 1..3`** and **`17` Reverbs**:

| Sonic Goal | `INSERT 1` | `INSERT 2` | `INSERT 3` | Delay / Reverb / Master |
| --- | --- | --- | --- | --- |
| **80s Analog Wide Pad** | `TAPE+` (hysteresis) | `JUNO` (`I+II` Dual-BBD) | `WIDE` or `MAXM` | `DLY 2 (A+PP)` + `HALL` / `CLOUD` |
| **Punchy Club Bass** | `TDRV` or `FOLD` | `EQ3` / `COMP` | `OTT` or `MAXM` | Dry sends + `MASTER: BMONO` + `COMP (PUNCH)` |
| **B3 Organ & Vintage EP** | `TAPE+` (warm drive) | `ROTRY` (dual-rotor) | `EXCIT` (air top) | `SPRING` or `ROOM` |
| **Evolving Ambient Space** | `PHAS8` or `WARPS` | `ORBIT360` (3D ITD/ILD) | `TWID` | `DLY 3 (RE-201 H12R)` + `CLD:SP` / `BDS:VN` |
| **Pumping Lead / Pluck** | `TAPE+` | `JUNO (I)` or `FLANG` | `SCMP` (`CLK` / `TRK 1`) | `DLY (1/8D)` + `SHIMR` (`LOCUT` up) |
| **Lo-Fi Tape / Chiptune** | `VINYL` or `DSTR` | `CRUSH` / `SCRM` | `LOCMP` | `DLY 2 (ANLG)` + `VTINY` / `PLATE` |

---

## 4. Multi-Timbral 4-Track Starters (`PARTS > LAYER / SPLIT`)

- **Synthwave Anthem Rig:** `T1: #26 JUNO` (`JUNO BRASS`) + `T2: #59 BS-MONO` (`REESE 98`) + `T3: #16 STRINGS` (`SOLINA`) + `T4: #10 DRUM`.
- **Neo-Soul & Jazz Keys:** `T1: #58 FRODHES` (`MK1 TINE`) layered with `T2: #7 WHEEL` (`JAZZ 888`) + `T3: #42 HADES` (`DEEP SUB`).
- **Cyberpunk Spectral Score:** `T1: #61 VITALIS` (`NEURO GRWL`) + `T2: #60 GRIMM` (`ABYSS`) + `T3: #28 ACID` (`TB3PO`) + `T4: #40 HEX`.
- **Ambient Generative Drift:** `T1: #57 SEEDS` (`MORP PAD`) + `T2: #43 ENSEMB` (`ABYSS PAD`) + `T3: #37 RINGS` (`SYMPQ`) on `Tessera > LIVE GEN`.

---

## 5. Essential Workstation Tips & External Libraries (`SAVE > FILES`)

- **Live Feedback (`PARAM 8` & `Bode`):** Watch the outer modulation rings on `KN1..K8` (`op 118`) and sweep `CUT`/`RES` directly on `EDIT > FILTER`'s live Bode curve (`480×360`).
- **Safe Experimentation:** Use **`MUTATE`** + **`UNDO`**, store 4 instant takes in **`Sound Lab > Quick Recall 1–4`**, or tap **`MANUAL`** to snap the patch to your physical deck.
- **Takeover & Spread:** Enable **`TAKEOVER = JOIN`** (`MENU > CONTROL`) to prevent jumps, and dial **`VOICE SPREAD`** (`0..100%`) or `EDIT > VOICE PRO` panner maps (`ROT8`, `SWARM`, `OCTLR`).
- **User Packs (`/data/frankenlucca_unleashed/`):** Drop `.u1p` presets in `presets/`, `.wt`/`.wav` wavetables in `wavetables/` (up to `192` `#49 DWAVE` slots), `.scl`/`.kbm` tunings in `tunings/`, and `.syx` dumps in `p600/`.
- **Contextual Help (`[GLO] + [EDIT]`):** Opens the 3-tab `480×360` overlay (`1:ENGINE`, `2:FX CHAIN`, `3:PAGE & KEYS`) without leaving your patch.

---

[Manual Hub](../../MANUAL.md) | **Cookbook Hub** | Next: [Vol 1A — VA Polysynths](01a_va_polysynths_cookbook.md)
