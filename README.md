# Felucca Unleashed

[![Version: v0.15](https://img.shields.io/badge/version-v0.15-brightgreen.svg)](#development-status)
[![License: GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue.svg)](LICENSE)
[![Target: Remote FM-1 (Android)](https://img.shields.io/badge/target-Remote%20FM--1%20(Android)-brightgreen.svg)](#target-platform--requirements)

**Felucca Unleashed** (`v0.15`) is a **fantasy custom firmware** forked from [Felucca 1.8.4](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments).

> **Documentation:** Read the full **[Felucca Unleashed User Manual](docs/MANUAL.md)** for detailed guides on **FuMi-1 Japanese & Expressive Suite (`v0.15`)** (21 curated `FM6` Japanese/shigin voices, **`IN`/`YO`/`MINYO` scales**, **`SUIKO`/`KOTO`/`USER` microtonal temperaments** + `DEPTH`/`A4`, **`Yoin` ring-out**, **`Hikiiro`/`Atooshi`/`Oshide`/Hermite S-curve sprung bend**, and **`ARP` `TRILL` / `OROSHI` accelerando**), **DUELL 1.5.1 Suite** (**`#49 DWAVE`** 26-table harmonic wavetable synth + `.wt`/`.wav` `/data/wavetables/`, Universal Per-Voice **`SUB OSC`** + 6-mode **`TWIN FILTER`** + **`CYCLE`** envelope + **`ANALOG DRIFT`** + **`PATCH TRIM`**, **`#35 VINYL`**, **`BBD CHORUS`**, **`ANALOG WARMTH`**, **`BASS MONO`**, **`REVERB LOW CUT`**, Delay **`RAND`/`OCT+`**, **`MIDI`/`PUMP` `DUCK`**, **`STOP ALL`** FX flush, **5 Universal Macros**, **Smart `MORPH` + `ROLL CHAINED`**, **`PARTS` `XFADE` / `DUEL`**), **Fantasy CFW expanded limits** (`512`-step patterns, `1,024` motion events, `127`-row songs, `8` flash slots, `/data/` `SAVE > FILES`), **32-voice polyphony**, **4-timbral `PARTS` modes & `PRO` curves**, all **49 selectable synthesis engines**, **1,235 factory presets** & **Universal `INIT` (`49/49`)**, **Guru-600 Suite (`#48 P600`)**, **4 Generative Sequencers**, **`CAPTURE`**, **`CHORD EXT` / `MEM`**, **`LFO 2`**, **Dual Serial Inserts (`35` FX)**, **17 stereo reverbs/granular processors**, **`AFTERBURNER`**, and **11-mode 3D visualizer**.

Instead of shrinking features to fit the physical M-VAVE FM-1's microcontroller flash, SRAM, and CPU ceiling, Felucca Unleashed asks: *what would Felucca look like with no embedded hardware bottleneck?* Running as a **Fantasy CFW (`v0.15`)** inside Remote FM-1 on Android, it preserves Felucca 1.8.4's workflow while lifting embedded track/song limits (`512`-step patterns, `1,024` motion events, `127`-row × `99`-repeat Song chains, `8` project slots, and persistent `/data/` storage via `SAVE > FILES`) and expanding the instrument to **32 voices**, **4-timbral performance modes** (w/ `XFADE` & `DUEL`), **49 selectable synthesis engines**, **1,235 factory presets with universal `INIT` (`49/49`)**, **FuMi-1 microtonal temperaments (`SUIKO`/`KOTO`/`USER`), Japanese scales, 21 `FM6` traditional patches, `Yoin`/string articulations & `TRILL`/`OROSHI` arp**, Universal Per-Voice **`SUB OSC` + `TWIN FILTER` + `CYCLE` Env + `ANALOG DRIFT`**, **5 Universal Transient Macros**, **Smart `MORPH` (`ROLL CHAINED`)**, **dual serial insert FX (`35` algorithms incl. `VINYL`)**, **`BBD CHORUS`**, **`ANALOG WARMTH`**, **`BASS MONO`**, **`REVERB LOW CUT`**, **`STOP ALL` FX flush**, **17 stereo reverbs & granular processors**, **`AFTERBURNER`**, and an **11-mode Q16 3D audio visualizer**.

---

## Target Platform & Requirements

> [!IMPORTANT]
> **Fantasy Custom Firmware — NOT for physical M-VAVE FM-1 hardware.**
>
> Felucca Unleashed **cannot** be flashed onto a physical M-VAVE FM-1 unit. Its `32 MiB` WebAssembly linear memory footprint (`virtual: true`), 32-voice allocator, 512-step expanded sequencer RAM, 4096-point FFT time-stretcher, and dual-insert stereo DSP chains far exceed the physical FM-1 hardware.

Felucca Unleashed runs **exclusively** as a `.rfm1` WebAssembly core inside **Remote FM-1** on **powerful Android tablets and smartphones**.

- **Required host:** **Remote FM-1 `v0.3.0+`** for Android (supports `.rfm1` `virtual: true` fantasy cores, `32 MiB` linear memory, ABI `fm1core` 6, and `fs1` `/data/` persistent file storage).
- **Recommended hardware:** High-performance Android tablets or flagship smartphones (e.g., Snapdragon 8 Elite / Snapdragon 8-series or equivalent flagship SoC with ample RAM) to sustain heavy 16–32 voice layered patches, 4-part splits, and stereo reverbs smoothly in real time under `wasm3`.
- **Upstream FM-1 hardware:** If you are looking for firmware for a physical M-VAVE FM-1, use upstream [Felucca](https://github.com/hugelton/Felucca) or [Fune](https://github.com/hugelton/Fune).

---

## Key Features

### 32-Voice Shared Polyphony
- Shared **32-voice budget (`NVOICE = 32`)** across all 4 synth tracks (up from 8 in stock Felucca).
- **`UNISON` capped at 8 voices** (`UNISON_MAX = 8`) to preserve Felucca's exact detune spread and gain balance while leaving 24 voices free for other parts.
- Expanded per-engine polyphony caps backed by a 34 KiB/part engine memory pool:
  - **32 voices:** `ANALOG`, `PHASE`, `LOFI`, `SAMPLE`, `TRIO`, `WHEEL`, `NOISE`, `SLICE`, `ADPCM`, `VPS`, `STRINGS`, `WSEQ`, `SUPER`, `TERRAIN`, `VECTOR`, `CZ`, `WAVE`, `TONE`, **`ADDTV`**, **`SEM`**, **`HADES`**, **`RODEO`**
  - **16 voices:** `FM6`, `VOICE`, `CS80`, `JUNO`, `PROPHET`, `P5 REV4` (with 2× oversampling), **`P600`** (8–16v dynamic per-track cap across the 32-voice pool, 8-voice `UNISON`), **`ENSEMB`** (6-tap stereo ensemble), **`MARE`** (4-VCO stereo dual-ladder / paraphonic), **`FMX`** (6-op multi-wave PM/FM/RING), **`HYBRID`** (3-osc + 2-filter + 16-slot matrix)
  - **12 voices:** `PLAITS`, `SID`, **`PRISM`** (8–12v across all 24 MI Plaits models), **`MACRO`** (48 MI Braids shapes at 2× OS)
  - **8 voices:** `GRAIN` (24 simultaneous grains), `STRETCH` (4096-pt spectral FFT), **`ELEM`** (all 5 MI Elements models incl. Ominous Voice at 8v), **`BEADS`** (Beads hidden 12-bank Wavetable Granular Synth + stereo reverb at 8v), `DRUM`, **`DRUM-X`** & **`HEX`** (8 fixed GM lanes each)
  - **6 voices:** `PHYS` (modal, Karplus-Strong, membrane, sympathetic strings)
  - **4 voices:** **`RINGS`** (all 6 official MI `rings::Part` polyphonic resonator modes + integrated reverb)
  - **1 voice:** `ACID`, `DRONE`

### 4-Timbral Performance Modes (`PARTS` / `PARTS 2`) & Perceptual Curves (`v0.12`)
- **Redesigned `PARTS` & `PARTS 2` pages** in the Home cycle (`HOME → MIXER → CLOCK → PARTS → PARTS 2 → HOME`):
  - **`PARTS` (`MODE` = `MONO` | `LAYER` | `SPLIT`)**:
    - **`MONO`** — monotimbral play on the selected track (`TRACK`, active count `n/4`).
    - **`LAYER`** — choose any of all **11 combinations of 2, 3, or 4 layers** (`1+2`, `1+3`, `1+4`, `2+3`, `2+4`, `3+4`, `123`, `124`, `134`, `234`, `ALL`) via `STACK` or toggle individual tracks with `PART` + `IN LYR`, with a live stacked-layer diagram.
    - **`SPLIT`** — interactive 4-octave visual keyboard (`C2..C6`) with movable `SPLIT` divider (`C1..C7`, default `C4`) and per-track zone assignment (`---`, `LOW`, `HI`, `FULL`) so drums or sequenced parts can stay independent of keyboard splits.
  - **`PARTS 2` (`PART ON/OFF`)**: disable up to **3 layers** (`T1..T4` ON/OFF, minimum 1 active enforced) to save CPU/voices (`0% CPU`, immediate voice silence). Disabled tracks remain **visible in place, dimmed (`T_DIM`) and locked** across `MIXER`, `HOME`, `EDIT`, `ENV`, `LFO`, `FX`, `SCL`, `ARP`, and `SEQ` without disappearing.
- **Perceptual Parameter Curves (`MENU > AUDIO > CURVE: PRO / STOCK`)**:
  - **`PRO` (default)** applies musical non-linear curves to Track **`LEVEL`** (Audio Taper anchored at `104 = -4.0 dB` preserving factory presets while making `v=32..96` smoothly audible), **`P_DIST`** (progressive log-drive), **`P_IMIX`** (Equal-Power `cos`/`sin` crossfade across all 35 inserts), **FX Sends** (`CHOR`/`DLY`/`REV` concave taper), **Filter `RES`** (log-$Q$ sweep across resonant engines), **`ENV ATK/DEC/REL`** (3-segment musical time curve), and tuned Remote FM-1 touch `accel()`.
  - **`STOCK`** restores bit-identical Felucca 1.8.4 behavior for legacy projects and golden comparisons.
- **Stuck-note immune routing & Shared MIDI channels (`G_ROUTE = TRACK`):** 4-bit track ownership masks, multi-track CC64 sustain, pitch bend, mod wheel, expression, aftertouch, CC74/CC71, and Program Change propagation.
- **Backwards-compatible project format:** Stores Fantasy CFW expanded patterns, `8` flash slots (`FUN11`), `PARTS` (`XFADE` & `DUEL`), and `DUELL` per-track/FX configuration with automatic migration of `v0.7–v0.13` and Felucca 1.8.4 projects.

### 49 Selectable Synthesis Engines & 1,235 Factory Presets (Universal `INIT` 49/49)
All **13 stock Felucca 1.8.4 engines** + **`ADPCM`** enabled by default + **35 engines** ported from DUELL (`OSCILL/R`), Guru-600 (`MarcGoudy/guru-600`), Stallion 1.1 (`EberonLtd/stallion-fm1`), Mutable Instruments (`pichenettes/eurorack` + KARMA), Caravel (`bonszaimusic`), Erica Synths LXR-02 DSP, Quantum GammaWave, Saadet, Optimist, plus **FuMi-1** curated FM6 banks — browsable in **`SAVE > PRESETS`** grouped into 6 synthesis families with aligned ≤ 4-char tags, 100% category coverage, **Universal `INIT` (49/49)**, and a dedicated **`LIST = INIT`** filter:

| Category | Engines |
| --- | --- |
| **Stock Felucca + ADPCM (14)** | `ANALOG`, `PHASE`, `LOFI`, `SAMPLE`, `VOICE` (32 presets), `TRIO`, `WHEEL`, `GRAIN` (34 presets), `PHYS` (40 presets), `DRUM`, `NOISE`, `FM6`, `SLICE`, `ADPCM` |
| **Stallion 1.1 Synthesis Quartet (+369 Level-Matched Presets)** | **`RODEO`** (#44 Oberheim OB-Xa/OB-8 2-VCO Hard Sync/X-MOD + 6-mode SVF w/ self-osc `RES 124..127`, 32v, 32 presets), **`MARE`** (#45 Moog Matriarch 4-VCO + dual stereo TPT ladder `SPACE`/`SPLT` + paraphonic mode, 16v, 32 presets), **`FMX`** (#46 6-op multi-wave PM/FM/RING w/ 10 waves & 40 algorithms, 16v, 32 presets), **`HYBRID`** (#47 3-osc × 10 modes + 2 filters incl. LADDER + 16-slot matrix + 4 macros `M1..M4`, 16v, 32 presets), plus +241 Stallion presets appended across `VPS`, `STRINGS`, `WSEQ`, `TERRAIN`, `VECTOR`, `WAVE`, `ACID`, `VOICE`, `GRAIN`, `PHYS` |
| **Mutable Instruments Synthesis Quintet (95+ algorithms)** | **`PRISM`** (all **24 Plaits models** incl. `SWARM`, `WAVE` 8×8, `CHORD`, `6OP A/B/C`, `SPECH` LPC/SAM speech & live `AUX` blend at 8–12 voices), **`ELEM`** (Elements `BOUNC`/`PICK`/`BOW`/`BLOW` at 44.1 kHz + **8-voice polyphonic Ominous Voice**), **`RINGS`** (all **6 official Rings modes**: `MODAL`, `SYMP`, `STRNG`, `FM`, `SYMPQ`, `STRRV`), **`MACRO`** (all **48 Braids shapes** at 2× OS `88.2 kHz → 44.1 kHz`, 12 voices), **`BEADS`** (hidden **12-bank Beads Wavetable Granular Synth**, 4 bit-depth qualities `4BIT`/`16+6`/`7BIT`/`16BT`, 8 voices + built-in Beads stereo reverb) |
| **Analog / Classic Polysynths** | **`P600`** (#48 Guru-600 Sequential Prophet-600 dual-VCO CEM3340 + Curtis CEM3372 4-pole LP + Poly-Mod + Unison + **255 factory slots** + 8 dedicated pages + Sequential/GliGli/Guru-600 `.syx` import/export), **`P5 REV4`** (Saadet Prophet-5 Rev 4 port: dual SSI Rev 1/2 + Curtis Rev 3/4 filters, 2× OS, `VINTAGE` drift, full Poly-Mod, thermal self-osc, 32 native presets, 4 deep-edit UI pages & raw Rev-4 SysEx import), **`SEM`** (Caravel Oberheim SEM 2-osc + continuous `STATE` LP↔Notch↔HP SVF + `VINT`, 32v, 8 presets), **`HADES`** (Caravel Dreadbox Hades dual divider sub-oscs + 3-pole 18 dB/oct LP + `BODY` 120 Hz shelf + `DRV`, 32v, 8 presets), **`ENSEMB`** (Caravel String/Choir/Dark morph + built-in 6-tap stereo ensemble, 16v, 14 presets), `CS80`, `JUNO`, `PROPHET`, `SUPER`, `STRINGS`, `ACID` |
| **Digital / Wavetable / Additive / FM** | **`DWAVE`** (#49 DUELL 32-voice band-limited harmonic wavetable synth w/ **26 multi-frame tables** × 64 harmonics + **`USR1..3`** `.wt`/`.wav` import + `BEND`/PolyBLEP `SYNC`/`STEPS`/`DTN`/SVF & 16 presets), **`ADDTV`** (Quantum GammaWave 32-voice 8-partial additive synth with morphable spectral profiles, per-partial decay, inharmonic `STRC`, sub-osc, SVF & 16 presets), `CZ` (phase distortion), `WAVE` (PPG/wavetable), `VPS` (vector phase shaping), `VECTOR` (4-wave joystick blend), `WSEQ` (wave sequencer), `TONE` (3-op FM), `SID` (reSID 6581/8580) |
| **Experimental / Granular / Percussion** | **`HEX`** (8-lane digital drum synthesizer built on Erica Synths LXR-02 open-source voice DSP — 5 kits, 8 presets, transient clicks, SVF, drive/crush, hat choke), **`DRUM-X`** (Quantum GammaWave Microtonic-style 8-lane A↔B morphable drum synth + GW-1 Trap, 12 kits), **`DRONE`** (coupled 4-generator network + **Caravel `CELL` modes** `CELLPR`/`CELLCH`/`CELLRG` + binaural `BEAT` + `HOLD`, 20 presets), `PLAITS`, `TERRAIN`, `STRETCH` |

### Generative Sequencer Suite (`SEQ > GEN` & `SEQ > GEN 2`)
Tap `SEQ` past `AUTOMATION` (`STEP → DETAIL → AUTOMATION → GEN → GEN 2`) to generate musical patterns directly into Felucca Unleashed's expanded 512-step sequencer (with live drum-grid / piano-roll preview and Editor SysEx `ED_GEN` cmd `98`):
- **`GRIDS`** *(Mutable Instruments Grids)* — authentic 5×5 bilinear topographic drum map (`MAP X`, `MAP Y`, `FILL`, `CHAOS`) driving multi-lane beats (`KICK`, `SNARE`, `CLAP`, `HATC`/`HATO` with accents) on `DRUM`/`DRUM-X`/`HEX` or percussive melodic lines on synths.
- **`MARBL`** *(Mutable Instruments Marbles)* — stochastic Deja Vu loop melody & rhythm generator (`DEJA`, `BIAS`, `STEPS`, `SEED`) locked to your track's `ROOT` & `SCALE`.
- **`TB3PO`** *(Acid 303 Generator)* — classic acid bassline generator (`DENS`, `ACC`, `SLIDE`, `OCT 1..3`, `SEED`) with automatic rest-safe slides, ready for `#28 ACID` or any synth.
- **`HARM`** *(Multi-Track Harmony Composer)* — 6 musical chord progressions (`DRONE`, `SWAY`, `DEEP`, `EPIC`, `POP`, `MOOD`) composing coordinated Track 1 `BASS`, Track 2 voice-led 3-note polyphonic `CHRD`, and Track 3 motif `LEAD` (`SCOPE = ALL` or single `TRK`).

### Expanded Sound Libraries
- **FM6 DX7 Voice Packs (+101 voices, 109 total presets):** **+80 curated 6-op FM voices** (`KEYS`, `BASS`, `BELLS`, `PADS`, `80S`, slots `41..120`) plus **+21 FuMi-1 Japanese & shigin voices** (`JP KOTO`..`MOKUGYO`, slots `121..141`) added alongside Felucca's factory FM6 slots.
- **SAMPLE Sets (10 total):** Felucca's built-in sets plus 5 additional CC0 multi-zone sets (`BASS`, `VIBES`, `HORNS`, `STRGS`, `SCRCH`).
- **DRUM & DRUM-X Kits (56 total):** Felucca's 44 `DRUM` kits (stock + 32 synth kits + `KAWA`/`PLAITS`/`X909`/`X808` + 8 X0X styles) plus **12 A↔B morphable `DRUM-X` synth kits** (leaving `DRUM` 100% untouched).

### Expanded Insert FX, Reverbs, MI Granular FX, Stereo/Grain Delay & Live Punch-In FX
- **35 Per-Track Insert FX (`FX > INSERT`):** Felucca's 8 stock inserts (`SOFT`, `HARD`, `FOLD`, `FUZZ`, `CRUSH`, `PHASR`, `FLANG`, `CHOR`) plus **27 Unleashed inserts**: `SFLD`, `RECT`, `HARM`, `RING`, `SUB`, `SLEW`, `FRMT`, `TAPE`, `SPIT`, `JUNO` (I / II / I+II chorus), `EQ3`, `WIDE`, `COMP`, **6 Quantum GammaWave inserts** (`HRTH`, `FLUX`, `COMB`, `SCRM`, `NTCH`, `APAN`), **2 official Mutable Instruments Warps inserts** (**`WARPS`** 6×-OS cross-modulation + 20-Band Vocoder, **`FREQS`** Bode Frequency Shifter), **5 Stallion inserts** (**`PITCH`** TripDeck 1v pitch shifter, **`PIT2`** TripDeck 2v harmonizer, **`PHAS6`** CS-1 6-stage analog phaser, **`DELAY`** short 2–92 ms track delay, and **`LOCMP`** Airwindows Pop3 lo-fi compressor), and **`#35 VINYL`** (DUELL vinyl wow/flutter, dust hiss & stochastic surface crackle).
- **Modulation, Delay, Arpeggiator & Sequencer Polish:** Chaotic non-repeating **`CHAO`** LFO wave on both LFO 1 & LFO 2, free **`ms` Global Delay times (`35..780 ms`)**, **`ARP INCL`** inclusive up-down mode, **`ALLOC POLY2`** tail-cutting polyphonic allocation, and **Ratchet `x1..x8`**.
- **17 Stereo Send Reverbs & Granular Processors (`FX > REVERB`):** `ROOM`, `SPRING`, `HALL`, `PLATE`, `FDN8`, `VTINY` (Airwindows VerbTiny), **3 Quantum GammaWave spatial reverbs** (`SHIMR`, `RESO`, `CLOUD`), **all 4 official Mutable Instruments Clouds modes** (**`CLD:GR`** Granular, **`CLD:ST`** WSOLA Stretch, **`CLD:LP`** Looping Delay, **`CLD:SP`** ***Spectral Madness*** 4096-pt STFT Phase Vocoder), and **all 4 official Mutable Instruments Beads media qualities** (**`BDS:DT`** Dirty Tape w/ Wow & Flutter, **`BDS:CT`** Clean Tape, **`BDS:VN`** Vintage Digital, **`BDS:DG`** Digital, with `SIZE = 127` unlocking Beads' Delay Mode).
- **Dedicated Mutable Instruments Granular Control (`FX > MI FX`):** 4 dedicated real-time controls for Clouds & Beads (`PITCH -24..+24 st`, `DENS`, `POS`, and live `FREZ` buffer freeze) + Editor SysEx `ED_MI` (cmd 97).
- **Advanced Stereo/Grain Delay (`FX > DLY 2`):** Adds `MODE` (`STD` / `PING` ping-pong / `ANLG` saturating wow & flutter / `A+PP`), grain `PITCH` (`-12..+12` st), grain `SPRAY`, and stereo `WIDE` (bit-identical to stock delay when set to `STD / 0 / 0 / 0`).
- **9 Live MIDI Punch-In FX (`FX` Hold Layer):** Appended to Felucca's `FX` performance layer: **`VIBRATO`** (`F5`) and **`PITCH DIVE`** (`G5`) mapped by default, plus **`STUT 1/8`**, **`STUT 1/16`**, **`HALF TEMPO`**, **`DEC-`**, **`DEC+`**, **`ATK+`**, and **`RANDOM`** assignable to any of the 16 white keys via `FX + PRESETS`.
- **Master Bus Dynamics (`FX > MASTER`):**
  - `COMP`: Bus glue compressor + lookahead brickwall limiter (`OFF`, `GLUE`, `PUNCH`, `PUMP`, `LIMIT`, `MAX`).
  - `DUCK`: Kick sidechain ducking triggered by both `DRUM` and `DRUM-X`, applied cleanly to melodic synth tracks.

### Fantasy CFW Expanded Limits & Persistent `/data/` Storage (`v0.13`)
- **Expanded Sequencer & Song Ceilings:** **512-step patterns (`NSTEP = 512`)** per track (8× stock FM-1 limit, selectable up to 512 steps across `LEN`, `BAR`, and `STEP`), **1,024 motion automation events** per pattern (`MOTION_MAX = 1024`), **127-row × 99-repeat Song chains** (`CHAIN_ROWS = 127`, `CHAIN_REP_MAX = 99`), and **8 internal flash project slots** (`PROJ_SLOTS = 8`, `FUN11` format with automatic migration from legacy projects).
- **Persistent Host Storage (`SAVE > FILES`):** Direct file browser for saving and loading **projects (`/data/projects/*.f11`)**, **patterns (`/data/patterns/*.fpt`)**, **songs (`/data/songs/*.fsg`)**, and **Prophet-600 SysEx patches/banks (`/data/p600/*.syx`)** on Remote FM-1's sandboxed `fs1` storage.

### Guru-600 Suite: Prophet-600 Engine, Dual Serial Inserts, Performance & 3D Visualizer (`v0.13`)
Ported and adapted from [Guru-600](https://github.com/MarcGoudy/guru-600) (`v1.4.2`, Marc Massé, `GPL-3.0-only`):
- **`#48 P600` (Sequential Circuits Prophet-600):** Authentic dual-VCO CEM3340 (`TRI`/`SAW`/`PULSE` + PW) + Curtis CEM3372 4-pole resonant LP filter + Poly-Mod + Unison + Arpeggiator + **255 factory slots** (`100` Sequential + `155` additional slots), **8 dedicated engine pages**, **Sequential / GliGli / Guru-600 `.syx` import/export**, and **GliGli MIDI CC mapping** (plus `CC16..19` / `CC80..83` support).
- **Dual Serial Track Inserts (`FX > INSERT` → `FX > INSERT 2`):** Independently run **a second full insert effect** in series after `INSERT 1` across any of the **34 insert algorithms**, paired with **`FX > INSRT 2M`** (`MIX` + per-track bipolar DJ **`FILT`**).
- **Global FX Bypass (`MENU > AUDIO > EFFECTS: ON/OFF`):** Single-switch global bypass for master/send/insert effects.
- **Universal `SAVE > MORPH` & `MUTATE`:** Morph smoothly between two presets or generate controlled random sound variations (`MUTATE`) across **every synthesis engine**, with **`SAVE`-hold Undo**.
- **Chord Memory (`SCL > CHORD > MEM`):** **`LEARN → KEEP`** live chord memory per track that recalls captured voicings across the keyboard.
- **`MENU > MIDI > MIDI KNOBS` (`CC16..19` / `CC80..83`):** Assignable MIDI CC destinations for external controllers plus real-time `cc_hit` activity feedback.
- **`ENV` Parameter Shortcuts:** **`ENV + PRESETS`** (`×10` coarse/bank jump) and **`ENV + KNOB`** instant parameter reset.
- **11-Mode Q16 3D Audio Visualizer (`MENU > DISPLAY > 3D`):** Real-time stereo waveform/spectrum 3D visualizer with `OFF`, `AUTO`, and **11 selectable geometric styles** (`DISC` .. `HELIX`).

### DUELL 1.5.1 Suite: `#49 DWAVE`, Universal Voice Chain, Mastering FX & Morph/Macros (`v0.14`)
Ported and adapted from [DUELL](https://github.com/oscillr/DUELL) (`v1.5.1`, OSCILL/R, `GPL-3.0-only`):
- **`#49 DWAVE` Harmonic Wavetable Synth:** 32-voice band-limited wavetable engine with **26 mathematical multi-frame tables** (`19 × 64` harmonics across 5 pitch levels), **3 persistent user slots (`USR1..3`)** loading `.wt` and mono/stereo `.wav` files from `/data/wavetables/`, `BEND`, PolyBLEP hard `SYNC`, `STEPS`, `DTN`, 2-pole Simper SVF (`CUT`/`RES`), **16 presets**, and **`INIT` (`49/49`)**.
- **Universal Per-Voice Synthesis Chain (All 49 Engines):**
  - **`EDIT > SUB OSC`:** Per-track sub-oscillator (`SINE`/`TRI`/`SQR`/`PLS`, `-2`/`-1`/`0` octaves, `HARM` octave stacking).
  - **`EDIT > TWIN FLT` & `TWIN 2/2`:** 6-mode per-voice second filter (`LP`, `BP`, `HP`, `NOTCH`, 4-pole `LADDER`, pitch-tracked `COMB`) with `DRIVE`, `SERIES`/`PARALLEL` routing, `BLEND`, `LINK`, `ENV`, `F2 KTR`, and Matrix `CUT2`/`RES2`.
  - **`ENV > CYCLE` & `CYCLE 2`:** Per-voice `LOOP`/`ONCE` modulation envelope with quadratic `CURVE` and tempo `SYNC` (`CYC` in `LFO > MOD`).
  - **`EDIT > VOICE 4`:** Organic per-voice **`ANALOG DRIFT`** and centered **`PATCH TRIM` (`-12 dB .. +12 dB`)**.
- **Finishing & Mix FX:** **`#35 VINYL`** insert (total **35** insert algorithms), **stereo `BBD CHORUS`** (+ `HISS`), **`ANALOG WARMTH`** (`0..100%`), **`BASS MONO`** (`0..100%`), **`REVERB LOW CUT`**, Delay **`RAND` / `OCT+`** modes (`FX > DLY 3`), **MIDI Note & Beat-`PUMP` `DUCK`** (`FX > MASTER 2`), and **`STOP ALL` smooth 25 ms FX tail flush** (double-tap `PLAY`).
- **Performance, Macros & Smart Morph (`SAVE > MACROS` / `MACROS 2`):** **5 Universal Transient Macros** (`TIMBR`, `ENV`, `FILTR`, `CHAR`, `MOTN` + `CC56..60`), **Smart `MORPH` / `WILD` + `ROLL CHAINED` + Matrix `MRPH`**, **`PARTS` `XFADE`** (velocity layer crossfading), and **`PARTS` `DUEL`** (hard L/R dual-mono isolation).

### FuMi-1 Suite: Japanese FM6 Patches, Microtuning, Articulations & `Oroshi` (`v0.15`)
Ported and adapted from [FuMi-1](https://github.com/cartesive/fumi-1) (`v1.1.1`, `cartesive`, `GPL-3.0-only`):
- **21 Curated Japanese / Shigin `ENG_FM6` Voices (Pack 6, Slots `121..141`, Presets `88..108`):** 5 velocity-timbre-sculpted Kotos (`JP KOTO`, `JP KOTO 2`, `KOTO PLUCK`, `KOTO RING`, `KOTO WARM`), `KUGO HARP`, 4 Bells (`JP CHIMES`, `RIN BELL`, `ST BELL`, `ICE BELLS`), 4 Winds (`SHAKUHACHI`, `BAMB FLUTE`, `DRAGON FLT`, `SHO REED`), 4 Sustained Strings/Winds (`KOKYU BOW`, `JP CLARINT`, `JP STRINGS`, `FAIRYTALE`), and 3 Traditional Percussion voices (`JP TAIKO`, `HYOSHIGI`, `MOKUGYO`).
- **Japanese Scales & Microtonal Temperaments Across All 49 Engines (`SCL > TUNING` / `MICRO` & `MENU > AUDIO > TEMPER`):** Appends **`IN` (`陰`), `YO` (`陽`), `MINYO` (`民謡`)** to `P_SCALE`, plus global **`SUIKO` (*純正律*)**, **`KOTO` (Pythagorean)**, and editable **12-degree `USER` (`±50 ct`)** temperaments with **`DEPTH` (`0..150 %`)** and **`A4 REF` (`430..445 Hz`)**.
- **Expressive String/Wind Articulation (`EDIT > FUMI ART` / `FUMI BND`):** Uniform **`Yoin` (余韻)** post-release ring-out (`20 ms .. 8 s`), **`Hikiiro`** (`-40 ct` pluck dip), **`Atooshi`** (`+100 ct` delayed push), **`Oshide`** (`+200 ct` finger squeeze), and **cubic Hermite S-curve sprung pitch bend** (`SEMI` / `WHOLE` / next **`SCALE`** degree, hold or tap-flick return).
- **`ARP` `TRILL` & `OROSHI` Accelerando (`ARP > ARP 3`):** Traditional *KA-ta* asymmetric pair-trill (`Pair gap 30..50 %` w/ `45 ms` anti-flam floor, `Ta level` velocity timbre contrast, micro-`Jitter`) and exponential **`OROSHI` (`颪`)** accelerando roll (`NONE` / `SHORT` / `MED` / `LONG`).

### Preserved Felucca 1.8.4 Core
- Full 4-track polymetric sequencer (expanded up to **512 steps**, ratchets `x1..x8`, step conditions, nudge, slide, tie, 1,024-event motion automation, and 127-row song chain).
- Arpeggiator, chord keys, scale quantizer, 4-slot modulation matrix, slicer, and aftertouch.
- Stock Felucca engine indices (`0..14`), baseline audio output (`chord rms 0.0640 / peak 0.252`), and git submodules (`firmware/engines/`, `firmware/bsp/`) remain untouched.

---

## Development Status

**Current version: `v0.15` (`felucca_unleashed-0.15.rfm1`)**

- Core audio, 32-voice polyphony, 4-timbral `PARTS` / `PARTS 2` (`XFADE` & `DUEL`) + `PRO` perceptual curves, **FuMi-1 Suite** (21 Japanese/shigin `FM6` voices, `IN`/`YO`/`MINYO` scales, `SUIKO`/`KOTO`/`USER` microtonality + `DEPTH`/`A4`, `Yoin`/`Hikiiro`/`Atooshi`/`Oshide`/Hermite S-curve sprung bend, `ARP TRILL` & `OROSHI`), **DUELL 1.5.1 Suite** (`#49 DWAVE` + `.wt`/`.wav` `/data/wavetables/`, Universal Per-Voice `SUB OSC` / 6-mode `TWIN FILTER` / `CYCLE` env / `DRIFT` / `TRIM`, `#35 VINYL`, `BBD CHORUS`, `ANALOG WARMTH`, `BASS MONO`, `REVERB LOW CUT`, Delay `RAND`/`OCT+`, MIDI/`PUMP` `DUCK`, `STOP ALL` FX flush, **5 Universal Macros**, Smart `MORPH` + `ROLL CHAINED`), **Fantasy CFW expanded ceilings** (`512`-step patterns, `1,024` motion events, `127`-row × `99`-repeat Song chains, `8` flash slots `FUN11`, and `/data/` `SAVE > FILES`), all **49 selectable engines**, **universal `INIT` across all 49/49 engines** (`LIST = INIT`), **1,235 factory presets**, **4 Generative Sequencers** (`GRIDS`, `MARBL`, `TB3PO`, `HARM`), retrospective **`CAPTURE`**, live **`CHORD EXT` / `MEM`**, **`LFO 2`** + **`CHAO`**, **`ARP TURING` / `INCL` / `TRILL` / `OROSHI`**, **`LATCH`**, **`ALLOC POLY2`**, **Ratchet `x1..x8`**, **dual serial track inserts (`INSERT -> INSERT 2`, 35 algorithms)** + DJ **`FILT`**, **17 stereo reverbs/granular processors** + **`AFTERBURNER`**, `FX > MI FX`, `FX > DLY 2` + free **ms Delay times**, 9 live MIDI Punch-In FX, **`EFFECTS ON/OFF`**, **`MIDI KNOBS`**, `ENV` shortcuts, **`MENU > DISPLAY > 3D` (11 modes)**, and master bus FX are implemented and verified under `wasm3` (**16 automated suites**, incl. FuMi-1 Suite).
- Real-device testing targets **Remote FM-1 `v0.3.0+` for Android** on flagship tablets and smartphones.

---

## Credits & Licence

Felucca Unleashed is free software licensed under **[GPL-3.0-only](LICENSE)**.

- **Upstream firmware:** Forked from [Felucca 1.8.4](https://github.com/hugelton/Felucca) by Leo Kuroshita (`@kurogedelic`, Hügelton Instruments).
- **Submodules:** Uses [Felucca-Engines](https://github.com/hugelton/Felucca-Engines) (MIT) and [felucca-bsp](https://github.com/hugelton/felucca-bsp) (MPL-2.0).
- **Ported engines, kits, samples, generative sequencers, and DSP FX:** Built upon the work of FuMi-1 (`cartesive`, `v1.1.1`, GPL-3.0-only — 21 curated `FM6` Japanese/shigin voices w/ Tim Conrardy / Tim Garrett / Aminet `patches.fm` attributions, `IN`/`YO`/`MINYO` scales, `SUIKO`/`KOTO`/`USER` temperaments, `Yoin`/`Hikiiro`/`Atooshi`/`Oshide`/Hermite S-curve bend, and `ARP TRILL`/`OROSHI`), DUELL (`OSCILL/R`, `v1.5.1`, GPL-3.0-only — `DWAVE` #49 + 26 wavetables, Universal Per-Voice `SUB OSC`/`TWIN FILTER`/`CYCLE`/`DRIFT`/`TRIM`, `#35 VINYL`, `BBD CHORUS`, `ANALOG WARMTH`, `BASS MONO`, `REVERB LOW CUT`, Delay `RAND`/`OCT+`, MIDI/`PUMP` `DUCK`, `STOP ALL` FX flush, 5 Macros, Smart `MORPH`/`ROLL CHAINED`, `PARTS` `XFADE`/`DUEL`), Guru-600 (`Marc Massé` / `@MarcGoudy`, `v1.4.2`, GPL-3.0-only — `P600` engine + Sequential/GliGli `.syx` import/export, 255 factory slots, dual serial inserts, `EFFECTS ON/OFF`, universal `MORPH`/`MUTATE`, `CHORD MEM`, `MIDI KNOBS`, `ENV` shortcuts, and 11-mode 3D visualizer), Stallion (`Eberon Limited` / `John Gorman`, `zvenson` / OberVave, `anonymousacademe` / TripDeck, GPL-3.0-only — `RODEO`, `MARE`, `FMX`, `HYBRID`, +369 level-matched presets, `PITCH`/`PIT2`/`PHAS6`/`DELAY`/`LOCMP` inserts, LFO `CHAO`, ms Delay, `ARP INCL`, `POLY2`, Ratchet `x8`), Mutable Instruments (`Émilie Gillet`, MIT / GPL-3.0-or-later — `PRISM` 24-model Plaits, `ELEM` Elements+Ominous, `RINGS` 6-mode, `MACRO` 48-shape Braids, `BEADS` 12-bank Wavetable Granular Synth & 4-media processor, Clouds 4-mode incl. Spectral Madness, Warps 6×-OS Xmod/20-band Vocoder/Bode Freq Shifter, Grids 5×5 drum map & Marbles Deja Vu), Erica Synths (`LXR-02` open-source drum DSP for `#40 HEX`, GPL-3.0-only, see [LICENSES/LXR-NOTICE.md](LICENSES/LXR-NOTICE.md)), KARMA (`Ariel Muchnik`, GPL-3.0-only), Quantum GammaWave / GW-1 / JIANT FM (`Guillermo Lauria`, `Frederic Valente`, `Juan Ignacio Antonucci`, GPL-3.0-only), Saadet (`Kerem Kilic` / Ellic Studio, MPL-2.0 — `P5 REV4`), Optimist (`w0ts`), Clipper (`3dSam`), CS-1 (`twochannels`), Caravel (`bonszaimusic`), Jangada (`Thiago Goncalves`), Mini-Tone (`Stephane Schmitz` / reSID 0.16 data by `Dag Lem`), Melodee (`Kerem Kilic` / uPD933 model by `Devin Acker`), Hortator (`DEADACTIVE`), fm-106 / KR-106 (`PatttF` / Kayrock Screenprinting), Kawa Tracker (`Guizmoh`), Airwindows VerbTiny & Pop3 (`Chris Johnson`, MIT), X0X / TB-3PO / Open303 / 9W9 / 8W8 / ER-99 / sc808 (`Charles Vestal`, `djphazer`, `Robin Schmidt`, `athousanddetails`, `Matthew Cieplak`, `Yoshinosuke Horiuchi`), MSFA (Apache-2.0), DaisySP (MIT), Rings (MIT), and `snes_spc` (LGPL-2.1+).
- Full notices and licence texts are included in [CREDITS.md](CREDITS.md), [LICENSING.md](LICENSING.md), and `LICENSES/`.

M-VAVE and FM-1 are trademarks of their respective owners. Felucca Unleashed is an independent community fantasy custom firmware project and is not affiliated with, endorsed by, or supported by M-VAVE or Hügelton Instruments.
