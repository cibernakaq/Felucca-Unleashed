<img src="docs/assets/frankenlucca-icon.svg" width="96" align="right" alt="FrankenLucca Unleashed icon" />

# FrankenLucca Unleashed

[![Version: v0.80](https://img.shields.io/badge/version-v0.80-brightgreen.svg)](#development-status)
[![License: GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue.svg)](LICENSE)
[![Target: Remote FM-1 v0.8.0+ / FrankenLucca Studio (Android)](https://img.shields.io/badge/target-FrankenLucca%20Studio%20v0.8.0%2B%20(Android)-brightgreen.svg)](#target-platform--requirements)

**FrankenLucca Unleashed** (`v0.80`) is an **Open Source fantasy custom firmware** and multi-engine workstation synthesizer forked from [Felucca 1.8.4](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments). It runs inside **FrankenLucca Studio** (`org.frankenlucca.studio`, supporting both **Hybrid Native ARM64 Multi-Core `libfm1core_frankenlucca.so`** and portable **`.rfm1` WebAssembly cores**) on Android tablets and smartphones, as native **`VST3` / `CLAP` / `LV2`** DAW plugins (`daw/`), and targets standalone Linux ARM64 SBC hardware.

> **Mission — The "Accessible Flagship" / Poor Man's Dream Workstation:**
> Not every musician has the budget for multi-thousand-dollar boutique hardware flagships. **FrankenLucca Unleashed + FrankenLucca Studio** proves that anyone can build a deeply expressive, stage- and studio-ready multi-engine workstation using a capable **Android tablet** paired with a **value 3+ octave MIDI controller** (plug-and-play auto-mapping for **Novation Launchkey MK4**, **Arturia MiniLab 37 / KeyLab Essential**, **Akai MPK**, **M-Audio Oxygen Pro**, **Nektar Impact**, and **Launchpad X**), powered 100% by **Open Source DSP** (`GPL-3.0-only` / `MIT` / `MPL-2.0` / `Apache-2.0`) and AI-assisted DSP engineering.

> **Documentation & Tutorials:**
> - Read the complete **[FrankenLucca Unleashed User Manual](docs/MANUAL.md)** and **[`v0.80` Release Notes](docs/RELEASE-NOTES-0.80.md)**
> - Step-by-step **Tutorials (English)**:
>   - [Tutorial 01 — Getting Started, General Controls, Navigation & DAW Plugins](docs/tutorials/01_getting_started_controls.md)
>   - [Tutorial 02 — Master Guide to All 61 Synthesis Engines](docs/tutorials/02_synthesis_engines_guide.md)
>   - [Tutorial 03 — Sound Sculpting: ZDF Filters, Envelopes, LFOs & Super-Matrix](docs/tutorials/03_sound_sculpting_filters_mod.md)
>   - [Tutorial 04 — Effects Chain (`FX`): Triple Inserts 1→2→3, Reverbs, Delays & Master](docs/tutorials/04_effects_audio_chain.md)
>   - [Tutorial 05 — Hybrid `Skiff + Tessera` Sequencer, Modern Arpeggiator & Live](docs/tutorials/05_hybrid_sequencer_arp_live.md)
>   - [Tutorial 06 — Loading & Using the Surge XT Data Pack on FrankenLucca Studio (Android)](docs/tutorials/06_surge_data_pack_guide.md)
>   - [Tutorial 07 — Spectral Wavetables, Physical Keys, Bass/Acid & Dark Ambient (`VITALIS`, `FRODHES`, `BS-MONO`, `GRIMM`, `B3`, `P600`)](docs/tutorials/07_spectral_wavetables_physical_dark_engines.md)
>   - [Tutorial 08 — Workstation Surfaces, MIDI Controllers, 4×4 RGB Pads, 1-Tap Reset & Tablet Benchmark](docs/tutorials/08_workstation_controllers_pads_reset_benchmark.md)

---

## Visual Tour (`480×360` Native Dual-Pane UI & Android Tablet Workstation)

| FrankenLucca Studio Workstation (`WS`) | `4×4 RGB Pads` Pro Surface | Focused Controls View (`CTRL`) |
| :---: | :---: | :---: |
| ![Workstation view](docs/images/tablet_ws_home.png) | ![4x4 RGB Pads Pro](docs/images/tablet_pads_4x4.png) | ![Controls view](docs/images/tablet_ctrl_view.png) |

![Home Overview](docs/images/fw_home.png)
![4-Track Mixer](docs/images/fw_mixer.png)
![4-Timbral PARTS Performance](docs/images/fw_parts.png)
![EDIT FILTER Live Bode Curve](docs/images/fw_edit_filter.png)
![ENV Shaded Envelope](docs/images/fw_env.png)
![LFO 3D Lissajous & Routing](docs/images/fw_lfo.png)
![FX Vertical LED Faders & Signal Chain](docs/images/fw_fx.png)
![HOLD=FX 4x4 Punch-In FX & Track Sends](docs/images/fw_hold_fx.png)
![SEQ STEP Piano Roll & Velocity/Ratchet Lane](docs/images/fw_seq_step.png)
![SAVE PRESETS 13-Row Browser](docs/images/fw_save_presets.png)
![SAVE WAYPNTS 4-Corner Bilinear Morph](docs/images/fw_save_waypoints.png)
![Engine #58 FRODHES Physical Electric Piano](docs/images/fw_frodhes.png)
![Engine #59 BS-MONO Bass & Acid](docs/images/fw_bsmono.png)
![Engine #60 GRIMM Dark Ambient & Ghost Choir](docs/images/fw_grimm.png)
![Engine #61 VITALIS Spectral Warping Wavetable](docs/images/fw_vitalis.png)

---

## Open Source Workstation vs. Commercial Flagships

| Capability | Commercial Flagships (MiniFreak 49 / ASM Leviasynth / Iridium MK2) | FrankenLucca Unleashed (`Studio` + `DAW`, Open Source) |
| --- | --- | --- |
| **Polyphony & Multitimbrality** | 6–16 voices, mono/bi-timbral | **32 shared voices**, **4 independent parts** (`MONO` / 11-combo `LAYER` / `SPLIT` / `XFADE` / `DUEL` / `R-RBN` / `RND-R`) |
| **Sound Engines** | ~22 oscillator types (VA, FM, Karplus, speech, granular/kernel) | **61 selectable engines (`62` total)** across 6 families (`15+7+15+9+12+3`): **`#61 VITALIS`** (256-pt IFFT spectral wavetable), **`#60 GRIMM`** (dark choir/tape/FDN), **`#59 BS-MONO`** (dual DCO + `K-WASUB`), **`#58 FRODHES`** (physical tine/mallet), **`#57 SEEDS`**, **`#56 VA PRO`** (`8` WDF/TPT filters), **`#55 HYPER8`** (`8-Op` per-op `DAHDSR`), **`#54 VOX SING`**, **`#53 SURGE`**, **`#52 VOX PRO`**, **`#51 PHYS 2`**, **`#50 GRNSM`** (`.sfz` `SFZ1`), **`#49 DWAVE`**, **`#48 P600`** (`PM D2` + 12/24 dB slope), **`#7 WHEEL`** (OrganVave B3 + Leslie + Scanner), **`#29 WAVE`** (Super-PPG+), **`P5 REV4`**, **`RODEO`**, **`MARE`**, **`FMX`**, **`HYBRID`**, **MI `PRISM`/`MACRO`/`ELEM`/`RINGS`/`BEADS`**, **`HEX`**, + **Dual-Engine `ENG A + ENG B`** |
| **Preset Library** | ~256–512 slots | **1,807 built-in browsable presets across all `61` selectable engines** + **611 Surge XT Factory presets** across **15 `/data/presets/SX_*.u1p` (`ULB1`) banks** + **`177` `.wt` wavetables** + **`4` Scala `.scl` + `2` `.kbm` tunings** (`data_pack/`), **Universal `INIT` (`61/61`)**, **zero `"INIT"` default boot rule**, **13-row `480×360` browser + 4-char `PRST FIND` + `A-Z` sort** |
| **Filters & Audio-Rate Mod** | Analog/digital SVF + basic FM | **8 `VA PRO` filters (`WDF-LAD`/`DIODE`/`K35-SK`/`OB-OTA`/`WDF-LP12`/`COMB`/`FORMNT`/`ST-MRPH`)**, **19-mode ZDF/Z-Plane `Twin Filter`** (`8P-48`, `OBX12/24`, `K35`, `DIODE`, `ZPLAN`, `CWARP`/`RWARP`/`TRIPL`, `VOWEL`, `V.LPG`), **`AUDIO FM` + 6-curve `DIGI FRM` (`FolderADAA`)**, **`VOICE PRO`** |
| **Envelopes, LFOs & Matrix** | 1–6 ADSR/DAHDSR + Cycling Env + 2–6 LFO + 7–40 slot Matrix | **`ENV` + `#55 HYPER8` per-op `DAHDSR` (`Delay`, `Hold`, `STAGE`/`FULL` loop, `Quantize`) + `ENV 2` + `CYCLE` + `Tides2` (kHz audio-rate) + 8-pt `MSEG` + `64-Step LFO` (`NOTE LOCK`) + `KOMPLEX` 4D LFO (`FLAVOUR`) + 40-slot Super-Matrix (`SMAT 40`, bulk `op 115`) + `WAYPNTS` 4-corner morph + `H8 MACRO` + `Mutator` + `Compare A/B` (`op 114`) + MPE & Poly-AT** |
| **Effects & Sampling** | 3-slot insert FX + basic WAV playback | **3 serial Inserts (`46` FX incl. `ORBIT360`, `TAPE+`/`ROTRY`/`EXCIT`/`OTT`/`WARPS`/`FREQS`/`PHAS8`/`MAXM`/`SCMP`) + `DLY` + `DLY 3` (`RE-201` 3-head Space Echo curve) + `17` stereo Reverbs + `FFT SPEC` (`128`-pt analyzer) + `BBD CHORUS` + `20-Band Vocoder` + Master Bus + 16 `HOLD=FX` Pads (`op 117`) + `#50 GRNSM` `.sfz` (`SFZ1`, `32` zones)** |
| **Sequencer, DAW & Runtime** | 64-step seq + hardware-only or proprietary editor | **Hybrid Native ARM64 Multi-Core (`libfm1core_frankenlucca.so`) + `.rfm1` + `VST3`/`CLAP`/`LV2` DAW plugins + `480×360` touch UI (`touch1`) + `ED_CRV 112–117` + 1-Tap Reset (`[ENV]+[HOME]` / `op 116`) + `ROUTE_FOLW` (`Ch 1 -> T1..T4`) + `512`-step `Skiff` + `13` `Tessera` generators + `TAPE MOT` + `26` ARP modes** |

---

## Core Architecture & Highlights

### 61 Selectable Synthesis Engines Across 6 Families
Every boot and every engine switch loads an expressive, clip-free showcase preset (`first_showcase_preset()`, zero `"INIT"` default patches; neutral `"INIT"` patches live cleanly in `CAT_INIT` / `LIST = INIT`):

1. **Family 1 — `VA/PLY` (15 engines):** `ANALOG` (48 OSS presets), `VA PRO` (`#56`, 8 WDF/TPT models incl. `ST-MRPH`), `P5 REV4` (`#32`), `P600` (`#48`, Guru-600 1.5 w/ `PM D2` & `12/24 dB` ladder slope), `PROPHET`, `RODEO`, `MARE`, `JUNO`, `SEM`, `HADES`, `CS80`, `ACID`, **`BS-MONO` (`#59`, dual PolyBLEP DCOs + `K-WASUB` sub-osc + audio-rate Filter FM + 12/24 dB OTA/Diode ladder + `LFO GRD` wobble + `kwasub_voice_guard` anti-stuck-note protection)**, `SUPER`, `TRIO`.
2. **Family 2 — `FM/ORG` (7 engines):** `FM6` (DX7 6-op + FuMi-1 & ZEN-1 banks), `FMX` (`#46`), `HYPER8` (`#55`, 8-op w/ `K-FOLD`/`K-HYPR` kernel & per-op `DAHDSR`), `TONE`, `CZ`, `PHASE`, **`WHEEL` (`#7`, OrganVave B3: 32 authentic 9-drawbar registrations, multi-contact key-click, 9-stage Scanner Chorus/Vibrato `V1..V3`/`C1..C3`, and dual-rotor stereo Leslie)**.
3. **Family 3 — `WT/VEC` (15 engines):** `WAVE` (`#29`, 32 tables + `WaveDraw`/`SpecDraw`), `DWAVE` (`#49`, 26 harmonic tables + 192 `/data/wavetables/` `.wt` slots), `SURGE` (`#53`, 6 modes + 120 built-in presets), **`VITALIS` (`#61`, 16-voice clean-room Spectral Warping Wavetable synth w/ 8×8×64 harmonic banks, 256-pt Real IFFT, 8 spectral morphs, 7 wave warps, 1..8 unison & dedicated `EDIT > VITALIS` live spectrum/waveform canvas)**, `HYBRID`, `WSEQ`, `VECTOR`, `SEEDS` (`#57`, 4-seed `A->B->C->D` morph), `VPS`, `TERRAIN`, `STRINGS`, `ENSEMB`, `ADDTV`, `SID`, `LOFI`.
4. **Family 4 — `MI/PHY` (9 engines):** `PRISM` (24 MI Plaits models), `MACRO` (48 MI Braids shapes), `ELEM` (MI Elements + Ominous Voice), `RINGS` (6 MI Rings modes), `BEADS` (12-bank MI Beads granular), `PLAITS`, `PHYS`, `PHYS 2` (`#51`, waveguide `STRBOW`/`AIRJET`/`PLUCK+`/`BARBEL`), **`FRODHES` (`#58`, 16-voice physical electric piano & tuned mallet: `MK1 TINE`, `DYNO`, `WURLI`, `VIBES`, `MARIMBA` w/ Hertzian hammer exciter, 4-mode asymmetric resonator, pickup bark & suitcase autopan)**.
5. **Family 5 — `SMP/VX` (12 engines):** `SAMPLE`, `ADPCM`, `SLICE`, `GRAIN`, `STRETCH`, `GRNSM` (`#50`, 8 modes incl. `LIVEIN` & clean-room `.sfz` `SFZ1` multi-sampling up to 32 zones), `VOICE`, `VOX PRO` (`#52`, 5-formant FOF across 7 vocal tracts), `VOX SING` (`#54`, bilingual ES/EN singing), `DRONE`, **`GRIMM` (`#60`, 12-voice dark ambient, dungeon synth & deathdream engine w/ `ABYSS`/`CRYPT`/`DREAM`/`CHOIR` modes, 3-band ghost-choir formants, vinyl/tape dust, wow/flutter tape saturator & 4-line cavernous FDN)**, `NOISE`.
6. **Family 6 — `DRUMS` (3 engines):** `DRUM` (44 GM kits + `LANE MIX`), `DRUM-X` (12 A↔B morphable kits), `HEX` (LXR-02 derived 8-lane digital drum synth).

### Signal-Flow Page Ordering & `480×360` Interactive Surfaces
- **Strict Left-to-Right Signal-Flow Navigation:** Turning `SELECT` steps cleanly across pages within each button group (`EDIT`, `ENV`, `LFO`, `FX`), while `GLO + SELECT` adjusts global `BPM` (`40..240`).
- **Full-Canvas `FX > FX` & `HOLD = FX` (`480×360`):**
  - **`FX > FX`:** Left pane renders 4 tall 24-segment vertical backlit LED faders (`DIST`, `CHOR`, `DLY`, `REV`) with touch drag; right pane displays the live **`FX SIGNAL CHAIN`** block diagram (`OSC -> INS1 -> INS2 -> INS3 -> SL/VC -> CHOR -> DLY -> REV -> AFTER -> MST`).
  - **`HOLD = FX`:** Left pane houses 16 **`PUNCH-IN FX`** touch pads (`F3 REPEAT 1/8` .. `G5 PITCH DIVE`) + `HOLD`/`LATCH`; right pane provides `T1..T4` `MUTE`/`SOLO`, live `D/C/E/R` send meters, `ALL FX OFF` panic, and intensity telemetry (`ED_CRV op 117` sync).
- **Space Echo `RE-201` Multi-Head Tape Curve (`FX > DLY 3`):** Physical 3-head spacing ratios (`1.00 : 1.94 : 2.91`), `12` head/spring combinations (`H1`..`ALL`), normalized multi-head gains, asymmetric tape saturation, and dual-rate flutter.
- **`ROUTE_FOLW` Default MIDI Routing & 1-Tap Reset:** MIDI Channel 1 follows whichever active track (`T1..T4`) or `PARTS` layer/split is selected, while hardware **`[ENV] + [HOME]`** (or host **`RST`** via `ED_CRV op 116`) resets the current page, button family, or full track to its captured preset baseline with 1-step `UNDO`.

### Hybrid Native ARM64 Multi-Core + `.rfm1` + Native DAW Plugins
- **Android Workstation (`FrankenLucca Studio`, `org.frankenlucca.studio`):** Runs both the **Hybrid Native ARM64 Multi-Core (`libfm1core_frankenlucca.so`)** for ultra-low-latency multi-core DSP on Android tablets/phones and portable **`.rfm1` WebAssembly cores** with shared `/data/frankenlucca_unleashed/` `fs1` storage, `WS | CTRL` faceplate modes, `KEYS | 2ROW | PADS | SKIFF` playing surfaces, `4×4 RGB Pads`, 8 controller profiles, and built-in Tablet Stress Benchmarking.
- **Native DAW Plugins (`daw/`):** Clean-room, zero-SDK-dependency C/C++ builds for **`FrankenLucca.vst3`**, **`FrankenLucca.clap`**, and **`frankenlucca.lv2`** on **Windows 11 (`x86_64-win`)** and **Linux (`x86_64-linux` / `aarch64-linux` Raspberry Pi 5)**. See [`daw/README.md`](daw/README.md).

---

## Custom Firmware Lineage & Open Source Debt

FrankenLucca Unleashed curates, harmonizes, and builds atop breakthroughs pioneered by the open-source M-VAVE FM-1 community and open-source DSP ecosystem (complete source attributions and licences are preserved in [CREDITS.md](CREDITS.md), [LICENSING.md](LICENSING.md), and [`LICENSES/`](LICENSES/)):

- **Core Architecture:** **[Felucca 1.8.4](https://github.com/hugelton/Felucca)** (Leo Kuroshita / Hügelton Instruments) provides the 4-track OS, audio/UI framework, and foundational engines; **Fune** & **FMini-1** explored the FM-1 community toolchain.
- **Deep Sequencer, Generative Suite & UI:** **Skiff (`v2.7.2`, `illuminus5`)** (`512`-step sequencer, ties, `FLAM`, `NUDGE`, `FREE TAKE`, `LANE MIX`, `SONG SND`, `T_TRK` colors), **Tessera (`v3.7.x`, `Rastapopolix`)** (`13` algorithmic generators, `61` scales, `CORDS` `TIDE`/`SWARM`, `LONG-FORM`, `TWID`/`TDRV`), **OPQuencer (`andrixb`)**, and **NanoFreak** (signal-flow UI ergonomics).
- **Synthesizers, Effects & Calibration:** **Frodhes** (`leonardoMirabal/frodhes`, electric piano & mallet inspiration), **Bass-Something-2 / K-WASUB** (`imijes`, `Guizmoh`, bass/acid & anti-stuck-note concepts), **GRiMM** (`GRiMMBIENT/grimm`, dark ambient / ghost choir / FDN inspiration), **Vital** (`mtytel/vital`, spectral wavetable morphing concepts for `#61 VITALIS`), **OrganVave B3** (drawbar/scanner/Leslie modeling), **DUELL (`v1.5.1`, `OSCILL/R`)**, **Guru-600 (`v1.4.2`/`1.5`, `MarcGoudy`)**, **Stallion (`v1.1`, `EberonLtd` / `zvenson` / `anonymousacademe`)**, **Saadet (`keremimo`)**, **Caravel (`bonszaimusic`)**, **FuMi-1 (`cartesive`)**, **Quantum [GammaWave](https://github.com/Guillel51/Quantum-GammaWave)** (`Guillel51` / `fvalente` / `JIANT FM`), **Mutable Instruments (`Émilie Gillet` + `KARMA`)**, **Erica Synths `LXR-02` DSP**, **Surge XT (`sst-filters` / `sst-waveshapers` / `.wt` / Factory patches)**, and **Airwindows (`Chris Johnson`)**.

---

## Target Platform & Requirements

> [!IMPORTANT]
> **Fantasy Custom Firmware — NOT for physical M-VAVE FM-1 hardware.**
>
> FrankenLucca Unleashed exceeds physical M-VAVE FM-1 microcontroller RAM/flash limits (`32 MiB` memory space, 32-voice pool, 512-step sequencer, 4096-pt FFT, and stereo FDN/spectral DSP). For physical M-VAVE FM-1 hardware, use upstream [Felucca](https://github.com/hugelton/Felucca) or [Fune](https://github.com/hugelton/Fune).

- **Android Workstation Host:** **FrankenLucca Studio** (`org.frankenlucca.studio`, formerly Remote FM-1) running Hybrid Native ARM64 Multi-Core (`libfm1core_frankenlucca.so`) or `.rfm1` (`fb1` `480×360`, `touch1`, `ain1`, `fs1` `/data/frankenlucca_unleashed/`, `ED_CRV 112–117`).
- **Desktop & SBC DAW Plugins (`daw/`):** Build **`FrankenLucca.vst3`**, **`FrankenLucca.clap`**, and **`frankenlucca.lv2`** via `cmake -S daw -B build/daw && cmake --build build/daw` for **Windows 11 (`x86_64`)** and **Linux (`x86_64` / `aarch64` Raspberry Pi 5)**.
- **Medium/Long-Term SBC Roadmap:** Native Linux ARM64 **Raspberry Pi 5** audio workstation and community open-hardware **DIY MIDI Hardware Synthesizer**.

---

## Development Status

**FrankenLucca Unleashed** ships with **61 selectable synthesis engines (`62` total)**, **1,807 built-in browsable presets** (+ **611** external Surge XT `.u1p` presets and **177** `.wt` wavetables), **8 `VA PRO` WDF/TPT filters**, **19 Twin Filter modes**, **46 Insert FX**, **17 stereo Reverbs**, **26 ARP modes**, **512-step `Skiff + Tessera` hybrid sequencing**, **`480×360` widescreen `touch1` UI**, **Hybrid Native ARM64 Multi-Core + `.rfm1`**, and **native `VST3` / `CLAP` / `LV2` DAW plugins**.

See [docs/MANUAL.md](docs/MANUAL.md), [docs/RELEASE-NOTES-0.80.md](docs/RELEASE-NOTES-0.80.md), [daw/README.md](daw/README.md), and [`docs/tutorials/`](docs/tutorials/) for full user documentation.

---

## Credits & Licence

FrankenLucca Unleashed is free software licensed under **[GPL-3.0-only](LICENSE)**. Complete third-party notices, clean-room attributions, and licence texts are maintained in [CREDITS.md](CREDITS.md), [LICENSING.md](LICENSING.md), and [`LICENSES/`](LICENSES/).

M-VAVE and FM-1 are trademarks of their respective owners. FrankenLucca Unleashed is an independent open-source project and is not affiliated with, endorsed by, or supported by M-VAVE or Hügelton Instruments.
