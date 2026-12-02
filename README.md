# Felucca Unleashed

[![Version: v0.28](https://img.shields.io/badge/version-v0.28-brightgreen.svg)](#development-status)
[![License: GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue.svg)](LICENSE)
[![Target: Remote FM-1 (Android)](https://img.shields.io/badge/target-Remote%20FM--1%20(Android)-brightgreen.svg)](#target-platform--requirements)

**Felucca Unleashed** (`v0.28`) is an **Open Source fantasy custom firmware** forked from [Felucca 1.8.4](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments), running as a `.rfm1` WebAssembly core inside **Remote FM-1 (`v0.3.0+`)**.

> **Project Goal:** Create a modern, deeply expressive open-source workstation synthesizer capable of matching and surpassing flagship commercial hardware keyboards such as the **Arturia MiniFreak / MiniFreak 49** in synthesis diversity, sound sculpting, per-voice modulation, integrated studio effects, hybrid generative sequencing, and live control — built **100% on Open Source technologies** (GPL-3.0 / MIT / MPL-2.0 / Apache-2.0).

> **Documentation & Tutorials:**
> - Read the full **[Felucca Unleashed User Manual (`v0.28`)](docs/MANUAL.md)**
> - Step-by-step **Spanish Tutorials**:
>   - [Tutorial 01 — Primeros Pasos, Controles Generales y Navegación](docs/tutorials/01_primeros_pasos_controles.md)
>   - [Tutorial 02 — Guía Maestra de los 52 Motores de Síntesis](docs/tutorials/02_motores_sintesis.md)
>   - [Tutorial 03 — Esculpido Sonoro: Filtros ZDF, Envolventes, LFOs y Super-Matriz](docs/tutorials/03_modulacion_y_filtros.md)
>   - [Tutorial 04 — Cadena de Efectos (`FX`): Inserts 1→2→3, Reverbs, Delays y Master](docs/tutorials/04_efectos_y_cadena_audio.md)
>   - [Tutorial 05 — Secuenciador Híbrido `Skiff + Tessera`, Arpegiador Moderno y Directo](docs/tutorials/05_secuenciador_arp_y_directo.md)

## Open Source Vision vs. Hardware Flagships (Arturia MiniFreak Benchmark)

Instead of shrinking features to fit the physical M-VAVE FM-1's microcontroller limits, Felucca Unleashed unleashes its DSP engine inside Remote FM-1 on Android:

| Capability | Commercial Benchmark (e.g. MiniFreak 49) | Felucca Unleashed (`v0.28`, Open Source) |
| --- | --- | --- |
| **Polyphony & Multitimbrality** | 6–12 voices, bi-timbral | **32 shared voices**, **4 independent parts** (`MONO` / 11-combo `LAYER` / `SPLIT` / `XFADE` / `DUEL`) |
| **Sound Engines** | ~22 oscillator types (VA, FM, Karplus, MicroFreak speech, granular) | **52 selectable engines** incl. **`#51 PHYS 2`** waveguide/bow/airjet+sympathetic body, **`#52 VOX PRO`** FOF+5-formant vocal synth, **`#50 GRNSM`** (`LIVEIN`+`USR1..4`), **`P600`**, **`P5 REV4`**, **`RODEO`**, **`MARE`**, **`FMX`**, **`HYBRID`**, **`DWAVE`**, **MI `PRISM`/`MACRO`/`ELEM`/`RINGS`/`BEADS`**, **`HEX`**, + **Dual-Engine `ENG A+ENG B` per voice** (`LYR`/`FLTFM`/`XFM`/`WRPS`/`VLKY`) |
| **Preset Library** | ~256–512 slots | **1,384 browsable presets** (`1,214` engine patches + expanded DX7/FuMi-1/P600 banks), **Universal `INIT` (52/52)**, calibrated gain leveling (`ul_preset_trim_tab.h`), **34 `"UL ..."` Showcase presets**, **4-char `PRST FIND` + `A-Z` sort** |
| **Filters & Audio-Rate Mod** | Analog SVF + basic FM | **Per-voice 13-mode ZDF/Z-Plane `Twin Filter`** (`OBX12`/`OBX24`/`K35`/`DIODE`/`ZPLAN`/`COMBB`), `SERIES`/`PARALLEL` routing, **44.1 kHz Audio-Rate Filter FM**, **`FolderADAA`**, Ring Mod, interactive **`FILTER` Bode curve** |
| **Envelopes, LFOs & Matrix** | 1 ADSR + Cycling Env + 2 LFO + 7-slot Matrix | **`ENV` + `ENV 2` + `CYCLE` + `Tides2` (kHz audio-rate) + 8-pt loopable `MSEG` + 16-node `LFO 1/2 Shaper` + 24-slot Super-Matrix (`MOD 24`) + `16` Tessera `CORDS` (`TIDE`/`SWARM`) + MPE & Poly-AT** |
| **Effects & Sampling** | 3-slot insert FX (11 algos) | **3 serial Inserts (`41` FX incl. `OTT`/`WARPS`/`FREQS`/`PHAS8`/`MAXM`/`TDRV`) + `DLY` + `17` stereo Reverbs (Clouds/`Spectral Madness`/Beads) + `BBD CHORUS` + `20-Band Vocoder` (`ain1` + inter-track) + Master Bus + 9 Punch-In FX** |
| **Sequencer & Arpeggiator** | 64-step seq + Spice/Dice + Arp | **512-step `Skiff` base sequencer** (per-note chord ties, `NUDGE`, `FLAM`, `FREE TAKE`, `4×512` `MOD LNS`, `SPICE`) layered seamlessly with **13 `Tessera` generators (`SEQ MIX`: `OVR`/`FILL`/`HARM`/`ACMP` + Live Key Follow + `COMMIT`)** & **`ARP PRO`** (`24` modes incl. `POLY`/`EUCLID`/`MARKOV`/`BROKEN`/`HOLLOW` + `RATCH%`/`OCT+%`/`MUTAT%`/`ARP>SEQ`) |

## Custom Firmware Lineage & Open Source Debt

Felucca Unleashed exists thanks to an extraordinary open-source M-VAVE FM-1 custom-firmware community. Rather than reinventing everything in isolation, it curates, harmonizes, and builds atop breakthroughs pioneered by these CFWs (all source attributions and licences are preserved in [CREDITS.md](CREDITS.md) and [`LICENSES/`](LICENSES/)):

- **Core Architecture & Hardware-Unchained Base:** **[Felucca 1.8.4](https://github.com/hugelton/Felucca)** (Leo Kuroshita / Hügelton Instruments) forms the 4-track OS, audio/UI framework, and original 13+1 engines; **Fune** & **FMini-1** explored the FM-1 community toolchain and alternative voice packs.
- **Deep Sequencer, Visual Identity & Workflow (`Skiff` & `NanoFreak`):** **Skiff (`v2.7.2`, `illuminus5`)** contributed the `512`-step deep sequencer (`NOTES`, `FEEL`, `FLAM`, `NUDGE`, `REC FEEL`, `FREE TAKE`), overlapping chord ties, `CHORD STRUM/FOLLOW`, drum `LANE MIX`, `SONG SND`, `T_TRK` multicolor identity, and themes; **NanoFreak** (plus Arturia MiniFreak workflow principles) inspired the **`v0.25`** coherent signal-flow page layout, dedicated `FILTER` live Bode graph, shaded ADSR visualization, and page-family visual color bars.
- **Generative Composition & Chaos (`Tessera`):** **Tessera (`v3.7.x`)** brought `13` algorithmic pattern generators (`TURING`, `EUCLID`, `MARKOV`, `ATLAS` Grids, `CONSTL`, `CHORD`, `ANSWER`), `61` microtonal scales, modular `CORDS` w/ Sprott `TIDE 1..3` & async `SWARM 1..8`, `MOD SCOPE`, long-form arrangement, and `TWID`/`TDRV` DSP.
- **Analog Emulations, Wavetables & Mastering (`DUELL`, `Guru-600`, `Stallion`, `Saadet`, `Caravel`):** **DUELL (`v1.5.1`, OSCILL/R)** brought `#49 DWAVE` (26 tables + `.wt`/`.wav`), universal `SUB OSC`/`TWIN FLT`/`CYCLE`/`ANALOG DRIFT`/`PATCH TRIM`, `BBD CHORUS`, `ANALOG WARMTH`, `BASS MONO`, `5 Macros`, and Smart `MORPH`; **Guru-600 (`MarcGoudy`)** contributed `#48 P600`, 255 factory slots + `.syx` import/export, `INSERT 2`, `CHORD MEM`, and the 11-mode 3D visualizer; **Stallion 1.1 (`EberonLtd` / `zvenson` / `anonymousacademe`)** supplied `RODEO`, `MARE`, `FMX`, `HYBRID`, `+369` level-matched presets, `CHAO` LFO, ms Delay, and `x8` ratchets; **Saadet (`Kerem Kilic`)** added `P5 REV4`; **Caravel (`bonszaimusic`)** contributed `SEM`, `HADES`, `ENSEMB`, `DRONE` `CELL`, and `CAPTURE`.
- **Cultural Expressivity, Microtuning & Specialty Engines (`FuMi-1`, `Quantum GammaWave`, `Mutable Instruments`, `Erica Synths`, `OPQuencer`, `mvave-fm1-mpe`):** **FuMi-1 (`cartesive`)** inspired authentic Japanese `FM6` timbres, `SUIKO`/`KOTO` microtonal temperaments, `Yoin`/`Hikiiro`/`Atooshi`/`Oshide` articulations, and `ARP TRILL`/`OROSHI`; **Quantum GammaWave** added `ADDTV`, `DRUM-X`, spectral reverbs (`SHIMR`/`RESO`/`CLOUD`), and `HRTH..APAN` FX; **Mutable Instruments** (MIT/GPL, Émilie Gillet) powers `PRISM`, `ELEM`, `RINGS`, `MACRO`, `BEADS`, `Clouds`, `Warps`/`Vocoder`, `Tides2`, `Grids`, and `Marbles`; **Erica Synths** open-source `LXR-02` DSP powers `#40 HEX`; and **OPQuencer** / MPE community work shaped per-step probability, per-track TX routing, and MPE/Poly-AT tracking.

---

> **v0.25–v0.28 Release Highlights:** `v0.25` (Lote A) re-architected UX ergonomics (`SELECT` page-turn default + `GLO+SELECT` BPM, coherent signal-flow `PAGES[]` ordering, `PRST FIND` 4-char search + `A-Z` sorting, `FILTER` live Bode graph, shaded ADSR, footer color bar); `v0.26` (Lote B) unified **`Skiff + Tessera`** into a two-layer live sequencer (`SEQ MIX`: `OVR`/`FILL`/`HARM`/`ACMP` + key follow + non-destructive `COMMIT`) and expanded the arpeggiator (**`POLY`/`EUCLID`/`MARKOV`/`BROKEN`/`HOLLOW`**, **`ARP PRO`** `RATCH%`/`OCT+%`/`MUTAT%`/`ARP>SEQ`); `v0.27` (Lote C) added two dedicated open-source DSP engines (**`#51 PHYS 2`** waveguide/bow/airjet+sympathetic body & **`#52 VOX PRO`** FOF + 5-formant vocal synth, **52 selectable engines total**); and `v0.28` (Lote D–E) calibrated factory preset loudness (`ul_preset_trim_tab.h`), added **34 `"UL ..."` Showcase presets**, updated this manual/README, and authored **5 Spanish tutorials**.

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
  - **32 voices:** `ANALOG`, `PHASE`, `LOFI`, `SAMPLE`, `TRIO`, `WHEEL`, `NOISE`, `SLICE`, `ADPCM`, `VPS`, `STRINGS`, `WSEQ`, `SUPER`, `TERRAIN`, `VECTOR`, `CZ`, `WAVE`, `TONE`, **`ADDTV`**, **`SEM`**, **`HADES`**, **`RODEO`**, **`DWAVE`**, **`GRNSM`**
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

### 52 Selectable Synthesis Engines & 1,384 Browsable Presets (Universal `INIT` 52/52)
All **13 stock Felucca 1.8.4 engines** + **`ADPCM`** enabled by default + **38 engines** ported/built across DUELL (`OSCILL/R`), Guru-600 (`MarcGoudy/guru-600`), Stallion 1.1 (`EberonLtd/stallion-fm1`), Mutable Instruments (`pichenettes/eurorack` + KARMA), Caravel (`bonszaimusic`), Erica Synths LXR-02 DSP, Quantum GammaWave, Saadet, Optimist, **FuMi-1** curated FM6 banks, **Lote 06 `#50 GRNSM`**, and **Lote C `#51 PHYS 2` & `#52 VOX PRO`** — browsable in **`SAVE > PRESETS`** & **`SAVE > PRST FIND`** (`A-Z` sort + 4-letter search) grouped into 6 synthesis families with aligned ≤ 4-char tags, 100% category coverage, **Universal `INIT` (52/52)**, and a dedicated **`LIST = INIT`** filter:

| Category | Engines |
| --- | --- |
| **Stock Felucca + ADPCM (14)** | `ANALOG`, `PHASE`, `LOFI`, `SAMPLE`, `VOICE` (32 presets), `TRIO`, `WHEEL`, `GRAIN` (34 presets), `PHYS` (40 presets), `DRUM`, `NOISE`, `FM6`, `SLICE`, `ADPCM` |
| **Stallion 1.1 Synthesis Quartet (+369 Level-Matched Presets)** | **`RODEO`** (#44 Oberheim OB-Xa/OB-8 2-VCO Hard Sync/X-MOD + 6-mode SVF w/ self-osc `RES 124..127`, 32v, 32 presets + 2 UL), **`MARE`** (#45 Moog Matriarch 4-VCO + dual stereo TPT ladder `SPACE`/`SPLT` + paraphonic mode, 16v, 32 presets), **`FMX`** (#46 6-op multi-wave PM/FM/RING w/ 10 waves & 40 algorithms, 16v, 32 presets + 2 UL), **`HYBRID`** (#47 3-osc × 10 modes + 2 filters incl. LADDER + 16-slot matrix + 4 macros `M1..M4`, 16v, 32 presets), plus +241 Stallion presets appended across `VPS`, `STRINGS`, `WSEQ`, `TERRAIN`, `VECTOR`, `WAVE`, `ACID`, `VOICE`, `GRAIN`, `PHYS` |
| **Mutable Instruments Synthesis Quintet (95+ algorithms)** | **`PRISM`** (all **24 Plaits models** incl. `SWARM`, `WAVE` 8×8, `CHORD`, `6OP A/B/C`, `SPECH` LPC/SAM speech & live `AUX` blend at 8–12 voices, +2 UL), **`ELEM`** (Elements `BOUNC`/`PICK`/`BOW`/`BLOW` at 44.1 kHz + **8-voice polyphonic Ominous Voice**, +2 UL), **`RINGS`** (all **6 official Rings modes**: `MODAL`, `SYMP`, `STRNG`, `FM`, `SYMPQ`, `STRRV`, +2 UL), **`MACRO`** (all **48 Braids shapes** at 2× OS `88.2 kHz → 44.1 kHz`, 12 voices, +2 UL), **`BEADS`** (hidden **12-bank Beads Wavetable Granular Synth**, 4 bit-depth qualities `4BIT`/`16+6`/`7BIT`/`16BT`, 8 voices + built-in Beads stereo reverb, +2 UL) |
| **Physical Modeling & Vocal Formants (Batch C)** | **`PHYS 2`** (#51 open-source 8-voice continuous Helmholtz `STRBOW`, non-linear `AIRJET`, dispersive stiff `PLUCK+`, coupled modal `BARBEL` + parallel `BODY` & `SYMP` resonators, 26 presets incl. 2 UL), **`VOX PRO`** (#52 open-source 12-voice pitch-synchronous FOF wavelets + 5-formant resonator bank across `SOPRAN..CYBRG` w/ diphthong `GLIDE`, `NASAL`, `CONS`, `GROWL` & `CHOIR`, 26 presets incl. 2 UL) |
| **Analog / Classic Polysynths** | **`P600`** (#48 Guru-600 Sequential Prophet-600 dual-VCO CEM3340 + Curtis CEM3372 4-pole LP + Poly-Mod + Unison + **255 factory slots** + 8 dedicated pages + Sequential/GliGli/Guru-600 `.syx` import/export), **`P5 REV4`** (Saadet Prophet-5 Rev 4 port: dual SSI Rev 1/2 + Curtis Rev 3/4 filters, 2× OS, `VINTAGE` drift, full Poly-Mod, thermal self-osc, 32 native presets, 4 deep-edit UI pages & raw Rev-4 SysEx import), **`SEM`** (Caravel Oberheim SEM 2-osc + continuous `STATE` LP↔Notch↔HP SVF + `VINT`, 32v, 8 presets), **`HADES`** (Caravel Dreadbox Hades dual divider sub-oscs + 3-pole 18 dB/oct LP + `BODY` 120 Hz shelf + `DRV`, 32v, 8 presets), **`ENSEMB`** (Caravel String/Choir/Dark morph + built-in 6-tap stereo ensemble, 16v, 14 presets), `CS80`, `JUNO`, `PROPHET`, `SUPER`, `STRINGS`, `ACID` |
| **Digital / Wavetable / Additive / FM** | **`DWAVE`** (#49 DUELL 32-voice band-limited harmonic wavetable synth w/ **26 multi-frame tables** × 64 harmonics + **`USR1..3`** `.wt`/`.wav` import + `BEND`/PolyBLEP `SYNC`/`STEPS`/`DTN`/SVF & 16 presets), **`ADDTV`** (Quantum GammaWave 32-voice 8-partial additive synth with morphable spectral profiles, per-partial decay, inharmonic `STRC`, sub-osc, SVF & 16 presets), `CZ` (phase distortion), `WAVE` (PPG/wavetable), `VPS` (vector phase shaping), `VECTOR` (4-wave joystick blend), `WSEQ` (wave sequencer), `TONE` (3-op FM), `SID` (reSID 6581/8580) |
| **Experimental / Granular / Percussion** | **`GRNSM`** (#50 8-mode Sample/Scan/Cloud/Hit/Freeze/Splat/WSOLA Stretch/`LIVEIN` host `ain1` Sampler, 32v, 16 presets), **`HEX`** (8-lane digital drum synthesizer built on Erica Synths LXR-02 open-source voice DSP — 5 kits, 8 presets, transient clicks, SVF, drive/crush, hat choke), **`DRUM-X`** (Quantum GammaWave Microtonic-style 8-lane A↔B morphable drum synth + GW-1 Trap, 12 kits), **`DRONE`** (coupled 4-generator network + **Caravel `CELL` modes** `CELLPR`/`CELLCH`/`CELLRG` + binaural `BEAT` + `HOLD`, 20 presets), `PLAITS`, `TERRAIN`, `STRETCH` |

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
- **41 Per-Track Insert FX (`FX > INSERT` → `INSERT 2` → `INSERT 3`):** Felucca's 8 stock inserts (`SOFT`, `HARD`, `FOLD`, `FUZZ`, `CRUSH`, `PHASR`, `FLANG`, `CHOR`) plus **33 Unleashed inserts**: `SFLD`, `RECT`, `HARM`, `RING`, `SUB`, `SLEW`, `FRMT`, `TAPE`, `SPIT`, `JUNO` (I / II / I+II chorus), `EQ3`, `WIDE`, `COMP`, **6 Quantum GammaWave inserts** (`HRTH`, `FLUX`, `COMB`, `SCRM`, `NTCH`, `APAN`), **2 official Mutable Instruments Warps inserts** (**`WARPS`** 6×-OS cross-modulation + 20-Band Vocoder, **`FREQS`** Bode Frequency Shifter), **5 Stallion inserts** (`PITCH`, `PIT2`, `PHAS6`, `DELAY`, `LOCMP`), **`#35 VINYL`**, **Tessera `#36 TWID` & `#37 TDRV`**, and **4 Lote 06 mastering/FX algorithms (`#38 OTT` 3-band multiband comp, `#39 DSTR` Destroy, `#40 PHAS8` 8-stage stereo phaser, `#41 MAXM` brickwall maximizer)** chained across up to **3 serial insert slots** per track!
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

### Skiff Suite: Deep Sequencer, Multicolor UI, Harmony & Performance (`v0.16`)
- **Deep 512-Step Sequencer (`NOTES`, `FEEL`, `REC FEEL`):** Independent per-note overlapping **4-bit chord ties** (`sk_step`), `.pool`-safe `NOTES` span editing up to step `511`, **2 ms `FLAM`** grace strikes, **1/64 `NUDGE` (`-32..+31`)** across all `512` steps, `KNOB 4` **`REC FEEL`** capture, and **`FWD`/`REV`/`PING`/`RAND`** play directions.
- **`FREE TAKE` Phase-Vector Beat Tracker:** Records unquantized live MIDI takes (`128` events), estimates tempo (`40..240 BPM`) via phase coherence, and commits quantized patterns with optional preserved feel and overlapping ties.
- **Harmony, Drums, Env 2 & Perform:** **`CHORD STRUM`** (`0..100 ms`, `DOWN`/`UP`/`ALT`), **`CHORD FOLLOW`** (`KEY`/`SCALE`/`FIT`), drum **`LANE MIX`** (`PAN`/`TUNE`/`DECAY`) + **`KIT USR` (`DK_USR` #56)** + clickless retrigger smoothing, lazy **`ENV 2` (`MS_ENV2`)**, **`PF_GATE`** trance gate, **`PF_DUB`** dub echo throw, elastic **`THROW`** knob returns, and **`SONG SND`** per-row sound overrides persisted in `FUN11` (`"SKIF"` tail block).
- **Multicolor UI & Themes:** Track-color identity (`T_TRK(0..3)`) across `HOME`/`MIXER`/`PARTS`/`ROLL`, `FM6` operator heatmap + `ALL OPS`, and 4 new palettes (**`SKIFF`**, **`CRYPT`**, **`NEON`**, **`QUARK`** — `14` palettes total).

### Lote 01: 24-Slot Super-Matrix, Per-Voice MPE, Poly-AT & `OPQuencer` (`v0.18`)
- **24-Slot Per-Track Super-Matrix (`LFO > MOD 24` / `MOD ADV`):** Unifies `30` modulation sources (classic + `LFO2`/`CYC`/`ENV2` + Tessera `TIDE 1..3`/`SWARM 1..8` + `MAC 1..5` + per-voice **`POLY AT`**, **`CC74 SLIDE`**, **`EXPR`**) routed through **`LIN`/`EXP`/`LOG`/`S-CRV`/`STEP`** shaping curves and **`BI`/`UNI`/`ABS`/`GATE`** polarities to **`44+`** destinations (`E1..E8`, `TWIN FLT`, `SUB OSC`, `INSERT 1/2`, `LFO 1/2`, plus **per-track `M1..M24 AMT` self-modulation** in **`ADD`** or **`VCA`** mode).
- **Per-Voice `MPE` (`MENU > MIDI > MIDI IN = MPE`) & Polyphonic Aftertouch (`0xA0`):** Simultaneous per-channel polyphonic pitch bends (up to `±96` st, default `±48` st via RPN 0 or `CHNCE+TX`), `CC74` slide/brightness expression, MPE channel pressure (`0xD0`), and standard Polyphonic Key Pressure (`0xA0`) tracked per voice outside `voice_t`.
- **`OPQuencer` `CV-P/R` & Fixed MIDI TX (`SEQ > CHNCE+TX`):** Independent per-track fixed MIDI OUT channel override (`AUTO / 1..16`) plus scale-quantized per-step Pitch Chance (`CV PRB 0..100%` × `CV RNG 0..12 st`), persisted in `FUN11` (`"SMAT"` chunk).

### Lote 02: Audio-Rate Filter FM, `Tides2` Cycling Slope kHz, ZDF/Z-Plane & `FolderADAA` (`v0.19`)
- **Sample-Rate `44.1 kHz` Filter FM, `FolderADAA` & Poly Ring Mod (`EDIT > AUDIO FM`):** Per-voice sample-accurate modulation of the Twin Filter cutoff (`±48` st) driven by `OSC` (voice pre-filter), `SUB OSC`, `TIDES 2`, or `NOISE`, paired with anti-aliased `FolderADAA` wavefolding (`sst-waveshapers`) and polyphonic Ring Modulator.
- **5+1 Nonlinear ZDF / Z-Plane Filter Models (`EDIT > TWIN FLT`: `13` types):** Adds `OBX12` (OB-Xd 12 dB diode multimode), `OBX24` (OB-Xd 24 dB Newton-Raphson + `atan`), `K35` (MS-20 saturating resonance), `DIODE` (Diode Ladder 24 dB), `ZPLAN` (Airwindows `ZLowpass2` 4-stage cascaded op-amp), and `COMBB` (negative-feedback bipolar Comb).
- **Mutable Instruments `Tides2` Slope Generator (`ENV > TIDES 2`):** Adds `AD`, `AR`, `LOOP`, and **`AUDIO` (`~20 Hz .. 10 kHz`, `1V/oct` Key Tracking + PolyBLEP)** with `SHAPE`, `SLOPE`, 2-pole LPF/Fold `SMOOTH`, Super-Matrix `SM_DST_FM_AMT..SM_DST_TIDE_SMT`, and `"L2AR"` persistence.

### Lote 03: Custom `LFO Shaper`, Loopable `MSEG`, `4 × 512` Mod Lanes & `Spice & Dice` (`v0.20`)
- **Custom `16`-Node `LFO Shaper` (`LFO > SHAPER`):** Independent per-track `16`-node shaper curves (`RAMP` linear, `STEP` staircase, `SMTH` cosine ease-in-out) for both **LFO 1** (`P_LWAVE = SHAP`) and **LFO 2** (`L2_WAVE = SHAP`), with real-time waveform preview in `LFO` / `LFO 2A` / `SHAPER`.
- **Loopable `8`-Point `MSEG` (`ENV > MSEG`):** Per-voice 8-point envelope with **`OFF`/`ONE`/`LOOP`/`PING`** (ping-pong) modes, per-segment levels (`-100..+100%`), durations (`1..127`), Surge-style concavity curves (`-100..+100%`), configurable loop start/end points, rate scaling (`SM_DST_MSEG_RTE`), and Super-Matrix source **`SM_SRC_MSEG`**.
- **`4` Continuous `512`-Step Mod Lanes (`SEQ > MOD LNS`):** Dedicated `.pool`-backed `int8_t[4][512]` parameter sequencer lanes advancing step-by-step with independent lengths (`SEQ` or `1..512`), clock dividers (`1..16`), and block slew smoothing (`0..100`), exposed to the Super-Matrix as **`SM_SRC_ML1..ML4`**.
- **Non-Destructive `Spice & Dice` (`SEQ > SPICE`):** Deterministic `dice_seed`-based variation (`SPICE 0..100%` + `SM_DST_SPICE` target + `LOCK`) over scale-quantized pitch degrees, octaves, velocities, and Mod Lanes with zero-cost **`REV`** (`SPICE = 0`) instant revert and sparse `"L3MS"` persistence in `FUN11`.

### Lote 04: `True Dual-Engine` Per-Voice Architecture (`EDIT > DUAL ENG` / `DUAL MOD`, `v0.21`)
- **`7` Polyphonic Auxiliary Synthesis Engines (`ENG B`) Across All `49` Main Engines:** Pair any track's main engine (`ENG A`) per voice with **`VA`** (Morphing Sine/Tri/PolyBLEP Saw/PWM), **`WTBL`** (4-spectrum morph wavetable), **`FM2`** (2-op feedback FM), **`PLCK`** (1024-sample polyphonic Karplus-Strong physical string), **`PRSM`** (Chebyshev formant cluster), **`SAWS`** (5-voice detuned Supersaw), or **`NOIS`** (note-tracked resonant SVF noise).
- **`5` Sample-Accurate `44.1 kHz` Combination Topologies (`TOPO`):**
  - **`LYR`** (Balanced Dual Layering), **`FLTFM`** (`ENG B -> Audio-Rate Filter FM` across any of the 13 Twin Filter modes or integrated SVF), **`XFM`** (`32`-sample fractional Through-Zero Phase Modulation / Warp of any `ENG A`), **`WRPS`** (**Mutable Instruments `Warps`** Wavefolder / Julian Parker Diode Ring / Digital Ring / Window Comparator morphing per voice), and **`VLKY`** (dynamic Velocity or Keyboard Pitch Crossfade Split).
- Full tuning (`COARSE ±24` st, `FINE ±50` ct), voice-envelope modulation (`ENV->B`), Super-Matrix destinations (`SM_DST_EB_MIX..SM_DST_EB_COAR`), `"L4DU"` persistence in `FUN11`, and SysEx `ED_CRV` ops `60..61`.

### Lote 05: `XYZ Touch Matrix` + `20-Band Polyphonic Vocoder` (`v0.22`)
- **`XYZ Touch Matrix` (`SAVE > XYZ PAD` / `XYZ MAP`):** Real-time 3-axis performance surface (`X -64..+63`, `Y -64..+63`, unipolar `Z 0..127`, texture-freeze `HOLD`, smooth slew `0..100`) mapped directly to `MIDI CC 85..88` (`CC85=X`, `CC86=Y`, `CC87=Z`, `CC88=HOLD`), `3` built-in quick target routes per track, and native Super-Matrix sources `SM_SRC_PADX/Y/Z`.
- **Mutable Instruments `20-Band Vocoder` (`FX > VOCODER`):** Dual-input external-carrier 20-band vocoder (`warps::Modulator`) where any synth track acts as polyphonic carrier modulated by any other track (`TRK 1..4`, with optional `MUTE MOD` isolation) or live host audio input (`EXT IN`, capability `wants: ["ain1"]` via `rfm1_audio_in`), with `FORMANT`, `RELEASE`, `MIX`, `SM_DST_VOC_*`, `"L5XV"` persistence in `FUN11`, and `ED_CRV` ops `62..63`.

### Lote 06: `#50 GRNSM` Sample/Granular/Stretch/`LIVE IN` Engine + `MULTI-FX 3` Rack (`v0.23`)
- **Engine `#50 GRNSM` (`GrainSampler`, `NENGINES = 51`):** Polyphonic 8-mode Sample & Granular engine surpassing MiniFreak Firmware 3.0 (**`SAMPLE`**, **`SCAN`**, **`CLOUD`** 4-grain overlap, **`HIT`**, **`FREEZE`**, **`SPLAT`** bidir/octave spray, **`STRTCH`** WSOLA time-stretch, and **`LIVEIN`** real-time host `ain1` granular sampler w/ capture freeze at `DENS >= 96`), across `7` decoded ROM PCM banks (`PIANO/FLUTE/SAX/BASS/VIBES/HORNS/STRGS`) + `LIVEIN` + **`USR1..USR4` user WAV slots**, ZDF resonant SVF filter, `16` factory presets, and Universal `INIT`.
- **Triple Serial Multi-FX (`INSERT 1 -> INSERT 2 -> INSERT 3` w/ `41` FX):** Adds **`FX > INSERT 3` / `INSRT 3M`** plus `4` new mastering/modulation FX usable across all `3` slots (**`OTT`** 3-band upward/downward multiband comp, **`DSTR`** Destroy, **`PHAS8`** 8-stage analog stereo phaser, and **`MAXM`** brickwall maximizer), Super-Matrix targets `SM_DST_INS3_A..MIX`, `"L6GX"` persistence in `FUN11`, and `ED_CRV` ops `64..65`.

### Lote 07: User Sample Loading (`/data/samples/*.wav`) & `USR1..USR4` in `#50 GRNSM` (`v0.24`)
- **`SAVE > FILES > SAMP` (`/data/samples/*.wav`):** Full 6-tab persistent browser (`PROJ`/`PAT`/`SONG`/`P600`/`WTAB`/`SAMP`) with `512 KiB`-chunked async `fs1` I/O up to `2 MiB` transfers, loading user **`8/16/24/32-bit` PCM**, **IEEE 32-bit Float**, and **`WAVE_FORMAT_EXTENSIBLE`** mono/stereo `.wav` files into **`4` `.pool`-backed slots (`USR1..USR4`, `~11.88 s` @ 44.1 kHz per slot)** with sample-rate pitch compensation, RIFF **`smpl`** MIDI root note + clickless `32`-sample linear crossfade sustain loops, `LIVEIN -> USR` snapshot capture & `.wav` export, `"L7US"` cold-boot auto-reload in `FUN11`, and SysEx `ED_CRV` ops `66..67`.

### Lote A: Coherent Signal-Flow UI, `PRST FIND` & Live `FILTER` Bode Curve (`v0.25`)
- **Ergonomic `SELECT` Navigation:** Plain **`SELECT`** turns pages smoothly within the active button group (`SEL_PAGE`); **`GLO` + `SELECT`** adjusts global **`BPM`** (`G_BPM`) on the fly without accidental tempo jumps.
- **Coherent Signal-Flow Ordering & Visual Polish (NanoFreak-inspired):** **`EDIT`**, **`ENV`**, **`LFO`**, **`FX`**, and **`SEQ`** pages ordered strictly along the physical signal chain (removing duplicate `"INSERT 2"` label via **`INSRT 1M`**), dedicated **`EDIT > FILTER`** page with live LP/BP/HP **Bode curve**, shaded ADSR envelope polygons, and a bottom family-color stripe in the status footer.
- **Preset Search & Sorting (`SAVE > PRST FIND`):** 4-character query filter (`K1..K4` `CH 1..4`) + **`OCT+`** **`SORT: A-Z`** toggle + **`OCT-`** clear, persisted via `ED_CRV` op `68`.

### Lote B: Two-Layer `Skiff + Tessera` Sequencer & Modern `ARP PRO` (`v0.26`)
- **`SEQ > SEQ MIX` (`GR_TS_MIX`):** Treats **`Skiff`** (`STEP`/`NOTES`/`FEEL`/`MOD LNS`) as the deterministic base track and overlays **`Tessera`** live generation in 4 blend modes — **`OVR`**, **`FILL`** (generative fills only on rests), **`HARM`** (melody-preserving harmonic voice + rest ornaments), and **`ACMP`** (live keyboard-tracking accompaniment across `SELF`, `TRK1..4`, or `ANY`), plus non-destructive **`COMMIT`** (**`OVR`**, **`ADD`**, **`APPND`**) & **Undo** (`ED_CRV` op `69`).
- **Modern Arpeggiator (`ARP > ARP PRO` & `5` New Modes):** Adds **`POLY`** (polyrhythmic 5-step jump/accent), **`EUCLID`** (Bjorklund gated stepping), **`MARKOV`** (probabilistic intervals), **`BROKEN`** (classic/modern broken chord contour), and **`HOLLOW`** (outer-interval pedal emphasis), plus **`ARP PRO`** controls (**`RATCH%`**, **`OCT+%`**, scale-locked **`MUTAT%`**, and **`ARP>SEQ`** capture of the last 16 steps + live 16-step `graph_arp_visual()` scope, `ED_CRV` op `70`).

### Lote C: `#51 PHYS 2` Waveguide & `#52 VOX PRO` FOF Vocal Engines (`v0.27`)
- **`#51 PHYS 2` (`eng_wguide.c`, 8 voices, 26 presets):** Continuous Helmholtz stick-slip **`STRBOW`**, non-linear **`AIRJET`**, dispersive stiff **`PLUCK+`**, and coupled **`BARBEL`** modal bars, followed by parallel acoustic **`BODY`** resonance and **`SYMP`** sympathetic strings.
- **`#52 VOX PRO` (`eng_voxpro.c`, 12 voices, 26 presets):** Pitch-synchronous **FOF** wavelets + **5-formant resonator bank** across 7 vocal tracts (`SOPRAN`, `ALTO`, `TENOR`, `BASS`, `CHILD`, `ROBOT`, `CYBRG`) with diphthong **`GLIDE`**, **`NASAL`**, transient **`CONS`**, throat **`GROWL`**, and **`CHOIR`** stereo ensemble.

### Lote D: Calibrated Preset Loudness Leveling & `34` `"UL ..."` Showcase Presets (`v0.28`)
- **Empirical Level Calibration (`ul_preset_trim_tab.h`):** Audited all `1,180` patches via offline RMS/Peak rendering and generated `404` non-clipping positive/safety gain trims (up to `+12 dB`) preserving all healthy patches `>= 0.040` RMS at `0 dB`.
- **`34` `"UL ..."` Showcase Patches (`ul_showcase.c`):** Added `+2` signature patches across `17` engines (`JUNO`, `PROPHET`, `CS80`, `SUPER`, `DWAVE`, `FMX`, `RODEO`, `PRISM`, `MACRO`, `BEADS`, `ELEM`, `RINGS`, `SEM`, `HADES`, `GRNSM`, `PHYS 2`, `VOX PRO`) showcasing Dual-Engine `ENG B`, ZDF Twin Filter, `Tides2 AUDIO` Filter FM, `FolderADAA`, `MSEG`, `LFO Shaper`, Super-Matrix, and triple `INSERT 1..3` racks (discoverable instantly by searching **`UL`** in `PRST FIND`).

### Preserved Felucca 1.8.4 Core
- Full 4-track polymetric sequencer (expanded up to **512 steps**, ratchets `x1..x8`, step conditions, nudge, slide, tie, 1,024-event motion automation, and 127-row song chain).
- Arpeggiator, chord keys, scale quantizer, 4-slot modulation matrix, slicer, and aftertouch.
- Stock Felucca engine indices (`0..14`), baseline audio output (`chord rms 0.0640 / peak 0.252`), and git submodules (`firmware/engines/`, `firmware/bsp/`) remain untouched.

---

## Development Status

**Current version: `v0.28` (`felucca_unleashed-0.28.rfm1`)**

- Core audio, **32-voice polyphony**, **4-timbral `PARTS` / `PARTS 2`** (`XFADE` & `DUEL`) + `PRO` curves, **Batch A** (`SELECT` page-turn + `GLO+SELECT` BPM, signal-flow `PAGES[]`, `PRST FIND` + `A-Z`, `FILTER` Bode curve), **Batch B** (`Skiff + Tessera` `SEQ MIX` w/ `FILL`/`HARM`/`ACMP` + `COMMIT` & `ARP PRO` w/ `POLY`/`EUCLID`/`MARKOV`/`BROKEN`/`HOLLOW`/`ARP>SEQ`), **Batch C** (`#51 PHYS 2` Waveguide & `#52 VOX PRO` FOF Vocal — **52 selectable engines** + **52/52 Universal `INIT`**), **Batch D** (`404`-entry empirical loudness calibration + **34 `"UL ..."` Showcase presets**), **Lotes 01–07** (`USR1..USR4` WAV sampler, `#50 GRNSM`, `INSERT 1->2->3` `41` FX, `XYZ PAD`, `20-Band Vocoder`, `Dual-Engine`, `LFO Shaper`, `MSEG`, `MOD LNS`, `Spice & Dice`, `Filter FM`, `Tides2`, `OBX12..COMBB`, `24`-slot Super-Matrix, `MPE`), **Tessera**, **Skiff**, **FuMi-1**, **DUELL 1.5.1**, **Guru-600**, **Stallion 1.1**, **1,384 browsable presets** (`1,214` core patches), and **29 automated `wasm3` verification suites** (`test_unleashed_*.py`) are implemented and verified.
- Complete documentation in **[MANUAL.md](docs/MANUAL.md)** and **5 Spanish tutorials** under [`docs/tutorials/`](docs/tutorials/).
- Real-device testing targets **Remote FM-1 `v0.3.0+` for Android** on flagship tablets and smartphones.

---

## Credits & Licence

Felucca Unleashed is free software licensed under **[GPL-3.0-only](LICENSE)**.

- **Upstream & Ecosystem Debt:** Forked from [Felucca 1.8.4](https://github.com/hugelton/Felucca) by Leo Kuroshita (`@kurogedelic`, Hügelton Instruments), alongside foundational open-source community firmwares **Fune** & **FMini-1** and UI inspiration from **NanoFreak**.
- **Submodules:** Uses [Felucca-Engines](https://github.com/hugelton/Felucca-Engines) (MIT) and [felucca-bsp](https://github.com/hugelton/felucca-bsp) (MPL-2.0).
- **Ported engines, kits, samples, generative sequencers, and DSP FX:** Built upon the work of Skiff (`illuminus5`, `v2.7.2`, GPL-3.0-only — 512-step per-note ties, `NOTES`/`FEEL`/`FLAM`/`NUDGE`/`REC FEEL`/`FREE TAKE` phase-vector BPM tracker, `FWD`/`REV`/`PING`/`RAND`, `CHORD STRUM` & `FOLLOW`, drum `LANE MIX` + `KIT USR`, `ENV 2`, `PF_GATE`/`PF_DUB` + elastic `THROW`, `SONG SND`, `T_TRK` multicolor UI, `FM6` heatmap, and `SKIFF`/`CRYPT`/`NEON`/`QUARK` palettes), FuMi-1 (`cartesive`, `v1.1.1`, GPL-3.0-only — 21 curated `FM6` Japanese/shigin voices w/ Tim Conrardy / Tim Garrett / Aminet `patches.fm` attributions, `IN`/`YO`/`MINYO` scales, `SUIKO`/`KOTO`/`USER` temperaments, `Yoin`/`Hikiiro`/`Atooshi`/`Oshide`/Hermite S-curve bend, and `ARP TRILL`/`OROSHI`), DUELL (`OSCILL/R`, `v1.5.1`, GPL-3.0-only — `DWAVE` #49 + 26 wavetables, Universal Per-Voice `SUB OSC`/`TWIN FILTER`/`CYCLE`/`DRIFT`/`TRIM`, `#35 VINYL`, `BBD CHORUS`, `ANALOG WARMTH`, `BASS MONO`, `REVERB LOW CUT`, Delay `RAND`/`OCT+`, MIDI/`PUMP` `DUCK`, `STOP ALL` FX flush, 5 Macros, Smart `MORPH`/`ROLL CHAINED`, `PARTS` `XFADE`/`DUEL`), Guru-600 (`Marc Massé` / `@MarcGoudy`, `v1.4.2`, GPL-3.0-only — `P600` engine + Sequential/GliGli `.syx` import/export, 255 factory slots, dual serial inserts, `EFFECTS ON/OFF`, universal `MORPH`/`MUTATE`, `CHORD MEM`, `MIDI KNOBS`, `ENV` shortcuts, and 11-mode 3D visualizer), Stallion (`Eberon Limited` / `John Gorman`, `zvenson` / OberVave, `anonymousacademe` / TripDeck, GPL-3.0-only — `RODEO`, `MARE`, `FMX`, `HYBRID`, +369 level-matched presets, `PITCH`/`PIT2`/`PHAS6`/`DELAY`/`LOCMP` inserts, LFO `CHAO`, ms Delay, `ARP INCL`, `POLY2`, Ratchet `x8`), Mutable Instruments (`Émilie Gillet`, MIT / GPL-3.0-or-later — `PRISM` 24-model Plaits, `ELEM` Elements+Ominous, `RINGS` 6-mode, `MACRO` 48-shape Braids, `BEADS` 12-bank Wavetable Granular Synth & 4-media processor, Clouds 4-mode incl. Spectral Madness, Warps 6×-OS Xmod/20-band Vocoder/Bode Freq Shifter, Grids 5×5 drum map & Marbles Deja Vu), Erica Synths (`LXR-02` open-source drum DSP for `#40 HEX`, GPL-3.0-only, see [LICENSES/LXR-NOTICE.md](LICENSES/LXR-NOTICE.md)), KARMA (`Ariel Muchnik`, GPL-3.0-only), Quantum GammaWave / GW-1 / JIANT FM (`Guillermo Lauria`, `Frederic Valente`, `Juan Ignacio Antonucci`, GPL-3.0-only), Saadet (`Kerem Kilic` / Ellic Studio, MPL-2.0 — `P5 REV4`), Optimist (`w0ts`), Clipper (`3dSam`), CS-1 (`twochannels`), Caravel (`bonszaimusic`), Jangada (`Thiago Goncalves`), Mini-Tone (`Stephane Schmitz` / reSID 0.16 data by `Dag Lem`), Melodee (`Kerem Kilic` / uPD933 model by `Devin Acker`), Hortator (`DEADACTIVE`), fm-106 / KR-106 (`PatttF` / Kayrock Screenprinting), Kawa Tracker (`Guizmoh`), Airwindows VerbTiny & Pop3 (`Chris Johnson`, MIT), X0X / TB-3PO / Open303 / 9W9 / 8W8 / ER-99 / sc808 (`Charles Vestal`, `djphazer`, `Robin Schmidt`, `athousanddetails`, `Matthew Cieplak`, `Yoshinosuke Horiuchi`), MSFA (Apache-2.0), DaisySP (MIT), Rings (MIT), and `snes_spc` (LGPL-2.1+).
- Full notices and licence texts are included in [CREDITS.md](CREDITS.md), [LICENSING.md](LICENSING.md), and `LICENSES/`.

M-VAVE and FM-1 are trademarks of their respective owners. Felucca Unleashed is an independent community fantasy custom firmware project and is not affiliated with, endorsed by, or supported by M-VAVE or Hügelton Instruments.
