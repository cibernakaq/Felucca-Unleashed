# FrankenLucca Unleashed — User Manual (`v0.70`)

> **Target Platform:** **FrankenLucca Unleashed (`v0.70`)** is an **Open Source fantasy custom firmware** forked from **Felucca 1.8.4**, designed to match and surpass commercial workstation synths like the **Arturia MiniFreak / MiniFreak 49**, **Waldorf Iridium MK2**, and **ASM Leviasynth** using 100% open-source DSP and firmware innovations. It is **not compatible with physical M-VAVE FM-1 hardware** and runs as a `.rfm1` core inside **FrankenLucca Studio (`0.7.0+`, `org.frankenlucca.studio`, formerly Remote FM-1 — [`RemoteFM1Android v0.7.0`](https://github.com/cibernakaq/RemoteFM1Android/releases/tag/v0.7.0)) on Android tablets and smartphones** (with `/data/frankenlucca_unleashed/` `fs1` storage, native `480×360` `fb1` 4:3 widescreen display support, `touch1` direct canvas control, `ED_CRV 112–115` workstation controls, and optional host `ain1` audio-in support), as native cross-platform **`VST3` / `CLAP` / `LV2` DAW plugins** (`daw/` for Windows 11 & Linux `x86_64`/`aarch64` Raspberry Pi 5), and toward standalone **Raspberry Pi 5** and **DIY MIDI Hardware Synthesizer** SBC builds.

> **Step-by-Step Tutorials (`docs/tutorials/`):**
> 1. [Tutorial 01 — Getting Started, General Controls, Navigation & DAW Plugins](tutorials/01_getting_started_controls.md)
> 2. [Tutorial 02 — Master Guide to All 57 Synthesis Engines](tutorials/02_synthesis_engines_guide.md)
> 3. [Tutorial 03 — Sound Sculpting: ZDF Filters, Envelopes, LFOs & Super-Matrix](tutorials/03_sound_sculpting_filters_mod.md)
> 4. [Tutorial 04 — Effects Chain (`FX`): Triple Inserts 1→2→3, Reverbs, Delays & Master](tutorials/04_effects_audio_chain.md)
> 5. [Tutorial 05 — Hybrid `Skiff + Tessera` Sequencer, Modern Arpeggiator & Live](tutorials/05_hybrid_sequencer_arp_live.md)
> 6. [Tutorial 06 — Loading & Using the Surge XT Data Pack on FrankenLucca Studio (Android)](tutorials/06_surge_data_pack_guide.md)

---

## Table of Contents

1. [Getting Started on FrankenLucca Studio](#1-getting-started-on-frankenlucca-studio)
2. [32-Voice Shared Polyphony](#2-32-voice-shared-polyphony)
3. [4-Timbral Performance Modes (`PARTS` / `PARTS 2`) & Perceptual Curves (`v0.12`)](#3-4-timbral-performance-modes-parts--parts-2--perceptual-curves-v012)
4. [MIDI Multi-Track Routing & CC Reference](#4-midi-multi-track-routing--cc-reference)
5. [Unleashed Synthesis Engines (+ ADPCM)](#5-unleashed-synthesis-engines--adpcm)
6. [Expanded Sound Libraries (FM6, SAMPLE, DRUM, DRUM-X, HEX)](#6-expanded-sound-libraries-fm6-sample-drum-drum-x-hex)
7. [Expanded Track Insert FX, Reverbs, `DLY 2`, Live Punch-In FX & Master Bus](#7-expanded-track-insert-fx-reverbs-dly-2-live-punch-in-fx--master-bus)
8. [Generative Sequencers (`SEQ > GEN` & `SEQ > GEN 2`)](#8-generative-sequencers-seq--gen--seq--gen-2)
9. [Caravel Modulation, Live Harmony & Capture Suite (`v0.8`)](#9-caravel-modulation-live-harmony--capture-suite-v08)
10. [Stallion Integration, Preset Browser Overhaul & Universal `INIT` (`v0.9–v0.11`)](#10-stallion-integration-preset-browser-overhaul--universal-init-v09v011)
11. [Intact Felucca 1.8.4 Core & Resources](#11-intact-felucca-184-core--resources)
12. [Fantasy CFW Expanded Limits, `/data/` Storage & Guru-600 Suite (`v0.13`)](#12-fantasy-cfw-expanded-limits-data-storage--guru-600-suite-v013)
13. [DUELL 1.5.1 Suite: `DWAVE`, Universal Voice Chain, Mastering FX & Performance (`v0.14`)](#13-duell-151-suite-dwave-universal-voice-chain-mastering-fx--performance-v014)
14. [FuMi-1 Suite: Japanese FM6 Voices, Microtuning, Articulations & `Oroshi` (`v0.15`)](#14-fumi-1-suite-japanese-fm6-voices-microtuning-articulations--oroshi-v015)
15. [Skiff Suite (`v0.16`)](#15-skiff-suite-v016)
16. [Tessera Generative Suite (`v0.17`)](#16-tessera-generative-suite-v017)
17. [Lote 01: 24-Slot Super-Matrix, Per-Voice MPE & `OPQuencer` (`v0.18`)](#17-lote-01-24-slot-super-matrix-per-voice-mpe--opquencer-v018)
18. [Lote 02: Audio-Rate Filter FM, `Tides2` kHz Slope, ZDF/Z-Plane & `FolderADAA` (`v0.19`)](#18-lote-02-audio-rate-filter-fm-tides2-khz-slope-zdfz-plane--folderadaa-v019)
19. [Lote 03: Custom `LFO Shaper`, Loopable `MSEG`, `4 × 512` Mod Lanes & `Spice & Dice` (`v0.20`)](#19-lote-03-custom-lfo-shaper-loopable-mseg-4--512-mod-lanes--spice--dice-v020)
20. [Lote 04: True Dual-Engine Per-Voice Architecture (`v0.21`)](#20-lote-04-true-dual-engine-per-voice-architecture-v021)
21. [Lote 05: `XYZ Touch Matrix` & `20-Band Polyphonic Vocoder` (`v0.22`)](#21-lote-05-xyz-touch-matrix--20-band-polyphonic-vocoder-v022)
22. [Lote 06: `#50 GRNSM` Sample/Granular/Stretch Engine & `MULTI-FX 3` (`v0.23`)](#22-lote-06-50-grnsm-samplegranularstretch-engine--multi-fx-3-v023)
23. [Lote 07: User Sample Loading (`/data/samples/*.wav`) & `USR1..USR4` (`v0.24`)](#23-lote-07-user-sample-loading-datasampleswav--usr1usr4-v024)
24. [Batch A: Ergonomic `SELECT`, Signal-Flow Order, `PRST FIND` & Live `FILTER` Bode Graph (`v0.25`)](#24-batch-a-ergonomic-select-signal-flow-order-prst-find--live-filter-bode-graph-v025)
25. [Batch B: Two-Layer `Skiff + Tessera` Sequencer (`SEQ MIX`) & Modern `ARP PRO` (`v0.26`)](#25-batch-b-two-layer-skiff--tessera-sequencer-seq-mix--modern-arp-pro-v026)
26. [Batch C: `#51 PHYS 2` Waveguide & `#52 VOX PRO` FOF Vocal Engines (`v0.27`)](#26-batch-c-51-phys-2-waveguide--52-vox-pro-fof-vocal-engines-v027)
27. [Batch D: Empirical Loudness Calibration & `34` `"UL ..."` Showcase Presets (`v0.28`)](#27-batch-d-empirical-loudness-calibration--34-ul--showcase-presets-v028)
28. [Batches S1–S6: Surge XT Integration Suite, Auto-Sync & Visual Overhaul (`v0.29–v0.34`)](#28-batches-s1s6-surge-xt-integration-suite-auto-sync--visual-overhaul-v029v034)
29. [Lotes L1–L5: `SEQARP`, `#54 VOX SING`, `#55 HYPER8`, `VOICE PRO` & `LFO STEP` (`v0.35`)](#29-lotes-l1l5-seqarp-54-vox-sing-55-hyper8-voice-pro--lfo-step-v035)
30. [Lote UI-1: Dual UI Density `VIEW: STD / DETAIL` & Runtime Geometry (`v0.36`)](#30-lote-ui-1-dual-ui-density-view-std--detail--runtime-geometry-v036)
31. [Lote UI-2: Widescreen `fb1` Extension & `480×272` Dual-Zone UI (`v0.37`)](#31-lote-ui-2-widescreen-fb1-extension--480272-dual-zone-ui-v037)
32. [Lote L6 & UI-3: Scala `.scl`, `8P-48`, `SCMP`, `8` Macros, `ARP TAP/DRIFT` & Deep `480×272` Visualizers (`v0.38`)](#32-lote-l6--ui-3-scala-scl-8p-48-scmp-8-macros-arp-tapdrift--deep-480272-visualizers-v038)
33. [v0.38.1 Patch: Balanced `480×272` Layout, Bidirectional `GLO + HOME` ↔ `fb1` Sync & 3D `Q10` Scaling](#33-v0381-patch-balanced-480272-layout-bidirectional-glo--home--fb1-sync--3d-q10-scaling)
34. [Punto 3 (`v0.39`): Direct Touchscreen (`touch1`) & Scala `.kbm` Keyboard Mapping](#34-punto-3-v039-direct-touchscreen-touch1--scala-kbm-keyboard-mapping)
35. [Waves 1–4 (`v0.40`): `480×360` Native UI, `#56 VA PRO` WDF, Super-`WAVE` PPG+, `WAYPNTS`, `H8 MACRO` & `SMAT 40`](#35-waves-14-v040-480360-native-ui-56-va-pro-wdf-super-wave-ppg-waypnts-h8-macro--smat-40)
36. [Lotes 3 & 5 (`v0.50`): `48` ANALOG Presets, `26` ARP Modes, `WaveDraw`/`SpecDraw`, `7` VA PRO Filters, `TAPE MOT`, `FAVS 1-8` & `HYPER8 Kernel`](#36-lotes-3--5-v050-48-analog-presets-26-arp-modes-wavedrawspecdraw-7-va-pro-filters-tape-mot-favs-1-8--hyper8-kernel)
37. [FrankenLucca Unleashed v0.60: Workstation ED_CRV 112, Anti-Click DSP & SBC Roadmap](#37-frankenlucca-unleashed-v060-workstation-ed_crv-112-anti-click-dsp--sbc-roadmap)
38. [FrankenLucca Unleashed v0.70: `#57 SEEDS`, `HYPER8 DAHDSR`, `VA PRO ST-MRPH`, `GRNSM SFZ1`, `ED_CRV 113–115` & Native DAW Plugins](#38-frankenlucca-unleashed-v070-57-seeds-hyper8-dahdsr-va-pro-st-mrph-grnsm-sfz1-ed_crv-113115--native-daw-plugins)

---

## 1. Getting Started on FrankenLucca Studio

1. Download the latest `frankenlucca_unleashed-0.70.rfm1` package from the [Releases](https://github.com/cibernakaq/Felucca-Unleashed/releases) page onto your Android tablet or smartphone (or build the native `VST3`/`CLAP`/`LV2` DAW plugins from `daw/` — see [Section 38.5](#385-cross-platform-native-daw-plugins-vst3--clap--lv2-daw)).
2. Open **FrankenLucca Studio (`0.7.0+` / `org.frankenlucca.studio`, formerly Remote FM-1 — [`RemoteFM1Android v0.7.0`](https://github.com/cibernakaq/RemoteFM1Android/releases/tag/v0.7.0))** and import `frankenlucca_unleashed-0.70.rfm1` (granting/attaching the `/data/frankenlucca_unleashed/` folder for `fs1` storage — existing `/data/felucca_unleashed/` libraries migrate cleanly — and optionally enabling audio input `ain1` for Vocoder/`LIVEIN`; FrankenLucca Unleashed boots directly into its **`480×360` (4:3)** dual-pane widescreen canvas with full `touch1` interaction and `ED_CRV 112–115` workstation controls).
3. Once booted, you have the full Felucca 1.8.4 interface with **4 independent synth/drum tracks (`T1..T4`)**, **one-handed `SELECT` page navigation**, **`GLO + SELECT` global `BPM` adjustment**, and **family-color footer indicators**:
   - **`SELECT` & `GLO + SELECT` (`v0.25`):** Turning **`SELECT`** steps smoothly across pages inside the active button group without changing tempo; hold **`GLO` + turn `SELECT`** anywhere to adjust global **`BPM`** (`40..240`).
   - **`HOME` cycle:** tap `HOME` repeatedly to step through **`HOME` → `MIXER` → `CLOCK` → `PARTS` → `PARTS 2` → `HOME`**.
   - **`FX` cycle (Signal-Flow Order):** tap `FX` or turn `SELECT` through **`FX` → `SLICER` → `INSERT` → `INSRT 1M` → `INSERT 2` → `INSRT 2M` → `INSERT 3` → `INSRT 3M` → `DLY` → `DLY 2` → `DLY 3` → `REVERB` (`LOCUT`) → `CHORUS` (`BBD`/`HISS`) → `MI FX` → `VOCODER` → `MASTER` → `MASTER 2` → `AFTER`**.
   - **`SEQ` cycle (Base `Skiff` → `SEQ MIX` → `Tessera`):** tap `SEQ` or turn `SELECT` through **`STEP` → `DETAIL` → `NOTES` → `FEEL` → `TAKE` → `AUTOMATION` → `MOD LNS` → `SPICE` → `SEQ MIX` → `LIVE GEN` → `GEN MOD` → `EVOLVE` → `TWEAK` → `LOGIC` → `GEN` → `GEN 2` → `CAPTURE` → `CHNCE+TX`** (with pattern lengths up to **512 steps** and **1,024 motion events**).
   - **`ARP` cycle:** tap `ARP` or turn `SELECT` through **`ARP` → `ARP 2` → `ARP 3` (`TRILL`/`OROSHI`) → `ARP PRO`** (`RATCH%`, `OCT+%`, `MUTAT%`, `ARP>SEQ`) → **`ARP SEQ` (`SEQARP`)** → **`ARP TAP`** (`TAP` capture + `DRIFT %` humanization, plus live 16-step `graph_arp_visual()`).
   - **`SCL` cycle:** tap `SCL` for **`SCL`** → **`CHORD`** (`CHRD`, `VOIC`, **`LATCH`** `OFF`/`NEW`/`STACK`, **`MEM`** `LEARN`/`KEEP`) → **`EXT`** (`CHORD EXT`) → **`TUNING`** (`TEMPER`/`DEPTH`/`A4`/`FINE`) → **`MICRO`** (`USER` ±50 ct) → **`STRUM`** → **`FOLLOW`** → **`MICRO 61`** (incl. imported Scala `.scl` tunings).
   - **`ENV` cycle (Signal-Flow Order):** tap `ENV` through **`ENV` → `ENV DEST` → `CYCLE` → `CYCLE 2` → `ENV 2` → `TIDES 2` → `MSEG`**.
   - **`LFO` cycle (Signal-Flow Order):** tap `LFO` through **`LFO` → `LFO 2` → `LFO DEST` → `LFO 2A` → `LFO 2B` → `SHAPER` → `CORDS` → `TIDE SWM` → `MOD` → `MOD 24` → `MOD ADV` → `LFO STEP`**.
   - **`SAVE` cycle:** tap `SAVE` repeatedly to step through **`USER` → `PRESETS` → `PRST FIND` (`4-char find` + `OCT+ A-Z sort`) → `PHRASES` → `PROJECT` → `TOOLS` → `FILES` (`9` `/data/` tabs, incl. `WTAB`, `SAMP`, `PRST`, `TXT`, `TUNE`) → `MORPH` → `MACROS` → `MACROS 2` → `MACROS 3` → `XYZ PAD` → `XYZ MAP` → `WAYPNTS` (`FAVS 1-8`) → `TAPE MOT`**, browsing all **57 selectable engines**, **1,679 built-in browsable presets (incl. `48` `#0 ANALOG`, `61` `#29 WAVE`, `24` `#56 VA PRO`, `24` `#57 SEEDS` & `120` `#53 SURGE`)** + **611 Surge XT Factory patches (`SX_*.u1p`)**, **34 `"UL ..."` + 10 `"SX ..."` Showcase patches**, and **57/57 universal `INIT`** patches (`LIST = INIT`).
   - **`EDIT` cycle (Signal-Flow Order):** tap `EDIT` to access **`EDIT 1`**, **`EDIT 2`**, engine-specific pages (e.g., **`FILTER` live Bode curve**, `LANES`, `SLICES`, `OPERATOR`, `P5` pages, `P600` pages), **`DUAL ENG` → `DUAL MOD` → `SUB OSC` → `AUDIO FM` → `TWIN FLT` → `TWIN 2/2` → `VOICE` → `VOICE 2` → `VOICE 3` → `VOICE 4` → `FUMI ART` → `FUMI BND`**.

> **Performance Tip:** Because FrankenLucca Unleashed runs inside `wasm3` with up to 32 simultaneous voices, 4-timbral layering, and stereo algorithmic reverbs, flagship Android devices (such as Snapdragon 8 Elite / 8-series tablets and phones) are strongly recommended.

---

## 2. 32-Voice Shared Polyphony

Stock Felucca shares an 8-voice global budget across its 4 tracks. **Felucca Unleashed expands the shared pool to 32 voices (`NVOICE = 32`)**, backed by a 34 KiB per-track engine memory region so heavy multi-track layers and sustained chords play without premature voice stealing.

### `UNISON` Behavior
When a track's `VOICE` mode (`EDIT → VOICE → VOICE`) is set to **`UNISON`**, Felucca Unleashed caps unison stacking to **8 voices (`UNISON_MAX = 8`)**:
- Preserves Felucca's original detune spread (`±40 cents`) and level scaling.
- Leaves **24 voices free** in the shared pool for your other 3 tracks (for example, an 8-voice `UNISON` bass on `T1` alongside lush layered chords on `T2` + `T3`).

### Per-Engine Polyphony Limits

| Polyphony Cap | Engines | Notes |
| --- | --- | --- |
| **32 voices** | `ANALOG`, `PHASE`, `LOFI`, `SAMPLE`, `TRIO`, `WHEEL`, `NOISE`, `SLICE`, `ADPCM`, `VPS`, `STRINGS`, `WSEQ`, `SUPER`, `TERRAIN`, `VECTOR`, `CZ`, `WAVE`, `TONE`, **`ADDTV`**, **`SEM`**, **`HADES`**, **`RODEO`**, **`DWAVE`**, **`GRNSM`** | Full shared pool available on a single track or spread across tracks. |
| **16 voices** | `FM6`, `VOICE`, `CS80`, `JUNO`, `PROPHET`, **`P5 REV4`**, **`ENSEMB`**, **`MARE`**, **`FMX`**, **`HYBRID`**, **`SURGE`**, **`VOX SING`**, **`HYPER8`**, **`VA PRO`**, **`SEEDS`** | Plenty of headroom for two-handed chords with long sustain/release tails. `ENSEMB` includes a built-in 6-tap stereo ensemble. |
| **12 voices** | `PLAITS`, `SID`, **`PRISM`**, **`MACRO`** | `PRISM` runs 8–12 voices across all 24 MI Plaits models (including `6OP A/B/C`, `STRMC`, `SPECH`, `PARTC`); `MACRO` runs 12 voices across all 48 MI Braids shapes at 2× oversampling. |
| **8 voices** | `GRAIN` (24 grains), `STRETCH`, **`ELEM`**, **`BEADS`**, **`P600`**, `DRUM`, **`DRUM-X`** & **`HEX`** (8 GM lanes) | `ELEM` runs 8 polyphonic voices on all 5 MI Elements models; `BEADS` runs 8 polyphonic wavetable granular voices + stereo reverb; **`P600`** runs 8 voices per track (`UNISON` 8v, expanded from original 6v); `DRUM`/`DRUM-X`/`HEX` provide 8 dedicated GM lanes each. |
| **6 voices** | `PHYS` | Each physical-model voice holds full delay-line resonators (`MODAL`, `STRNG`, `MEMB`, `SYMP`). |
| **4 voices** | **`RINGS`** | Internal 4-voice polyphonic resonator (`rings::Part`) with all 6 official modes and integrated Dattorro reverb. |
| **1 voice** | `ACID`, `DRONE` | Monophonic TB-303 engine (`ACID`) and coupled oscillator network (`DRONE`). |

---

## 3. 4-Timbral Performance Modes (`PARTS` / `PARTS 2`) & Perceptual Curves (`v0.12`)

Felucca Unleashed provides workstation-grade live multitimbral routing across all **4 tracks** plus track-level power control (`PART OFF`).

### Opening `PARTS` and `PARTS 2`
Tap **`HOME`** repeatedly:

```text
HOME  ──▶  MIXER  ──▶  CLOCK  ──▶  PARTS  ──▶  PARTS 2  ──▶  HOME
```

### Page 1: `PARTS` (Mode, Stacks & Split Zones)

| Knob | In `MONO` | In `LAYER` | In `SPLIT` |
| --- | --- | --- | --- |
| **Knob 1** | `MODE` (`MONO` / `LAYER` / `SPLIT`) | `MODE` (`MONO` / `LAYER` / `SPLIT`) | `MODE` (`MONO` / `LAYER` / `SPLIT`) |
| **Knob 2** | `TRACK` (`T1..T4`) | `STACK` (all **11 valid 2/3/4-layer combos**: `1+2`, `1+3`, `1+4`, `2+3`, `2+4`, `3+4`, `123`, `124`, `134`, `234`, `ALL`) | `SPLIT` (`C1..C7`, default `C4`) |
| **Knob 3** | `PARTS` (`n/4` active summary) | `PART` (track cursor `T1..T4`) | `PART` (track cursor `T1..T4`) |
| **Knob 4** | *(empty)* | `IN LYR` (`ON` / `---` for selected `PART`) | `ZONE` (`---` / `LOW` / `HI` / `FULL` for selected `PART`) |

- **Visual Panel:** Displays 4 track status chips (`T1..T4` + engine tag or `OFF`), plus a contextual diagram: monotimbral summary (`MONO`), stacked layer lanes (`LAYER`), or a 4-octave keyboard (`C2..C6`) with movable split marker and `LOW`/`HI` track boxes (`SPLIT`).

### Page 2: `PARTS 2` (Disabling Layers — `PART OFF`)
- **Knobs 1..4 (`T1..T4`):** Turn right for **`ON`**, left for **`OFF`**. Up to **3 layers** can be disabled (minimum 1 active track is always enforced with `MIN 1 PART ON`).
- **Zero CPU & Voices:** Switching a track `OFF` immediately silences its voices/latch/arp and bypasses its DSP, sequencer, and MIDI routing.
- **Visible but Dimmed & Locked:** Disabled tracks **never disappear** from `T1..T4`, `MIXER`, or `HOME > TRACKS/LEVELS`; their cards, badges (`OFF`), and graphs render dimmed (`T_DIM`) and parameter edits are safely locked until re-enabled in `PARTS 2`.

### Perceptual Parameter Curves (`MENU > AUDIO > CURVE`)
- **`PRO` (default):** Musical non-linear response across **Track `LEVEL`** (Audio Taper anchored at `104 = -4.0 dB` preserving all factory presets), **`P_DIST`** (progressive log-drive), **`P_IMIX`** (Equal-Power `cos`/`sin` crossfade on all 35 inserts), **FX Sends** (`CHOR`/`DLY`/`REV`), **Filter `RES`** (log-$Q$ sweep across resonant engines), **`ENV ATK/DEC/REL`** (3-segment musical curve), and tuned Remote FM-1 touch acceleration.
- **`STOCK`:** Bit-identical Felucca 1.8.4 linear/exponential curves for legacy projects.

### Practical Performance Details
- **Zero Stuck Notes & Per-Track FX:** Changing `MODE`, `SPLIT`, or zones while holding notes releases cleanly. Every track keeps its own `SCL`, `CHRD`, `ARP`, `PAN`, `LEVEL`, `INSERT`, `INSERT 2`, and sends.
- **Project Compatibility:** `MODE`, `SPLIT`, `PART OFF`, `LAYER`, and `SPLIT` zones are stored cleanly alongside `v0.13` `FUN11` 8-slot project data (`NSTEP = 512`, `CHAIN_ROWS = 127`), with automatic migration for `v0.7–v0.12` and Felucca 1.8.4 projects.

---

## 4. MIDI Multi-Track Routing & CC Reference

Felucca Unleashed upgrades Felucca's MIDI engine to full multi-track 4-bit ownership (1 compact byte per `(channel, note)` storing 4 active track bits + 4 sustain-pedal track bits).

### How `PARTS` Interacts with `MENU > MIDI > MIDI IN` (`G_ROUTE`)

| `MIDI IN` Setting | Behavior in `SINGLE` | Behavior when `PARTS MODE ≠ SINGLE` |
| --- | --- | --- |
| **`CH1-4`** *(default)*<br>*(also `CH5-8`, `CH9-12`, `CH13-16`)* | Channels 1..4 trigger Tracks 1..4 individually. | **Base channel (`CH1`, or `CH5`/`CH9`/`CH13`)** triggers your active **`PARTS`** layer/split! Channels `+1..+3` (`CH2..CH4`) remain individually addressable for external sequencers/DAWs. |
| **`SEL`** | Every MIDI channel plays the selected track. | Every MIDI channel triggers your active **`PARTS`** layer/split. |
| **`TRACK`** | Each track listens to its own channel in `MENU > MIDI > T1..T4 CHANNEL`. | **Shared MIDI channels:** Assign any combination of tracks (`T1..T4`) to the **same channel** (or `OMNI`) to build custom multi-track MIDI layers independently of `PARTS MODE` (e.g., `T1 + T3` on `CH1`, `T2 + T4` on `CH2`). |

### Multi-Track Controllers
All channel performance messages automatically broadcast to every track owned by that channel (including both sides of a `SPLIT` and any notes currently held by the sustain pedal):
- **CC64 (Sustain Pedal):** Holds notes cleanly across all layered/split non-`DRUM` tracks; `DRUM` tracks ignore sustain.
- **Pitch Bend (`0xE0`) & RPN 0 (Bend Range):** Broadcast to all target tracks.
- **CC1 (Mod Wheel), CC11 (Expression), Channel Aftertouch (`0xD0`):** Routed to every target track's modulation matrix.
- **Standard CCs:** `CC5` (Glide), `CC7` (Level), `CC10` (Pan), `CC56..60` (Macros 1..5), `CC71` (Resonance), `CC72` (Release), `CC73` (Attack), `CC74` (Cutoff/Brightness), `CC75` (Decay), `CC85..88` (`XYZ Touch Matrix`: `X`, `Y`, `Z`, `HOLD`), `CC91` (Reverb), `CC93` (Chorus), `CC94` (Delay).
- **Program Change (`0xC0`) & Panic (`CC120` All Sound Off, `CC121` Reset All Controllers, `CC123` All Notes Off):** Applied cleanly to all target tracks on the channel.

### CC74 (Cutoff / Brightness) & CC71 (Resonance) on Unleashed Engines

| Engine | CC74 Target | CC71 Target | Engine | CC74 Target | CC71 Target |
| --- | --- | --- | --- | --- | --- |
| **`VPS`** | `CUT` (`E5`) | `RES` (`E6`) | **`PROPHET`** | `CUT` (`E5`) | `RES` (`E6`) |
| **`STRINGS`** | `CUT` (`E5`) | `RES` (`E8`) | **`PLAITS`** | `TONE` (`E6`) | — |
| **`WSEQ`** | `CUT` (`E7`) | `RES` (`E8`) | **`JUNO`** | `CUT` (`E5`) | `RES` (`E6`) |
| **`CS80`** | `LPF` (`E6`) | `RES` (`E7`) | **`CZ`** | `DCW` (`E2`) | — |
| **`DRONE`** | `TONE` (`E6`) | — | **`ACID`** | `CUT` (`E1`) | `RESO` (`E2`) |
| **`SUPER`** | `CUT` (`E6`) | `RES` (`E7`) | **`WAVE`** | `CUT` (`E5`) | `RES` (`E6`) |
| **`TERRAIN`** | `CUT` (`E7`) | `RES` (`E8`) | **`STRETCH`** | `TONE` (`E5`) | — |
| **`VECTOR`** | `CUT` (`E8`) | — | **`TONE`** | `A LEV` (`E5`) | `FDBK` (`E7`) |
| **`SID`** | `CUT` (`E6`) | `RES` (`E7`) | **`P5 REV4`** | `CUT` (`E1`) | `RES` (`E2`) |
| **`ADDTV`** | `CUT` (`E5`) | `RES` (`E6`) | **`DRUM-X`** | `TONE` (`E3`) | `MRPH` (`E1`) |
| **`PRISM`** | `TIMB` (`E3`) | `MRPH` (`E4`) | **`ELEM`** | `BRIT` (`E3`) | `DAMP` (`E4`) |
| **`RINGS`** | `BRIT` (`E3`) | `DAMP` (`E4`) | **`MACRO`** | `TIMB` (`E2`) | `COLR` (`E3`) |
| **`BEADS`** | `CUT` (`E7`) | `GRN` (`E3`) | **`HEX`** | `CUT` (`E4`) | `RES` (`E5`) |
| **`SEM`** | `CUT` (`E5`) | `RES` (`E6`) | **`HADES`** | `CUT` (`E5`) | `RES` (`E6`) |
| **`ENSEMB`** | `TONE` (`E3`) | `MORPH` (`E2`) | **`P600`** | `CUT` (`E4`) | `RES` (`E5`) |
| **`DWAVE`** | `CUT` (`E7`) | `RES` (`E8`) | **`GRNSM`** | `CUT` (`E6`) | `RES` (`E7`) |

- **`MENU > MIDI > MIDI KNOBS` (`CC16..19` / `CC80..83`) & GliGli Prophet-600 CCs:** Assign custom MIDI CC destinations with live `cc_hit` indicator feedback; `#48 P600` also responds directly to standard GliGli Prophet-600 MIDI CCs and Program Changes (see [Section 12.6](#126-midi-knobs-cc1619--cc8083-gligli-ccs--env-shortcuts)).

---

## 5. Unleashed Synthesis Engines (+ ADPCM)

Browse engines via **`SAVE` → `PRESETS`** (or turn Knob 1 / `PRESETS` on the browser page). In addition to all **13 stock Felucca 1.8.4 engines**, FrankenLucca Unleashed enables **`ADPCM`** by default and adds **43 new synthesis engines** (**57 selectable total**, including `#44–#47` from Stallion 1.1 in [Section 10](#10-stallion-integration-preset-browser-overhaul--universal-init-v09v011), `#48 P600` in [Section 12.2](#122-48-p600-prophet-600-engine--sequentialgligli-syx-importexport), `#49 DWAVE` in [Section 13.1](#131-engine-49-dwave--band-limited-additive-wavetable-synth-32v-16-presets-tag-dwav), `#50 GRNSM` in [Section 22.1](#221-engine-50-grnsm-grainsampler-edit--edit-12), `#51 PHYS 2` & `#52 VOX PRO` in [Section 26](#26-batch-c-51-phys-2-waveguide--52-vox-pro-fof-vocal-engines-v027), `#53 SURGE` in [Section 28](#28-batches-s1s6-surge-xt-integration-suite-auto-sync--visual-overhaul-v029v034), `#54 VOX SING` & `#55 HYPER8` in [Section 29](#29-lotes-l1l5-seqarp-54-vox-sing-55-hyper8-voice-pro--lfo-step-v035), `#56 VA PRO` in [Section 35](#35-waves-14-v040-480360-native-ui-56-va-pro-wdf-super-wave-ppg-waypnts-h8-macro--smat-40), and `#57 SEEDS` in [Section 38](#38-frankenlucca-unleashed-v070-57-seeds-hyper8-dahdsr-va-pro-st-mrph-grnsm-sfz1-ed_crv-113115--native-daw-plugins)):

| Engine | Poly | `EDIT 1` (Knobs 1–4) | `EDIT 2` (Knobs 1–4) | Character / Architecture |
| --- | --- | --- | --- | --- |
| **`ADPCM`** | 32 | `WAVE`, `NOIS`, `SR`, `ECHO` | `EDL`, `EFB`, `FIR`, `EVOL` | SNES SPC700-style 32 kHz 4-bit BRR Gaussian interpolator with 8-tap FIR echo. |
| **`VPS`** | 32 | `D`, `V`, `VENV`, `OSC2` | `CUT`, `RES`, `DTN`, `SUB` | Vector Phase Shaping oscillator with shape envelope, second oscillator, and sub. |
| **`STRINGS`** | 32 | `16'`, `8'`, `4'`, `ENS` | `CUT`, `RATE`, `SHP`, `RES` | Classic divide-down analog string machine with built-in ensemble chorus. |
| **`WSEQ`** | 32 | `SEQ`, `RATE`, `XFADE`, `LOOP` | `START`, `PITCH`, `CUT`, `RES` | Korg Wavestation-inspired crossfading wave sequencer. |
| **`CS80`** | 16 | `I`, `II`, `II FT`, `MIX` | `HPF`, `LPF`, `RES`, `RING` | Dual-channel Yamaha CS-80 style synth with series HPF+LPF per channel and ring mod. |
| **`DRONE`** | 1 | `SPREAD`, `COUPLE`, `TOPO`, `CHAR` | `DRIFT`, `TONE`, `BEAT`, `HOLD` | Self-evolving coupled oscillator network for ambient beds and textures. |
| **`SUPER`** | 32 | `SUPR`, `SDTN`, `MIX`, `DRFT` | `SUB`, `CUT`, `RES`, `FTYP` | Polyphonic 7-saw JP-8000 style superwave with sub-oscillator and multi-mode filter (`LP12`/`LP24`/`BP`/`HP`). |
| **`TERRAIN`** | 32 | `TERR`, `RAD`, `X`, `Y` | `ORB`, `DRIFT`, `CUT`, `RES` | 2D wave-terrain synthesis scanning orbital paths across mathematical surfaces. |
| **`VECTOR`** | 32 | `A`, `B`, `C`, `D` | `X`, `Y`, `MOVE`, `CUT` | 4-wave vector synthesizer with automated `X`/`Y` joystick morphing. |
| **`SID`** | 12 | `WAVE`, `PW`, `MOD`, `RATIO` | `MODE`, `CUT`, `RES`, `MODEL` | reSID-based Commodore 64 **6581 / 8580** voice with combined waveforms, ring/sync, and multi-mode SID filter. |
| **`PROPHET`** | 16 | `A`, `B`, `B FRQ`, `MIX` | `CUT`, `RES`, `PMOD`, `PW` | Prophet-5 Rev 4 style dual oscillator with Poly-Mod, hard sync, and Curtis 4-pole ladder filter. |
| **`PLAITS`** | 12 | `MODEL`, `HARM`, `TIMB`, `MORPH` | `AUX`, `TONE`, `LPG`, `VEL` | 4 Mutable Instruments Plaits models in fixed point: Waveshaper, Additive, Formant/Grain, and Particle, with LPG and AUX blend. |
| **`JUNO`** | 16 | `WAVE`, `PW`, `SUB`, `NOIS` | `CUT`, `RES`, `KEY`, `HPF` | Roland Juno-106 style DCO + IR3109/BA662 4-pole OTA low-pass ladder + high-pass filter. Pairs naturally with the `JUNO` track insert chorus. |
| **`CZ`** | 32 | `TONE`, `DCW`, `W.TIM`, `DTN` | `A.TIM`, `LINE`, `MOD`, `VIB` | Casio CZ-101 / uPD933-style Phase Distortion synthesizer with dual lines and ring/noise mod. |
| **`ACID`** | 1 | `CUT`, `RESO`, `ENV`, `DEC` | `ACC`, `WAVE`, `DRV`, `SLD` | Dedicated monophonic TB-303 bassline synth with diode ladder filter, accent, drive, and slide. |
| **`WAVE`** | 32 | `TABL`, `POS`, `DTN`, `SUB` | `CUT`, `RES`, `DRV`, `KTR` | PPG / wavetable synthesizer with smooth table-position scanning, detune, sub, and filter drive. |
| **`STRETCH`** | 8 | `SRC`, `POS`, `STRCH`, `SMEAR` | `TONE`, `SUB`, `SHIM`, `BLUR` | Real-time 4096-point PaulStretch FFT spectral time-stretcher over any `SAMPLE` set (including the 5 new Unleashed sets and `USR1..3`), with octave `SUB` and `SHIM` shimmer. |
| **`TONE`** | 32 | `ALG`, `C`, `A`, `B` | `A LEV`, `B LEV`, `FDBK`, `MIX` | 3-operator FM synthesizer with clean macro control over carrier/modulator ratios and feedback. |
| **`P5 REV4`** | 16 | `CUT`, `RES`, `ENV`, `VINT` | `POLY`, `REV`, `REL`, `GLID` | Authentic Prophet-5 Rev 4 engine ported from Saadet (MPL-2.0): switchable Rev 1/2 **SSI** (per-stage tanh saturation) & Rev 3/4 **Curtis** 4-pole filters at **2× oversampling**, `VINTAGE` per-voice drift, full Poly-Mod, hard sync, thermal self-oscillation, 32 native presets, 4 deep-edit pages, and raw Prophet-5 Rev 4 SysEx import. |
| **`ADDTV`** | 32 | `SPCT`, `TILT`, `DECY`, `STRC` | `CUT`, `RES`, `DRV`, `SUB` | Quantum GammaWave 8-partial additive synthesizer at full 32-voice polyphony: morphable harmonic profiles (`ORGAN` → `SAW` → `SQUARE` → `BELL` → `GLASS` → `REED` → `HOLLOW` → `METAL`), spectral `TILT`, per-partial exponential `DECY` (higher partials decay faster), inharmonic `STRC` bell/metallic stretch, sub-octave sine, soft-clip drive, SVF filter, and 16 factory presets. |
| **`DRUM-X`** | 8 | `MRPH`, `TUNE`, `TONE`, `DECY` | `NOIS`, `FM`, `FOLD`, `DRV` | Quantum GammaWave Microtonic-style 8-lane A↔B morphable drum synthesizer + GW-1 full-rate Trap `SNARE`/`CLAP` models, 12 curated A/B kits, closed-hat → open-hat choke, `EDIT > LANES` per-lane levels, `EDIT` hold-layer black-key per-lane mutes, full SEQ 8-lane grid compatibility, kick sidechain ducking trigger, and automatic `LYR ALL` skip — coexisting cleanly alongside `#10 DRUM`. |
| **`PRISM`** | 8–12 | `MODL`, `HARM`, `TIMB`, `MRPH` | `AUX`, `ENV`, `LPG`, `SUB` | Complete **24-model Mutable Instruments Plaits** engine (`FOLD`, `SWARM`, `WAVE` 192 waves 8×8, `HARM`, `CHORD`, `VA`, `VCF`, `PHDIS`, `FM`, `6OP A/B/C` DX7 banks, `GRAIN`, `TERRN`, `STRMC`, `CHIP`, `STRNG`, `MODAL`, `NOISE`, `SPECH` LPC/SAM speech, `PARTC`, `KICK`, `SNARE`, `HIHAT`) with live `AUX` output blend and 24 presets. |
| **`ELEM`** | 8 | `MODL`, `STRC`, `BRIT`, `DAMP` | `POS`, `ACC`, `BOW`, `EXC` | **Mutable Instruments Elements** physical-modeling exciters (`BOUNC`, `PICK`, `BOW`, `BLOW` at full 44.1 kHz) over a modal bank + official C++ **`OMIN` (Ominous Voice)** unlocked to **8 polyphonic voices**, with dynamic per-model knob labels and 16 presets. |
| **`RINGS`** | 4 | `MODL`, `STRC`, `BRIT`, `DAMP` | `POS`, `POLY`, `ODD`, `GAIN` | Official **6-mode Mutable Instruments Rings** (`rings::Part` C++ at 44.1 kHz): `MODAL` (64-mode), `SYMP` (8 sympathetic strings), `STRNG` (inharmonic dispersed string), `FM` (2-op FM voice), `SYMPQ` (quantized chord sympathetic strings), and `STRRV` (string + integrated Dattorro disaster reverb), with 12 presets. |
| **`MACRO`** | 12 | `SHAP`, `TIMB`, `COLR`, `ENV` | `CUT`, `RES`, `DRV`, `SUB` | Complete **48-shape Mutable Instruments Braids** (`MacroOscillator` C++ at 2× oversampling `88.2 kHz → 44.1 kHz`, concert-pitch calibrated to 0.01% error): `CSAW`, `MRPH`, `COMB`, `TOY`, `ZLPF..ZHPF`, `VOSM`, `VOWL`, `VFOF`, `PLUK`, `BOWD`, `BLOW`, `FLUT`, `BELL`, `WMAP`, `WLIN`, `WTx4`, `TWNQ`, `CLKN`, `CLOU`, `QPSK`, `?`, etc., with post-SVF, drive, sub, and 24 presets. |
| **`BEADS`** | 8 | `BANK`, `WAVE`, `GRN`, `DENS` | `SIZE`, `QUAL`, `CUT`, `VERB` | Hidden **Mutable Instruments Beads Wavetable Granular Synth** unlocked to **8 polyphonic voices**: all **12 wavetable banks** (`B01..B12`), continuous wavetable + granular wavetable cloud, **4 bit-depth qualities** (`4BIT`, `16+6`, `7BIT`, `16BT`), per-voice post-SVF (CC74), built-in Beads stereo reverb, and 16 presets. |
| **`HEX`** | 8 | `KIT`, `TUNE`, `DECY`, `CUT` | `RES`, `DRV`, `CRSH`, `SNAP` | **8-lane digital drum synthesizer** built on Erica Synths LXR-02 open-source voice DSP (adapted via KARMA; GPL-3.0-only): 5 curated kits (`BOOM`, `ACID`, `METL`, `GLCH`, `ROOM`), 8 factory presets, FM/snare/clap/cymbal/hat synthesis + transient click generators (`SNAP`), per-voice multi-mode SVF (`CUT`/`RES`), distortion (`DRV`), sample-rate decimation (`CRSH`), closed-hat → open-hat choke, kick sidechain ducking, `EDIT > LANES`, and automatic `LYR ALL` skip. |
| **`SEM`** | 32 | `OSC1`, `OSC2`, `DTN`, `MIX` | `CUT`, `RES`, `STATE`, `VINT` | **Caravel Oberheim SEM** virtual-analogue synth: 2 BLEP oscillators (`SAW`/`PULSE`/`TRI`/`PWM`), per-voice vintage drift (`VINT`), and 2-pole TPT SVF with continuous **`STATE`** morph (`LP → Notch → HP`), 8 presets. |
| **`HADES`** | 32 | `WAVE`, `PW`, `SUB1`, `SUB2` | `CUT`, `RES`, `DRV`, `BODY` | **Caravel Dreadbox Hades** bass/lead synth: morphable Saw/Pulse oscillator, two exact phase-divider sub-oscillators (`-1` & `-2` oct), 3-pole `18 dB/oct` resonant LP filter, `120 Hz` `BODY` bass shelf, soft `DRV`, 8 presets. |
| **`ENSEMB`** | 16 | `REG`, `MORPH`, `TONE`, `DRIFT` | `ENS`, `RATE`, `TEXT`, `MIX` | **Caravel String/Choir/Dark Ensemble** synth: 3 registers (`16'`/`8'`/`4'`), continuous `MORPH` (`STRINGS → CHOIR → DARK`), built-in **6-tap stereo ensemble** (`3 L + 3 R` taps), and 14 presets. |
| **`RODEO`** | 32 | See [Section 10](#10-stallion-integration-preset-browser-overhaul--universal-init-v09v011) | See Section 10 | **Stallion OB-Xa / OB-8** dual-VCO Hard Sync/X-MOD + 6-mode Simper SVF w/ self-oscillation (32 presets). |
| **`MARE`** | 16 | See Section 10 | See Section 10 | **Stallion Matriarch** 4-VCO + dual stereo TPT transistor ladder (`STER`/`PARA`/`SERI`/`SPLT`, 32 presets). |
| **`FMX`** | 16 | See Section 10 | See Section 10 | **Stallion 6-Op Multi-Wave FM** w/ 10 waveforms, `PM`/`FM`/`RING`, and 40 algorithms (32 presets). |
| **`HYBRID`** | 16 | See Section 10 | See Section 10 | **Stallion 3-Osc + Dual-Filter Synth** w/ 16-slot matrix & 4 macros `M1..M4` (32 presets). |
| **`P600`** | 8 | `A WAV`, `A FRQ`, `B WAV`, `B FRQ` | `CUT`, `RES`, `MIX`, `FENV` | **Guru-600 Sequential Prophet-600** dual-VCO CEM3340 + Curtis CEM3372 4-pole LP + Poly-Mod + Unison + **255 factory slots**, 8 dedicated pages, and Sequential/GliGli `.syx` import/export (see [Section 12.2](#122-48-p600-prophet-600-engine--sequentialgligli-syx-importexport)). |
| **`DWAVE`** | 32 | `TBL`, `POS`, `BEND`, `SYNC` | `STEPS`, `DTN`, `CUT`, `RES` | **DUELL Harmonic Wavetable Synth**: 26 mathematical multi-frame tables (19 × 64 harmonics across 5 band-limited levels) + 3 user `.wt`/`.wav` slots (`/data/wavetables/`), phase warp, PolyBLEP hard sync, staircase scan & 2-pole SVF (16 presets, see [Section 13.1](#131-engine-49-dwave--band-limited-additive-wavetable-synth-32v-16-presets-tag-dwav)). |
| **`GRNSM`** | 32 | `MODE`, `SRC`, `START`, `SIZE` | `DENS`, `CUT`, `RES`, `FBK` | **Lote 06 GrainSampler**: 8-mode polyphonic Sample / `SCAN` / `CLOUD` / `HIT` / `FREEZE` / `SPLAT` / `STRTCH` (WSOLA) / `LIVEIN` (host `ain1` granular sampler) across 7 ROM banks + `USR1..4` (`/data/samples/*.wav`) + **`SFZ1`** clean-room `.sfz` multi-sampling (up to 32 key/velocity zones), per-voice ZDF resonant SVF & 18 presets (see [Section 22.1](#221-engine-50-grnsm-grainsampler-edit--edit-12) & [Section 38.3](#383-50-grnsm-clean-room-sfz-multi-sampling-sfz1)). |
| **`PHYS 2`** | 8 | `MODL`, `EXCT`, `DAMP`, `POS` | `SYMP`, `BODY`, `BRIG`, `VEL` | **Batch C Waveguide (`#51`)**: continuous stick-slip `STRBOW`, non-linear `AIRJET`, dispersive stiff `PLUCK+`, coupled modal `BARBEL` + acoustic `BODY` & `SYMP` resonators (26 presets, see [Section 26](#26-batch-c-51-phys-2-waveguide--52-vox-pro-fof-vocal-engines-v027)). |
| **`VOX PRO`** | 12 | `TRCT`, `VOWL`, `GLDE`, `CONS` | `NASL`, `GRWL`, `CHOR`, `BRTH` | **Batch C Vocal FOF (`#52`)**: pitch-synchronous FOF wavelets + 5-formant vocal tract bank (`SOPRAN..CYBRG`), automatic diphthong `GLIDE`, nasal/consonant/throat synthesis & stereo choir (26 presets, see [Section 26](#26-batch-c-51-phys-2-waveguide--52-vox-pro-fof-vocal-engines-v027)). |
| **`SURGE`** | 16 | `MODE`, `SHAPE`, `SUB`, `UNIS` | `CUT`, `RES`, `DRIVE`, `FLT` | **Surge XT Hybrid Engine (`#53`)**: 6 synthesis modes (`CLAS`, `MODRN`, `WINDW`, `ALIAS`, `FM3`, `WTBL`) + Simper ZDF SVF filter + **120 built-in presets** incl. 92 audio-audited Surge XT Factory patches (see [Section 28](#28-batches-s1s6-surge-xt-integration-suite-auto-sync--visual-overhaul-v029v034)). |
| **`VOX SING`** | 16 | `MODE`, `TRCT`, `RATE`, `CHOR` | `CONS`, `NASL`, `BRTH`, `GLDE` | **Text-to-Singing (`#54`)**: Bilingual ES/EN G2P singing synthesizer (`<= 60` chars, `/data/text/*.txt`, 10 presets, see [Section 29](#29-lotes-l1l5-seqarp-54-vox-sing-55-hyper8-voice-pro--lfo-step-v035)). |
| **`HYPER8`** | 16 | `MORPH`, `MOD`, `FB`, `PW` | `E.LVL`, `E.TIM`, `DTN`, `KERN` | **8-Op Hybrid FM/PM/PD (`#55`)**: 32 algos, 8-slot `Algo Morph`, `K-FOLD`/`K-HYPR` kernel, per-op **`DAHDSR`** (`Delay`, `Hold`, `STAGE`/`FULL` loop, `1..15` `Quantize`), `H8 MACRO` rigs & `8×8` grid (24 presets, see [Section 29](#29-lotes-l1l5-seqarp-54-vox-sing-55-hyper8-voice-pro--lfo-step-v035) & [Section 38.2](#382-55-hyper8-per-operator-dahdsr--56-va-pro-st-mrph-filter)). |
| **`VA PRO`** | 16 | `SHAPE`, `OSC2`, `DET/SY`, `SUB/NZ` | `CUT`, `RES`, `DRIVE`, `MODEL` | **Nonlinear WDF/TPT Analog (`#56`)**: 2 PolyBLEP/BLAMP VCOs + Sub + Pink/White noise + **8 filter models** (`WDF-LAD`, `DIODE`, `K35-SK`, `OB-OTA`, `WDF-LP12`, `COMB`, `FORMNT`, **`ST-MRPH`** 2p/4p TPT SVF), 24 presets (see [Section 35](#35-waves-14-v040-480360-native-ui-56-va-pro-wdf-super-wave-ppg-waypnts-h8-macro--smat-40) & [Section 38.2](#382-55-hyper8-per-operator-dahdsr--56-va-pro-st-mrph-filter)). |
| **`SEEDS`** | 16 | `MORPH`, `TOPO`, `SCATTR`, `DUST` | `TONE`, `RES`, `FEEDB`, `WAVE` | **4-Seed Waypoint Morph (`#57`)**: 4 sub-oscillator seeds (`S0..S3`) scanned smoothly across `A -> B -> C -> D` waypoints via `ADD`/`RM`/`FM`/`HYBRD` topologies, `SCATTR`, `DUST` sparkle excitation, key-tracked ZDF SVF, DC-blocked `FEEDB`, 4 waves (`SINE`/`TRI`/`SSAW`/`HARM`), 24 presets (see [Section 38.1](#381-engine-57-seeds--4-seed-waypoint-morph-synthesizer)). |

### 5.1 Deep Dive: `P5 REV4` Engine, Deep-Edit Pages & Raw SysEx

`P5 REV4` (Engine `#32`, coexisting alongside `#24 PROPHET`) runs the complete Prophet-5 Rev 4 synthesis architecture from Saadet at **16 voices** and **2× oversampling**:

- **Live Performance Macros (`EDIT 1` / `EDIT 2`):** Non-destructive bipolar offsets (`-63..+63`) over the loaded patch's cutoff (`CUT`), resonance (`RES`), filter envelope amount (`ENV`), vintage drift (`VINT`), Poly-Mod depth (`POLY`), filter revision override (`REV`: `PATCH` / `SSI` / `CURTIS`), release scaling (`REL`), and glide (`GLID`).
- **4 Deep-Edit Pages (visible only on `P5 REV4`):** Tap `EDIT` past `EDIT 2` to edit all **56 native Prophet-5 Rev 4 parameters** directly on the screen (turn **Knob 1** to select a row, **Knob 2** to edit the value, **Knob 3** to jump categories, **Knob 4** to toggle switches):
  - **`P5 OSC`:** Osc A/B frequency, Fine B, Saw/Tri/Pulse waveforms, PW A/B, Hard Sync, Lo-Freq B, Keyboard track B, Glide, Osc A/B/Noise mixer levels.
  - **`P5 FLT`:** Cutoff, Resonance (thermal self-oscillation at high resonance even with oscillators muted), Filter Key Track (`0` / `HALF` / `FULL`), Filter Revision (`REV 1/2 SSI` vs `REV 3/4 CURTIS`), Filter Env Amount, Velocity to Filter/Amp, `VINTAGE` drift (`0` stable Rev 4 .. `127` loose Rev 1).
  - **`P5 ENV`:** Dual ADSR (SSM-style filter envelope + exponential amp envelope), Release On/Off switch, Unison mode/count/detune, Pitch Bend range, and Retrigger mode.
  - **`P5 MOD`:** Full Poly-Mod (`FILT ENV` and `OSC B` source amounts → `FREQ A`, `PW A`, `FILTER`), LFO rate/initial/waveforms (`SAW`/`TRI`/`PULSE`), Wheel Mix (LFO ↔ Noise), Wheel destinations, and Aftertouch to Filter/LFO.
- **32 Original Native Presets:** Built from scratch to highlight Rev 1/2 SSI warmth, Rev 3/4 Curtis punch, Hard Sync leads, audio-rate Poly-Mod bells/rings, Lo-Freq B sweeps, thermal self-oscillation percussion, and `VINTAGE` drift pads.
- **Raw Prophet-5 Rev 4 SysEx Import:** Send standard Sequential Prophet-5 Rev 4 `.syx` program/edit-buffer dumps (`F0 01 32/31 02/03 ... F7`) directly over MIDI IN to load patches bit-for-bit onto the selected track (switches to `P5 REV4` automatically). Also supports Editor Command `95` (`ED_P5`: `GET`, `PUT`, `FIELD EDIT`, `SET NAME`, `SEND DUMP`).

---

## 6. Expanded Sound Libraries (FM6, SAMPLE, DRUM, DRUM-X, HEX)

### FM6: +80 Curated DX7 Voices
On top of Felucca's 8 factory FM6 patches (`F1..F8`) and 32 user bank slots (`B1..B32`), Felucca Unleashed adds **80 classic 6-operator DX7 voices** organized into 5 packs:
- **`KEYS`** (electric pianos, clavinets, organs)
- **`BASS`** (slap, woody, synth basses)
- **`BELLS`** (tubular bells, vibes, marimbas, metallic chimes)
- **`PADS`** (warm FM strings, choirs, evolving sweeps)
- **`80S`** (brass, leads, iconic 80s synth patches)

Browse them directly under **`SAVE → PRESETS → FM6`** or dial through **`EDIT 2 → SLOT`**. All 8 FM6 macro controls (`ALG`, `FB`, `MLVL`, `MRAT`, `MEG`, `VMOD`, `DTUN`, `SLOT`) and Felucca's operator editor pages work on every pack voice, now with **16-voice polyphony**.

### SAMPLE: 5 New Multi-Zone CC0 Sets (10 Sets Total)
In addition to Felucca's stock sets (`PIANO`, `FLUTE`, `SAX` + user slots `USR1..3`), **`SAMPLE`** (and by extension **`GRAIN`** and **`STRETCH`**) includes 5 new multi-zone CC0 instrument sets:

| `SET` / `SRC` | Instrument | Great Pairing |
| --- | --- | --- |
| **`BASS`** | Upright / Acoustic Bass | Left hand in `SPL 1\|2` (`T2`) with `FM6` or `PIANO` on `T1`. |
| **`VIBES`** | Vibraphone | Layered with `JUNO` pad in `LYR 1+2` + `PLATE` reverb. |
| **`HORNS`** | Brass / Horns | Layered with `PROPHET` or `CS80` brass. |
| **`STRGS`** | Orchestra Strings | Fed into `STRETCH` or `GRAIN` for huge ambient pads. |
| **`SCRCH`** | Scratch / FX hits | Rhythmic slicing, percussion accents, or `SLICER` stutter. |

### DRUM: 44 Drum Kits
Felucca's 8-lane General MIDI `DRUM` engine expands to **44 selectable kits** via **`EDIT 1 → KIT`** (with 16 curated presets in `PRESETS → DRUM`):
- **Felucca stock kits:** `STD`, `DEEP`, `TIGHT`, `PERC`.
- **X0X analog/sample kits:** `X909`, `X808`, plus **8 X0X style kits** (Techno 909, Trap 808, Boom 808, etc.).
- **Specialized DSP kits:** `KAWA` (Kawa Tracker crunch), `PLAITS` (Mutable Instruments percussion synthesis).
- **32 Synth Drum Kits:** covering `606 ACID`, `BOOMBAP`, `LO-FI`, `HOUSE`, `SYNTHWAVE`, electro, industrial, chiptune, and experimental percussion.

### DRUM-X: 12 Morphable A↔B Drum Synth Kits
Select **`DRUM-X`** (`#34`) via `SAVE → PRESETS` to access 12 dedicated Microtonic-style A↔B morphable kits (`QUANTUM X`, `MICRO 808`, `TECHNO 9X`, `INDUSTRIAL`, `TRAP GW-1`, `ELECTRO FM`, `GLITCH LAB`, `ACID PERC`, `LASER ZAP`, `DUB TECH`, `LOFI CRUNCH`, `AMBIENT PRC`). Sweeping **`MRPH` (Knob 1)** smoothly interpolates pitch, pitch-envelope depth, decay, noise mix, and brightness across all 8 GM drum lanes simultaneously (and can be modulated by the track LFO `SHP` destination or motion-automated in the sequencer).

---

## 7. Expanded Track Insert FX, Reverbs, `DLY 2`, Live Punch-In FX & Master Bus

### Per-Track Insert FX (`FX → INSERT`, `INSERT 2` / `2M`, `INSERT 3` / `3M` — 44 Algorithms)
Each track can chain **three serial insert slots** (`INSERT` → `INSERT 2` → `INSERT 3`, each with independent `MIX`, plus bipolar DJ `FILT` on **`INSRT 2M`**; see [Section 12.3](#123-dual-serial-track-inserts-insert--insert-2--effects-onoff) and [Section 22.2](#222-triple-multi-fx-rack-fx--insert-3--insrt-3m--ott--dstr--phas8--maxm)). Alongside Felucca's 8 stock inserts (`SOFT`, `HARD`, `FOLD`, `FUZZ`, `CRUSH`, `PHASR`, `FLANG`, `CHOR`), 5 Stallion inserts (`PITCH`, `PIT2`, `PHAS6`, `DELAY`, `LOCMP`), `#35 VINYL`, Tessera `#36 TWID` & `#37 TDRV`, **4 Lote 06 FX (`OTT`, `DSTR`, `PHAS8`, `MAXM`)**, and **3 Batch S3 Surge-inspired inserts (`#42 TAPE+` hysteresis/flutter, `#43 ROTRY` stereo Leslie horn/drum speaker, `#44 EXCIT` split-band air exciter)**, Felucca Unleashed provides **44 total inserts**, available on every track:

| Insert | Knob 2 | Knob 3 | Knob 4 | What It Does |
| --- | --- | --- | --- | --- |
| **`SFLD`** | `DRIVE` | `TONE` | `LEVEL` | Smooth wavefolder saturation for harmonic richness. |
| **`RECT`** | `DRIVE` | `TONE` | `LEVEL` | Full-wave rectifier (octave-up fuzz/buzz). |
| **`HARM`** | `DRIVE` | `TONE` | `LEVEL` | Asymmetric harmonic exciter / tube-style warmth. |
| **`RING`** | `FREQ` | `TONE` | `LEVEL` | Built-in carrier ring modulator for metallic/bell textures. |
| **`SUB`** | `SUB` | `TONE` | `LEVEL` | Sub-octave divider / bass enhancer. |
| **`SLEW`** | `SLEW` | `TONE` | `LEVEL` | Slew-rate limiter (tames harsh transients into dark lo-fi curves). |
| **`FRMT`** | `VOWEL` | `TONE` | `LEVEL` | Vocal formant filter sweep (`A-E-I-O-U`). |
| **`TAPE`** | `CHAR` | `RATE` | `TONE` | Tape saturation with wow/flutter pitch drift and HF rolloff. |
| **`SPIT`** | `CHAR` | `RATE` | `TONE` | Gritty gated/spitty vintage distortion texture. |
| **`JUNO`** | `MODE` (`I` / `II` / `I+II`) | `DEPTH` | `LEVEL` | Authentic Roland Juno-106 BBD stereo chorus (pairs with `JUNO` or any synth!). |
| **`EQ3`** | `LOW` | `MID` | `HIGH` | 3-band track equalizer (`64` = flat). |
| **`WIDE`** | `WIDE` | `RATE` | `LEVEL` | Stereo widener / Haas-style dimensional enhancer. |
| **`COMP`** | `THRS` | `RATIO` | `GAIN` | Per-track dynamics compressor with makeup gain. |
| **`HRTH`** | `DRIVE` | `TONE` | `SUB` | *Quantum GammaWave Hearth:* asymmetric warm tube saturation + crackling spark harmonics + sub-octave glue. |
| **`FLUX`** | `FLUX` | `DRIFT` | `TONE` | *Quantum GammaWave Flux:* slow organic thermal drift + soft analog high-frequency roll-off. |
| **`COMB`** | `FREQ` | `FDBK` | `DAMP` | *Quantum GammaWave Comb:* tuned Karplus-style resonant comb filter (`22 Hz .. 4.4 kHz`) with negative/positive damping. |
| **`SCRM`** | `CUT` | `RES` | `DRIVE` | *Quantum GammaWave Scream:* self-saturating 2-pole SVF with feedback overdrive that screams musically at high resonance. |
| **`NTCH`** | `CUT` | `RES` | `MORPH` | *Quantum GammaWave Notch/Shelf:* continuous morph from resonant band-reject notch (`0`) to resonant high/low tilt shelf (`127`). |
| **`APAN`** | `RATE` | `DEPTH` | `WAVE` | *Quantum GammaWave Auto-Pan:* true stereo L/R panning LFO (`SINE` / `TRI` / `SQR` / `S&H`). |
| **`WARPS`** | `ALGO` | `TIMB` | `CARR` | *Mutable Instruments Warps:* 6× oversampled cross-modulation (`0..89`: XFADE → Wavefolder → Analog Diode Ring Mod → Digital Ring Mod → XOR → Comparator) and **20-Band Analog-Modelled Vocoder** (`90..127`), with internal carrier (`SELF`/`SIN`/`TRI`/`SAW` or `SAW`/`PLS`/`NOIS` in Vocoder) tracking the track's played MIDI note! |
| **`FREQS`** | `SHFT` | `SIDE` | `FDBK` | *Mutable Instruments Warps Easter Egg:* Hilbert quadrature stereo **Bode Frequency Shifter** (`SHFT` centered at `64 = 0 Hz`, counter-panned Up/Down sidebands in stereo, soft-clipped feedback). |

### 14 New Stereo Send Reverbs & Granular Processors (`FX → REVERB` + `FX → MI FX`)
Select the global reverb / granular processor with **Knob 1 (`TYPE`)** on `FX → REVERB` (shaped by `SIZE` and `DAMP`, fed by each track's `REV` send):
- Stock Felucca: `ROOM`, `SPRING`, `HALL`.
- **New in Unleashed (17 total):**
  - **`PLATE`** — Dense, bright stereo studio plate reverb (ideal for vocals, snares, `FM6`, and `PROPHET`).
  - **`FDN8`** — 8-line Feedback Delay Network stereo hall/cathedral reverb (lush, long ambient tails).
  - **`VTINY`** — Airwindows VerbTiny algorithmic stereo reverb (vivid, musical spatial sheen).
  - **`SHIMR`** — *Quantum GammaWave Shimmer:* hall reverb with dual-tap octave-up pitch-shifter fed back into the tank (`SIZE` controls decay & shimmer intensity, `DAMP` tames brightness).
  - **`RESO`** — *Quantum GammaWave Chord Resonator:* 4 tuned comb resonators (`root`, `3rd`, `5th`, `octave`) that automatically track your active track scale (`SCL`) and latest played MIDI note!
  - **`CLOUD`** — *Quantum GammaWave Granular Cloud:* 12-grain stereo half-rate granular wash (`0.74 s` circular buffer) with true L/R spatial dispersion and infinite **`FREEZE`** when `SIZE = 127`.
  - **`CLD:GR`** — *Mutable Instruments Clouds Mode 0 (Granular):* official 32-grain stereo texture synthesizer + diffuser + reverb.
  - **`CLD:ST`** — *Mutable Instruments Clouds Mode 1 (WSOLA Stretch):* pitch-shifting / time-stretching overlap-add processor.
  - **`CLD:LP`** — *Mutable Instruments Clouds Mode 2 (Looping Delay):* smooth stereo pitch-shifting delay & loop buffer.
  - **`CLD:SP`** — *Mutable Instruments Clouds Mode 3 (Spectral Madness):* official 4096-point STFT phase vocoder with spectral bin warping, quantization, and infinite spectral freeze!
  - **`BDS:DT`** — *Mutable Instruments Beads (`Dirty Tape`):* 8-bit µ-law 16 s tape buffer with authentic **Wow & Flutter** and caveman reverb.
  - **`BDS:CT`** — *Mutable Instruments Beads (`Clean Tape`):* 12-bit warm 8 s tape buffer with 2× time stretch and caveman reverb.
  - **`BDS:VN`** — *Mutable Instruments Beads (`Vintage Digital`):* 12-bit crisp 8 s digital granular/delay processor with reverb.
  - **`BDS:DG`** — *Mutable Instruments Beads (`Digital`):* 16-bit full-fidelity 4 s stereo granular processor + studio reverb (set `SIZE = 127` on `REVERB` to unlock **Beads Delay Mode**!).
- **Deep Controls (`FX → MI FX`):** Tap `FX` past `MASTER` to open **`MI FX`** for real-time control of Clouds & Beads: **`PITCH`** (`-24..+24 st`), **`DENS`** (`0..100%`, bipolar regular/random cloud in Beads), **`POS`** (`0..100%`, quadratic time curve for immediate grains), and **`FREZ`** (`OFF`/`ON` live buffer freeze).
- **`AFTERBURNER` (`FX → AFTER`):** Tap `FX` once past `MI FX` (11th FX tap) to enable Caravel's **post-reverb 4-line 32-bit FDN** (`ON`, `TIME 10..60 s`, `AMT`, `DAMP`) that stretches **only the wet reverb tail** into a lush 10–60 s ambient halo above any reverb model (bit-identical bypass when `OFF`).
- **Bipolar Per-Track DJ Filter (`FX → INSERT 2`, Knob 4 `FILT`):** Sweeps smoothly from `100% LP` (`-64`) through `OFF` (`0`, bit-identical bypass) to `100% HP` (`+63`) per track without using the `INSERT` slot.
- **Per-Track `LATCH` (`SCL → CHORD`, Knob 3) & `ARP TURING` (`ARP → MODE`):** `LATCH` (`OFF` / `NEW` / `STACK`) holds notes or stacked chords per track (released cleanly on `STOP` or `LATCH → OFF`); `ARP` mode **`TURING`** adds a 16-bit shift-register melody generator over held notes.

### Advanced Stereo / Grain Delay (`FX → DLY 2`)
Tap `FX` once past `DLY` to open **`FX → DLY 2`** (packed into `G_MIDI` without changing `G_COUNT = 27`; when set to `STD / 0 / 0 / 0`, output is 100% bit-identical to stock Felucca delay):

| Knob | Parameter | Range / Values | Description |
| --- | --- | --- | --- |
| **Knob 1** | `MODE` | `STD`, `PING`, `ANLG`, `A+PP` | `STD`: classic Felucca mono delay · `PING`: alternating L/R stereo ping-pong · `ANLG`: warm BBD/tape saturation with wow & flutter · `A+PP`: analog saturation + stereo ping-pong. |
| **Knob 2** | `PITCH` | `-12` .. `+12` st | Dual-grain Hann-windowed pitch-shifter inside the delay feedback path (e.g., `+12` for shimmering octave echoes, `-12` for dark sub-echoes). |
| **Knob 3** | `SPRAY` | `0%` .. `100%` | Randomized grain start-time jitter for diffused, textured delay clouds. |
| **Knob 4** | `WIDE` | `0%` .. `100%` | Stereo Haas/allpass widening applied to the delay wet return. |

### 9 Live MIDI Punch-In FX (`FX` Hold Layer)
Alongside Felucca's 14 audio master performance effects on the **`FX`** hold layer (press and hold `FX`, then hold any white key `F3..G5`), Felucca Unleashed appends **9 live MIDI/Note Punch-In FX** ported from Quantum GammaWave (`FX + PRESETS` lets you assign any of the 23 effects to any of the 16 white keys):

| Default Key | Effect | What It Does While Held |
| --- | --- | --- |
| **`F5` (Key 14)** | **`VIBRATO`** | Instant expressive `~5.5 Hz` pitch vibrato (`±55 cents`) on melodic tracks. |
| **`G5` (Key 15)** | **`PITCH DIVE`** | Smooth downward tape/whammy pitch dive (`-12` semitones) that snaps back on release. |
| *Assignable* | **`STUT 1/8`** / **`STUT 1/16`** | Tempo-synced MIDI re-trigger stutter (`1/8` or `1/16`) on currently held notes. |
| *Assignable* | **`HALF TEMPO`** | Instant half-time sequencer playback (`0.5×` speed) while held, returning cleanly in sync on release. |
| *Assignable* | **`DEC-`** / **`DEC+`** | Live non-destructive envelope shortening (tight staccato) or lengthening (washy sustain). |
| *Assignable* | **`ATK+`** | Live slow-attack pad swell override on newly triggered notes. |
| *Assignable* | **`RANDOM`** | Musical live pitch scatter (`0`, `±12`, `+7`, `-5` st on synths; `±3` st on drums) on new notes. |

### Master Bus Dynamics (`FX → MASTER`)
Tap `FX` past `CHORUS` to open the new **`MASTER`** page:

| Knob | Parameter | Values | Description |
| --- | --- | --- | --- |
| **Knob 1** | `COMP` | `OFF`, `GLUE`, `PUNCH`, `PUMP`, `LIMIT`, `MAX` | Stereo master bus compressor + lookahead brickwall limiter.<br>• **`OFF`**: bypassed (stock Felucca master bus).<br>• **`GLUE`**: gentle 2:1 mix cohesion.<br>• **`PUNCH`**: slower attack for transient snap.<br>• **`PUMP`**: energetic dance/house compression.<br>• **`LIMIT`**: transparent brickwall peak protection.<br>• **`MAX`**: loud, hot master maximization. |
| **Knob 2** | `DUCK` | `0%` .. `100%` | **Kick sidechain ducking**: detects kick hits from any track running `DRUM`, `DRUM-X`, or `HEX` and automatically ducks melodic synth tracks in sync for effortless club/electronic groove pumping. |

---

## 8. Generative Sequencers (`SEQ > GEN` & `SEQ > GEN 2`)

Tap **`SEQ`** past `AUTOMATION` (`STEP → DETAIL → AUTOMATION → GEN → GEN 2`) to access **4 built-in algorithmic pattern generators** that write directly into Felucca's 64-step sequencer (with live drum-grid / piano-roll visual feedback on screen):

| `GEN` Mode | `GEN` Knobs 2–4 | `GEN 2` Knobs 1–2 & 4 | What It Generates |
| --- | --- | --- | --- |
| **`GRIDS`** *(Mutable Instruments Grids)* | `MAP X`, `MAP Y`, `FILL` | `CHAOS`, `--`, `APPLY` (`GO`) | Bilinear 5×5 topographic drum map across `KICK`, `SNARE`, `CLAP`, `HATC`/`HATO` (with accents) for `DRUM`/`DRUM-X`/`HEX`, or percussive bass/chord hits on melodic tracks. |
| **`MARBL`** *(Mutable Instruments Marbles)* | `DEJA`, `BIAS`, `SEED` | `STEPS`, `--`, `APPLY` (`GO`) | Stochastic Deja Vu loop generator (`DEJA` locks an 8- or 16-step register or shuffles permutations >75%; `BIAS` skews pitch & density; `STEPS` quantizes toward triad gravity), always locked to the track's `SCL` (`ROOT` & `SCALE`). |
| **`TB3PO`** *(Acid 303 Generator)* | `DENS`, `ACC`, `SEED` | `SLIDE`, `OCT` (`1..3`), `APPLY` (`GO`) | Classic acid bassline generator with probability-controlled density, accents, and rest-safe slides — pairs immediately with `#28 ACID` or any mono/poly synth. |
| **`HARM`** *(Multi-Track Harmony Composer)* | `PROG`, `DENS`, `SEED` | `OCT` (`1..5`), `SCOPE` (`TRK`/`ALL`), `APPLY` (`GO`) | Composes full harmonic arrangements from 6 chord progressions (`DRONE`, `SWAY`, `DEEP`, `EPIC`, `POP`, `MOOD`). With `SCOPE = ALL`, fills **Track 1 (`BASS`)**, **Track 2 (voice-led 3-note polyphonic `CHRD`)**, and **Track 3 (motif `LEAD`)** in one turn while automatically skipping drum tracks! |

- **Instant Re-Roll:** Turning any parameter knob on `GEN` or `GEN 2` updates the pattern immediately; turning **`APPLY` (`GO`, Knob 4 on `GEN 2`)** increments the seed/variation for endless fresh grooves.
- **Editor SysEx `ED_GEN` (cmd `98`):** Supports `op 0` (`GET`), `op 1` (`SET & APPLY` per track), and `op 2` (`INSPECT` step/hit/accent/slide/poly counts).

---

## 9. Caravel Modulation, Live Harmony & Capture Suite (`v0.8`)

### Independent Per-Track `LFO 2` (`LFO → LFO 2A` & `LFO → LFO 2B`)
Tap **`LFO`** past `MOD` (`LFO → LFO 2 → LFO DEST → MOD → LFO 2A → LFO 2B`) to configure an **independent second LFO per track** with its own xorshift32 RNG (never disturbing LFO 1 or stock renders):
- **`LFO 2A`:** `RATE` (free Hz), `WAVE` (`SIN`/`TRI`/`SAW`/`SQR`/`S&H`), `PHS` (start phase `0..127`), `FADE` (fade-in time).
- **`LFO 2B`:** `SYNC` (`OFF`, `4BAR..1/32`), `TRIG` (`NOTE`/`FREE`), `POL` (`BI`/`UNI`).
- **3 New Modulation Matrix Sources (`LFO → MOD`):** **`LFO2`**, **`S&H2`**, and **`SLEW2`** can be routed to any destination (`PITCH`, `CUT`, `SHP`, `AMP`, `PAN`, `DIST..REV`, `E1..E8`, `DEPTH`, `VEL`, `TIME`).

### Live `CHORD EXT` Detector (`SCL → EXT`)
Tap **`SEL`** (`SCL`) twice past `SCL` (`SCL → CHORD → EXT`) to turn any melodic track into an automatic harmonic companion that analyzes physically held chords on another track (`T1..T4`) in real time:
- **`SRC`** (`OFF`, `T1..T4`): Source track to listen to.
- **`EXT`** (`7`, `7+9`, `7+9+13`): Extension notes to generate — automatically picks a **minor 7th** over minor/diminished chords and a **major 7th** over major chords, plus 9th and 13th tensions.
- **`OCT`** (`-2..+2`): Octave offset for the generated extensions.
- **`MODE`** (`AUTO` / `KEY`): `AUTO` triggers automatically as soon as a chord is held on `SRC`; `KEY` gates extensions only while a key is held on the follower track. Releases cleanly on source note-off, `SRC → OFF`, or `STOP`.

### Retrospective MIDI `CAPTURE` Looper (`SEQ → CAPTURE`)
Tap **`SEQ`** past `GEN 2` (`STEP → DETAIL → AUTOMATION → GEN → GEN 2 → CAPTURE`) to capture live playing retrospectively at **`1/4096`-bar resolution** without ever arming `REC` beforehand:
- **`LEN`** (`1`, `2`, `4`, `8`, `16`, `32 BAR`): Retrospective capture window.
- **`QUANT`** (`OFF`, `1/16`, `1/8`, `1/4`, `1/2`, `1/1`): Non-destructive playback quantization (preserves original captured note timing & note durations).
- **`LOOP`** (`EMPTY` / `PLAY` / `PAUSE`): Turn **clockwise** to capture the last `LEN` bars (or overdub new live playing into an active loop); turn **counter-clockwise** to toggle `PLAY`/`PAUSE` (releasing all sounding loop notes cleanly).
- **`WIPE`** (`GO`): Clears the track's captured loop cleanly.
- **Editor SysEx `ED_CRV` (cmd `99`):** Controls and inspects `AFTERBURNER` (`ops 0..1`), DJ `FILT` (`ops 2..3`), `LFO 2` (`ops 4..5`), `CHORD EXT` (`ops 6..7`), `CAPTURE` (`ops 8..9`), and universal `INIT` / browser audit (`ops 10..11`).

---

## 10. Stallion Integration, Preset Browser Overhaul & Universal `INIT` (`v0.9–v0.11`)

### Preset Browser Overhaul & Universal `INIT` (`49/49` Engines in `v0.14`)
Press **`SAVE`** twice (`SAVE → USER → PRESETS`) to browse **1,214 curated factory sounds** across all **49 selectable engines** (`943` across the original 47 + `255` `#48 P600` slots in `v0.13` + `16` `#49 DWAVE` presets in `v0.14`) + **universal `INIT` on all 49/49 engines**:
- **Grouped by Synthesis Family (`ENGINE_ORDER`):** Analog/VA Classics → FM/PD/Organ → Wavetable/Hybrid/Vector/Additive/Lo-Fi → Mutable Instruments & Physical → Samples/Granular/Vocal/Drone/Noise → Drums (`DRUM`, `DRUM-X`, `HEX`).
- **Clean ≤4-Char Tags:** Every engine uses a crisp ≤4-character tag (`DWAV`, `P600`, `P5R4`, `RODO`, `MARE`, `FMX`, `HYBR`, `STRG`, `VECT`, `PRSM`, `DRMX`, `ENSM`, etc.) that never overlaps preset names.
- **Universal `INIT` on Every Engine (49/49):** Every engine starts with a clean **`INIT`** patch (first slot in both `SAVE → PRESETS` and the `EDIT` hold layer), resetting motor parameters, ADSR, FX, DJ `FILT`, `LATCH`, and modulations to a clean starting point for sound design.
- **`LIST = INIT` Filter (`Knob 4`):** Cycle `ALL → FAV → INIT → BASS → LEAD → PAD → PLUCK → KEYS → DRUM → FX → OTHER` — pick **`INIT`** to jump straight to any engine's `INIT` patch, or **`DRUM`** to browse all `DRUM`, `DRUM-X`, `HEX`, and `SLICE` kits together.
- **+369 Level-Matched Stallion 1.1 Presets:** Expanded factory banks for `VPS` (32), `STRINGS` (35), `WSEQ` (29), `TERRAIN` (35), `VECTOR` (41), `WAVE` (35), `ACID` (30), `VOICE` (32), `GRAIN` (34), `PHYS` (40), plus 32 presets each on the 4 new Stallion engines.

### 4 New Stallion Synthesis Engines (`#44–#47`)
- **`#44 RODEO`** *(Oberheim OB-Xa / OB-8 via OberVave, 32v, 32 presets, tag `RODO`)* — 2 polyBLEP VCOs with Hard Sync (`SYSAW`/`SYPLS`/`SYBTH`) and bipolar `DTUNE`/`XMOD`, plus a 6-mode Simper SVF (`LP12`, `HP12`, `BP12`, `NOTCH`, `LP24` 4-pole ladder feedback, `MORPH`) with genuine self-oscillation at `RES 124..127`.
- **`#45 MARE`** *(Moog Matriarch inspired, 16v / paraphonic, 32 presets, tag `MARE`)* — up to 4 continuous-morphing VCOs (`TRI → SAW → SQR → PLS`), Hard Sync / linear FM (`SY/FM`), dual 4-pole Zavalishin TPT transistor ladders in `STER`/`PARA`/`SERI`/`SPLT` (+Noise) with true stereo `SPACE` separation & L/R energy balancing, AC-coupled all-pass warmth, mixer drive (`FX → DIST`), and 4-VCO paraphonic chord sharing in `VOICE = LEG`.
- **`#46 FMX`** *(6-Operator Multi-Wave FM, 16v, 26 factory patches, 32 presets, tag `FMX`)* — 10 waveforms per operator (`SINE`, `TRI`, `SAW`, `SQR`, `HALF`, `ABS`, `QUART`, `PULSE`, `SIN8`, `NOISE`), `PM`/`FM`/`RING` + `FIX` modes, 40 algorithms, and live brightness control via `MOD`, `SHAPE`, and MIDI CC74.
- **`#47 HYBRID`** *(3-Osc + Dual-Filter Hybrid Synth, 16v, 27 factory patches, 32 presets, tag `HYBR`)* — 3 oscillators × 10 modes (`SAW`, `PULSE`, `TRI`, `SINE` feedback, `MORPH`, `SUPER` 7-saw, `FM`, `SYNC`, `FOLD`, `NOISE`), Ring Mod + Drive, 2 filters (`LP12..LADDER`) in `SER`/`PAR`/`SPLIT`, `ENV2`/`ENV3`, `LFO2`/`LFO3`, 16-slot internal modulation matrix, and 4 performance macros (`M1..M4`).

### Stallion FX, Modulation & Sequencer Polish (`v0.11`)
- **5 New Track Insert FX (`FX → INSERT`, 34 total):** **`PITCH`** (TripDeck 1v pitch shifter), **`PIT2`** (TripDeck 2v harmonizer), **`PHAS6`** (CS-1 6-stage analog phaser), **`DELAY`** (short 2–92 ms slapback/doubler/comb track delay), and **`LOCMP`** (Airwindows Pop3 lo-fi compressor).
- **LFO `CHAO` Wave:** 6th chaotic non-repeating logistic-map waveform on both **LFO 1** (`LFO → WAVE`) and **LFO 2** (`LFO → LFO 2A → WAVE`).
- **Free `ms` Global Delay Times (`FX → DLY → TIME`):** `35ms`, `50ms`, `75ms`, `100ms`, `150ms`, `200ms`, `300ms`, `400ms`, `500ms`, `600ms`, `700ms`, `780ms` alongside tempo-synced note divisions.
- **`ARP INCL` (`ARP → MODE`):** Inclusive up-down arpeggio repeating extreme notes (`C E G G E C ...`).
- **`ALLOC POLY2` (`VOICE 2 → ALLOC`):** Cuts previously released voice tails on each new note for crisp arpeggios and chord changes.
- **Ratchet `x1..x8` (`STEP → DETAIL` / `SEQ → AUTOMATION`):** Extended step ratcheting up to 8 subdivisions per step while remaining 100% backwards-compatible with legacy projects.

---

## 11. Intact Felucca 1.8.4 Core & Resources

Everything from upstream Felucca 1.8.4 remains intact and works the same way:
- **Polymetric sequencer** per track (stock 64-step limit lifted to **512 steps** and **1,024 motion events** in `v0.13`, with independent `LEN`, `DIV`, `SWING`, `GATE`, `RATCH` `x1..x8`, `CHANCE`, step `CONDITION` `a:b` / `FILL`, `NUDGE`, `SLIDE`, `TIE`, live recording, step preview, and motion automation).
- **Song Chain (`GLO → SONG`)** for arranging multi-section songs (expanded from 16 rows × 16 repeats to **127 rows × 99 repeats** across **8 flash slots** in `v0.13`).
- **Arpeggiator (`ARP` / `ARP 2`)**, **Scale & Chord Keys (`SCL` / `CHORD`)**, **4-slot Modulation Matrix (`LFO → MOD`)**, **Slicer (`FX → SLICER`)**, and **Aftertouch (`VOICE 3`)**.
- **Web Editor SysEx compatibility** (`ED_TRACK`, `ED_PRESET`, `ED_SET`, `ED_TRACK_PARAM`, `ED_MENU_SET`, plus `ED_CRV` ops `12..24` in `v0.13`).

For full documentation of the base Felucca 1.8.4 controls, sequencer shortcuts, and button combos, see the [upstream Felucca Manual](https://github.com/hugelton/Felucca/wiki/Home) and [docs/controls.jpg](controls.jpg).

---

## 12. Fantasy CFW Expanded Limits, `/data/` Storage & Guru-600 Suite (`v0.13`)

Version **`v0.13`** turns Felucca Unleashed into a true **Fantasy Custom Firmware** tailored for **Remote FM-1 (`v0.3.0+`, `32 MiB` RAM, `virtual: true`, `fs1`)** on Android and incorporates the full DSP, workflow, and visual suite from **[Guru-600](https://github.com/MarcGoudy/guru-600) (`v1.4.2`, Marc Massé, GPL-3.0-only)** — excluding screen-reader accessibility.

### 12.1 Fantasy CFW Expanded Limits & `SAVE > FILES` (`/data/`)
- **512-Step Patterns (`NSTEP = 512`):** Each track pattern supports up to **512 steps** (up from 64 in stock FM-1 firmware) across `SEQ > STEP`, `SEQ > DETAIL`, `BAR` navigation, and `SEQ > GEN`.
- **1,024 Motion Automation Events (`MOTION_MAX = 1024`):** Record dense parameter sweeps over full 512-step phrases without running out of automation slots.
- **127-Row × 99-Repeat Song Chains (`CHAIN_ROWS = 127`, `CHAIN_REP_MAX = 99`):** Build full multi-minute arrangements directly inside `GLO > SONG`.
- **8 Flash Project Slots (`PROJ_SLOTS = 8`, `FUN11`):** Save up to **8 complete projects** internally (`SAVE > PROJECT`), with transparent automatic migration of legacy Felucca 1.8.4 and `v0.7–v0.12` projects.
- **Persistent `/data/` Browser (`SAVE > FILES`):** Load and save files across all persistent folders directly inside FrankenLucca Studio's `fs1` sandboxed storage under `/data/frankenlucca_unleashed/` (preserving migration compatibility from previous `/data/felucca_unleashed/` setups):
  - **Projects (`PROJ`):** `/data/frankenlucca_unleashed/projects/*.f11`
  - **Patterns (`PAT`):** `/data/frankenlucca_unleashed/patterns/*.fpt`
  - **Songs (`SONG`):** `/data/frankenlucca_unleashed/songs/*.fsg`
  - **Prophet-600 SysEx (`P600`):** `/data/frankenlucca_unleashed/p600/*.syx`
  - **Wavetables (`WTAB`):** `/data/frankenlucca_unleashed/wavetables/*.wt` (`"vawt"` Surge XT int16/f32) & `.wav`
  - **Samples (`SAMP`):** `/data/frankenlucca_unleashed/samples/*.wav` (`8/16/24/32` PCM / `f32`)
  - **Track Presets & Surge Banks (`PRST`):** `/data/frankenlucca_unleashed/presets/*.u1p` (`ULP1` 80-byte single presets & `ULB1` multi-preset banks up to 200 presets/file)

### 12.2 `#48 P600` Prophet-600 Engine & Sequential / GliGli `.syx` Import/Export
- **Architecture:** Dual CEM3340-style oscillators (`A WAV`/`A FRQ` + `B WAV`/`B FRQ` — Saw, Triangle, variable Pulse + PW), Mixer (`MIX`), 4-pole resonant Curtis CEM3372 low-pass filter (`CUT`, `RES`, `FENV`), Filter & Amp ADSR envelopes, Poly-Mod routing, LFO, Glide, Arpeggiator, and **8-voice per-track polyphony** (`8`-voice `UNISON`) sharing the 32-voice pool (`MIDI_CC_ENG = 0x56` / `86`).
- **Dedicated Panel Workflow:** Tap `EDIT` to step through `P600`'s **8 dedicated pages** (`OSC`, `FILTER`, Poly-Mod, Envelopes, LFO/Arp/Glide).
- **255 Factory Slots & `.syx` Compatibility:** Includes **`255` built-in `P600` program slots** (`100` Sequential Circuits patches + `155` factory/user slots) plus real-time **Sequential / GliGli / Guru-600 `.syx` import & export** (via MIDI SysEx or **`SAVE > FILES`** under `/data/p600/*.syx`).

### 12.3 Dual Serial Track Inserts (`INSERT → INSERT 2`) & `EFFECTS ON/OFF`
- **Serial Insert Chaining:** Tap `FX` through **`INSERT` → `INSERT 2` → `INSRT 2M`** (`FX → SLICER → INSERT → INSERT 2 (mix) → DLY → DLY 2 → REVERB → CHORUS → MASTER → MI FX → AFTER → INSERT 2 (serial 2nd insert) → INSRT 2M (mix + DJ FILT) → DLY 3 → MASTER 2`). Every track can stack any two of the **35 insert FX** in series per track (e.g., `TAPE` → `EQ3`, `PHAS6` → `PIT2`, `WARPS` → `LOCMP`, or `VINYL`), with `INSRT 2M` controlling the wet/dry balance and post-insert bipolar DJ `FILT`.
- **Global FX Bypass (`MENU > AUDIO > EFFECTS`):** Toggle **`ON` / `OFF`** to bypass all track inserts and global effects instantly for A/B dry monitoring or CPU savings.

### 12.4 Universal `SAVE > MORPH` & `MUTATE` (With `SAVE`-Hold Undo)
- **Preset Morphing (`SAVE > MORPH`):** Smoothly interpolate parameters between two presets on **any of the 49 synthesis engines**, creating evolving hybrids and intermediate timbres.
- **Controlled Randomization (`MUTATE`):** Generate instant musical variations (`MUTATE`) on any track's active patch without losing your starting sound — **press and hold `SAVE`** to undo back to the pre-morph/pre-mutate patch.

### 12.5 Chord Memory (`SCL > CHORD > MEM`: `LEARN → KEEP`)
- On **`SCL > CHORD`**, set `CHORD` to **`MEM`**: switch to **`LEARN`** to capture any polyphonic chord (up to 3 notes stored per track), then switch to **`KEEP`** to trigger your captured voicing anywhere on the keyboard or step sequencer.

### 12.6 `MIDI KNOBS` (`CC16..19` / `CC80..83`), GliGli CCs & `ENV` Shortcuts
- **`MENU > MIDI > MIDI KNOBS`:** Map external hardware controllers sending **`CC16..19`** or **`CC80..83`** directly to track/engine parameters with live **`cc_hit`** LED/UI feedback when CCs arrive.
- **GliGli Prophet-600 CCs:** `#48 P600` natively responds to GliGli Prophet-600 SysEx/CC mappings over MIDI in addition to `CC74` (`CUT`) / `CC71` (`RES`).
- **`ENV` Parameter Shortcuts:**
  - **`ENV + PRESETS`:** `×10` step jump for rapid preset/parameter scrolling.
  - **`ENV + KNOB`:** Instant snap back to default/original value.

### 12.7 11-Mode Q16 3D Audio Visualizer (`MENU > DISPLAY > 3D`)
- Open **`MENU > DISPLAY > 3D`** to choose between **`OFF`**, **`AUTO`** (**default**, rotates styles), or any of the **11 fixed-point Q16 3D audio-reactive visualizers** (`DISC` .. `HELIX`) driven in real time by the stereo audio output (`L`/`R` scope buffers).

### 12.8 Editor / Automation SysEx (`ED_CRV` Ops `12..24`)
- Programmatic Web Editor / harness access (`F0 7D 46 4C 63 <op> ... F7`) covers `P600` SysEx dump & preset selection, dual serial insert routing (`INSERT 2`), `EFFECTS ON/OFF`, `MORPH` / `MUTATE`, `CHORD MEM`, `MIDI KNOBS` & `cc_hit`, GliGli CCs, `3D` visualizer style selection, expanded sequencer lengths (`512` steps / `127` song rows / `8` slots), and `SAVE > FILES`.

---

## 13. DUELL 1.5.1 Suite: `DWAVE`, Universal Voice Chain, Mastering FX & Performance (`v0.14`)

Version **`v0.14`** integrates the non-redundant synthesis, per-voice chain, finishing/mastering FX, and morph/macro performance innovations from **[DUELL](https://github.com/oscillr/DUELL) (`v1.5.1`, OSCILL/R, GPL-3.0-only)** seamlessly on top of all 48 existing engines and the 32-voice pool (all new parameters initialize at neutral bypass `0` for bit-identical `v0.13` and stock Felucca compatibility):

### 13.1 Engine `#49 DWAVE` — Band-Limited Additive Wavetable Synth (32v, 16 Presets, Tag `DWAV`)
- **26 Built-In Wavetables × 19 Frames × 64 Harmonics:** Band-limited across 5 pitch levels (`SAWSQ`, `PWM`, `HARM`, `ODD`, `ORGAN`, `VOWEL`, `BRASS`, `BOWED`, `RESO`, `COMB`, `DIGI`, `GLASS`, `CHIME`, `ROUGH`, `BAND`, `DUAL`, `THIN`, `PIPE`, `REESE`, `HOOVR`, `GROWL`, `WOBBL`, `YELL`, `METAL`, `STAIR`, `AIR`).
- **3 Persistent User Slots (`USR1..USR3`):** Load custom `.wt` harmonic binaries or mono/stereo PCM `.wav` wavetables (converted automatically via 64-harmonic DFT) from **`/data/wavetables/`** (`SAVE > FILES` → `TYPE = WTAB`).
- **Oscillator & Filter Shaping (`EDIT 1` / `EDIT 2`):** `TBL`, `POS`, `BEND` (phase warp), `SYNC` (PolyBLEP hard sync), `STEPS` (staircase frame quantize w/ hysteresis), `DTN` (detune), plus built-in 2-pole Simper SVF (`CUT`, `RES`), **`INIT` (`49/49`)**, and **16 factory presets** (`MIDI_CC_ENG = 0x78`).

### 13.2 Universal Per-Voice Chain Across All 49 Engines (`EDIT` Cycle)
- **`EDIT > SUB OSC` (`LVL`, `WAVE`, `OCT`, `HARM`):** Per-voice sub-oscillator (`SINE`, `TRI`, `SQR`, `PLS`) tracking pitch at `-2 OCT`, `-1 OCT`, or `0 OCT` with variable harmonic enrichment (`HARM`) — always mono-centered for solid low end even under `SPREAD`/`UNISON`.
- **`EDIT > TWIN FLT` & `TWIN 2/2` (`TYPE`, `CUT`, `RES`, `DRV`, `ROUTE`, `BLEND`, `LINK`, `ENV`):** Second per-voice filter with **6 topologies** (`LP`, `BP`, `HP`, `NOTCH`, 4-pole `LADDER` w/ nonlinear tanh feedback, and pitch-tracked `COMB`), pre/post `DRIVE`, `SERIES` or `PARALLEL` routing, `BLEND`, primary-filter `LINK`, `ENV` sweep, Matrix `CUT2`/`RES2` modulation, and Key Tracking (`F2 KTR`).
- **`ENV > CYCLE` & `CYCLE 2` (`MODE`, `RISE`, `FALL`, `CURVE`, `SYNC`):** Per-voice loopable or one-shot Modulation Function Generator with quadratic curvature (`-64..+63`) and tempo sync — exposed in `LFO > MOD` as **`CYC` (`MS_CYC`)**.
- **`EDIT > VOICE 4` (`DRIFT`, `TRIM`, `F2 KTR`, `DETUN`):** Organic per-voice **`ANALOG DRIFT`** (pitch, filter cutoff, and envelope timing scatter) and centered **`PATCH TRIM`** (`-12 dB .. +12 dB` per-track makeup gain without touching mixer `LEVEL`).

### 13.3 Finishing & Mix FX Suite (`FX` Cycle)
- **`#35 VINYL` (`FX > INSERT` / `INSERT 2`):** Wow & flutter pitch wobble, tone-shaped dust hiss, and stochastic surface crackles.
- **`BBD CHORUS` (`FX > CHORUS` K3 `MODE: STD/BBD`, K4 `HISS`):** Classic 80s analog bucket-brigade stereo chorus (~9 kHz pre/post dark LPF + optional analog BBD noise floor).
- **`REVERB LOW CUT` (`FX > REVERB` K4 `LOCUT`):** High-pass filter on the shared reverb return to eliminate sub-bass mud.
- **`ANALOG WARMTH` & `BASS MONO` (`FX > MASTER` K3 `WARM`, K4 `BMONO`):** Master bus ~96 Hz low warmth lift + subtle asymmetric saturation + HF air roll-off, paired with sub-110 Hz stereo side summing (`0..100%`) for club/phone phase tightness.
- **Delay `EV` Modes (`FX > DLY 3` K1 `EV`):** `OFF`, `RAND` (random delay tap drift), and `OCT+` (octave shimmer delay regeneration).
- **Extended Ducking (`FX > MASTER 2` `DK SRC`, `DK CH`, `DK NOT`):** Choose `INT` (drums), `MIDI` (trigger on any MIDI Channel / Note filter), `ALL`, or beat-synced **`PUMP`** without requiring a drum track.
- **`STOP ALL` Smooth FX Flush:** Double-tap **`PLAY`** (`<= 300 ms`) to halt transport and apply a click-free 25 ms fade-down & clear of all lingering delay/reverb/chorus tails (also via `ED_CRV op 28`).

### 13.4 5 Universal Macros, Smart `MORPH` (`ROLL CHAINED`) & `PARTS` `XFADE` / `DUEL`
- **5 Universal Transient Macros (`SAVE > MACROS` / `MACROS 2`, plus `CC56..CC60`):** Non-destructive `-100%..+100%` per-track macros (**`TIMBR`**, **`ENV`**, **`FILTR`**, **`CHAR`**, **`MOTN`**) adapting automatically to all 49 engines without modifying saved patches (automatically reset on load/`INIT`).
- **Smart `MORPH` & `ROLL CHAINED` (`SAVE > MACROS 2` K4 `MPH: SMART/WILD`):** `SMART` rules enforce safe attack ceilings, sustain floors, minimum LP cutoffs, send caps, and staggered discrete switching (`MK_FADE`) — plus **`ROLL CHAINED`** when rolling from an active morph blend and Matrix **`MRPH` (`MD_MRPH`)** modulation of the live morph fader.
- **`PARTS` `XFADE` & `DUEL` (`SAVE > MACROS 2` K2 `XFADE`, K3 `DUEL`):** Smooth velocity crossfading (`0..100%`) across active `LAYER` tracks, plus **`DUEL`** hard L/R dual-mono track isolation across enabled parts.
- **`ED_CRV` Ops `25..29`:** Full programmatic access for DUELL voice chain (`op 25`), finishing FX/performance (`op 26`), 5 macros (`op 27`), `STOP ALL` FX flush (`op 28`), and `DWAVE` custom harmonic wavetables (`op 29`).

---

## 14. FuMi-1 Suite: Japanese FM6 Voices, Microtuning, Articulations & `Oroshi` (`v0.15`)

Version **`v0.15`** integrates the expressive acoustic/shigin innovations from **[FuMi-1](https://github.com/cartesive/fumi-1) (`v1.1.1`, `cartesive`, GPL-3.0-only)** across `ENG_FM6`, all 49 synthesis engines' tuning path, and the arpeggiator (all parameters initialize at `0`/neutral defaults for bit-identical `v0.14` compatibility):

### 14.1 Pack 6 `FUMI` — 21 Curated Japanese / Shigin `FM6` Voices (Slots `121..141`, Presets `88..108`)
- **Kotos & Harp (6):** `JP KOTO`, `JP KOTO 2`, `KOTO PLUCK` (velocity `kvs` brightness sculpted), `KOTO RING`, `KOTO WARM`, `KUGO HARP`.
- **Bells & Chimes (4):** `JP CHIMES`, `RIN BELL`, `ST BELL`, `ICE BELLS`.
- **Traditional Winds (4):** `SHAKUHACHI`, `BAMB FLUTE`, `DRAGON FLT`, `SHO REED`.
- **Sustained Strings & Pads (4):** `KOKYU BOW`, `JP CLARINT`, `JP STRINGS`, `FAIRYTALE`.
- **Percussion (3):** `JP TAIKO`, `HYOSHIGI` (fixed-frequency dual hardwood clack), `MOKUGYO` (hollow pitched temple woodblock).

### 14.2 Japanese Scales & Microtonal Temperaments Across All 49 Engines
- **3 New Japanese Pentatonic Scales (`SCL` → `SCL`):** Appended to `N_SCALE` (`16 = IN 陰`, `17 = YO 陽`, `18 = MINYO 民謡`), automatically supported by quantizers, chord modes, and scale-degree bend.
- **`SCL > TUNING` (`TEMPER`, `DEPTH`, `A4 REF`, `FINE`) & `MENU > AUDIO > TEMPER`:** Choose **`EQUAL`**, **`SUIKO`** (*純正律* measured from the Suiko ST-50: `fa -20.8 ct`, `do -16.0 ct`, `sib -25.0 ct`), **`KOTO`** (Pythagorean pure fifths/fourths), or **`USER`**, scale the temperament intensity with **`DEPTH` (`0..150 %`)**, set **`A4 REF` (`430..445 Hz`)**, and trim **`FINE`** (`-50..+50 ct`).
- **`SCL > MICRO` (`DEG`, `CENT`, `COPY`, `ACTV`):** Inspect live per-degree cent offsets or edit all 12 chromatic degrees relative to `ROOT` (`-50..+50 ct`) with one-knob template copy from `SUIKO` or `KOTO`.

### 14.3 Expressive String / Wind Articulations & Sprung Hermite S-Curve Bend (`EDIT` Cycle)
- **`EDIT > FUMI ART` (`YOIN`, `HIKIRO`, `ATOOSH`, `OSHIDE`):**
  - **`YOIN` (余韻):** Uniform exponential ring-out decay after key release (`OFF`, `20 ms .. 8 s`), active across `FM6` (`ownenv`) and ADSR engines alike.
  - **`HIKIRO` (引き色):** Instant `-40 ct` pluck attack dip recovering cleanly over `150 ms`.
  - **`ATOOSH` (後押し):** Delayed `+100 ct` expressive string push rising `200 ms` after note-on.
  - **`OSHIDE` (押し手):** Smoothed `+200 ct` continuous finger squeeze (`~80 ms` S-feel settle).
- **`EDIT > FUMI BND` (`TGT`, `TIME`, `UP`, `DN`):** Sprung **cubic Hermite S-curve** pitch bend (`SEMI +100 ct`, `WHOLE +200 ct`, or next **`SCALE`** degree; down `-40 ct`) with adjustable duration (`20..274 ms`, default `90 ms`) and hold / tap-flick spring-back.

### 14.4 Arpeggiator `TRILL` (*KA-ta*) & `OROSHI` (`颪` Accelerando)
- **Two New `ARP > MODE` Choices:** **`17 = TRILL`** (humanized *KA-ta* pair-trill rhythm and velocity accent) and **`18 = OROSHI`** (traditional exponential accelerando roll).
- **`ARP > ARP 3` (`OROSHI`, `PAIR`, `TA LVL`, `JITTER`):** Configure `OROSHI` ramp length (`AUTO` / `NONE` / `SHORT 1.5s` / `MED 3.0s` / `LONG 5.0s`), **`PAIR`** asymmetry (`30..50 %` w/ `45 ms` anti-flam floor), **`TA LVL`** (`30..100` weak-beat velocity contrast for FM6 `kvs` brightness), and micro-**`JITTER`** (`0..20 %`).
- **`ED_CRV` Ops `30..32`:** Full programmatic SysEx access for FuMi-1 global tuning (`op 30`), per-track articulation & trill settings (`op 31`), and Hermite S-curve sprung bend triggers (`op 32`).

---

## 15. Skiff Suite (v0.16)

Ported from [Skiff `v2.7.2`](https://github.com/illuminus5/skiff), **v0.16** upgrades the 512-step Felucca Unleashed sequencer into a note-granular composition environment with 4-track chromatic UI identity and 4 new visual themes.

### 15.1 Deep Sequencer (`NOTES`, `FEEL`, `REC FEEL`)
- **Per-note Overlapping Ties:** Each of the 4 chord slots (`C1..C4`) per step stores an independent 1-bit tie flag inside `sk_step` (`16-bit` per step across all `512` steps), holding individual notes smoothly across subsequent chords or `REST` steps without truncating ringing voices.
- **`NOTES` Span Editor:** Inspect any step `0..511`, resize note duration (`LEN`) in `.pool` work buffers (`sk_ed_work`/`sk_ed_ext`), and toggle per-voice ties.
- **`FEEL` Micro-Timing & Ornamentation:**
  - **Flam (`FLAM`):** Fires a `9/16`-velocity grace hit `2 ms` (`88` samples) ahead of the main attack, drawn visually as an offset dot in `ROLL`.
  - **1/64 Nudge (`NUDGE -32..+31`):** Sub-step timing shift with full `16-bit` step-index tracking across `0..511`.
  - **`REC FEEL`:** Mapped to `KNOB 4` on `LAYER_REC` (and on `STRUM`) to capture unquantized live `nudge64` offsets and legato ties directly during recording.
- **Track Playback Direction (`DIR`):** Select `FWD`, `REV`, `PING`, or `RAND` per track across all `512` steps.
- **`FREE TAKE` Phase-Vector Beat Tracker & Commit:** Records up to `128` raw note events (`40..240 BPM` phase-coherence estimator `sk_take_analyze`) and commits them into the grid (`sk_take_commit`) while optionally preserving ties and `nudge64` micro-timing.

### 15.2 Harmony, Drums, Env 2, Perform & Song Sound
- **`CHORD STRUM` (`0..100 ms`, `DOWN` / `UP` / `ALT`):** Staggers multi-note attacks automatically on key press with key-off safety cancellation for pending queue slots.
- **`CHORD FOLLOW` (`KEY` / `SCALE` / `FIT`):** Harmonizes follower tracks continuously against a master track.
- **`LANE MIX` & `KIT USR` (`DK_USR` #56):** Dedicated per-lane `PAN` (`-63..+63`), `TUNE` (`-24..+24`), `DECAY` (`-64..+63`), selectable `KIT USR` instrument assignments, and clickless retrigger decay smoothing on `DRUM`, `DRUM-X`, and `HEX`.
- **`ENV 2` (`MS_ENV2`):** Secondary per-voice ADSR (`MOD` source `18`, `"ENV2"`), ticked lazily only when routed in the track's modulation matrix.
- **`PERFORM` `PF_GATE`, `PF_DUB` & `THROW`:** Adds tempo-synced stereo trance gate (`PF_GATE`), dub echo throw (`PF_DUB`), and elastic `THROW` (`THR_SNAP..4BEAT`) offsets on `CUTOFF`/`TIMBRE`.
- **`SONG SND`:** Stores per-row `(engine, preset)` overrides in `SONG` chains, applied automatically by `chain_apply()`.

### 15.3 Multicolor UI, `FM6` Operator Heatmap & Palettes
- **Track Identity (`T_TRK(0..3)`):** Track badges, `HOME`, `MIXER`, `PARTS`, `ROLL` bars, and `BAR row/total` counters distinguish tracks T1–T4 chromatically while keeping `MONO` strictly grayscale.
- **4 New Palettes (`14` total):** `SKIFF`, `CRYPT` (phosphor wireframes), `NEON` (gradient ramps & dashed meters), and `QUARK` (corner brackets & dot ticks).
- **`FM6` Heatmap & `ALL OPS`:** `graph_fm6` shades active modulators and feedback paths by live level, paired with a dedicated 4-knob `ALL OPS` view.

### 15.4 Persistence (`"SKIF"`) & `ED_CRV` Ops `33..39`
- **Project v11 `"SKIF"` Tail Block:** Losslessly packs `sk_step[4][512]` (sparse or dense `12-bit`), `sk[4]`, `sk_usr_kit[8]`, `sk_rec_feel`, and `sk_song_snd` inside `FUN11`.
- **`ED_CRV` Ops (`F0 7D 46 4C 63 ... F7`):**
  - `33`: Read/write step `ties`, `flam`, `nudge64`, `dir`, `rec_feel` (`0..511`).
  - `34`: Read/write track `dir`, `strum`, `fol_*`, `eg2_a/d/s/r`, `thr_ret`.
  - `35`: Read/write drum `LANE MIX` (`pan`, `tune`, `decay`) and `KIT USR` role.
  - `36`: Control `FREE TAKE` (`0` inspect, `1` push event, `2` analyze BPM, `3` commit, `4` clear).
  - `37`: Control `THROW` offsets (`add`/`release`) and `PF_GATE` / `PF_DUB`.
  - `38`: Read/write `SONG SND` row/track engine & preset overrides.
  - `39`: Query palette count & `T_TRK` flags (`act=0`), switch palette (`act=1`), or trigger `NOTES` span resize (`act=2`).

---

## 16. Tessera Generative Suite (v0.17)

Ported from [Tessera `v3.7.x`](https://github.com/Rastapopolix/tessera) by Theo Dainis, **v0.17** turns Felucca Unleashed into a complete generative ambient, polyrhythmic, microtonal, and long-form algorithmic composition instrument on top of its 49 engines, 32 voices, 512-step patterns, and 1,235 presets.

### 16.1 Microtonality (`MICRO 61`), Chords, `ZEN-1` FM6 & FX
- **`61` Microtonal Scale Tables (`TS_MICRO_SCALE[61]`) + `USER` 12-Tone:** Adds EDO divisions (`5..53 EDO`), Just Intonation (`JI-MAJ`, `JI-MIN`, `JI-12`, `PARTCH` 43-tone, `HARRIS`, `PYTH`), historical meantones & well-temperaments (`WERCK3`, `KIRN3`, `VALLOT`, `YOUNG2`), Indonesian `SLENDR`/`PELOG`, `SHRUTI` 22, `Bohlen-Pierce`, Maqam, plus editable `USER` ±100¢ offsets (`SCL > MICRO 61`).
- **`4` New 12-TET Scales & `3` New Chord Modes:** Appends `HIRA`, `IWATO`, `KUMOI`, `RYUKYU` (`N_SCALE = 23`) and `2NDS`, `4THS`, `5THS` open voicings.
- **`9 ZEN-1` FM6 Voices (`ZN1..ZN9`) + 32-Slot DX7 User Bank:** Adds 9 original ambient FM6 voices (`SOFT PAD`..`FURIN`) plus a 32×128-byte DX7 VMEM user bank in `.pool`.
- **Two Mastering/Insert FX:** `#36 TWID` (L-only 4× all-pass cascade stereo widener) and `#37 TDRV` (tanh saturator + triangle wavefolder with auto makeup).

### 16.2 Thirteen Live Algorithmic Generators (`SEQ > LIVE GEN / GEN MOD`)
- Zero-destructive live synthesis-rate generators selectable per track: `TURING` (16-bit LFSR), `EUCLID` (Bjorklund E(k,n)+rot), `MARKOV` (weight matrix + `SOURCE KEYS` learner), `MORPH` (dual rhythm morpher), `ATLAS` (Mutable Grids 5×5 + Toms), `BOUNCE` (4 bouncing balls + `FALL` 8 leaves), `AWAKE` (dual intersecting Euclidean loops), `POLY` (4 polyrhythmic dividers), `QUAD` (4×4 grid walker), `CONSTL` (scrolling starfield + crosshair), `SERIES` (Per Nørgård Infinity Series), `CHORD` (12 progressions + `BREATH`), and `ANSWER` (`REPLY` mirror + Eno primes + `BEND` 16-tap delay).
- **Freeze to `512` Steps (`GEN MOD > FREEZE`):** Prints any generator loop cleanly into `t->step[0..511]` with snapshot Undo.
- **`STEP EVOLVE`, `STEP ACC`, `TWEAK`, `LOGIC`, `SEQ DIR` (`EVOLVE / TWEAK / LOGIC`):** Adds per-step pitch accumulation (`WRAP/PING/CLAMP`), non-destructive `DRIFT/ORNAMENT/SERIAL` mutations, `SHIFT/DROP/HUMAN/FOLLOW` (`SAME/CHORD/CONTRA/BASS/CANON2/HARM`), inter-track `AND/OR/XOR/NOT` logic gates, `GRAVITY` tonic attraction, and `PEND/FOLD/DRUNK` playback directions.

### 16.3 Modular `CORDS`, `TIDE` / `SWARM` & `MOD SCOPE` (`LFO > CORDS / TIDE SWM`)
- **16 Live / 32 Saved Modular Cords:** `30` sources (`LFO`, `ENV`, `VEL`, `KEY`, `RAND`, `S&H`, `SLEW`, `GATE`, `NOTE`, `CV`, `DRIFT`, `TIDE 1..3` J. C. Sprott jerk circuits, `SWARM 1..8` async LFOs, `EOC`, `ENERGY`, `BUS A/B`, `MAC 1..4`) routed in `BI`/`UNI`/`GATE`/`HOLD` mode to `PITCH`, `CUTOFF`, `SHAPE`, `AMP`, `PAN`, `LEVEL`, sends, generator params, `M1..M16 AMT` VCA depth, `CLOCK`, `PLAY`, `SHIFT`, `TEMPO`, and `FILL`.
- **`112`-Col `MOD SCOPE`:** Visualizes source trajectory, modulated output, and comparator threshold in real time.

### 16.4 Long-Form Composition (`GLO > PIECE / ENTRIES / GENERATE / LANDSCPE`)
- **`FORM` & `CHAIN` (`OFF`, `AB..AABC`, `WANDER`):** Project-wide phrase evolution (`4/8/16` bars) synced to track sections.
- **`ENTRIES` & `ENERGY`:** Automatic role classification (`BASS/RHY/HARM/MEL/ANCH`) with cut/fade layering + 3–6 min parabolic tide & sparse rest breathing.
- **`PIECE` Planner:** 1–240 min timeline across `10` macro shapes (`ARCH..USER`) with 15% Return-to-A and 5% tonic resolution.
- **One-Button `GENERATE` (`15` Styles):** Instant repeatable full-piece synthesis across 15 styles (`AUTUMN..WILD`) with lossless Before/After RAM `SWAP` and `"TESS"` tail chunk persistence in `FUN11`.

### 16.5 `ED_CRV` Ops `40..49`
- `40..49`: Programmatic access for generators (`40`), freeze-to-steps (`41`), evolve/acc/tweak/logic (`42`), cords (`43`), TIDE/SWARM/BUS (`44`), long-form CHAIN/ENTRIES/ENERGY (`45`), PIECE (`46`), 15-style GENERATE/SWAP (`47`), 61 microtonal scales (`48`), and DX7 32-voice user VMEM bank (`49`).

---

## 17. Lote 01: 24-Slot Super-Matrix, Per-Voice MPE & `OPQuencer` (`v0.18`)

Inspired by [Arturia MiniFreak's](https://www.arturia.com/) modulation architecture alongside community FM-1 custom firmwares [mvave-fm1-mpe](https://github.com/monch1962/mvave-fm1-mpe) and [OPQuencer](https://github.com/andrixb/OPQuencer), **v0.18 (Lote 01)** expands Felucca Unleashed's expressive modulation, polyphonic MPE/Poly-AT input, and generative pitch randomness without altering stock presets or `voice_t` ABI.

### 17.1 Unified 24-Slot Per-Track Super-Matrix (`LFO > MOD 24` & `MOD ADV`)
- **`24` Independent Slots per Track (`M1..M24`):** Stored in `.pool`-backed `ul_smat[NTRK][24]` alongside Felucca's stock 4-slot matrix and Tessera Cords.
- **`30` Modulation Sources:** `OFF`, `LFO1`, `ENV1`, `VEL`, `KEY`, `RAND`, `MODW`, `AFTT`, `BEND`, `LFO2`, `CYC`, `ENV2`, `TID1..3`, `SWM1..8`, `MAC1..5`, per-voice **`POLY AT`**, per-voice **`CC74 SLIDE`**, and **`EXPR`**.
- **Shaping Curves & Polarities (`MOD ADV`):** Every slot independently applies **`LIN`**, **`EXP`**, **`LOG`**, **`SCRV`** (smooth S-curve), or **`STEP`** (5-level staircase) shaping, plus **`BI`**, **`UNI`**, **`ABS`** (full-wave rectify), or **`GATE`** (>50% digital switch) polarity.
- **Full Destination Reach + Self-Modulation (`M1..M24 AMT`):** Modulates voice pitch/cutoff/shape/amp, sends, ADSR (`ATK/DEC/SUS/REL`), LFO1/LFO2 rate/depth/vib, engine params **`E1..E8`**, **`INSERT 1` & `INSERT 2`** (`A/B/C/MIX`), **`TWIN FLT`** (`CUT2/RES2/BLND2`), **`SUB OSC`** (`SUBLV/SUBHM`), `DRIFT`, `CYC RISE/FALL`, `MORPH`, `VEL`, and **`M1..M24 AMT`** self-modulation in **`ADD`** or **`VCA`** multiplicative scaling mode.

### 17.2 Per-Voice `MPE` (`ROUTE_MPE = 6`), Poly-AT (`0xA0`) & `CC74` Slide
- **Enable MPE:** Set **`MENU > MIDI > MIDI IN`** to **`MPE`** (`ROUTE_MPE = 6`).
- **Simultaneous Per-Voice Expression:** Active voices track their originating MIDI channel (`ul_v_mch`), enabling conflicting/opposing polyphonic pitch bends across identical notes (`C4` on Ch 2 bent `+12` st while `C4` on Ch 3 bends `-12` st simultaneously, default `±48` st or RPN 0 up to `±96` st), selective per-channel note-off, **`CC74`** timbre/brightness slide, **`0xA0`** Polyphonic Key Pressure, and MPE Member Channel Pressure (`0xD0`).

### 17.3 `OPQuencer` Fixed MIDI TX & Pitch Chance (`SEQ > CHNCE+TX`)
- **`TX CH` (`AUTO` or `1..16`):** Overrides external MIDI TX channel per track independently of `MENU > MIDI > MIDI IN`.
- **`CV PRB` (`0..100%`) & `CV RNG` (`0..12` st):** Applies scale-quantized per-step pitch probability variation via the track's active scale and transpose settings.

### 17.4 Persistence (`"SMAT"`) & `ED_CRV` Ops `50..52`
- **Project v11 `"SMAT"` Tail Block:** Sparsely serializes `ul_smat[4][24]`, `ul_opq[4]`, and `ul_mpe_cfg` inside `FUN11` cleanly after `"TESS"`.
- **`ED_CRV` Ops:** `50` (read/write/clear 24 Super-Matrix slots + read live `ul_smat_out`), `51` (configure MPE zone/semi & inspect live per-voice channel/Poly-AT/CC74/bend_q8), and `52` (read/write OPQuencer `tx_ch`, `cv_prob`, `cv_range` + live `trk_midi_ch`).

---

## 18. Lote 02: Audio-Rate Filter FM, `Tides2` kHz Slope, ZDF/Z-Plane & `FolderADAA` (`v0.19`)

### 18.1 Per-Sample `Audio-Rate Filter FM`, `FolderADAA` & Poly Ring Mod (`EDIT > AUDIO FM`)
- **`FM SRC` (`OFF`, `OSC`, `SUB`, `TIDES`, `NOISE`) & `FM AMT` (`-100..+100%`):** Modulates Twin Filter cutoff sample-by-sample (`44.1 kHz`, up to `±48` st) per voice with zero-divergence clamping.
- **`FOLD` (`0..100%`) & `6` ADAA Waveshapers (`GLO + K3`):** Anti-aliased first-order antiderivative waveshaping ported from [`sst-waveshapers`](https://github.com/surge-synthesizer/sst-waveshapers) (`FOLD`, `ASYM`, `SIN`, `WEST`, `CHEB`, `SOFT`, GPL-3.0-or-later).
- **`RING` (`0..100%`):** Per-voice polyphonic audio-rate ring modulator driven by `FM SRC`.

### 18.2 Nonlinear ZDF & Z-Plane Twin Filters (`EDIT > TWIN FLT`: `16` Total Modes)
- Alongside DUELL's original 6 filters (`LP`, `BP`, `HP`, `NOTCH`, `LADDR`, `COMB`), adds:
  - **`OBX12` / `OBX24` (`sst-filters` `OBXDFilter`):** Diode-pair 2-pole multimode & `atan`-damped 4-pole Newton-Raphson ladder.
  - **`K35` (`sst-filters` `K35Filter`):** Korg MS-20 Sallen-Key ZDF with `tanh` inside the resonance loop.
  - **`DIODE` (`sst-filters` `DiodeLadderFilter`):** 4-stage nonlinear Diode Ladder.
  - **`ZPLAN` (`Airwindows ZLowpass2`, MIT):** 4-stage cascaded op-amp saturating Z-Plane filter.
  - **`COMBB`:** Bipolar negative-feedback Comb waveguide.
  - **`CWARP` / `RWARP` / `TRIPL` (Batch S1):** Nonlinear Cutoff Warp, Resonance Warp, and Tri-Pole ZDF filters (`16` total Twin Filter modes).

### 18.3 `Tides2 PolySlopeGenerator` (`ENV > TIDES 2`)
- Ported from Mutable Instruments [`tides2`](https://github.com/pichenettes/eurorack) (`MIT`): selectable **`AD`**, **`AR`**, **`LOOP`**, or **`AUDI` (`~20 Hz .. 10 kHz`, `1V/oct` `KTRK` + PolyBLEP)** with `SHAPE` (`Log/Lin/Exp`), `SLOPE` tilt, and `SMTH` (`<50%` 2-pole LPF / `>50%` wavefold), simultaneously updating `SM_SRC_CYC`.

### 18.4 Persistence (`"L2AR"`), Super-Matrix & `ED_CRV` Ops `53..55`
- Persisted cleanly in `FUN11` after `"SMAT"`, exposable via Super-Matrix (`SM_DST_FM_AMT..SM_DST_TIDE_SMT`), and controlled over SysEx via `ED_CRV` ops `53..55`.

---

## 19. Lote 03: Custom `LFO Shaper`, Loopable `MSEG`, `4 × 512` Mod Lanes & `Spice & Dice` (`v0.20`)

### 19.1 Custom `16`-Node `LFO Shaper` (`LFO > SHAPER`)
- **Dual Target (`LFO1` & `LFO2`):** Setting `LFO > WAVE = SHAP` or `LFO 2A > WAVE = SHAP` routes that track's LFO through an independent `16`-node user waveform (`-100..+100%` per node, configurable `2..16` steps).
- **3 Interpolation Modes:** `RAMP` (linear segments), `STEP` (staircase hold), and `SMTH` (cosine ease-in-out S-curve), drawn live on both the LFO pages and `SHAPER`.

### 19.2 Loopable `8`-Point `MSEG` (`ENV > MSEG`)
- **4 Modes:** `OFF`, `ONE` (one-shot), `LOOP` (sustained sustain loop between `loop_s..loop_e` releasing through tail points on note-off), and `PING` (bidirectional ping-pong loop).
- **Per-Segment Curves:** `lvl (-100..+100%)`, `dur (1..127)`, and Surge-style concavity `crv (-100..+100%)` per point, routed via **`SM_SRC_MSEG`** and rate-modulated via **`SM_DST_MSEG_RTE`**.

### 19.3 `4 × 512`-Step Continuous Mod Lanes (`SEQ > MOD LNS`)
- Four independent bipolar (`-100..+100%`) parameter sequencer lanes per track stored in `.pool` (`int8_t[4][512]`) with per-lane length (`SEQ` or `1..512`), step clock divider (`1..16`), and block slew smoothing (`0..100`), available directly in the Super-Matrix as **`SM_SRC_ML1..ML4`**.

### 19.4 Non-Destructive `Spice & Dice` (`SEQ > SPICE`)
- **`SPICE` (`0..100%` + `SM_DST_SPICE`):** Applies deterministic variation seeded by `dice_seed` across scale-quantized pitch offsets, octaves (`±12`), step velocities, and Mod Lane targets (`seq_step` & `ul_mlane_seq_step`).
- **`DICE` / `LOCK` / `REV`:** Re-roll `dice_seed`, lock against accidental rerolls, or revert instantaneously (`SPICE = 0`) without overwriting recorded pattern steps.
- Sparse persistence in `FUN11` (`"L3MS"` after `"L2AR"`) and full SysEx control via `ED_CRV` ops `56..59`.

---

## 20. Lote 04: True Dual-Engine Per-Voice Architecture (`v0.21`)

### 20.1 Auxiliary Synthesis Engine B (`EDIT > DUAL ENG`)
- Any track (`1..4`) running any of the `49` main synthesis engines (`ENG A`) can pair each active voice with a lightweight polyphonic **`ENG B`** generator (`VA`, `WTBL`, `FM2`, `PLCK` Karplus-Strong, `PRSM` formant cluster, `SAWS` 5-voice Supersaw, or `NOIS` tracked SVF noise) sharing the `32`-voice pool.

### 20.2 `5` Sample-Accurate `44.1 kHz` Topologies (`TOPO`)
- **`LYR` (Layer):** Balanced dual-engine amplitude blend (`mix 0..100%`).
- **`FLTFM` (Filter FM):** `ENG B` modulates the voice's Twin Filter cutoff (or an integrated 44.1 kHz SVF if Twin Filter is off) sample-by-sample.
- **`XFM` (Cross-FM / Through-Zero PM):** `ENG B` modulates a `32`-sample fractional delay buffer of `ENG A` at audio rate (`44.1 kHz`) for true Bessel FM/PM sidebands on any engine.
- **`WRPS` (`MI Warps` XMOD):** Per-voice morph through Wavefolder Sum, Julian Parker Diode Ring Mod, Digital Ring Mod, and Comparator/XOR.
- **`VLKY` (Vel/Key Split):** Dynamic smooth crossfade across `ENG A <-> ENG B` driven by note Velocity (`XMOD 0..49`) or Keyboard Pitch (`XMOD 50..100`).

### 20.3 Tuning, Super-Matrix, Persistence (`"L4DU"`) & `ED_CRV 60..61`
- Dedicated `EDIT > DUAL MOD` page (`COARSE -24..+24`, `FINE -50..+50`, `XMOD 0..100`, `ENV B -100..+100`), Super-Matrix targets (`SM_DST_EB_MIX..SM_DST_EB_COAR`), `"L4DU"` chunk in `FUN11`, and SysEx ops `60..61`.

---

## 21. Lote 05: `XYZ Touch Matrix` & `20-Band Polyphonic Vocoder` (`v0.22`)

### 21.1 `XYZ Touch Matrix` (`SAVE > XYZ PAD` / `XYZ MAP`)
- **3-Axis Live Surface:** `PAD X` (`-64..+63`), `PAD Y` (`-64..+63`), unipolar `PAD Z` (`0..127`), `HOLD` (`FREE`/`HOLD` texture lock), and optional slew (`0..100`), directly addressable via MIDI CCs **`CC 85` (`X`)**, **`CC 86` (`Y`)**, **`CC 87` (`Z`)**, and **`CC 88` (`HOLD`)**.
- **Flexible Routing:** Each track exposes both **`SM_SRC_PADX/Y/Z`** inside the 24-slot Super-Matrix AND `3` immediate direct quick assignments (`AXIS X/Y/Z` -> any `SM_DST_*` with `-100..+100%` amount on `XYZ MAP`).

### 21.2 `20-Band Polyphonic Vocoder` (`FX > VOCODER`)
- **True Dual-Input `MI Warps` 20-Band Vocoder:** Any synth track (`PROPHET`, `MARE`, `RODEO`, `DWAVE`, `ANALOG`, etc.) serves as polyphonic **Carrier** while another track (`TRK 1..4` — drums/percussion/voice) or live host audio input (**`EXT`**, via `wants: ["ain1"]` / `rfm1_audio_in`) drives the **Modulator** filter bank.
- Controls: `MOD SRC`, `MIX` (`0..100%`), `FRMNT` (`-50..+50` formant shift), `REL` (`0..100` band decay), optional `MUTE MOD` modulator-track solo isolation, Super-Matrix targets (`SM_DST_VOC_MIX`, `SM_DST_VOC_FRM`, `SM_DST_VOC_REL`), `"L5XV"` persistence in `FUN11`, and `ED_CRV` ops `62..63`.

---

## 22. Lote 06: `#50 GRNSM` Sample/Granular/Stretch Engine & `MULTI-FX 3` (`v0.23`)

### 22.1 Engine `#50 GRNSM` (`GrainSampler`, `EDIT > EDIT 1/2`)
- **8 Polyphonic Play Modes (`E0 MODE`):** `SAMPLE`, `SCAN`, `CLOUD`, `HIT`, `FREEZE`, `SPLAT`, `STRTCH` (WSOLA decoupled time-stretch), and `LIVEIN` (real-time host `ain1` granular sampler — freezes capture buffer when `DENS >= 96`).
- **Sources (`E1 SRC`):** `PIANO`, `FLUTE`, `SAX`, `BASS`, `VIBES`, `HORNS`, `STRGS`, and `LIVEIN`, paired with per-voice ZDF resonant SVF filter (`E5 CUT`, `E6 RES`), grain `START`/`SIZE`/`DENS`/`FBK`, and `16` factory presets.

### 22.2 Triple Multi-FX Rack (`FX > INSERT 3` / `INSRT 3M`) & `OTT / DSTR / PHAS8 / MAXM`
- **3rd Serial Insert Slot per Track (`INSERT 1 -> INSERT 2 -> INSERT 3`):** Reuses all `44` insert algorithms (incl. `#42 TAPE+`, `#43 ROTRY`, `#44 EXCIT` added in Batch S3) with independent `TYPE`, `A`, `B`, `C`, `MIX`, Super-Matrix destinations (`SM_DST_INS3_A..MIX`), `"L6GX"` flash persistence, and SysEx `ED_CRV` ops `64..65`.
- **New Studio FX (`38..41`):** `OTT` (3-band upward/downward comp), `DSTR` (Destroy folder+crush), `PHAS8` (8-stage analog stereo phaser), and `MAXM` (brickwall maximizer).

---

## 23. Lote 07: User Sample Loading (`/data/samples/*.wav`) & `USR1..USR4` (`v0.24`)

### 23.1 `/data/frankenlucca_unleashed/samples/*.wav` Browser (`SAVE > FILES > SAMP`)
- `SAVE > FILES` exposes all **9 persistent folders** (`PROJ`, `PAT`, `SONG`, `P600`, `WTAB`, **`SAMP`**, **`PRST`**, `TXT`, `TUNE`) inside `/data/frankenlucca_unleashed/` (migrating seamlessly from previous `/data/felucca_unleashed/` directories) backed by `512 KiB`-chunked asynchronous `fs1` I/O (up to `2 MiB` read/write transfers).
- **Supported Formats:** `8/16/24/32-bit` PCM, `32-bit` IEEE Float, and `WAVE_FORMAT_EXTENSIBLE` (mono or stereo downmixed cleanly), preserving source sample-rate pitch compensation (`rate_q16`) and RIFF **`smpl`** MIDI unity root note + loop bounds.

### 23.2 `USR1..USR4` Multi-Slot Storage, `LIVEIN` Capture & Crossfade Loop in `#50 GRNSM`
- **`4` `.pool`-Backed Sample Slots (`P_E1 SRC = 8..11` -> `USR1..USR4`):** Up to `524,288` samples (`~11.88 s @ 44.1 kHz`) per slot across all `8` `#50 GRNSM` synthesis modes (`SAMPLE`, `SCAN`, `CLOUD`, `HIT`, `FREEZE`, `SPLAT`, `STRTCH`, `LIVEIN`).
- **Seamless Crossfade Loop:** When `GRM_SAMPLE` plays a user WAV with embedded `smpl` loop markers (`START = 0`), sustain loops blend across a `32`-sample linear crossfade at the wrap boundary.
- **`LIVEIN -> USR` Capture & WAV Export:** Snapshot the active track's live `ain1` circular buffer into `USR1..USR4` or export any `USR` slot back to `/data/samples/<name>.wav` (`16-bit` mono PCM + `smpl` chunk), with `"L7US"` cold-boot auto-reload persistence in `FUN11` and SysEx `ED_CRV` ops **`66..67`**.

---

## 24. Batch A: Ergonomic `SELECT`, Signal-Flow Order, `PRST FIND` & Live `FILTER` Bode Graph (`v0.25`)

### 24.1 `SELECT` Navigation vs. `GLO + SELECT` BPM
- **Default `SELECT` Knob (`SEL_PAGE`):** Turning `SELECT` moves cleanly through pages inside the active button group (`HOME`, `EDIT`, `ENV`, `LFO`, `FX`, `SCL`, `SAVE`, `ARP`, `SEQ`) without accidentally changing tempo.
- **Quick Tempo (`GLO + SELECT`):** Hold **`GLO`** and turn **`SELECT`** from any page to adjust **`G_BPM`** immediately (you can also adjust BPM in `HOME > CLOCK`).

### 24.2 Signal-Flow Page Ordering & NanoFreak-Inspired Visuals
- All major groups follow the logical audio/control chain (`EDIT 1/2 → FILTER → DUAL → SUB OSC → AUDIO FM → TWIN FLT → VOICE`; `ENV → ENV DEST → CYCLE → ENV 2 → TIDES 2 → MSEG`; `LFO → LFO 2 → LFO DEST → SHAPER → CORDS → MOD → MOD 24`; `FX → SLICER → INSERT 1/1M → INSERT 2/2M → INSERT 3/3M → DLY 1..3 → REVERB → CHORUS → MI FX → VOCODER → MASTER 1/2 → AFTER`).
- Duplicate `"INSERT 2"` label ambiguity removed by naming Slot 1 wet/dry mix **`INSRT 1M`**.
- **Visual Polish:** Dedicated **`EDIT > FILTER`** page renders a real-time **LP / BP / HP Bode magnitude curve**, `ENV` renders a **shaded ADSR envelope**, and every page displays a **group family color bar** in the footer.

### 24.3 `SAVE > PRST FIND` (`GR_BFIND`): 4-Letter Search & `A-Z` Sort
- **`SAVE > PRST FIND`:** Use **`K1..K4`** (`CH 1..CH 4`) to specify up to 4 characters (`A–Z`, `0–9`, or wildcard space) filtering across all **`1,509` browsable presets** (for example, `B E L L`, `U L`, or `S X`).
- **Alphabetical Sort (`OCT+`):** Press **`OCT+`** inside `PRESETS` or `PRST FIND` to toggle **`SORT: A-Z`** / **`DEFAULT`**.
- **Clear Filter (`OCT-`):** Press **`OCT-`** in `PRST FIND` to clear the 4-character query; SysEx `ED_CRV` op **`68`** mirrors/controls search and sort state.

---

## 25. Batch B: Two-Layer `Skiff + Tessera` Sequencer (`SEQ MIX`) & Modern `ARP PRO` (`v0.26`)

### 25.1 Hybrid Sequencer Layers (`SEQ > SEQ MIX` / `GR_TS_MIX`)
- **`Skiff` Base + `Tessera` Overlay:** Pattern tracks always preserve your deterministic **`Skiff` `STEP`/`NOTES`/`FEEL`/`MOD LNS`** base layer, while **`Tessera` (`LIVE GEN`)** operates non-destructively above it via **`K1 LAYER`**:
  - **`OVR`:** Classic override (Tessera owns the step stream).
  - **`FILL`:** Preserves all non-empty Skiff steps/ties/accents and lets Tessera fill **rest steps only**.
  - **`HARM`:** Keeps your Skiff lead/bass notes intact, adds a scale-quantized generated harmonic voice on top, and optionally embellishes rests.
  - **`ACMP` (`Live Accompaniment`):** Preserves your Skiff pattern and **tracks live MIDI/keyboard notes** from **`K2 KEYS<-`** (`SELF`, `TRK1..4`, or `ANY`), dynamically transposing and harmonizing live backing accompaniment around your main keyboard melody.
- **Non-Destructive `COMMIT` & `UNDO` (`K3`/`K4`):** Choose **`OVR`**, **`ADD`** (merge new generative notes/harmonies without erasing Skiff steps), or **`APPND`** (append after `P_SLEN`, growing up to `512` steps), then turn **`K4 ADD>SQ`** clockwise to commit or counter-clockwise to **Undo**; persisted via `ED_CRV` op **`69`**.

### 25.2 Modern Arpeggiator (`ARP` & `ARP > ARP PRO`)
- **5 New Algorithmic Arpeggiator Modes (`19..23` in `ARP > MODE`):** **`POLY`** (polyrhythmic 5-step accent & jump), **`EUCLID`** (Bjorklund gated advancement), **`MARKOV`** (musical interval probability transitions), **`BROKEN`** (`0-2-1-3-2-4-3-1` broken-chord contour), and **`HOLLOW`** (outer-interval pedal emphasis).
- **`ARP PRO` Page (`GR_ARP_PRO`):** Adds **`K1 RATCH%` (`0..100%`)**, **`K2 OCT+%` (`0..100%`)**, scale-locked **`K3 MUTAT%` (`0..100%`)**, and **`K4 ARP>SEQ`** (captures the last 16 live triggered steps + velocities + ratchets into the track's `STEP` sequencer, with counter-clockwise Undo / Euclidean overlay), plus a live 16-step **`graph_arp_visual()`** display across all `ARP` pages and `ED_CRV` op **`70`**.

---

## 26. Batch C: `#51 PHYS 2` Waveguide & `#52 VOX PRO` FOF Vocal Engines (`v0.27`)

- **Total Selectable Engines Expanded to `52`** (`SELECTABLE_ENGINES = 0, 2..52`, preserving retired #1 `DIGITAL`), with **`52/52` Universal `INIT`** patches.
- **`#51 PHYS 2` (`eng_wguide.c`, `8` voices, `26` presets incl. `2` UL Showcase):**
  - 4 physical synthesis topologies: **`STRBOW`** (continuous stick-slip bowed string), **`AIRJET`** (non-linear jet flute/pipe), **`PLUCK+`** (dispersive stiff plucked string + pickup comb), and **`BARBEL`** (coupled mallet + 4-mode inharmonic modal bar/bell), followed by parallel acoustic **`BODY`** resonance and sympathetic strings (**`SYMP`**).
- **`#52 VOX PRO` (`eng_voxpro.c`, `12` voices, `26` presets incl. `2` UL Showcase):**
  - Pitch-synchronous **FOF** wavelets + **5-formant vocal tract filter bank** across 7 tract shapes (**`SOPRAN`**, **`ALTO`**, **`TENOR`**, **`BASS`**, **`CHILD`**, **`ROBOT`**, **`CYBRG`**), featuring attack diphthong **`GLIDE`**, **`NASAL`**, transient **`CONS`** (consonants), throat **`GROWL`**, and stereo **`CHOIR`**.

---

## 27. Batch D: Empirical Loudness Calibration & `34` `"UL ..."` Showcase Presets (`v0.28`)

- **Empirical Preset Gain Calibration (`ul_preset_trim_tab.h`):** All `1,180` baseline presets were audited offline via `rfm1_run`; `404` quiet patches received positive/safety gain trims (up to **`+12 dB`** via `duell_trim_q12`) without clipping, leaving healthy patches (`>= 0.040` RMS) untouched at `0 dB`.
- **`34` `"UL ..."` Showcase Presets (`ul_showcase.c`):** Appended `+2` signature patches across `17` engines (`JUNO`, `PROPHET`, `CS80`, `SUPER`, `DWAVE`, `FMX`, `RODEO`, `PRISM`, `MACRO`, `BEADS`, `ELEM`, `RINGS`, `SEM`, `HADES`, `GRNSM`, `PHYS 2`, `VOX PRO`) pre-configured with Dual-Engine `ENG B`, ZDF Twin Filter, `Tides2 AUDIO` Filter FM, `FolderADAA`, `MSEG`, `LFO Shaper`, Super-Matrix, and `INSERT 1..3` FX chains (`clean_engine_of()` safely resets showcase DSP state when switching away).

---

## 28. Batches S1–S6: Surge XT Integration Suite, Auto-Sync & Visual Overhaul (`v0.29–v0.34`)

- **Batch S1 (`v0.29` — Nonlinear `sst-filters`, `6` ADAA Waveshapers & Mod Sources):**
  - Expanded **`EDIT > TWIN FLT`** to **`16` modes** adding **`CWARP`** (Cutoff Warp nonlinear ZDF), **`RWARP`** (Resonance Warp saturated feedback ZDF), and **`TRIPL`** (Tri-Pole 3-pole asymmetric multimode ZDF).
  - Expanded `FolderADAA` on **`EDIT > AUDIO FM`** (`GLO + K3`) to **6 antiderivative ADAA shapes**: `FOLD`, `ASYM`, `SIN`, `WEST`, `CHEB`, `SOFT`.
  - Added Super-Matrix sources **`ENVF`** (`SM_SRC_ENVF` live audio envelope follower) and **`ALT`** (`SM_SRC_ALT` alternating `-1/+1` polarity per voice).
- **Batch S2 (`v0.30` — Surge `.wt` `"vawt"` Importer & Engine `#53 SURGE`):**
  - Extended **`#49 DWAVE`** (`USR1..USR3`) to natively import Surge XT **`"vawt"`** multi-frame `.wt` wavetables (both `int16` `flags&4` and `float32`).
  - Added 16-voice **`#53 SURGE`** (`eng_surge.c`): 6 synthesis modes (**`CLAS`**, **`MODRN`**, **`WINDW`**, **`ALIAS`**, **`FM3`**, **`WTBL`**) + Simper ZDF SVF filter + **53/53 Universal `INIT`** (**53 selectable engines**).
- **Batch S3 (`v0.31` — Surge-Inspired Insert FX `#42..#44`):**
  - Expanded `INSERT 1..3` to **`44` active algorithms** (`IT_N = 45`): **`42 TAPE+`** (magnetic hysteresis drive, asymmetric bias & flutter), **`43 ROTRY`** (dual-rotor stereo Leslie horn/drum crossover), and **`44 EXCIT`** (split-band air harmonic exciter).
- **Batch S4 (`v0.32` — `.fxp` Transpiler & `10` `"SX ..."` Showcase Presets):**
  - Added **`surge_fxp2ul.py`** in `FM-1 CFW 2 RFM1/tools/` to extract `<patch>` XML from Surge XT `.fxp` files and transpile oscillators, filters, waveshapers, and FX into Felucca Unleashed `.syx`/`ULP1`/`ULB1`/C specs.
  - Added **10 curated `"SX ..."` showcase presets** across `#53 SURGE`, `#49 DWAVE`, `#35 PRISM`, `#46 FMX`, `#44 RODEO`, and `#45 MARE`.
- **Batch S5 (`v0.33` — Full `611`-Preset `/data/presets/` Library & `120`-Preset `#53 SURGE` Pack):**
  - Added **`FS1_KIND_PRST` (`SAVE > FILES > PRST`)**: loads & saves 80-byte **`ULP1`** `.u1p` presets (`/data/presets/*.u1p`) and browses **`ULB1`** multi-preset banks (up to `200` presets per file in RAM via `< BACK` + scrollable rows + `LOAD`), plus SysEx `ED_CRV` op `73`.
  - Batch-transpiled **611 compatible Surge XT Factory `.fxp` patches** into **`15` `SX_*.u1p` category banks** (`BASSES`, `BRASS`, `CHORDS`, `FX`, `KEYS`, `LEADS`, `MPE`, `PADS`, `PERCUSSI`, `PLUCKS`, `POLYSYNT`, `SEQUENCE`, `SPLITS`, `VOCODER`, `WINDS`) alongside **`177` `.wt` wavetables** in **`data_pack/`**.
  - Integrated **`92` audio-audited Surge XT Factory patches** (`ul_surge_pack.h`) directly into `#53 SURGE` (**`120` presets total**), bringing the firmware's built-in library to **`1,339` core engine presets (`1,509` total browsable presets)**!
- **`ED_CRV` Surge Ops (`71..73`):** `op 71` (read/set `FolderADAA` `fold_type`, read Twin `f2_type` & live `ENVF` telemetry), `op 72` (import/inspect `"vawt"` `.wt` wavetables on `DWAVE` `USR1..3`), and `op 73` (`/data/presets/*.u1p` `ULP1` save/load, `ULB1` bank index selection/close, background dedup sync trigger `sub=6..8`, and WASM self-test).
- **Batch S6 (`v0.34` — Bulk Auto-Sync with Deduplication & Visual Overhaul):**
  - **Background Bulk Sync & Strict Dedup:** Automatically scans `/data/presets/*.u1p` (`FS1_MAX_FILES = 256u`) and `/data/wavetables/*.wt`/`.wav` on boot, indexing up to **`1,024` unique presets** in the unified RAM library (`* [ALL: N PRST]` / `* [SYNC ALL]` in `SAVE > FILES > PRST`) while skipping duplicates and presets already built into `#53 SURGE` (`0..119`), and importing up to **`192` extended wavetables** (`DWV_NX = 192u`) into `#49 DWAVE` slots `29..220` with filename + content hash deduplication.
  - **Vibrant Default Theme & 3 New High-Gamut Palettes (`17` Total):** Added **`#14 PRISM`** (new default), **`#15 AURORA`**, and **`#16 SOLAR`** (`NPALETTES = 17`) with WCAG-verified contrast and dual-hue gradient rules.
  - **3D Visualizers Enabled by Default:** Clean boot initializes `MENU > DISPLAY > 3D` to **`AUTO`** (`1`).
  - **Visual Overhauls:** Redesigned **`EDIT > DUAL ENG`** (`GR_DUAL_A`/`GR_DUAL_B`) with live A/B oscillator scopes, center topology router badge, crossfade balance gauge, and 3-column voice telemetry; redesigned **`HOME > SYSTEM > ABOUT`** with a minimalist English `"FELUCCA Unleashed"` / `"Standing on the shoulders of giants"` tribute layout; and standardized all **6 tutorials** (`01..06`, including the Android Surge Data Pack guide) in **English**.

---

## 29. Lotes L1–L5: `SEQARP`, `#54 VOX SING`, `#55 HYPER8`, `VOICE PRO` & `LFO STEP` (`v0.35`)

- **Lote L1 — `SEQARP` Transposable Sequence Arpeggiator (`GR_ARP_SEQ`):**
  - Added **`AM_SEQARP` (`24 SEQARP`)** in `ARP > MODE`: loops an entire sequence (`TRK SEQ`, 32 Factory patterns `PATTERNS[]`, or embedded `.u1p` preset pattern) while transposing every step in real time around held keys (`LOWEST`, `FIRST`, or `C4 FIXED` root).
  - Supports **Key Sync vs Continuous (`SYNC`)**, **Scale Lock (`S.LOCK`)**, live **Step Offset (`-16..+15`)**, and probabilistic **Entropy Shuffle**, with `.u1p` sequence trailers and `L8AR` flash/project persistence (`ED_CRV 70` `act=4/5`).
- **Lote L2 — Engine `#54 VOX SING` (Text-to-Singing `<= 60` Chars):**
  - 16-voice polyphonic **Spanish & English G2P** formant + FOF vocal engine (`eng_voxsing.c` + `ul_sing_g2p.c`) with 4 phrase progression modes (`SYLL`, `PHON`, `WORD`, `AUTO`), ~25 ms chord unison sync, 8 factory singing patches, and `L9SG` persistence.
  - Added **`FS1_KIND_TXT` (`SAVE > FILES > TXT`)** loading `/data/text/*.txt`, an interactive in-device 60-character editor (**`* [EDIT TEXT]`**), `'S','G','T','X'` `.u1p` phrase saving, and SysEx `ED_CRV 74`.
- **Lote L3 — Engine `#55 HYPER8` (8-Op Hybrid FM/PM/PW/Sync/PD Synthesizer):**
  - Expanded selectable engines to **55 (`UNLEASHED_NENG = 41`)** adding **`#55 HYPER8`** (`eng_hyper8.c`): 8 operators × 7 modulation modes (`PM`, `FM`, `PW`, `SYNC`, `PD1..3`), **32 algorithms**, continuous **8-slot `Algo Morph` (`MORPH`)**, global **Operator Env Level/Time Bias (`E.LVL` / `E.TIM`)**, and full **8×8 Free Modulation Matrix + Direct Out** (`ED_CRV 75`, `L9H8` persistence, matrix visualizer UI).
- **Lote L4 — `EDIT > VOICE PRO` & `18`-Mode Twin Filters (`F2_VOWEL` / `F2_LPG`):**
  - Added **`EDIT > VOICE PRO`** (`GR_VOICE5`): **16 Panner Maps (`PMAP_*`)** routing stereo placement per voice, **VoiceMod (`ANLG`, `SPRD`, `HARM`, `CUST`)** + `SM_SRC_VMOD`, **`SNAP`** instant DCA attack bypass (`P_ATK <= 24`), and standard **Sostenuto Pedal (`MIDI CC 66`)**.
  - Expanded `EDIT > TWIN FLT` to **18 modes** adding **`VOWEL`** (morphing 3-band A–E–I–O–U formant resonator) and **`V.LPG`** (West Coast vactrol strike/decay Low-Pass Gate).
- **Lote L5 — `LFO > LFO STEP` (`64-Step LFO`, `Phase Stagger`, `Env Quantize` & `Env Loop`):**
  - Added **`LFO > LFO STEP`** (`GR_LFO_STEP`): **64-step LFO** (`STEP` clocked/slew vs `SEMI` `-24..+24` semitone quantizer lock + Note-On Step Advance + `SM_SRC_SLFO`), per-voice **LFO Phase Stagger (`0..360°`)**, **Envelope Quantize (`1..64`)**, **AD Envelope Loop (`ELOOP+`)**, `L45V` project persistence, and `ED_CRV 76`.

---

## 30. Lote UI-1: Dual UI Density `VIEW: STD / DETAIL` & Runtime Geometry (`v0.36`)

- **Instant Layout Mode Toggle (`GLO + HOME`) & Persistent Setting (`MENU > DISPLAY > VIEW`):**
  - **`STD` (Default):** Classic `1 × 4` card strip (`y = 28..72`, `44 px`) with full `122 px` visual graph panel (`y = 76..198`), `100%` bit-identical to original FM-1 / Remote FM-1 layout.
  - **`DETAIL` (Recommended on Medium/Large Screens):** Displays **`2 × 4` (`8` simultaneous parameters)**:
    - **Row 1 (`y = 27..67`, `40 px`):** Edited directly with **`K1..K4`** (current page).
    - **Row 2 (`y = 69..106`, `37 px`):** Edited directly by holding **`[ARP] + K1..K4`** — displays and edits the companion sibling page in the current family (e.g., `EDIT 1` + `EDIT 2`, `LFO 2A` + `LFO STEP`, or on `HOME`: `E1..E4` on Row 1 + `T1..T4 LEVEL` mixer on Row 2).
    - **Visual Graph Panel (`y = 109..199`, `90 px`):** Scales live envelopes, LFOs, filter Bode curves, scopes, and 3D visualizers proportionally cleanly inside `90 px`.
    - **Automatic List/Overlay Exemption:** Entering browser/grid/timeline screens (`PRESETS`, `STEP` piano roll, `PROJECT`, `USER`, `SONG`, `AUTOMATION`, `FILES`, `PARTS`, `MORPH`) or quick layers temporarily expands the panel back to `122 px` automatically.
- **SysEx & Future Widescreen/SBC Readiness (`ul_view.h` / `ul_view.c`):**
  - `MENU > DISPLAY > VIEW` is exposed over Web/MIDI SysEx (`ED_MENU` id `38`), while `ED_CRV` op `77` inspects/sets `ul_layout_t ul_lay` (`view_mode`, `rows_shown`, card/graph coordinates, `scr_w`, `scr_h`) for future rectangular host screens (`WIDE`) and native Linux SBC targets (e.g. Raspberry Pi 5).

---

## 31. Lote UI-2: Widescreen `fb1` Extension & `480×272` Dual-Zone UI (`v0.37`)

- **Backward-Compatible `fb1` Host Extension (`rfm1_fb1.h`):**
  - Manifest declares `"wants": ["ain1", "fb1"]` alongside optional Wasm exports `rfm1_fb()` (returns `rfm1_fb1_t*` descriptor with `magic = "RFB1"`, active `width`/`height`/`stride`, `px_addr`, `writes`) and `rfm1_fb_resize(w, h)` (supporting `240..480` × `240..320` RGB565 BE framebuffers).
  - Classic `240×240` hosts ignore `fb1` and continue reading `fm1panel_t.lcd` with zero changes.
- **Dual-Zone Widescreen Architecture (`UL_VIEW_WIDE` at `480×272`):**
  - **Left Column (`x = 0..238`):** Simultaneous **`2 × 4` (`8` knobs)** at full `46 px` card height (`y = 28..74` Row 1 `K1..K4`, `y = 80..126` Row 2 **`[ARP]+K1..K4`**) plus the **Left Lower Aux Dock** (`y = 132..230`) displaying companion indicator and real-time `T1..T4` engine/level/peak bars.
  - **Right Viewport (`x = 240..480`, `202 px` tall):** Dedicated visual panel (`y = 28..230`) expanding waveforms, filter Bode plots, envelopes, LFOs, piano roll, browser, and 3D visualizers alongside a bottom info strip.
  - **Full-Width Header/Footer & Centered Dialogs:** Header (`0..24`) and Footer (`234..272`) span the full width cleanly; `MENU`, `ABOUT`, `INFO`, `CONFIRM`, splash, and `COUNT-IN` center cleanly inside the wider viewport.
- **SysEx Control & Diagnostic Inspection (`ED_CRV 78`):** `[78, 0]` queries framebuffer dimensions, `[78, 1, w_lo, w_hi, h_lo, h_hi]` triggers `ul_fb_resize(w, h)`, and `[78, 2/3, ...]` reads pixel/rect verification telemetry.

---

## 32. Lote L6 & UI-3: Scala `.scl`, `8P-48`, `SCMP`, `8` Macros, `ARP TAP/DRIFT` & Deep `480×272` Visualizers (`v0.38`)

- **Scala `.scl` Microtuning Importer (`FS1_KIND_TUN = 8` -> `/data/tunings/*.scl`):**
  - Parses standard Huygens-Fokker `.scl` files (`1..32` degrees, `p/q` ratios & decimal cents, arbitrary periods incl. `3/1` Bohlen-Pierce tritave & Wendy Carlos Alpha) into `ul_scala_bank[16]` with strict deduplication during `SYNC ALL` and direct `SAVE > FILES > TUNE` load/export. Selectable right inside **`SCL > MICRO 61`** (`ED_CRV 79`).
- **8-Pole `48 dB/oct` Cascade Ladder (`8P-48`, `F2_8POLE = 18`):**
  - Dual-stage cascaded 4-pole ZDF resonant lowpass added to **`EDIT > TWIN FLT`** (`F2_N = 19`).
- **`SCMP` Sidechain Duck/Pump Insert FX (`IT_SCMP = 45`, `IT_N = 46`):**
  - Usable across `INSERT 1..3` with `SRC` (`CLK` 1/4 beat pump locked to `BPM`, `TRK 1..4` live track peak, or `SUM`), `DUCK`, and `REL`, plus Super-Matrix target `SM_DST_SCMP`.
- **8 Universal Hardware Macros (`ul_mac_v[NTRK][8]`, `CC 56..63`):**
  - Extends Macros 1..5 (`TIMBR`, `ENV`, `FILTR`, `CHAR`, `MOTN`) with **`SPACE`** (`CC61`), **`DRIVE`** (`CC62`), and **`PITCH`** (`CC63`) on **`SAVE > MACROS 3`** (`RESET ALL` on K4) and extended `ED_CRV 27`.
- **Expanded Super-Matrix & Arpeggiator `TAP / STEP DRIFT %`:**
  - Appends `SM_SRC_MAC6..MAC8` (`54..56`) and destinations `SM_DST_ARP_ENT`, `SM_DST_ARP_OFF`, `SM_DST_SLFO_RTE`, and `SM_DST_SCMP`.
  - Adds **`ARP > ARP TAP`** (`GR_ARP_TAP`) with rhythmic **`TAP`** division/BPM capture (`ul_arp_rhythm_tap()`) and **`DRIFT %`** (`step_drift` `E.Deviation` micro-timing humanization) verified via `ED_CRV 80`.
- **Lote UI-3 — Expanded `480×272` (`UL_VIEW_WIDE`) Visualizers:**
  - Across `480×272` widescreen hosts, renders expanded visualizer telemetry for **`HOME > PARTS`** (4-track live mixer), **`EDIT > FILTER`** (`F1 + Twin F2` overlaid Bode response), **`LFO > MOD 24`** (active Super-Matrix route & curve card), **`EDIT > VOICE PRO` / `LFO STEP`** (16-voice `VoiceMod` & stagger bars), **`SEQ > STEP`** (velocity/ratchet lane), **`#55 HYPER8`** (8-op output meter bars), and **`MACROS 1..3`** (live 8-bar hardware Macro visualizer) while keeping `240×240` `STD`/`DETAIL` bit-clean.

---

## 33. `v0.38.1` Patch: Balanced `480×272` Layout, Bidirectional `GLO + HOME` ↔ `fb1` Sync & 3D `Q10` Scaling

- **Balanced `480×272` Dual-Pane Geometry (`ul_view.c` / `ui_draw.c` / `ui_graph.c`):**
  - **Top Parameter Row (`y = 28..72`, `44 px`):** Displays Row 1 (`K1..4`) on the left (`x = 0..238`) and companion `[ARP] + K1..4` on the top right (`x = 240..478`, or a `T1..T4` engine/level overview row on full-panel pages such as `STEP`, `SONG`, `PRESETS`, and `MIXER`).
  - **Lower Stage (`y = 78..230`, `152 px` tall):** Left lower viewport (`x = 0..238`, bordered by continuous center divider `x = 239`) renders primary visualizers, scopes, Bode graphs, 3D graphics, and `Lote UI-3` meters cleanly (without overlapping internal overlay banners); right lower dock (`x = 243..477`) houses a spacious **4-track live mixer** (`T1..T4` level bars, peak meters, and companion cue).
  - **Full-Width Step & Status Footer (`y = 234..272`):** Stretches 16 wide step LEDs cleanly across `x = 12..468` with centered active track/slot telemetry.
- **Bidirectional `GLO + HOME` ↔ Host Inline Widescreen Sync (`ul_view.c` / `core_felucca_unleashed.c`):**
  - When running inside an `fb1`-capable host (`RemoteFM1Android v0.3.2-fb1+`), pressing **`GLO + HOME`** toggles the framebuffer and UI geometry between **`240×240` (`STD`)** and **`480×272` (`WIDE`)**, automatically triggering inline faceplate expansion/collapse on Android (without fullscreen takeover). Conversely, double-tapping the Android screen resizes the firmware cleanly in real time. Classic `240×240`-only hosts retain `STD ↔ DETAIL` behavior.
- **3D Visualizer `Q10` Scaling (`ui_graph3d.c`):**
  - Precomputes a single reciprocal factor `g3_sy_q10` once per frame to scale 3D shapes proportionally across compact `240×240 DETAIL` panels (`90 px`), `STD` (`122 px`), and `WIDE` (`152 px`) with zero bottom clipping and zero 64-bit divisions per pixel.

---

## 34. Punto 3 (`v0.39`): Direct Touchscreen (`touch1`) & Scala `.kbm` Keyboard Mapping

- **Backward-Compatible `touch1` ABI Extension (`wants: ["ain1", "fb1", "touch1"]`, `rfm1_touch(kind, x, y, ptr_id)`):**
  - **Cards (`K1..4` & Companion `[ARP]+K1..4`):** Touch and drag vertically inside any top-row knob card (`Row 1` or `Row 2`) to adjust parameters smoothly across `240×240 STD`, `240×240 DETAIL`, and `480×272 WIDE`.
  - **`480×272` Lower-Right Mixer Dock:** Tap any track `T1..T4` to select it, or drag horizontally over its fader bar to adjust `LEVEL` in real time.
  - **Interactive Visual Canvases:** Drag directly inside **`SAVE > XYZ PAD`** (`X`/`Y`/`Z`), **`EDIT > FILTER`** (`CUT`/`RES`), **`LFO > SHAPER`** (`16` nodes), **`ENV > MSEG`** (`8` points), **`HOME > PARTS` / `PARTS 2`** (track toggle/select), **`SEQ > STEP`** columns & footer step bar, **`PRESETS` / `FILES` / `USER` / `PROJECT` / `SONG`** scrollable lists, confirmation YES/NO buttons, and `MENU` rows — while fast double-tap cleanly toggles `240×240 ↔ 480×272` inline inside **Remote FM-1 `v0.3.3-fb1`**.
- **Scala `.kbm` Keyboard Mapping Importer (`ul_scala.c` + `FS1_KIND_TUN` + `SCL > MICRO 61`):**
  - Imports standard Huygens-Fokker `.kbm` keyboard mapping files from `/data/tunings/*.kbm` (with `SYNC ALL` deduplication and `16`-slot `.pool` bank `ul_kbm_bank`), supporting non-linear degree tables, `'x'` unmapped keys, `first_note`/`last_note` bounds, `mid_note` degree zero, formal octave wrap, and exact `Hz` reference pitch anchoring (`ref_note` @ `ref_hz`).
  - Selectable directly on **`K4 KBM`** inside **`SCL > MICRO 61`** (`LINEAR` or loaded `.kbm`, working alongside both `.scl` files and `12-TET`, verified via `ED_CRV 79 sub=4/5/6`).

---

## 35. Waves 1–4 (`v0.40`): `480×360` Native UI, `#56 VA PRO` WDF, Super-`WAVE` PPG+, `WAYPNTS`, `H8 MACRO` & `SMAT 40`

- **Native `480×360` (4:3) Dual-Zone Architecture & Help Overlay (Waves 1–2):**
  - Replaced legacy `240×240` sizing with **`480×360` native 4:3** layouts tailored for Android tablets (such as OnePlus Pad) and SBC displays (`5"`+), featuring expanded dual-pane visualizers across `EDIT` (`VA PRO+`, `WAVE+`, `H8 MACRO`, `PLAITS+`, `BRAIDS+`, `TWIN FLT`, `DIGI FRM`), `LFO` (`MOD 40`, `KOMPLEX`, `NOTE LOCK`, `LFO STEP`), `FX` (`FFT SPEC` 128-pt analyzer, `#46 ORBIT360` binaural panner, `SLICER` `USER` 16-bar draw), `SAVE` (`WAYPNTS`, `MORPH` Mutator sections + 1-slot Undo), and **`GLO + EDIT` Contextual Help Overlay** (`ENG`, `FX`, `KEYS`).
- **`SMAT 40`, `KOMPLEX`, `FLAVOUR` & `NOTE LOCK` (Wave 3):**
  - Expanded Super-Matrix to **40 slots (`SMAT 40`)** with per-slot bypass/offset/VCA & fast-assign, **`KOMPLEX` 4D chaotic/quantized LFO**, **`FLAVOUR`** analog micro-variance, **`LFO > NOTE LOCK`** per-note pitch-class parameter locks, and deep modular pages **`PLAITS+`** & **`BRAIDS+`**.
- **Wave 4 Synthesizers, Morphing & Calibration:**
  - **`#56 VA PRO` (`ul_vapro_wdf.h` / `eng_vapro.c`):** 16-voice nonlinear analog synthesizer with **5 WDF/RK2/ZDF filter models** (`WDF-LAD`, `DIODE`, `K35-SK`, `OB-OTA`, `WDF-LP12`), self-oscillation, thermal drift, drive/bias, `24` open-source presets, **`EDIT > VA PRO+`**, and `ED_CRV 106`.
  - **`#29 WAVE` Super-`WAVE` PPG+ (`eng_wave.c` + `ul_wave_pro.*`):** Upgraded strictly with **100% open-source** procedural PPG & Surge XT (`GPL-3.0`) wavetables (`32` tables = `8` legacy + `8` procedural PPG + `16` Surge XT, `61` presets keeping `0..34` bit-exact legacy defaults), `SMOOTH`/`PPG STEP`/`ZC-MORPH`/`UPPER+SUB` scan modes, 5 spectral warps (`FORMANT`, `PD-KNEE`, `PWM-WRP`, `FOLD`, `SYNC`), sub-to-pos FM, `PPG-24dB`/`DIODE` filters, **`EDIT > WAVE+`** (`3D` waterfall + 16-bar harmonics + touch scrub & `PAGE 1/2`), and `ED_CRV 107`.
  - **`SAVE > WAYPNTS`, `EDIT > H8 MACRO` & `Mutator Smart Explorer` (`ul_waypoints.c`):** 4-corner A/B/C/D bilinear morphing + Orbit LFO (`ED_CRV 108`), `8` non-destructive curated `HYPER8` templates × `5` pots + calibrated `HYPER8` presets (`ED_CRV 109`), and bounded `FX`/`ENV` Smart Explorer styles (`ED_CRV 110`).
  - **Engine Family Re-Balancing & Preset Audit:** Re-balanced the 6 `HOLD+EDIT` engine families (`14 + 7 + 13 + 8 + 11 + 3 = 56` selectable engines so `INIT`/`CLEAN` never overlap on the 16 white keys) and calibrated `#5 VOICE`, `#54 VOX SING`, and `#13 SLICE`.

---

## Tutorials (`docs/tutorials/`)

1. [01 — Getting Started, General Controls, Navigation & DAW Plugins](tutorials/01_getting_started_controls.md)
2. [02 — Master Guide to All 57 Synthesis Engines](tutorials/02_synthesis_engines_guide.md)
3. [03 — Sound Sculpting: ZDF Filters, Envelopes, LFOs & Super-Matrix](tutorials/03_sound_sculpting_filters_mod.md)
4. [04 — Effects Chain (`FX`): Triple Inserts 1→2→3, Reverbs, Delays & Master](tutorials/04_effects_audio_chain.md)
5. [05 — Hybrid `Skiff + Tessera` Sequencer, Modern Arpeggiator & Live](tutorials/05_hybrid_sequencer_arp_live.md)
6. [06 — Loading & Using the Surge XT Data Pack on FrankenLucca Studio (Android)](tutorials/06_surge_data_pack_guide.md)

---

## 36. Lotes 3 & 5 (`v0.50`): `48` ANALOG Presets, `26` ARP Modes, `WaveDraw`/`SpecDraw`, `7` VA PRO Filters, `TAPE MOT`, `FAVS 1-8` & `HYPER8 Kernel`

- **Lote 3 (ANALOG Bank, Vocal Calibration, `13`-Row Browser & Arpeggiator Parity):**
  - **`#0 ANALOG` (`48` Presets):** Expanded with `36` level-matched OSS presets (`12..47`) alongside the `12` stock patches for `48` total presets across Leads, Basses, Pads/Strings, Brass/Keys, and Plucks/Arp.
  - **Calibrated Vocal Tracts (`#5 VOICE` & `#52 VOX PRO`):** Refined glottal tilt, aspiration shaping, and F1–F5 formant balance across `#5 VOICE` and `#52 VOX PRO`'s `7` vocal tracts (`SOPRAN`, `ALTO`, `TENOR`, `BASS`, `CHILD`, `ROBOT`, `CYBRG`).
  - **`GR_BROWSE` (`13` Rows on `480×360`):** Expanded preset browser viewport density to `13` visible rows in `480×360` widescreen mode.
  - **`26` ARP Modes (`STRUM`, `ROAM` & `8 Arp Snapshots`):** Added `AM_STRUM` (velocity-sensitive strum via Mod Wheel `CC1` / Aftertouch) for `26` total ARP modes, `ROAM` octave/inversion wandering, and `8 Arp Snapshots` (`UL_ARP_SNAP_N = 8`, recall/save via `CC89`/`CC90` or `ARP PRO`).
- **Lote 5 (`5A`/`5B`/`5C` — Custom Wavetable Drawing, `7` VA PRO Filters, `TAPE MOT`, `FAVS 1-8` & `HYPER8 Kernel`):**
  - **`EDIT > WAVE+` (`WaveDraw` / `SpecDraw`):** Draw custom `32`-sample Catmull-Rom waveforms (`WaveDraw`) or `16`-harmonic additive spectra (`SpecDraw`) directly on screen (`ED_CRV 107`).
  - **`#56 VA PRO` (`7` Filter Models):** Added `COMB` (damped interpolated resonator comb) and `FORMNT` (3-band parallel vocal vowel morph) alongside the `5` WDF/ZDF models (`VP_FLT_N = 7`, `ED_CRV 106`).
  - **`SAVE > TAPE MOT` (4-Track A22 Motion Recorder):** Per-track synchronized knob & macro motion recorder across `4` lanes (`FILT`, `TIMB`, `MOD`, `FX`), `32` linearly interpolated steps across `1BAR` (`16`), `2BAR` (`32`), or `4BAR` (`64` sub-sampled), and `ED_CRV 111`.
  - **`SAVE > WAYPNTS` (`FAVS 1-8`) & `#55 HYPER8` Kernel (`K-FOLD`/`K-HYPR`):** Added `FAVS 1-8` instant `4×2` snapshot pad matrix inside `WAYPNTS` (`ED_CRV 108` sub-ops `10..12`), and upgraded `#55 HYPER8` Kernel with `K-FOLD` (`H8W_KFOLD`), `K-HYPR` (`H8W_KHYPR`), and tanh cross-feedback (`BITE/FB`).

---

## 37. FrankenLucca Unleashed v0.60: Workstation ED_CRV 112, Anti-Click DSP & SBC Roadmap

- **Rebrand & Storage Migration (`FrankenLucca Unleashed v0.60` + `FrankenLucca Studio 0.6.0+`):**
  - Rebranded the fantasy CFW to **FrankenLucca Unleashed** (`v0.60`, `frankenlucca_unleashed-0.60.rfm1`, preserving its historical **Felucca 1.8.4** lineage) and paired it with the Android workstation host **FrankenLucca Studio (`0.6.0+`, `org.frankenlucca.studio`)** and the custom open-core mark (`docs/assets/frankenlucca-icon.svg`).
  - Standardized persistent `fs1` storage under **`/data/frankenlucca_unleashed/`** (automatically migrating existing `/data/felucca_unleashed/` preset, wavetable, tuning, sample, text, project, pattern, song, and `.syx` folders).
- **DSP Anti-Click, Calibration & Automated Stress Harness:**
  - **Voice Steal Micro-Fade (`voice_steal_fade`):** Voices stolen at full polyphony render a brief fade-out ramp into an isolated steal buffer before re-allocation, eliminating hard zero-crossing discontinuities.
  - **Audio-Side Parameter Snapshot Crossfades (`xf_snap`):** `track_preset_flush` and `mix_part_` snapshot `t->p[]`, `trim_off`, and `ul_dual_cfg[].eng` on the audio side during preset/engine crossfades (`xf_on`) so rapid switching never causes clicks or abrupt gain jumps.
  - **Soft-Knee FX Headroom & Calibration:** Applied `soft_knee` saturation across Chorus, Delay, and `BBD` paths (`fx.c`), calibrated **`FM6 PAD`** (`TRK_DEF`) and **`#51 PHYS 2`** loudness/stability, and added the **`tests/test_stress_chirps.c`** DSP stress/chirp/click/dropout verification suite.
- **Workstation Protocol (`ED_CRV op 112`, `tests/test_lote2_workstation_crv.c`):**
  - **Sub-op `0` (`K5..K8` Row-2 Knobs):** Routes hardware/touchscreen Row-2 knobs directly through shared `ul_edit_row2_knob(k, s)` with full parity against physical `[ARP] + K1..K4`.
  - **Sub-ops `1..2` (56-Engine Step & Direct Set):** Steps along `ENGINE_ORDER` (`< ENG | ENGINE | ENG >`) or sets `eng_id` directly for the 56-engine picker with `panic_req` and crossfade safety.
  - **Sub-ops `3..6` (`T1..T4`, `ARP LATCH`, `MUTATE`/`UNDO`, `TAP TEMPO`):** Switches active track (`song.sel` `0..3`), toggles `P_AHOLD` (`ARP LATCH`), triggers bounded Smart `MUTATE` or exact 1-slot `UNDO`, and feeds direct `TAP TEMPO` (`glo_tap` parity).
- **Hardware SBC Roadmap & GitHub Sync:**
  - **Medium Term (`Raspberry Pi 5` Native Target):** Port FrankenLucca Unleashed's real-time C/DSP engine directly to native Linux ARM64 on **Raspberry Pi 5** paired with a dedicated I2S/USB **DAC audio module** and **USB/UART DIN MIDI** interface.
  - **Long Term (`DIY Community MIDI Hardware Synthesizer`):** Evolve the firmware into the core OS/firmware of an open-hardware **DIY MIDI Hardware Synthesizer** built around Raspberry Pi or another community-supported SBC (physical encoders, high-res 4:3 screen, tactile keybed/pads, studio DAC, DIN MIDI I/O).
  - **GitHub `About` Sync (`tools/sync_github_about.py`):** Automatically parses `versions.lock.json`, `core.h`, `fx.c`, `seq.c`, `ul_vapro_wdf.h`, and `ul_view.h` to keep repository capability telemetry synchronized.

---

## 38. FrankenLucca Unleashed v0.70: `#57 SEEDS`, `HYPER8 DAHDSR`, `VA PRO ST-MRPH`, `GRNSM SFZ1`, `ED_CRV 113–115` & Native DAW Plugins

### 38.1 Engine `#57 SEEDS` — 4-Seed Waypoint Morph Synthesizer
Clean-room 16-voice polyphonic sub-oscillator synthesizer (`eng_seeds.c`, `ENGI_SEEDS = 57u`, bringing FrankenLucca Unleashed to **`57` selectable / `58` total engines** and **`57/57` Universal `INIT`**):
- **4 Waypoint States (`A -> B -> C -> D`) Scanned by `MORPH` (`K1`):** Smoothly interpolates seed frequency ratios, partial amplitudes, modulation depth, and filter color across 4 topological waypoints per voice.
- **4 Modulation Topologies (`TOPO`, `K2`):** **`ADD`** (harmonic partial additive blend), **`RM`** (ring-modulated seed pairs `S0*S1` & `S2*S3` + fundamental anchor), **`FM`** (exponential/phase FM cascade `S3 -> S2 -> S1 -> S0`), and **`HYBRD`** (coupled RM + FM + phase-sync hybrid matrix).
- **Sculpting & Sparkle Controls (`EDIT 1/2`):** **`SCATTR`** (`K3`, per-seed pitch/ratio scatter), **`DUST`** (`K4`, deterministic micro-impulse & noise sparkle resonator excitation), **`TONE`** (`K5`, key-tracked ZDF state-variable filter), **`RES`** (`K6`, nonlinear-damped resonance), **`FEEDB`** (`K7`, DC-blocked cross-seed feedback), and **`WAVE`** (`K8`, `SINE` / `TRI` / `SSAW` / `HARM` seed bank), paired with **`24` built-in musical presets** (`PAD`, `LEAD`, `PLUCK`, `KEYS`, `FX`, `BASS`, verified in `tests/test_seeds_unit.c`).

### 38.2 `#55 HYPER8` Per-Operator `DAHDSR` & `#56 VA PRO` `ST-MRPH` Filter
- **`#55 HYPER8` Per-Operator `DAHDSR`, Env Loop & Staircase Quantize (`eng_hyper8.c`, `ul_hyper8_state.h`):**
  - Inside `GR_H8_TMPL` Banks `3/4` & `4/4` (`H8 OP DAHDSR` / `ALL 8 OPS DAHDSR`), every one of the 8 operators gains **`DELAY`** (`0..127` → `0..2s` pre-attack silence gate), peak **`HOLD`** (`0..127` → `0..2s` sustain plateau before decay), **`ENV LOOP`** (`OFF`, **`STAGE`** `D -> A` loop, **`FULL`** `A..D` incl. Delay+Hold while gate is held), and **`ENV QUANT`** (`0 = OFF`, **`1..15`** discrete amplitude staircase steps). Legacy presets (`delay=0, hold=0, loop=0, quant=0`) remain bit-identical (`tests/test_hyper8_dahdsr.c`).
- **`#56 VA PRO` Filter #8 — `ST-MRPH` (`VP_FLT_STATE_MRPH`, `VP_FLT_N = 8`):**
  - Clean-room **2-pole / 4-pole TPT State-Variable Filter** (`ul_vapro_wdf.h`) with continuous angular morphing across **`LP -> BP -> HP -> NOTCH`** controlled by `wdf_bias` & `ftype` inside `VA PRO+` (`tests/test_vapro_unit.c`).

### 38.3 `#50 GRNSM` Clean-Room `.sfz` Multi-Sampling (`SFZ1`)
- **`.sfz` Multi-Sample Parser & WAV RIFF PCM Loader (`ul_multisample.h` / `ul_multisample.c`):**
  - Supports `<control> default_path=`, `<global>`, `<group>`, `<region>`, `sample=`, `lokey=`, `hikey=`, `pitch_keycenter=`, `lovel=`, `hivel=`, `loop_mode=` (`no_loop`, `loop_continuous`, `loop_sustain`, `one_shot`), `loop_start=`, `loop_end=`, `offset=`, `tune=` (cents), and `key=`.
  - Indexes up to **`32` key/velocity zones (`UL_SFZ_MAX_ZONES = 32`)** into a **`4 MiB` `.pool` PCM buffer** (`UL_SFZ_POOL_SAMPLES = 2,097,152` on host/RFM1/DAW/WASM; `64 KiB` safe fallback on embedded targets).
  - Load any `.sfz` instrument from `/data/frankenlucca_unleashed/samples/` in **`SAVE > FILES > SAMP`**: it asynchronously streams referenced WAV zones and selects **`SFZ1`** (`#12`, `GRN_SRC_N = 13`) inside **`#50 GRNSM`** across all 8 granular/sampler/stretch modes (`tests/test_lote3_sfz_smat.c`).

### 38.4 Workstation Telemetry, Compare A/B & Bulk SMAT (`ED_CRV ops 113–115`)
- **`ED_CRV op 113` (Active 8-Slot Telemetry):** Streams live track index, active engine, `ARP LATCH`, `Compare A/B` state, and the **8 active knob values + 6-char labels** (`ul_ws_telem_t`, 61-byte payload / 67-byte 7-bit SysEx framing) with `mode 0` (arm auto-push + query), `mode 1` (single query), and `mode 2` (disarm) via `ed_crv_telem_poll()`.
- **`ED_CRV op 114` (`Compare A/B` Per-Track Snapshot & Glitch-Free Toggle):** Stores an independent `.pool`-backed `A` snapshot per track (`p[]`, `eng_req`, `preset`, `duell`, `h8`, `vapro`, `fm6`, `lfo2`, `crv_filt`) via `mode 1` (save), `mode 2` (glitch-free A↔B swap with `panic_req` when engine/voice changes), and `mode 3` (discard), verified in `tests/test_lote1_telemetry_compare.c`.
- **`ED_CRV op 115` (`SMAT 40` Bulk Read/Write/Clear/Meta):** Exposes sub-ops `0 READ_RANGE` (`trk`, `start 0..39`, `count 1..40`), `1 WRITE_SLOT` (7-bit wire framing for `src`, `dst`, `curve`, `pol`, `amt_mag 0..100`, `amt_neg`, `bypass`), `2 CLEAR_TRK`, and `3 META_INFO` (`UL_SMAT_SLOTS`, `SM_SRC_N`, `SM_DST_N`, `SM_CRV_N`, `SM_POL_N`), verified in `tests/test_lote3_sfz_smat.c`.

### 38.5 Cross-Platform Native DAW Plugins (`VST3` + `CLAP` + `LV2`, `daw/`)
FrankenLucca Unleashed `v0.70` includes clean-room, zero-SDK-dependency native C/C++ plugin wrappers in [`daw/`](../daw/README.md) compiling the real-time 44.1 kHz DSP engine (`daw/src/fl_daw_core.c` + Mutable Instruments `mi_dsp`) without Emscripten:
- **Supported Plugin Formats & Output Bundles:**
  - **VST3 (`GPL-3.0-only` COM ABI):** `build/daw/FrankenLucca.vst3/Contents/<arch>-<os>/FrankenLucca.<vst3|so>` + `Contents/Resources/moduleinfo.json`.
  - **CLAP (`MIT` ABI + `GPL-3.0-only` core):** `build/daw/FrankenLucca.clap`.
  - **LV2 (`ISC` ABI + `GPL-3.0-only` core):** `build/daw/frankenlucca.lv2/frankenlucca.<dll|so>` + `manifest.ttl` + `frankenlucca.ttl`.
- **Target Platforms:** **Windows 11 (`x86_64-win`)** and **Linux (`x86_64-linux` & `aarch64-linux` Raspberry Pi 5)**.
- **DAW Integration Features:**
  - Automatic linear sample-rate resampling when the DAW runs at non-44.1 kHz rates (e.g., `48 kHz`, `96 kHz`).
  - **12 Host-Automatable Parameters (`fl_daw_core.h`):** 8 Hardware Macros (`MACRO0..MACRO7` mapped to `CC 56..63`), `TRACK` (`0..3`), `ENGINE` (`0..57`), `MASTER` (`0..1023`), and `BPM` (`40..240`).
  - Full MIDI Note On/Off, Polyphonic Aftertouch, Pitch Bend, full `ED_CRV` SysEx routing (including `ops 112–115`), full `.f11` project & `.u1p` preset state serialization, and `240×180` / `480×360` RGB565 framebuffer render hook.
- **Build & Validate:**
  ```sh
  cmake -S daw -B build/daw
  cmake --build build/daw
  ctest --test-dir build/daw --output-on-failure
  ```
