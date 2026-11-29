# Felucca Unleashed

[![Version: v0.12](https://img.shields.io/badge/version-v0.12-brightgreen.svg)](#development-status)
[![License: GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue.svg)](LICENSE)
[![Target: Remote FM-1 (Android)](https://img.shields.io/badge/target-Remote%20FM--1%20(Android)-brightgreen.svg)](#target-platform--requirements)

**Felucca Unleashed** (`v0.12`) is a **fantasy custom firmware** forked from [Felucca 1.8.4](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments).

> **Documentation:** Read the full **[Felucca Unleashed User Manual](docs/MANUAL.md)** for detailed guides on 32-voice polyphony, 4-timbral `PARTS` modes, multi-track MIDI routing, all **33 new synthesis engines** (including **`P5 REV4`**, **`ADDTV`**, **`DRUM-X`**, **`HEX`**, the **Mutable Instruments synthesis quintet `PRISM` / `ELEM` / `RINGS` / `MACRO` / `BEADS`**, the **Caravel trio `SEM` / `HADES` / `ENSEMB`** + **`DRONE` CELL modes**, and the **Stallion quartet `RODEO` / `MARE` / `FMX` / `HYBRID`**), **943 curated factory presets** (+369 level-matched Stallion presets), **Universal `INIT` (47/47 engines)** & family-organized `SAVE > PRESETS` browser (`LIST = INIT`), **4 Generative Sequencers (`SEQ > GEN` / `GEN 2`)**, retrospective MIDI **`CAPTURE`** looper (`SEQ > CAPTURE`), live **`CHORD EXT`** detector (`SCL > EXT`), independent per-track **`LFO 2`** + chaotic **`CHAO`** LFO wave, **`ARP TURING`** & **`ARP INCL`**, per-track **`LATCH`**, **`ALLOC POLY2`**, **Ratchet `x1..x8`**, **`AFTERBURNER`** (10–60 s post-reverb FDN), bipolar per-track DJ **`FILT`**, **34 track insert FX** (incl. `PITCH`, `PIT2`, `PHAS6`, `DELAY`, `LOCMP`), **17 stereo reverbs/granular processors**, **`FX > MI FX`**, **`FX > DLY 2`** + free **ms Delay times (`35..780 ms`)**, **`FX > MASTER`**, and 9 live MIDI Punch-In FX.

Instead of shrinking features to fit the physical M-VAVE FM-1's microcontroller flash, SRAM, and CPU ceiling, Felucca Unleashed asks: *what would Felucca look like with no embedded hardware bottleneck?* It preserves Felucca 1.8.4's workflow, UI, sequencer, modulation matrix, project format, and stock sound character while expanding the instrument to **32 voices**, **4-timbral performance modes**, **47 selectable synthesis engines**, **943 factory presets with universal `INIT` (47/47)**, **44 `DRUM` + 12 morphable `DRUM-X` + 5 `HEX` digital drum kits**, **4 Generative Sequencers (`GRIDS`, `MARBL`, `TB3PO`, `HARM`)**, retrospective **`CAPTURE`** MIDI looper (1–32 bars w/ overdub & non-destructive `QUANT`), live **`CHORD EXT`** cross-track chord-extension follower (`7` / `7+9` / `7+9+13`), independent per-track **`LFO 2`** (`LFO2`/`S&H2`/`SLEW2`) + chaotic **`CHAO`** wave, **`ARP TURING`** / **`ARP INCL`**, per-track **`LATCH`**, **`ALLOC POLY2`**, **Ratchet `x1..x8`**, **10 sample sets**, **+80 DX7 FM6 voices**, **34 track insert FX** + bipolar DJ **`FILT`**, **17 stereo send reverbs & granular processors** + **`AFTERBURNER` (10–60 s post-reverb FDN)**, **`FX > MI FX`**, **`FX > DLY 2`** + free ms Delay times, **9 live MIDI Punch-In FX**, and a **master bus compressor/limiter with kick ducking**.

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
  - **32 voices:** `ANALOG`, `PHASE`, `LOFI`, `SAMPLE`, `TRIO`, `WHEEL`, `NOISE`, `SLICE`, `ADPCM`, `VPS`, `STRINGS`, `WSEQ`, `SUPER`, `TERRAIN`, `VECTOR`, `CZ`, `WAVE`, `TONE`, **`ADDTV`**, **`SEM`**, **`HADES`**, **`RODEO`**
  - **16 voices:** `FM6`, `VOICE`, `CS80`, `JUNO`, `PROPHET`, `P5 REV4` (with 2× oversampling), **`ENSEMB`** (6-tap stereo ensemble), **`MARE`** (4-VCO stereo dual-ladder / paraphonic), **`FMX`** (6-op multi-wave PM/FM/RING), **`HYBRID`** (3-osc + 2-filter + 16-slot matrix)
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
  - **`PRO` (default)** applies musical non-linear curves to Track **`LEVEL`** (Audio Taper anchored at `104 = -4.0 dB` preserving all 943 factory presets while making `v=32..96` smoothly audible), **`P_DIST`** (progressive log-drive), **`P_IMIX`** (Equal-Power `cos`/`sin` crossfade across all 34 inserts), **FX Sends** (`CHOR`/`DLY`/`REV` concave taper), **Filter `RES`** (log-$Q$ sweep across 23 resonant engines), **`ENV ATK/DEC/REL`** (3-segment musical time curve), and tuned Remote FM-1 touch `accel()`.
  - **`STOCK`** restores bit-identical Felucca 1.8.4 behavior for legacy projects and golden comparisons.
- **Stuck-note immune routing & Shared MIDI channels (`G_ROUTE = TRACK`)**: 4-bit track ownership masks, multi-track CC64 sustain, pitch bend, mod wheel, expression, aftertouch, CC74/CC71, and Program Change propagation.
- **Backwards-compatible project format:** Keeps `G_COUNT = 27` intact by packing `PARTS` config in inert `G_SYNC`, `G_INFO`, and `G_ENGGO` slots with automatic migration of `v0.7–v0.11` and Felucca 1.8.4 projects.

### 47 Selectable Synthesis Engines & 943 Factory Presets (Universal `INIT` 47/47)
All **13 stock Felucca 1.8.4 engines** + **`ADPCM`** enabled by default + **33 engines** ported from Stallion 1.1 (`EberonLtd/stallion-fm1`), Mutable Instruments (`pichenettes/eurorack` + KARMA), Caravel (`bonszaimusic`), Erica Synths LXR-02 DSP, Quantum GammaWave, Saadet, Optimist, and the FM-1 CFW ecosystem — browsable in **`SAVE > PRESETS`** grouped into 6 synthesis families with aligned ≤ 4-char tags, 100% category coverage, **Universal `INIT` (47/47)**, and a dedicated **`LIST = INIT`** filter:

| Category | Engines |
| --- | --- |
| **Stock Felucca + ADPCM (14)** | `ANALOG`, `PHASE`, `LOFI`, `SAMPLE`, `VOICE` (32 presets), `TRIO`, `WHEEL`, `GRAIN` (34 presets), `PHYS` (40 presets), `DRUM`, `NOISE`, `FM6`, `SLICE`, `ADPCM` |
| **Stallion 1.1 Synthesis Quartet (+369 Level-Matched Presets)** | **`RODEO`** (#44 Oberheim OB-Xa/OB-8 2-VCO Hard Sync/X-MOD + 6-mode SVF w/ self-osc `RES 124..127`, 32v, 32 presets), **`MARE`** (#45 Moog Matriarch 4-VCO + dual stereo TPT ladder `SPACE`/`SPLT` + paraphonic mode, 16v, 32 presets), **`FMX`** (#46 6-op multi-wave PM/FM/RING w/ 10 waves & 40 algorithms, 16v, 32 presets), **`HYBRID`** (#47 3-osc × 10 modes + 2 filters incl. LADDER + 16-slot matrix + 4 macros `M1..M4`, 16v, 32 presets), plus +241 Stallion presets appended across `VPS`, `STRINGS`, `WSEQ`, `TERRAIN`, `VECTOR`, `WAVE`, `ACID`, `VOICE`, `GRAIN`, `PHYS` |
| **Mutable Instruments Synthesis Quintet (95+ algorithms)** | **`PRISM`** (all **24 Plaits models** incl. `SWARM`, `WAVE` 8×8, `CHORD`, `6OP A/B/C`, `SPECH` LPC/SAM speech & live `AUX` blend at 8–12 voices), **`ELEM`** (Elements `BOUNC`/`PICK`/`BOW`/`BLOW` at 44.1 kHz + **8-voice polyphonic Ominous Voice**), **`RINGS`** (all **6 official Rings modes**: `MODAL`, `SYMP`, `STRNG`, `FM`, `SYMPQ`, `STRRV`), **`MACRO`** (all **48 Braids shapes** at 2× OS `88.2 kHz → 44.1 kHz`, 12 voices), **`BEADS`** (hidden **12-bank Beads Wavetable Granular Synth**, 4 bit-depth qualities `4BIT`/`16+6`/`7BIT`/`16BT`, 8 voices + built-in Beads stereo reverb) |
| **Analog / Classic Polysynths** | **`P5 REV4`** (Saadet Prophet-5 Rev 4 port: dual SSI Rev 1/2 + Curtis Rev 3/4 filters, 2× OS, `VINTAGE` drift, full Poly-Mod, thermal self-osc, 32 native presets, 4 deep-edit UI pages & raw Rev-4 SysEx import), **`SEM`** (Caravel Oberheim SEM 2-osc + continuous `STATE` LP↔Notch↔HP SVF + `VINT`, 32v, 8 presets), **`HADES`** (Caravel Dreadbox Hades dual divider sub-oscs + 3-pole 18 dB/oct LP + `BODY` 120 Hz shelf + `DRV`, 32v, 8 presets), **`ENSEMB`** (Caravel String/Choir/Dark morph + built-in 6-tap stereo ensemble, 16v, 14 presets), `CS80`, `JUNO`, `PROPHET`, `SUPER`, `STRINGS`, `ACID` |
| **Digital / Wavetable / Additive / FM** | **`ADDTV`** (Quantum GammaWave 32-voice 8-partial additive synth with morphable spectral profiles, per-partial decay, inharmonic `STRC`, sub-osc, SVF & 16 presets), `CZ` (phase distortion), `WAVE` (PPG/wavetable), `VPS` (vector phase shaping), `VECTOR` (4-wave joystick blend), `WSEQ` (wave sequencer), `TONE` (3-op FM), `SID` (reSID 6581/8580) |
| **Experimental / Granular / Percussion** | **`HEX`** (8-lane digital drum synthesizer built on Erica Synths LXR-02 open-source voice DSP — 5 kits, 8 presets, transient clicks, SVF, drive/crush, hat choke), **`DRUM-X`** (Quantum GammaWave Microtonic-style 8-lane A↔B morphable drum synth + GW-1 Trap, 12 kits), **`DRONE`** (coupled 4-generator network + **Caravel `CELL` modes** `CELLPR`/`CELLCH`/`CELLRG` + binaural `BEAT` + `HOLD`, 20 presets), `PLAITS`, `TERRAIN`, `STRETCH` |

### Generative Sequencer Suite (`SEQ > GEN` & `SEQ > GEN 2`)
Tap `SEQ` past `AUTOMATION` (`STEP → DETAIL → AUTOMATION → GEN → GEN 2`) to generate musical patterns directly into Felucca's 64-step sequencer (with live drum-grid / piano-roll preview and Editor SysEx `ED_GEN` cmd `98`):
- **`GRIDS`** *(Mutable Instruments Grids)* — authentic 5×5 bilinear topographic drum map (`MAP X`, `MAP Y`, `FILL`, `CHAOS`) driving multi-lane beats (`KICK`, `SNARE`, `CLAP`, `HATC`/`HATO` with accents) on `DRUM`/`DRUM-X`/`HEX` or percussive melodic lines on synths.
- **`MARBL`** *(Mutable Instruments Marbles)* — stochastic Deja Vu loop melody & rhythm generator (`DEJA`, `BIAS`, `STEPS`, `SEED`) locked to your track's `ROOT` & `SCALE`.
- **`TB3PO`** *(Acid 303 Generator)* — classic acid bassline generator (`DENS`, `ACC`, `SLIDE`, `OCT 1..3`, `SEED`) with automatic rest-safe slides, ready for `#28 ACID` or any synth.
- **`HARM`** *(Multi-Track Harmony Composer)* — 6 musical chord progressions (`DRONE`, `SWAY`, `DEEP`, `EPIC`, `POP`, `MOOD`) composing coordinated Track 1 `BASS`, Track 2 voice-led 3-note polyphonic `CHRD`, and Track 3 motif `LEAD` (`SCOPE = ALL` or single `TRK`).

### Expanded Sound Libraries
- **FM6 DX7 Voice Packs:** **+80 curated 6-op FM voices** (`KEYS`, `BASS`, `BELLS`, `PADS`, `80S`) added alongside Felucca's factory FM6 slots.
- **SAMPLE Sets (10 total):** Felucca's built-in sets plus 5 additional CC0 multi-zone sets (`BASS`, `VIBES`, `HORNS`, `STRGS`, `SCRCH`).
- **DRUM & DRUM-X Kits (56 total):** Felucca's 44 `DRUM` kits (stock + 32 synth kits + `KAWA`/`PLAITS`/`X909`/`X808` + 8 X0X styles) plus **12 A↔B morphable `DRUM-X` synth kits** (leaving `DRUM` 100% untouched).

### Expanded Insert FX, Reverbs, MI Granular FX, Stereo/Grain Delay & Live Punch-In FX
- **34 Per-Track Insert FX (`FX > INSERT`):** Felucca's 8 stock inserts (`SOFT`, `HARD`, `FOLD`, `FUZZ`, `CRUSH`, `PHASR`, `FLANG`, `CHOR`) plus **26 Unleashed inserts**: `SFLD`, `RECT`, `HARM`, `RING`, `SUB`, `SLEW`, `FRMT`, `TAPE`, `SPIT`, `JUNO` (I / II / I+II chorus), `EQ3`, `WIDE`, `COMP`, **6 Quantum GammaWave inserts** (`HRTH`, `FLUX`, `COMB`, `SCRM`, `NTCH`, `APAN`), **2 official Mutable Instruments Warps inserts** (**`WARPS`** 6×-OS cross-modulation + 20-Band Vocoder, **`FREQS`** Bode Frequency Shifter), and **5 Stallion inserts** (**`PITCH`** TripDeck 1v pitch shifter, **`PIT2`** TripDeck 2v harmonizer, **`PHAS6`** CS-1 6-stage analog phaser, **`DELAY`** short 2–92 ms track delay, and **`LOCMP`** Airwindows Pop3 lo-fi compressor).
- **Modulation, Delay, Arpeggiator & Sequencer Polish:** Chaotic non-repeating **`CHAO`** LFO wave on both LFO 1 & LFO 2, free **`ms` Global Delay times (`35..780 ms`)**, **`ARP INCL`** inclusive up-down mode, **`ALLOC POLY2`** tail-cutting polyphonic allocation, and **Ratchet `x1..x8`**.
- **17 Stereo Send Reverbs & Granular Processors (`FX > REVERB`):** `ROOM`, `SPRING`, `HALL`, `PLATE`, `FDN8`, `VTINY` (Airwindows VerbTiny), **3 Quantum GammaWave spatial reverbs** (`SHIMR`, `RESO`, `CLOUD`), **all 4 official Mutable Instruments Clouds modes** (**`CLD:GR`** Granular, **`CLD:ST`** WSOLA Stretch, **`CLD:LP`** Looping Delay, **`CLD:SP`** ***Spectral Madness*** 4096-pt STFT Phase Vocoder), and **all 4 official Mutable Instruments Beads media qualities** (**`BDS:DT`** Dirty Tape w/ Wow & Flutter, **`BDS:CT`** Clean Tape, **`BDS:VN`** Vintage Digital, **`BDS:DG`** Digital, with `SIZE = 127` unlocking Beads' Delay Mode).
- **Dedicated Mutable Instruments Granular Control (`FX > MI FX`):** 4 dedicated real-time controls for Clouds & Beads (`PITCH -24..+24 st`, `DENS`, `POS`, and live `FREZ` buffer freeze) + Editor SysEx `ED_MI` (cmd 97).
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

**Current version: `v0.11` (`felucca_unleashed-0.11.rfm1`)**

- Core audio, 32-voice polyphony, 4-timbral `PARTS` routing, all **47 selectable engines** (including the **Stallion 1.1 quartet `#44 RODEO`, `#45 MARE`, `#46 FMX`, `#47 HYBRID`**) grouped cleanly by synthesis family in `SAVE > PRESETS` with aligned ≤4-character engine tags, **universal `INIT` presets across all 47/47 engines** (`LIST = INIT` filter + first slot per engine), **943 curated factory presets** (including **+369 level-matched Stallion 1.1 presets** across 14 engines), **4 Generative Sequencers** (`GRIDS`, `MARBL`, `TB3PO`, `HARM`), retrospective MIDI **`CAPTURE`** looper (`SEQ > CAPTURE`), live **`CHORD EXT`** detector (`SCL > EXT`), independent per-track **`LFO 2`** + chaotic **`CHAO`** LFO wave (LFO 1 & 2), **`ARP TURING`** & **`ARP INCL`**, per-track **`LATCH`**, **`ALLOC POLY2`**, **Ratchet `x1..x8`**, **34 track inserts** (incl. Stallion `PITCH`, `PIT2`, `PHAS6`, `DELAY`, `LOCMP`) + bipolar DJ **`FILT`**, **17 stereo reverbs/granular processors** + **`AFTERBURNER`**, `FX > MI FX`, `FX > DLY 2` + free **ms Global Delay times (`35..780 ms`)**, 9 live MIDI Punch-In FX, and master bus FX are implemented and verified under `wasm3` (**`242/242`** automated tests passing across 12 suites).
- Real-device testing focuses exclusively on **Remote FM-1 for Android** on flagship tablets and smartphones.

---

## Credits & Licence

Felucca Unleashed is free software licensed under **[GPL-3.0-only](LICENSE)**.

- **Upstream firmware:** Forked from [Felucca 1.8.4](https://github.com/hugelton/Felucca) by Leo Kuroshita (`@kurogedelic`, Hügelton Instruments).
- **Submodules:** Uses [Felucca-Engines](https://github.com/hugelton/Felucca-Engines) (MIT) and [felucca-bsp](https://github.com/hugelton/felucca-bsp) (MPL-2.0).
- **Ported engines, kits, samples, generative sequencers, and DSP FX:** Built upon the work of Stallion (`Eberon Limited` / `John Gorman`, `zvenson` / OberVave, `anonymousacademe` / TripDeck, GPL-3.0-only — `RODEO`, `MARE`, `FMX`, `HYBRID`, +369 level-matched presets, `PITCH`/`PIT2`/`PHAS6`/`DELAY`/`LOCMP` inserts, LFO `CHAO`, ms Delay, `ARP INCL`, `POLY2`, Ratchet `x8`), Mutable Instruments (`Émilie Gillet`, MIT / GPL-3.0-or-later — `PRISM` 24-model Plaits, `ELEM` Elements+Ominous, `RINGS` 6-mode, `MACRO` 48-shape Braids, `BEADS` 12-bank Wavetable Granular Synth & 4-media processor, Clouds 4-mode incl. Spectral Madness, Warps 6×-OS Xmod/20-band Vocoder/Bode Freq Shifter, Grids 5×5 drum map & Marbles Deja Vu), Erica Synths (`LXR-02` open-source drum DSP for `#40 HEX`, GPL-3.0-only, see [LICENSES/LXR-NOTICE.md](LICENSES/LXR-NOTICE.md)), KARMA (`Ariel Muchnik`, GPL-3.0-only), Quantum GammaWave / GW-1 / JIANT FM (`Guillermo Lauria`, `Frederic Valente`, `Juan Ignacio Antonucci`, GPL-3.0-only), Saadet (`Kerem Kilic` / Ellic Studio, MPL-2.0 — `P5 REV4`), Optimist (`w0ts`), Clipper (`3dSam`), CS-1 (`twochannels`), Caravel (`bonszaimusic`), Jangada (`Thiago Goncalves`), Mini-Tone (`Stephane Schmitz` / reSID 0.16 data by `Dag Lem`), Melodee (`Kerem Kilic` / uPD933 model by `Devin Acker`), Hortator (`DEADACTIVE`), fm-106 / KR-106 (`PatttF` / Kayrock Screenprinting), Kawa Tracker (`Guizmoh`), Airwindows VerbTiny & Pop3 (`Chris Johnson`, MIT), X0X / TB-3PO / Open303 / 9W9 / 8W8 / ER-99 / sc808 (`Charles Vestal`, `djphazer`, `Robin Schmidt`, `athousanddetails`, `Matthew Cieplak`, `Yoshinosuke Horiuchi`), MSFA (Apache-2.0), DaisySP (MIT), Rings (MIT), and `snes_spc` (LGPL-2.1+).
- Full notices and licence texts are included in [CREDITS.md](CREDITS.md), [LICENSING.md](LICENSING.md), and `LICENSES/`.

M-VAVE and FM-1 are trademarks of their respective owners. Felucca Unleashed is an independent community fantasy custom firmware project and is not affiliated with, endorsed by, or supported by M-VAVE or Hügelton Instruments.
