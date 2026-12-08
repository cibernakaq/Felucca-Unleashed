<img src="docs/assets/frankenlucca-icon.svg" width="96" align="right" alt="FrankenLucca Unleashed icon" />

# FrankenLucca Unleashed

[![Version: v2.60](https://img.shields.io/badge/version-v2.60-brightgreen.svg)](#development-status)
[![License: GPL-3.0-only](https://img.shields.io/badge/license-GPL--3.0--only-blue.svg)](LICENSE)
[![Target: FrankenLucca Studio 2.6.0+ (Android)](https://img.shields.io/badge/target-FrankenLucca%20Studio%202.6.0%2B%20(Android)-brightgreen.svg)](#target-platform--requirements)

**FrankenLucca Unleashed** (`v2.60`) is an **Open Source multi-engine workstation synthesizer** forked from [Felucca 1.8.4](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments). Built around a pure **Native Bundle** architecture (`libfm1core_frankenlucca.so` `float32` ARM64 Multi-Core + **Universal `ULP2`/`ULB2` 21-category preset library** + **Reimplemented Dual-Scene `#53 SURGE v2`** + **Deep Bidirectional Novation Launchkey 49 MK4 Workstation Bridge** + Google AI Edge `LiteRT 2.4.1` Qualcomm QNN Hexagon HTP embedded directly inside **FrankenLucca Studio `2.6.0`**, zero-SDK **`VST3` / `CLAP` / `LV2`** DAW plugins, and **2027+ ARM64 SBC** CMake targets), alongside a turbo **`480×360` WebAssembly Workstation `/demo/`** (`-O3 -msimd128`, live Mic-In, drag-and-drop `.mid`/`.sf2`/`.wav`/`.mp3`/`.flac`/`.ogg`/`.wt`, `128 MiB` heap), a **Multi-ABI Plugdata (`hvcc`) & Faust (`.wasm`) MIDI/MPE Host**, and the complete **Surge XT Preset & Wavetable Ecosystem** (`641` Base patches + `221` `.wt` embedded, or **`3,563` patches + `1,097` `.wt` + `200` tunings** via the optional `29.04 MiB` Full Expansion Pack).

> **Mission — The "Accessible Flagship" / Poor Man's Dream Workstation:**
> Not every musician has the budget for multi-thousand-dollar boutique hardware flagships. **FrankenLucca Unleashed + FrankenLucca Studio** proves that anyone can build a deeply expressive, stage- and studio-ready multi-engine workstation using a capable **Android tablet** paired with a **value 3+ octave MIDI controller** (plug-and-play auto-mapping for **Novation Launchkey MK4**, **Arturia MiniLab 37 / KeyLab Essential**, **Akai MPK**, **M-Audio Oxygen Pro**, **Nektar Impact**, and **Launchpad X**), powered 100% by **Open Source DSP** (`GPL-3.0-only` / `MIT` / `BSD-3` / `MPL-2.0` / `Apache-2.0`) and AI-assisted DSP engineering.

> **Documentation, Live Browser Demo & Showcase:**
> - Try the **[Live `480×360` WebAssembly Workstation Demo (`/demo/`)](https://cibernakaq.github.io/FrankenLucca/demo/)**, explore the **[Online Manuals & Tutorials Hub (`#docs`)](https://cibernakaq.github.io/FrankenLucca/#docs)**, **[Showcase (`site/`)](site/index.html)**, **[Open-Source Sustainability & 4 Funding Modes (`#support`)](https://cibernakaq.github.io/FrankenLucca/#support)**, **[User Manual](docs/MANUAL.md)**, **[`v2.60` Release Notes](docs/RELEASE-NOTES-v2.60.md)**, **[ARM64 SBC 2027+ Roadmap](docs/SBC-ARM64-PORT-2027.md)**, and **[Sound Design Cookbook Hub](docs/tutorials/cookbook/00_sound_design_cookbook_hub.md)**
> - Step-by-step **Tutorials (English)**:
>   - [Tutorial 01 — Getting Started, General Controls, Navigation & DAW Plugins](docs/tutorials/01_getting_started_controls.md)
>   - [Tutorial 02 — Synthesis Engines (Part 1): Classic Analog, FM/Organ & Wavetable](docs/tutorials/02_synthesis_engines_guide.md)
>   - [Tutorial 02b — Synthesis Engines (Part 2): Physical, Bioacoustic, Sample/Vocal & Drums](docs/tutorials/02b_synthesis_engines_physical_vocal_drums.md)
>   - [Tutorial 03 — Sound Sculpting: ZDF Filters, Envelopes, LFOs & Super-Matrix](docs/tutorials/03_sound_sculpting_filters_mod.md)
>   - [Tutorial 04 — Effects Chain (`FX`): Triple Inserts 1→2→3, Dual-BBD, Reverbs & Master Limiter](docs/tutorials/04_effects_audio_chain.md)
>   - [Tutorial 05 — Hybrid `Skiff + Tessera` Sequencer, Modern Arpeggiator & Live Performance](docs/tutorials/05_hybrid_sequencer_arp_live.md)
>   - [Tutorial 06 — Loading & Using the Surge XT & SoundFont `CC0 1.0` Data Packs on Android](docs/tutorials/06_surge_data_pack_guide.md)
>   - [Tutorial 07 — Spectral Wavetables, Bioacoustics, Physical Keys, Bass/Acid & Dark Ambient (`VITALIS`, `FAUNA`, `FRODHES`, `BS-MONO`, `GRIMM`, `B3`, `P600`)](docs/tutorials/07_spectral_wavetables_physical_dark_engines.md)
>   - [Tutorial 08 — Workstation Surfaces, MIDI Controllers, 4×4 RGB Pads, 1-Tap Reset & Tablet Benchmark](docs/tutorials/08_workstation_controllers_pads_reset_benchmark.md)
>   - [Tutorial 09 — Sound Lab, `VITALIS` Wavetable Creation, `FAUNA` & Live Workstation Workflow](docs/tutorials/09_sound_lab_vitalis_fauna_live_workflow.md)
>   - [Tutorial 10 — Bidirectional Standard MIDI File (`.mid`) Import & Export (`1 / 4 / 7+` Tracks & `16`-Ch GM Bus)](docs/tutorials/10_midi_file_import_export_guide.md)
>   - [Tutorial 11 — Ordered Installation, Setup & Verified Tablet Specs (`APK → Data Folder → Data Packs`)](docs/tutorials/11_installation_setup_order_guide.md)
>   - [Tutorial 12 — Complete 20-Band Vocoder Guide (`WAV` / `MP3` / `FLAC` / `OGG`, Live Tablet Mic & DAW Sidechain)](docs/tutorials/12_vocoder_wav_mp3_mic_sidechain_guide.md)
>   - [Tutorial 13 — Hexagon NPU AI, `Neural-INR` Wavetables & `NN-AMP`](docs/tutorials/13_hexagon_npu_neural_inr_ai_guide.md)
>   - [Tutorial 14 — `#68 MOSAIC`, `#69 ATTRACTOR`, `#70 SPECTRA` & Visual Renovation](docs/tutorials/14_mosaic_attractor_spectra_engines_guide.md)
>   - [Tutorial 15 — Pre-Compiled Plugdata (`hvcc`) & Faust (`.wasm`) MIDI Instruments](docs/tutorials/15_plugdata_hvcc_faust_wasm_guide.md)

---

## Visual Tour (`480×360` Native Dual-Pane UI & Android Tablet Workstation)

| FrankenLucca Studio Workstation (`WS`) | `4×4 RGB Pads` Pro Surface | Focused Controls View (`CTRL`) |
| :---: | :---: | :---: |
| ![Workstation view](docs/images/tablet_ws_home.png) | ![4x4 RGB Pads Pro](docs/images/tablet_pads_4x4.png) | ![Controls view](docs/images/tablet_ctrl_view.png) |

| Sound Lab (`MANUAL`, `Quick Recall 1–4`, `JUNO`, `VOICE ALLOC`) | `VITALIS` Visual Wavetable & Harmonic Studio | Android-Parity Browser Wasm Workstation (`/demo/`) |
| :---: | :---: | :---: |
| ![Tablet Sound Lab](docs/images/tablet_sound_lab.png) | ![Tablet Vitalis Wavetable Editor](docs/images/tablet_vitalis_wt.png) | ![Android-Parity Browser Wasm Workstation](docs/images/web_demo_ws_studio.png) |

| Universal 4-Column Preset Browser (`2,722`–`5,644` Presets) | `#53 SURGE v2` Dual-Scene Engine (`Sound Lab`) | `480×360` Hardware `PRESETS` (`2,143` + `ULB2`) |
| :---: | :---: | :---: |
| ![Universal Preset Browser](docs/images/tablet_preset_browser.png) | ![SURGE v2 Dual-Scene Tab](docs/images/tablet_surge_tab.png) | ![Hardware Presets View](docs/images/fw_save_presets.png) |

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
![Engine #61 VITALIS 480x360 Live Spectrum, Wave Lines, Harmonic Editor & Audio->WT](docs/images/fw_vitalis.png)
![Engine #61 VITALIS 3D-WT Waterfall & [W|3D|SP|XY]](docs/images/vitalis_3d_480.png)
![Engine #61 VITALIS Dual-Warp & Cubic Smooth](docs/images/vitalis_dual_480.png)
![Engine #67 NEURAL RTNeural DDSP & Hexagon Neural-INR](docs/images/fw_neural.png)
![Engine #68 MOSAIC Corpus Concatenative Scatter Map](docs/images/fw_mosaic.png)
![Engine #69 ATTRACTOR Chaotic ODE & CA Lattice](docs/images/fw_attractor.png)
![Engine #70 SPECTRA Sinusoidal + Bark Noise + Transient SMS](docs/images/fw_spectra.png)
![Engine #62 FAUNA Bioacoustic Syrinx & Vocal-Tract Physical Modeling](docs/images/fw_fauna.png)
![Engine #63 USER DSP Programmable Micro-DSP & Faust/Plugdata WASM](docs/images/userdsp_480.png)
![Engine #64 NOISE PRO Procedural Noise Synthesis (VELVET / PERLIN / RESO-3)](docs/images/fw_noisepro.png)
![FX DLY 3 RE-201 Space Echo](docs/images/fx_dly3_480.png)
![FX 20-Band Vocoder](docs/images/fx_vocod_480.png)
![FX MI FX Clouds/Beads](docs/images/fx_mifx_480.png)
![FX Master Warm Sat, BMONO & Peak-Hold Limiter](docs/images/fx_master_480.png)
![ARP 3 Oroshi & Ka-ta](docs/images/arp3_480.png)
![MENU 480x360 System & Display](docs/images/menu_480.png)
![NAME 480x360 QWERTY Touch Editor](docs/images/name_480.png)

---

## Open Source Workstation vs. Commercial Flagships

| Capability | Commercial Flagships (MiniFreak 49 / ASM Leviasynth / Iridium MK2) | FrankenLucca Unleashed (`Studio` + `DAW`, Open Source) |
| --- | --- | --- |
| **Polyphony & Multitimbrality** | 6–16 voices, mono/bi-timbral | **32 shared voices** (`23 ms` soft voice steal + per-voice DC clamp, `VOICE ALLOC` `STEAL`/`ACTIVE`, `VOICE SPREAD`), **4 independent parts** (`MONO` / 11-combo `LAYER` / `SPLIT` / `XFADE` / `DUEL` / `R-RBN` / `RND-R`) |
| **Sound Engines** | ~22 oscillator types (VA, FM, Karplus, speech, granular/kernel) | **70 selectable engines (`71` total incl. `#1 DIGITAL`)** across 6 families (`15+7+17+11+17+3`): **`#68 MOSAIC`** (Corpus Concatenative scatter), **`#69 ATTRACTOR`** (Lorenz/Chua/Rossler/Halvorsen + CA-R110/GRAY-RD), **`#70 SPECTRA`** (Sinusoidal + Bark Noise + Transient SMS), **`#65 PULSAR`** (Pulsar/FOF/VOSIM/Stoch-Mask), **`#66 SCANNED`** (64-node 2D touch-to-pluck membrane), **`#67 NEURAL`** (`RTNeural::ModelT` + `NRL_NEUR_WT` + `NRL_DDSP_PERC`), **`#56 VA PRO` Tri-VCO** (`3` VCOs + Pink/White Noise + FM/Ring X-Mod + `8` WDF/TPT filters, `36` presets), **`#64 NOISE PRO`** (`8` procedural noise topologies), **`#63 USER DSP`** (`.wasm` ABI via `tools/dsp2felucca.py`), **`#62 FAUNA`**, **`#61 VITALIS`** (256-pt IFFT + Dual-Warp + `[W|3D|SP|XY]`), **`#51 PHYS 2`** (`OCARNA`), **`#12 SAMPLE PRO`** (`.sf2`), **`#19 DRONE`**, **`#60 GRIMM`**, **`#59 BS-MONO`**, **`#58 FRODHES`**, + **Dual-Engine `ENG A + ENG B`** |
| **Preset Library** | ~256–512 slots | **2,143 audited preset slots (`2,081` factory slots across `NENGINES = 71`)** + **611 Surge XT Factory presets** across **15 `/data/presets/SX_*.u1p` banks** + **2nd Open-Source `CC0 1.0` SoundFont Data Pack (`19` `.sf2` + `3` `.sfz` instruments)** + **`177` `.wt` wavetables** + **`14` EN/ES `data_pack/text/*.txt` lyric files** + **`4` `.scl` + `2` `.kbm` tunings**, **Universal `INIT` (`70/70`)**, **zero `"INIT"` default boot rule**, **13-row `480×360` browser + `PRST FIND` + `Quick Recall 1–4` + `MANUAL`** |
| **Filters & Audio-Rate Mod** | Analog/digital SVF + basic FM | **8 `VA PRO` filters (`WDF-LAD`/`DIODE`/`K35-SK`/`OB-OTA`/`WDF-LP12`/`COMB`/`FORMNT`/`ST-MRPH`)**, **19-mode ZDF/Z-Plane `Twin Filter`**, **`DRAW FLT` 16-band drawable peaking EQ**, **`AUDIO FM` + 6-curve `DIGI FRM` (`FolderADAA`)**, **`VITALIS` Dual-Warp + `FM_OSC`/`RM_OSC`**, **`VOICE PRO`** |
| **Envelopes, LFOs & Matrix** | 1–6 ADSR/DAHDSR + Cycling Env + 2–6 LFO + 7–40 slot Matrix | **`ENV` + `#55 HYPER8` per-op `DAHDSR` + `ENV 2` + `CYCLE` + `Tides2` (kHz audio-rate) + 8-pt `MSEG` + `64-Step LFO` (`NOTE LOCK`) + `PERLIN` + `LORENZ` / `ROSSLER` Chaos + `PATH 2D` 16-node spline LFO + `KOMPLEX` 4D LFO + 40-slot Super-Matrix (`SMAT 40`, bulk `op 115`, `PATHX`/`PATHY`/`CHAOS`) + `WAYPNTS` + `H8 MACRO` + `Mutator` + `Compare A/B` (`op 114`) + MPE & Poly-AT** |
| **Effects & Sampling** | 3-slot insert FX + basic WAV playback | **3 serial Inserts (`50` FX incl. `CONVL` 8-IR, `MBSPLT` LR4/M-S, `NNTUBE` 2-layer tanh MLP, `USER`, `ORBIT360`, `TAPE+`/`ROTRY`/`EXCIT`/`OTT`/`WARPS`/`FREQS`/`PHAS8`/`MAXM`/`SCMP`) + `DLY` + `DLY 3` (`RE-201` 3-head Space Echo) + `17` stereo Reverbs + `FFT SPEC` (`128`-pt) + `Dual-BBD CHORUS` (`I/II/I+II`) + `20-Band Vocoder` + Master Bus w/ `peak-hold -2 dBFS` C1 soft-sat limiter + 16 `HOLD=FX` Pads (`op 117`) + `#50 GRNSM` `.sfz` (`32` zones)** |
| **Sequencer, DAW & Runtime** | 64-step seq + hardware-only or proprietary editor | **Native ARM64 Multi-Core (`NATIVE MC` `libfm1core_frankenlucca.so` `float32`, POSIX/futex workers + Big/Prime pinning) + `VST3`/`CLAP`/`LV2` DAW plugins + `2027+` ARM64 SBC (`platform/` + `CMakePresets.json`) + `Sound Lab` + Bidirectional `.mid` Import & Export + `16`-Ch GM Backing Bus (`ul_gm_bus`: 32-voice SoundFont PCM running in lockstep while keeping 4 live synth tracks `T1..T4`, `/data/soundfonts/gm_default.sf2`) + Turbo Browser Wasm `/demo/` (`-O3 -msimd128`, Mic-In, Drag-and-Drop `.mid/.sf2/.wav/.wt`) + `21` firmware palettes & `MENU > DISPLAY > TONE` + `SCENE MATRIX 4×4` + `512`-step `Skiff` + `13` `Tessera` generators + `26` ARP modes** |

---

## Core Architecture & Highlights

### 64 Selectable Synthesis Engines Across 6 Families (`65` Total Incl. `#1 DIGITAL`)
Every boot and every engine switch loads an expressive, clip-free showcase preset (`first_showcase_preset()`, zero `"INIT"` default patches; neutral `"INIT"` patches live cleanly in `CAT_INIT` / `LIST = INIT`):

1. **Family 1 — `VA/PLY` (15 engines):** `ANALOG` (48 OSS presets), **`VA PRO` (`#56`, Tri-VCO: 3 PolyBLEP/PolyBLAMP VCOs w/ independent `VCO2` shape/link, `VCO3` `-24..+24` st / `SUB-1` / `SUB-2`, simultaneous Pink/White noise, `X-MOD` FM/Ring, `8` WDF/TPT models incl. `ST-MRPH`, `VA PRO+` `PG 1..4`, `36` presets)**, `P5 REV4` (`#32`), `P600` (`#48`, Guru-600 1.5 w/ `PM D2` & `12/24 dB` ladder slope), `PROPHET`, `RODEO`, `MARE`, **`JUNO` (`#26`, VCA `ENV/GATE` + VCF `+`/`INV` + `LFO Delay` ramp + Dual-BBD stereo chorus `I/II/I+II` + calibrated exact Hz self-oscillation)**, `SEM`, `HADES`, `CS80`, `ACID`, **`BS-MONO` (`#59`, dual PolyBLEP DCOs + `K-WASUB` sub-osc + audio-rate Filter FM + 12/24 dB OTA/Diode ladder + `LFO GRD` wobble + `kwasub_voice_guard` anti-stuck-note protection)**, `SUPER`, `TRIO`.
2. **Family 2 — `FM/ORG` (7 engines):** `FM6` (DX7 6-op + FuMi-1 & ZEN-1 banks), `FMX` (`#46`), `HYPER8` (`#55`, 8-op w/ `K-FOLD`/`K-HYPR` kernel & per-op `DAHDSR`), `TONE`, `CZ`, `PHASE`, **`WHEEL` (`#7`, OrganVave B3: 32 authentic 9-drawbar registrations, multi-contact key-click, 9-stage Scanner Chorus/Vibrato `V1..V3`/`C1..C3`, and dual-rotor stereo Leslie)**.
3. **Family 3 — `WT/VEC` (15 engines):** `WAVE` (`#29`, 32 tables + `WaveDraw`/`SpecDraw`), `DWAVE` (`#49`, 26 harmonic tables + 192 `/data/wavetables/` `.wt` slots), `SURGE` (`#53`, 6 modes + 120 built-in presets), **`VITALIS` (`#61`, 16-voice clean-room Spectral Warping Wavetable synth w/ 8×8×64 harmonic banks, `USR1..USR4`, 256-pt Real IFFT, 8 spectral morphs, 9 wave warps + Dual-Warp `WARP B` & cubic smooth, audio-rate `FM_OSC`/`RM_OSC`, `1..8` unison, & `EDIT > VITALIS` `480×360` `Wave Lines` / `32` & `64`-bar `Harmonic Editor` / `Audio → WT`)**, `HYBRID`, `WSEQ`, `VECTOR`, `SEEDS` (`#57`, 4-seed `A->B->C->D` morph), `VPS`, `TERRAIN`, `STRINGS`, `ENSEMB`, `ADDTV`, `SID`, `LOFI`.
4. **Family 4 — `MI/PHY` (10 engines):** `PRISM` (24 MI Plaits models), `MACRO` (48 MI Braids shapes), `ELEM` (MI Elements + Ominous Voice), `RINGS` (6 MI Rings modes), `BEADS` (12-bank MI Beads granular), `PLAITS`, `PHYS`, **`PHYS 2` (`#51`, 5 waveguide & physical models `STRBOW`/`AIRJET`/`PLUCK+`/`BARBEL`/Helmholtz `OCARNA` vessel flute w/ edge-tone chiff & dual chamber + `32` presets incl. `6` Ocarina presets: `ALTO C OC`, `SOPRNO OC`, `BASS C OC`, `PRECOLUMB`, `DBL OCARN`, `FAIRYWIND`)**, **`FRODHES` (`#58`, 16-voice physical electric piano & tuned mallet: `MK1 TINE`, `DYNO`, `WURLI`, `VIBES`, `MARIMBA` w/ Hertzian hammer exciter, 4-mode asymmetric resonator, pickup bark & suitcase autopan)**, **`FAUNA` (`#62`, 16-voice clean-room bioacoustic physical modeling across `16` species & `32` presets: `SONGBIRD`, `CICADA`, `CRICKET`, `TREEFROG`, `BULLFROG`, `WOLF HWL`, `GROWL`, `CETACEAN`, `AYAYMAMA`, `OWL HOOT`, `BARN OWL`, `LION ROAR`, `BELLOW`, `BOVINE MOO`, `CANID BARK`, `BEE BUZZ` in `TUNED` & `BIO-CALL` modes)**.
5. **Family 5 — `SMP/VX` (14 engines):** **`SAMPLE` (`#12 SAMPLE` / `SAMPLE PRO`, 32-voice modernized engine w/ 4-pt Cubic Hermite Catmull-Rom interpolation, TSVF multimode filter, 64-sample raised-cosine loop crossfade, stereo `WID`, native SoundFont 2.04 `.sf2` + `.sfz` parser, `64` curated presets & 2nd Open-Source `CC0 1.0` SoundFont Data Pack `felucca_unleashed-soundfont_pack.zip` under `/data/soundfonts/` w/ graceful built-in CC0 fallback)**, `ADPCM`, `SLICE`, `GRAIN`, `STRETCH`, `GRNSM` (`#50`, 8 modes incl. `LIVEIN` & clean-room `.sfz` `SFZ1` multi-sampling up to 32 zones), `VOICE`, `VOX PRO` (`#52`, 5-formant FOF across **11 vocal tracts** `SOPRAN..SPECTR`), `VOX SING` (`#54`, 12-voice bilingual ES/EN singing + `14` `data_pack/text/*.txt` lyric files), **`DRONE` (`#19`, `8`-voice polyphonic per-voice coupled oscillator & Caravel `CELL` network w/ dynamic polyphony gain scaling)**, **`GRIMM` (`#60`, 12-voice dark ambient, dungeon synth & deathdream engine w/ `ABYSS`/`CRYPT`/`DREAM`/`CHOIR` modes, 3-band ghost-choir formants, vinyl/tape dust, wow/flutter tape saturator & 4-line cavernous FDN)**, `NOISE`, **`USER DSP` (`#63`, 32-voice programmable micro-DSP synth with 8 topologies `VA-FOLD`..`NOISRES`, 16 presets, ZDF SVF, & Faust/Plugdata `.wasm` ABI via `tools/dsp2felucca.py`)**, **`NOISE PRO` (`#64`, 32-voice procedural noise synthesizer with 8 algorithms `VELVET`, `PERLIN`, `WDF-NZ`, `RESO-3`, `SHPRD`, `CRACKL`, `BITGLCH`, `DUST3D` & `24` presets)**.
6. **Family 6 — `DRUMS` (3 engines):** `DRUM` (44 GM kits + `LANE MIX`), `DRUM-X` (12 A↔B morphable kits), `HEX` (LXR-02 derived 8-lane digital drum synth).

### Signal-Flow UI, `Sound Lab`, Hardware Palettes & Workstation Controls
- **Strict Left-to-Right Signal-Flow Navigation:** Turning `SELECT` steps cleanly across pages within each button group (`EDIT`, `ENV`, `LFO`, `FX`), while `GLO + SELECT` adjusts global `BPM` (`40..240`).
- **21 Hardware-Inspired Palettes (`UI_PALETTES`) & `MENU > DISPLAY > TONE`:** Switch LCD intensity between `FULL`, `SOFT` (studio default), and `NIGHT`, with **`FREAK`** (`UI_DEFAULT_INDEX`: matte charcoal + signal orange/cyan), **`LEVIA`** (dark teal-slate + luminous turquoise + amber), **`TITAN`** (satin slate-gray + amber/silver), and **`SOFT SLATE`** (`UI_SLATE_INDEX = 17`), paired with `Stellar Freak`, `Leviathan Teal`, and `Titanium MK2` chassis themes in FrankenLucca Studio.
### Voice, 64-Engine DSP Antialiasing & Live Browser Wasm Workstation
- **Voice, Modulation & Master Dynamics:** `23 ms` (`1024`-sample) soft voice steal crossfade + per-voice DC clamp, `VOICE ALLOC` (`STEAL` / `ACTIVE`), `VOICE SPREAD` (`0..100%`), **Constant-Power Stereo Panning (`ul_pan_q12`, `-3 dB` center, `L²+R²` constant)**, continuous smooth **`PERLIN`** LFO gradient noise, and a **`peak-hold -2 dBFS`** C1 soft-saturation output limiter.
- **64-Engine Wave 3 Frontier DSP (`test_dsp_aliasing_upgrade` 58/58 PASS, RMS Audit `0.1891`):** Integrates **`Signalsmith DSP`** (`8×8` Hadamard/Householder FDN Reverb & `RealFFT` Partitioned Convolution `IT_CONVL`), **`Signalsmith` phase-locked spectral `STFT` Stretch (`STRETCH`/`GRNSM`)**, **`chowdsp_wdf`** 12AX7 Triode NR Wave-Digital (`IT_NNTUBE`) + NR2 ZDF filters (`Ladder`, `Diode 303`, `K35`, `SEM`), **Vicanek/Orfanidis** matched-magnitude `DRAW FLT`, **ITU-R BS.1770-4 LUFS (`M`/`S`/`I`) + 4× HIIR `-1.0 dBTP` True-Peak Limiter**, **LR4** complementary Bass-Mono/Imaging, **Jiles-Atherton** hysteresis `TAPE+`, **NE570** BBD chorus, per-sample **TPT slew + `14-bit` float32 `p_f[]` + Analog RC envelopes**, **2× HIIR + ADAA2** across FM/VA/Phase/Surge/Drone, **7-level `DWAVE` mipmaps**, and **2nd-order Thiran dispersion** (`PHYS`/`PHYS 2`/`FRODHES` up to 24 modes).
- **All-64-Engine (`1,989` Audit Slots) RMS Balance (`tests/test_all64_rms_audit.c`):** Every selectable engine and built-in preset slot (`64` engines / `1,989` audit slots) is gain-calibrated for consistent headroom (`grand_avg_rms = 0.1891`, `0` silent engines, `0` NaNs, `0` clipping).
- **Turbo `480×360` WebAssembly Workstation Demo (`web/emu/`):** Built with Emscripten (`-O3 -msimd128 -fno-math-errno`, `128 MiB` heap, decoupled AudioWorklet & UI thread, `Lagrange4` 44.1 kHz resampling), running cleanly at **[`https://cibernakaq.github.io/FrankenLucca/demo/`](https://cibernakaq.github.io/FrankenLucca/demo/)** with live **Mic / Line-In monitoring (`#micInBtn`)**, **Drag-and-Drop / File Loading (`.mid`, `.sf2`, `.wav`, `.wt`)**, interactive `480×360` `touch1` LCD, **`KN1..K8`** (`PARAM 8 | MACROS 1–8`), **`KEYS | 2ROW | PADS | SKIFF`**, **`Stellar Freak` / `Leviathan Teal` / `Titanium MK2`** themes, and quick engine buttons (**`#56 VA PRO`**, **`#61 VITALIS`**, **`#62 FAUNA`**, **`#64 NOISE PRO`**).
- **Stage & Studio Control:** `Bank Select (CC 0/32) + Program Change (30 ms debounce)`, bidirectional **`14-bit NRPN`** (`CC 99/98/6/38`), **`TAKEOVER`** (`JOIN` / `JUMP`), **`MANUAL`** live-knob snapshot, **`Quick Recall 1–4`**, **`GLOBAL > AUTOSAVE`** (`MENU > SYSTEM > AUTOSAVE`), **`ROUTE_FOLW`** default MIDI routing, and 1-tap preset reset (`[ENV] + [HOME]` / `ED_CRV op 116`).
- **Full-Canvas `FX > FX` & `HOLD = FX` (`480×360`):**
  - **`FX > FX`:** Left pane renders 4 tall 24-segment vertical backlit LED faders (`DIST`, `CHOR`, `DLY`, `REV`) with touch drag; right pane displays the live **`FX SIGNAL CHAIN`** block diagram (`OSC -> INS1 -> INS2 -> INS3 -> SL/VC -> CHOR -> DLY -> REV -> AFTER -> MST`).
  - **`HOLD = FX`:** Left pane houses 16 **`PUNCH-IN FX`** touch pads (`F3 REPEAT 1/8` .. `G5 PITCH DIVE`) + `HOLD`/`LATCH`; right pane provides `T1..T4` `MUTE`/`SOLO`, live `D/C/E/R` send meters, `ALL FX OFF` panic, and intensity telemetry (`ED_CRV op 117` sync).
- **Space Echo `RE-201` Multi-Head Tape Curve (`FX > DLY 3`):** Physical 3-head spacing ratios (`1.00 : 1.94 : 2.91`), `12` head/spring combinations (`H1`..`ALL`), normalized multi-head gains, asymmetric tape saturation, and dual-rate flutter.

### Native ARM64 Multi-Core (`NATIVE MC`) + Native DAW Plugins + ARM64 SBC (`2027+`)
- **Android Workstation (`FrankenLucca Studio 2.6.0`, `org.frankenlucca.studio`):** Embeds the **`NATIVE MC` `float32` ARM64 Multi-Core engine (`libfm1core_frankenlucca.so`)** directly (up to 6 futex workers + Big/Prime core pinning + ADPF) with persistent `/data/frankenlucca_unleashed/` `fs1` storage, **Universal `ULP2`/`ULB2` 21-Category Preset Browser**, **Reimplemented Dual-Scene `#53 SURGE v2`**, **`Sound Lab`**, **Bidirectional `.mid` Import & Export Studio + `16`-Ch GM Backing Bus**, `4×4 RGB Pads`, and 8 controller profiles (incl. **Novation Launchkey 49 MK4 64-Pad / 9-Fader / 3-Bank Encoder / Touch-to-Peek / OLED Deep Bridge**). `wasm3` remains dedicated strictly to `#63 USER DSP` Plugdata & Faust `.wasm` instruments.
- **Native DAW & SBC Bundle (`daw/` & `platform/`):** Clean-room, zero-SDK-dependency C/C++ builds (`FrankenLucca-Unleashed-v2.10-native-daw-bundle.zip`) for **`FrankenLucca.vst3`**, **`FrankenLucca.clap`**, **`frankenlucca.lv2`**, and standalone POSIX ARM64 (`CMakePresets.json` `sbc-arm64-release` for 2027+ **Raspberry Pi 5** & SBC targets — see [`docs/SBC-ARM64-PORT-2027.md`](docs/SBC-ARM64-PORT-2027.md) and [`daw/README.md`](daw/README.md)).

---

## Custom Firmware Lineage & Open Source Debt

FrankenLucca Unleashed curates, harmonizes, and builds atop breakthroughs pioneered by the open-source M-VAVE FM-1 community and open-source DSP ecosystem (complete source attributions and licences are preserved in [CREDITS.md](CREDITS.md), [LICENSING.md](LICENSING.md), and [`LICENSES/`](LICENSES/)):

- **Core Architecture:** **[Felucca 1.8.4](https://github.com/hugelton/Felucca)** (Leo Kuroshita / Hügelton Instruments) provides the 4-track OS, audio/UI framework, and foundational engines; **Fune** & **FMini-1** explored the FM-1 community toolchain.
- **Deep Sequencer, Generative Suite & UI:** **Skiff (`v2.7.2`, `illuminus5`)** (`512`-step sequencer, ties, `FLAM`, `NUDGE`, `FREE TAKE`, `LANE MIX`, `SONG SND`, `T_TRK` colors), **Tessera (`v3.7.x`, `Rastapopolix`)** (`13` algorithmic generators, `61` scales, `CORDS` `TIDE`/`SWARM`, `LONG-FORM`, `TWID`/`TDRV`), **OPQuencer (`andrixb`)**, and **NanoFreak** (signal-flow UI ergonomics).
- **Synthesizers, Effects & Calibration:** **Mindlin-Laje syrinx ODEs (`birdsongs`) / Faust `physmodels.lib` / Andy Farnell bioacoustics** (`#62 FAUNA` clean-room inspiration), **Vital** (`mtytel/vital`, spectral wavetable morphing & visual editor concepts for `#61 VITALIS`), **Frodhes** (`leonardoMirabal/frodhes`, electric piano & mallet inspiration), **Bass-Something-2 / K-WASUB** (`imijes`, `Guizmoh`, bass/acid & anti-stuck-note concepts), **GRiMM** (`GRiMMBIENT/grimm`, dark ambient / ghost choir / FDN inspiration), **OrganVave B3** (drawbar/scanner/Leslie modeling), **DUELL (`v1.5.1`, `OSCILL/R`)**, **Guru-600 (`v1.4.2`/`1.5`, `MarcGoudy`)**, **Stallion (`v1.1`, `EberonLtd` / `zvenson` / `anonymousacademe`)**, **Saadet (`v1.1.0`, `keremimo`)** & clean-room **JN-80** concepts, **Caravel (`bonszaimusic`)**, **FuMi-1 (`cartesive`)**, **Quantum [GammaWave](https://github.com/Guillel51/Quantum-GammaWave)** (`Guillel51` / `fvalente` / `JIANT FM`), **Mutable Instruments (`Émilie Gillet` + `KARMA`)**, **Erica Synths `LXR-02` DSP**, **Surge XT (`sst-filters` / `sst-waveshapers` / `.wt` / Factory patches)**, and **Airwindows (`Chris Johnson`)**.

---

## Target Platform & Requirements

> [!IMPORTANT]
> **Fantasy Custom Firmware — NOT for physical M-VAVE FM-1 hardware.**
>
> FrankenLucca Unleashed exceeds physical M-VAVE FM-1 microcontroller RAM/flash limits (`32 MiB` memory space, 32-voice pool, 512-step sequencer, 4096-pt FFT, and stereo FDN/spectral DSP). For physical M-VAVE FM-1 hardware, use upstream [Felucca](https://github.com/hugelton/Felucca) or [Fune](https://github.com/hugelton/Fune).

- **Android Workstation Host:** **FrankenLucca Studio `2.1.0+`** (`org.frankenlucca.studio`, `versionCode >= 24`) bundling `libfm1core_frankenlucca.so` (`fm1core_audio_f32` native ARM64 Multi-Core engine, `fb1` `480×360`, `touch1`, `ain1`, `fs1` `/data/frankenlucca_unleashed/`, `ED_CRV 112–125`).
- **Desktop & SBC DAW Plugins (`daw/` & `platform/`):** Build **`FrankenLucca.vst3`**, **`FrankenLucca.clap`**, **`frankenlucca.lv2`**, and standalone ARM64 SBC targets via `cmake --preset sbc-arm64-release` for **Windows 11 (`x86_64`)** and **Linux (`x86_64` / `aarch64` Raspberry Pi 5)**.
- **Medium/Long-Term SBC Roadmap:** Native Linux ARM64 **Raspberry Pi 5** audio workstation and community open-hardware **DIY MIDI Hardware Synthesizer**.

---

## Development Status

**FrankenLucca Unleashed `v2.10`** ships with **64 selectable synthesis engines (`65` total incl. `#1 DIGITAL`)**, **1,989 audited preset slots** across all `64` engines (`grand_avg_rms = 0.1891`, `0` silent, `0` NaN, `0` clipping) (+ **611** external Surge XT `.u1p` presets, **177** `.wt` wavetables, **14** EN/ES `data_pack/text/*.txt` lyric files, and **19** `CC0 1.0` `.sf2` SoundFont 2.04 + **3** `.sfz` banks in `felucca_unleashed-soundfont_pack.zip`), **Wave 3 Frontier DSP (`Signalsmith` FDN8 / RealFFT Convolution / STFT Stretch, `chowdsp_wdf` 12AX7 & NR2 ZDF, Vicanek `DRAW FLT`, ITU-R BS.1770-4 LUFS + 4× `-1.0 dBTP` Limiter, Jiles-Atherton `TAPE+`, NE570 BBD, LR4 Imaging & `OTT`, per-sample TPT slew, 14-bit `p_f[]`, Analog RC envelopes, 2× HIIR/ADAA2, Thiran dispersion)**, **`480×360` Full-Height UI Overhaul (`CMMT` unlock, Scala cents, functional `LAND`/`EDIT`/`P5`/`ZDF` panels, `HOLD=EDIT` touch, unified theme palette)**, **Turbo `/demo/` WebAssembly**, and **Native DAW & 2027+ ARM64 SBC Bundle (`VST3` / `CLAP` / `LV2` + `platform/`)**.

See the **[Live Wasm Demo (`/demo/`)](https://cibernakaq.github.io/FrankenLucca/demo/)**, **[Online Manuals & Tutorials Hub (`#docs`)](https://cibernakaq.github.io/FrankenLucca/#docs)**, [site/index.html](site/index.html) (GitHub Pages showcase), [docs/MANUAL.md](docs/MANUAL.md), [docs/RELEASE-NOTES-v2.10.md](docs/RELEASE-NOTES-v2.10.md), [docs/SBC-ARM64-PORT-2027.md](docs/SBC-ARM64-PORT-2027.md), [Cookbook Hub](docs/tutorials/cookbook/00_sound_design_cookbook_hub.md), [daw/README.md](daw/README.md), and [`docs/tutorials/`](docs/tutorials/) for full user documentation.

---

## Open-Source Sustainability & Credits

FrankenLucca Unleashed is free software licensed under **[GPL-3.0-only](LICENSE)** — 100% of firmware, Android Studio, and DAW code remains unlocked with zero paywalls or subscriptions. Support ongoing DSP work via the **[4 Funding Modes (`#support`)](https://cibernakaq.github.io/FrankenLucca/#support)**:

1. **Direct Patronage:** Monthly or one-time backing via [GitHub Sponsors](https://github.com/sponsors/cibernakaq).
2. **Community Feature Bounties:** Transparent roadmap goals in [GitHub Discussions](https://github.com/cibernakaq/FrankenLucca/discussions).
3. **Optional Studio Sound Packs:** Curated banks & preset packs while keeping 100% of core code `GPL-3.0-only`.
4. **Corporate / Hardware Sponsorship:** Bronze, Silver & Gold partner tiers (`Ko-fi` and `Polar.sh` remain gated until creator accounts are verified).

Complete third-party notices, clean-room attributions, and licence texts are maintained in [CREDITS.md](CREDITS.md), [LICENSING.md](LICENSING.md), and [`LICENSES/`](LICENSES/).

M-VAVE and FM-1 are trademarks of their respective owners. FrankenLucca Unleashed is an independent open-source project and is not affiliated with, endorsed by, or supported by M-VAVE or Hügelton Instruments.
