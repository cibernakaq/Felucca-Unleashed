# Felucca Unleashed

[![Version: v0.3 (Alpha 3)](https://img.shields.io/badge/version-v0.3%20(alpha%203)-orange.svg)](#development-status)
[![License: GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue.svg)](LICENSE)
[![Target: Remote FM-1 (Android)](https://img.shields.io/badge/target-Remote%20FM--1%20(Android)-brightgreen.svg)](#target-platform--requirements)

> **v0.3 (Alpha 3) — Early Development.** Felucca Unleashed is in early alpha development (`v0.3`, Alpha 3). Features, DSP tuning, engine parameters, and UI pages are actively evolving and may change between builds.

**Felucca Unleashed** is a **fantasy custom firmware** forked from [Felucca 1.8.4](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments).

> **Documentation:** Read the full **[Felucca Unleashed User Manual](docs/MANUAL.md)** for detailed guides on 32-voice polyphony, 4-timbral `PARTS` modes, multi-track MIDI routing, all 20 new synthesis engines (including **`P5 REV4`**, **`ADDTV`**, and **`DRUM-X`**), expanded libraries, 27 track insert FX, 9 stereo reverbs, **`FX > DLY 2`**, **`FX > MASTER`**, and 9 live MIDI Punch-In FX.

Instead of shrinking features to fit the physical M-VAVE FM-1's microcontroller flash, SRAM, and CPU ceiling, Felucca Unleashed asks: *what would Felucca look like with no embedded hardware bottleneck?* It preserves Felucca 1.8.4's workflow, UI, sequencer, modulation matrix, project format, and stock sound character while expanding the instrument to **32 voices**, **4-timbral performance modes**, **34 synthesis engines**, **44 `DRUM` + 12 morphable `DRUM-X` kits**, **10 sample sets**, **+80 DX7 FM6 voices**, **27 track insert FX**, **9 stereo reverbs** (incl. `SHIMR`, `RESO`, `CLOUD`), **`FX > DLY 2`** stereo/analog/grain delay, **9 live MIDI Punch-In FX**, and a **master bus compressor/limiter with kick ducking**.

---

## Target Platform & Requirements

> [!IMPORTANT]
> **Fantasy Custom Firmware — NOT for physical M-VAVE FM-1 hardware.**
>
> Felucca Unleashed **cannot** be flashed onto a physical M-VAVE FM-1 unit. Its memory footprint (`16 MiB` linear memory, `~1.7 MiB` packed `.rfm1` core), 32-voice allocator, 4096-point FFT time-stretcher, and stereo DSP chains far exceed the physical FM-1 hardware.

Felucca Unleashed runs **exclusively** as a `.rfm1` WebAssembly core inside **Remote FM-1** on **powerful Android tablets and smartphones**.

- **Required host:** **Remote FM-1** for Android (loading `.rfm1` v1 / ABI `fm1core` 6 cores).
- **Recommended hardware:** High-performance Android tablets or flagship smartphones (e.g., Snapdragon 8 Elite / Snapdragon 8-series or equivalent flagship SoC with ample RAM) to sustain heavy 16–32 voice layered patches, 4-part splits, and stereo reverbs smoothly in real time under `wasm3`.
- **Upstream FM-1 hardware:** If you are looking for firmware for a physical M-VAVE FM-1, use upstream [Felucca](https://github.com/hugelton/Felucca) or [Fune](https://github.com/hugelton/Fune).

---

## Key Features

### 32-Voice Shared Polyphony
- Shared **32-voice budget (`NVOICE = 32`)** across all 4 synth tracks (up from 8 in stock Felucca).
- **`UNISON` capped at 8 voices** (`UNISON_MAX = 8`) to preserve Felucca's exact detune spread and gain balance while leaving 24 voices free for other parts.
- Expanded per-engine polyphony caps backed by a 34 KiB/part engine memory pool:
  - **32 voices:** `ANALOG`, `PHASE`, `LOFI`, `SAMPLE`, `TRIO`, `WHEEL`, `NOISE`, `SLICE`, `ADPCM`, `VPS`, `STRINGS`, `WSEQ`, `SUPER`, `TERRAIN`, `VECTOR`, `CZ`, `WAVE`, `TONE`, **`ADDTV`**
  - **16 voices:** `FM6`, `VOICE`, `CS80`, `JUNO`, `PROPHET`, `P5 REV4` (with 2× oversampling)
  - **12 voices:** `PLAITS`, `SID` (expanded from the classic 3-voice SID limit for rich chords and layering)
  - **8 voices:** `GRAIN` (24 simultaneous grains), `STRETCH` (4096-pt spectral FFT), `DRUM` & **`DRUM-X`** (8 fixed GM lanes each)
  - **6 voices:** `PHYS` (modal, Karplus-Strong, membrane, sympathetic strings)
  - **1 voice:** `ACID`, `DRONE`

### 4-Timbral Performance Modes (`PARTS`) & Multi-Track MIDI
Inspired by bitimbral FM-1 firmwares (such as Saadet and Duell) and extended to all **4 Felucca tracks**:
- **New `PARTS` page** in the Home cycle (`HOME → MIXER → CLOCK → PARTS → HOME`) with two controls:
  - **`MODE`**:
    - `SINGLE` — standard single-track Felucca behavior (default).
    - `LYR 1+2` — bitimbral layer on Tracks 1 + 2.
    - `LYR 1-3` — tritimbral layer on Tracks 1 + 2 + 3.
    - `LYR ALL` — quadtimbral layer across all melodic tracks (automatically skips any track running `DRUM` unless all 4 tracks are `DRUM`).
    - `SPL 1|2` — split keyboard: notes `< SPLIT` play Track 2 (left hand), notes `≥ SPLIT` play Track 1 (right hand).
    - `SPL 12|3` — split + layer: notes `< SPLIT` play Track 3 (left hand), notes `≥ SPLIT` layer Tracks 1 + 2 (right hand).
  - **`SPLIT`**: adjustable split point from `C1` to `C7` (default `C4 = 60`).
- **Stuck-note immune routing:** Both the local keyboard and MIDI IN track per-note 4-bit track ownership masks, so changing `MODE`, `SPLIT`, `OCT`, `CHRD`, or `G_ROUTE` while holding notes or sustain pedal releases cleanly with zero stuck notes.
- **Shared MIDI channels (`G_ROUTE = TRACK`):** Multiple tracks assigned to the same MIDI channel (or `OMNI`) now trigger simultaneously, with multi-track CC64 sustain pedal, pitch bend, mod wheel (CC1), expression (CC11), aftertouch, mapped CCs, CC120/121/123, and Program Change propagation.
- **MIDI CC74 / CC71 support** mapped across all 20 Unleashed engines.
- **Backwards-compatible project format:** Keeps `G_COUNT = 27` intact by reusing inert `G_SYNC`, `G_INFO`, and `G_MIDI` slots, so existing Felucca 1.8.4 projects load cleanly with `MODE = SINGLE`, `SPLIT = C4`, and `DLY 2 = STD`.

### 34 Selectable Synthesis Engines
All **13 stock Felucca 1.8.4 engines** + **`ADPCM`** enabled by default + **20 engines** ported from Quantum GammaWave, Saadet, Optimist, and the FM-1 CFW ecosystem:

| Category | Engines |
| --- | --- |
| **Stock Felucca + ADPCM (14)** | `ANALOG`, `PHASE`, `LOFI`, `SAMPLE`, `VOICE`, `TRIO`, `WHEEL`, `GRAIN`, `PHYS`, `DRUM`, `NOISE`, `FM6`, `SLICE`, `ADPCM` |
| **Analog / Classic Polysynths** | **`P5 REV4`** (Saadet Prophet-5 Rev 4 port: dual SSI Rev 1/2 + Curtis Rev 3/4 filters, 2× OS, `VINTAGE` drift, full Poly-Mod, thermal self-osc, 32 native presets, 4 deep-edit UI pages & raw Rev-4 SysEx import), `CS80` (dual-channel HPF+LPF + ring mod), `JUNO` (DCO + 4-pole OTA ladder + HPF), `PROPHET` (dual-osc + Poly-Mod + Curtis 4-pole), `SUPER` (7-saw JP-8000 style), `STRINGS` (divide-down ensemble), `ACID` (TB-303 style) |
| **Digital / Wavetable / Additive / FM** | **`ADDTV`** (Quantum GammaWave 32-voice 8-partial additive synth with morphable spectral profiles, per-partial decay, inharmonic `STRC`, sub-osc, SVF & 16 presets), `CZ` (phase distortion), `WAVE` (PPG/wavetable), `VPS` (vector phase shaping), `VECTOR` (4-wave joystick blend), `WSEQ` (wave sequencer), `TONE` (3-op FM), `SID` (reSID 6581/8580) |
| **Experimental / Granular / Percussion** | **`DRUM-X`** (Quantum GammaWave Microtonic-style 8-lane A↔B morphable drum synth + GW-1 full-rate Trap `SNARE`/`CLAP`, 12 curated kits, full grid/lane-level/lane-mute integration), `PLAITS` (4 Mutable Instruments models: waveshaper, additive, formant/grain, particle), `TERRAIN` (2D wave-terrain orbit), `DRONE` (coupled network), `STRETCH` (4096-pt PaulStretch FFT) |

### Expanded Sound Libraries
- **FM6 DX7 Voice Packs:** **+80 curated 6-op FM voices** (`KEYS`, `BASS`, `BELLS`, `PADS`, `80S`) added alongside Felucca's factory FM6 slots.
- **SAMPLE Sets (10 total):** Felucca's built-in sets plus 5 additional CC0 multi-zone sets (`BASS`, `VIBES`, `HORNS`, `STRGS`, `SCRCH`).
- **DRUM & DRUM-X Kits (56 total):** Felucca's 44 `DRUM` kits (stock + 32 synth kits + `KAWA`/`PLAITS`/`X909`/`X808` + 8 X0X styles) plus **12 A↔B morphable `DRUM-X` synth kits** (leaving `DRUM` 100% untouched).

### Expanded Insert FX, Reverbs, Stereo/Grain Delay & Live Punch-In FX
- **27 Per-Track Insert FX (`FX > INSERT`):** Felucca's 8 stock inserts (`SOFT`, `HARD`, `FOLD`, `FUZZ`, `CRUSH`, `PHASR`, `FLANG`, `CHOR`) plus **19 Unleashed inserts**: `SFLD`, `RECT`, `HARM`, `RING`, `SUB`, `SLEW`, `FRMT`, `TAPE`, `SPIT`, `JUNO` (I / II / I+II chorus), `EQ3`, `WIDE`, `COMP`, and **6 Quantum GammaWave inserts** (`HRTH`, `FLUX`, `COMB`, `SCRM`, `NTCH`, `APAN`).
- **9 Stereo Send Reverbs (`FX > REVERB`):** `ROOM`, `SPRING`, `HALL`, `PLATE`, `FDN8`, `VTINY` (Airwindows VerbTiny), plus **3 Quantum GammaWave spatial reverbs**: **`SHIMR`** (octave-up shimmer), **`RESO`** (4-comb scale/note-tracking chord resonator), and **`CLOUD`** (12-grain stereo granular wash with `SIZE=127` freeze).
- **Advanced Stereo/Grain Delay (`FX > DLY 2`):** Adds `MODE` (`STD` / `PING` ping-pong / `ANLG` saturating wow & flutter / `A+PP`), grain `PITCH` (`-12..+12` st), grain `SPRAY`, and stereo `WIDE` (bit-identical to stock delay when set to `STD / 0 / 0 / 0`).
- **9 Live MIDI Punch-In FX (`FX` Hold Layer):** Appended to Felucca's `FX` performance layer: **`VIBRATO`** (`F5`) and **`PITCH DIVE`** (`G5`) mapped by default, plus **`STUT 1/8`**, **`STUT 1/16`**, **`HALF TEMPO`**, **`DEC-`**, **`DEC+`**, **`ATK+`**, and **`RANDOM`** assignable to any of the 16 white keys via `FX + PRESETS`.
- **Master Bus Dynamics (`FX > MASTER`):**
  - `COMP`: Bus glue compressor + lookahead brickwall limiter (`OFF`, `GLUE`, `PUNCH`, `PUMP`, `LIMIT`, `MAX`).
  - `DUCK`: Kick sidechain ducking triggered by both `DRUM` and `DRUM-X`, applied cleanly to melodic synth tracks.

### Preserved Felucca 1.8.4 Core
- Full 4-track polymetric 64-step sequencer (ratchets, step conditions, nudge, slide, tie, motion automation, song chain).
- Arpeggiator, chord keys, scale quantizer, 4-slot modulation matrix, slicer, and aftertouch.
- Stock Felucca engine indices (`0..14`), baseline audio output (`chord rms 0.0640 / peak 0.252`), and git submodules (`firmware/engines/`, `firmware/bsp/`) remain untouched.

---

## Development Status

**Current version: `v0.3` (`felucca_unleashed-0.3.rfm1` — Alpha 3)**

- Core audio, 32-voice polyphony, 4-timbral `PARTS` routing, all 34 engines (including `P5 REV4`, `ADDTV`, and `DRUM-X`), sample/FM6/drum libraries, 27 inserts, 9 reverbs, `FX > DLY 2`, 9 live MIDI Punch-In FX, and master bus FX are implemented and verified under `wasm3` (`136/136` automated tests passing across `86` engine/FX regression checks, `25` 32-voice & 4-timbral tests, `10` `P5 REV4` tests, and `15` dedicated Quantum GammaWave DSP/UI/SysEx tests).
- As an **Alpha 3 (`v0.3`)** release, expect rough edges, ongoing DSP level/gain calibration across newly ported engines, and potential changes to experimental features before Beta.
- Real-device testing focuses exclusively on **Remote FM-1 for Android** on flagship tablets and smartphones.

---

## Credits & Licence

Felucca Unleashed is free software licensed under **[GPL-3.0-only](LICENSE)**.

- **Upstream firmware:** Forked from [Felucca 1.8.4](https://github.com/hugelton/Felucca) by Leo Kuroshita (`@kurogedelic`, Hügelton Instruments).
- **Submodules:** Uses [Felucca-Engines](https://github.com/hugelton/Felucca-Engines) (MIT) and [felucca-bsp](https://github.com/hugelton/felucca-bsp) (MPL-2.0).
- **Ported engines, kits, samples, and DSP FX:** Built upon the work of Quantum GammaWave / GW-1 / JIANT FM (`Guillermo Lauria`, `Frederic Valente`, GPL-3.0-only — `ADDTV`, `DRUM-X`, `SHIMR`/`RESO`/`CLOUD`, `DLY 2`, inserts `HRTH..APAN`, Punch-In MIDI FX), Saadet (`Kerem Kilic` / Ellic Studio, MPL-2.0 — `P5 REV4`), Optimist (`w0ts`), Clipper (`3dSam`), CS-1 (`twochannels`), Caravel (`bonszaimusic`), Jangada (`Thiago Goncalves`), Mini-Tone (`Stephane Schmitz` / reSID 0.16 data by `Dag Lem`), Melodee (`Kerem Kilic` / uPD933 model by `Devin Acker`), Mutable Instruments Plaits / Hortator (`Emilie Gillet` / `DEADACTIVE`), fm-106 / KR-106 (`PatttF` / Kayrock Screenprinting), Kawa Tracker (`Guizmoh`), Airwindows VerbTiny (`Chris Johnson`), X0X / Open303 / 9W9 / 8W8 / ER-99 / sc808 (`Charles Vestal`, `Robin Schmidt`, `athousanddetails`, `Matthew Cieplak`, `Yoshinosuke Horiuchi`), MSFA (Apache-2.0), DaisySP (MIT), Rings (MIT), and `snes_spc` (LGPL-2.1+).
- Full notices and licence texts are included in [CREDITS.md](CREDITS.md), [LICENSING.md](LICENSING.md), and `LICENSES/`.

M-VAVE and FM-1 are trademarks of their respective owners. Felucca Unleashed is an independent community fantasy custom firmware project and is not affiliated with, endorsed by, or supported by M-VAVE or Hügelton Instruments.
