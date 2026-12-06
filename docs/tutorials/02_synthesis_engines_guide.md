# Tutorial 02 — Master Guide to All 57 Synthesis Engines

**FrankenLucca Unleashed (`v0.70`)** (running inside **FrankenLucca Studio `0.7.0+`**, `org.frankenlucca.studio`, and natively as **VST3 / CLAP / LV2** DAW plugins) includes **57 selectable engines (`58` total)** (13 stock engines + `ADPCM` + 43 Unleashed engines culminating in **`#53 SURGE`**, **`#54 VOX SING`**, **`#55 HYPER8`**, **`#56 VA PRO`**, and **`#57 SEEDS`**) sharing a **32-voice dynamic pool**, plus a **True Dual-Engine (`ENG B`)** system that layers or cross-modulates a second synthesis engine per voice on top of *any* of the 57 engines. Switch engines at any time using the **`< ENG | ENGINE | ENG >`** control strip and **57-engine picker** (`ED_CRV op 112`) or `SAVE > PRESETS`!

---

## 1. The 6 Engine Families (`ENGINE_ORDER`)

In `SAVE > PRESETS` or when holding `EDIT`, engines are organized cleanly by sonic family:

### Family 1 — Classic Analog & Virtual Analog (`14` engines)
- **`VA PRO` (`#56` — *v0.40–v0.70*):** 16-voice nonlinear analog modeling engine powered by Wave Digital Filters (**WDF**), RK2/ZDF, and TPT topologies with **8 switchable filter models** (**`WDF-LAD`**, **`DIODE`**, **`K35-SK`**, **`OB-OTA`**, **`WDF-LP12`**, **`COMB`** resonator, **`FORMNT`** 3-band vocal vowel filter, plus `v0.70`'s clean-room **`ST-MRPH`** 2p/4p TPT State-Variable filter with continuous `LP -> BP -> HP -> NOTCH` morph), self-oscillation, thermal drift, asym bias/drive, `24` open-source presets, and deep **`EDIT > VA PRO+`** screen (`ED_CRV 106`).
- **`ANALOG` (`48` OSS Presets in `v0.50`):** Expanded from 12 stock patches to **48 open-source presets** across Leads, Basses, Pads/Strings, Brass/Keys & Plucks, paired with **`EDIT > FILTER`** live interactive **Bode magnitude graph** (`LP` / `BP` / `HP`).
- **`P600` (`#48`, Guru-600):** Authentic **Prophet-600** emulation (dual VCO CEM3340, 4-pole Curtis CEM3372 ladder filter, Poly-Mod, 255 factory slots & `.syx` import/export).
- **`P5 REV4` (`#32`, Saadet):** Authentic **Prophet-5 Rev 4** with switchable **`SSI` (Rev 1/2)** vs **`CURTIS` (Rev 3/4)** filters at 2× oversampling, thermal drift (`VINTAGE`), and true filter self-oscillation.
- **`RODEO` (`#44`, Stallion):** Inspired by **Oberheim OB-Xa / OB-8** (32 voices, Hard Sync, linear X-Mod, 6-mode Simper SVF with self-oscillation at `RES 124..127`).
- **`MARE` (`#45`, Stallion):** Inspired by **Moog Matriarch** (4 VCOs per voice, dual stereo TPT ladder `SPACE`/`SPLT`, and paraphonic chords).
- **`SEM` (`#41`, Caravel):** Oberheim SEM dual oscillator with continuous variable **`STATE`** (`LP ↔ NOTCH ↔ HP`) filter.
- **`HADES` (`#42`, Caravel):** Dreadbox Hades-inspired bass/lead with 2 frequency-divider sub-oscillators, 3-pole `18 dB/oct` LP, `120 Hz` `BODY`, and drive.
- **`STRINGS`, `ENSEMB`:** Moved into Family 3 (`WT/VEC`) in `v0.40` so every `HOLD + EDIT` family stays `<= 14` engines (`INIT`/`CLEAN` never collide).
- **`JUNO`, `PROPHET`, `CS80`, `SUPER`, `ACID`:** Calibrated analog polysynths and acid 303 basslines.

### Family 2 — Multi-Algo Hybrid, FM & Phase
- **`SURGE` (`#53` — *Surge XT Suite S2–S5*):** 16-voice hybrid synthesizer with **6 core synthesis modes** inspired by Surge XT (`CLAS` saw/pulse morph + unison spread, `MODRN` PolyBLEP hard sync + sub, `WINDW` formant window wavetables, `ALIAS` quantized metallic waves, `FM3` 3-op linear/feedback FM, `WTBL` 4-frame spectral morph) + ZDF Simper SVF and **120 built-in presets** (including 92 audio-audited Surge XT Factory patches). Load hundreds more `SX_*.u1p` presets effortlessly via **`SAVE > FILES > PRST`**!
- **`FMX` (`#46`, Stallion):** **6-operator** multi-wave `PM`/`FM`/`RING` synthesizer with **10 waveforms** and **40 algorithms**.
- **`HYPER8` (`#55` — *Lote L3 + v0.50 Kernel + v0.70 DAHDSR*):** 16-voice **8-operator** phase/frequency/pulse-width/hard-sync/CZ-PD synthesizer featuring **32 factory algorithms**, continuous **8-slot `Algo Morph` (`MORPH`)**, Odin/Iridium-inspired **`K-FOLD` / `K-HYPR` kernel wavefolding & cross-feedback (`BITE/FB`)**, per-operator **`DAHDSR`** envelopes (`DELAY` `0..2s`, peak `HOLD` `0..2s`, `OFF`/`STAGE`/`FULL` envelope looping, and `1..15` amplitude `Quantize` inside `GR_H8_TMPL` Banks `3/4` & `4/4`), global **Operator Env Level/Time Bias (`E.LVL` / `E.TIM`)**, a customizable **8×8 Free Matrix + Direct Out** (`ED_CRV 75`), calibrated presets, and **`EDIT > H8 MACRO`** (`8` curated macro templates × `5` pots).
- **`HYBRID` (`#47`, Stallion):** **3 oscillators × 10 modes**, dual filter (incl. ladder), 16-slot matrix, and 4 macros.
- **`FM6`:** DX7-compatible 6-op FM with **FuMi-1 Japanese** + **ZEN-1** packs, 32-slot `.syx` VMEM user bank, and `v0.60` calibrated default **`FM6 PAD`** on Track 2.
- **`CZ`, `TONE`, `PHASE`, `TRIO`, `WHEEL`:** Phase distortion, 3-op FM, and drawbar organ engines.

### Family 3 — Wavetables, Hybrid, Additive & Retro-Digital (`14` engines)
- **`SEEDS` (`#57` — *v0.70*):** Clean-room 16-voice **4-Seed Waypoint Morph Synthesizer** morphing 4 sub-oscillator seeds (`S0..S3`) via **`MORPH`** across 4 topological waypoints (`A -> B -> C -> D`) with **4 Modulation Topologies (`TOPO`)**: **`ADD`** (harmonic additive), **`RM`** (ring-mod pairs), **`FM`** (4-seed FM cascade), and **`HYBRD`** (coupled RM + FM + phase-sync matrix), plus per-seed **`SCATTR`**, deterministic **`DUST`** sparkle excitation, key-tracked ZDF SVF (**`TONE`** / **`RES`**), DC-blocked **`FEEDB`**, **`4` seed waveforms** (`SINE`, `TRI`, `SSAW`, `HARM`), and **`24` built-in presets** + Universal `INIT`.
- **`WAVE` (`#29`, Super-PPG+ & Surge XT GPL-3.0 — *v0.40 + v0.50*):** Upgraded to **`32` open-source wavetables** (`8` legacy + `8` procedural PPG + `16` Surge XT `GPL-3.0`) and **`61` presets** (`0..34` preserving legacy zero-config parity), featuring **`SMOOTH` / `PPG STEP` / `ZC-MORPH` / `UPPER+SUB`** scan modes, **5 spectral warps**, sub-to-pos audio-rate FM, **`PPG-24dB` / `DIODE`** ladder filters, **`EDIT > WAVE+`** (`3D` waterfall, 16-band harmonics & touch scrub), and **`v0.50` `WaveDraw` (`32`-sample) / `SpecDraw` (`16`-harmonic) touchscreen painters** (`PG 3..4`)!
- **`DWAVE` (`#49`, DUELL):** **26 mathematical band-limited harmonic wavetables** (`0..25`), **3 manual `USR1..USR3` slots** (`26..28`), plus an **extended `192`-slot `/data/wavetables/` RAM bank (`29..220`)** automatically populated with Surge XT **`"vawt"` (`int16`/`float32`)** `.wt` or `.wav` files (all **177 `.wt`** wavetables from `data_pack/` fit right in memory!), complete with `BEND`, PolyBLEP `SYNC`, and `STEPS`.
- **`ADDTV` (`#33`, Quantum):** 32-voice **8-partial additive synth** with spectral profiles, inharmonic `STRC`, and independent per-partial decay.
- **`WSEQ`, `VECTOR`, `VPS`, `TERRAIN`, `SID`, `LOFI`, `STRINGS`, `ENSEMB`:** Wave sequencing, 4-corner vector morphing, Wave Terrain, reSID 6581/8580, and ensemble string machines.

### Family 4 — Physical Modeling & Mutable Instruments Quintet
- **`PHYS 2` (`#51 WGUIDE`):** 8-voice waveguide engine (calibrated in `v0.60`) with acoustic **`BODY`** & **`SYMP`** sympathetic strings across 4 real physical models:
  - **`STRBOW`:** Continuous Helmholtz stick-slip bowed string (`SOLO CELO`, `VIOLN BOW`, `ERHU SILK`).
  - **`AIRJET`:** Nonlinear blown flute/pipe (`SHAKUHACH`, `CONCRT FL`, `BAMBOO PP`).
  - **`PLUCK+`:** Stiff dispersive plucked string + pickup comb (`12-STRING`, `SITAR SYM`, `HARPSCHRD`).
  - **`BARBEL`:** Coupled mallet + 4 inharmonic modal bars (`MARIMBA W`, `GAMELAN 2`, `TUBL BELL`, `TIBET BWL`).
- **`PHYS` (`#9`):** Original physical engine preserved 100% + Stallion bank.
- **`PRISM` (`#35`):** All **24 official Mutable Instruments Plaits** models (`VA`, `WAVE` 8×8, `FM6 A/B/C`, `SWARM`, `CHORD`, `SPECH`, etc.).
- **`MACRO` (`#38`):** All **48 Mutable Instruments Braids** shapes at 2× oversampling (`88.2 kHz → 44.1 kHz`).
- **`ELEM` (`#36`):** Modal **MI Elements** exciters + 8-voice polyphonic *Ominous* synth.
- **`RINGS` (`#37`):** All **6 official MI Rings** resonator modes + reverb.
- **`BEADS` (`#39`):** Hidden **12-bank MI Beads Wavetable Granular Synth** across 4 bit-depth qualities (`4BIT..16BT`).
- **`PLAITS` (`#25`):** 4 fast fixed-point Plaits models.

### Family 5 — Vocal, Granular, Samplers & Noise
- **`VOX PRO` (`#52 FOF`):** 12-voice vocal synthesizer combining pitch-synchronous **FOF wavelets** + **5-formant filter bank**, transient consonants (`CONS`), nasal coupling (`NASAL`), Tuvan throat subharmonics (`GROWL`), stereo `CHOIR`, and automatic diphthong `GLIDE` across **7 vocal tracts** (`SOPRAN`, `ALTO`, `TENOR`, `BASS`, `CHILD`, `ROBOT`, `CYBRG`).
- **`VOX SING` (`#54` — *Lote L2*):** Polyphonic **Text-to-Singing** formant + FOF synthesizer that sings short Spanish or English phrases (**up to 60 characters**), complete with bilingual G2P hyphen/phoneme parsing, 4 progression modes (`SYLL`, `PHON`, `WORD`, `AUTO` tempo-synced), ~25 ms chord unison lock, in-device 60-character editor (**`SAVE > FILES > TXT > * [EDIT TEXT]`**), `/data/text/*.txt` file loading, and `.u1p` `'SGTX'` phrase trailers.
- **`VOICE` (`#5`):** Original 3-formant synth preserved + Stallion bank.
- **`GRNSM` (`#50 GrainSampler` — *v0.23–v0.70*):** 32-voice, **8-mode** sampler/granular/WSOLA time-stretch engine (`SAMPLE`, `SCAN`, `CLOUD`, `HIT`, `FREEZE`, `SPLAT`, `STRTCH`, `LIVEIN` over host `ain1`) with `7` ROM sets + **`USR1..USR4`** loaded from `/data/samples/*.wav` + **`v0.70` clean-room `.sfz` multi-sampling (`SFZ1`)** supporting up to **32 key/velocity zones** (`lokey`/`hikey`/`lovel`/`hivel`/`pitch_keycenter`/`loop_mode`/`offset`/`tune`) inside a `4 MiB` `.pool` PCM bank.
- **`SAMPLE`, `ADPCM`, `SLICE`, `GRAIN`, `STRETCH`, `DRONE`, `NOISE`:** Multi-zone samplers, PaulStretch FFT, and coupled drone networks.

### Family 6 — Percussion (`DRUM`, `DRUM-X`, `HEX`)
- **`DRUM` (`#10`):** 44 8-lane GM kits (808/909/X0X/Kawa/Plaits), per-lane **`LANE MIX`**, and custom **`KIT USR`**.
- **`DRUM-X` (`#34`):** 12 kits continuously morphable between **Kit A ↔ Kit B**.
- **`HEX` (`#40`):** Erica Synths LXR-02 inspired 8-lane digital drum synthesizer with transient clicks (`SNAP`), SVF, drive, and bitcrush.

---

## 2. True Dual-Engine Architecture (`EDIT > DUAL ENG`)

Open **`EDIT > DUAL ENG`** to inspect the redesigned dual-oscillator routing diagram and waveform scopes! Pair `ENG A` with **`ENG B`** (`VA`, `WTBL`, `FM2`, `PLCK`, `PRSM`, `SAWS`, `NOIS`) on any track via **5 audio-rate topologies**:
1. **`LYR` (`A + B`):** Balanced parallel layering with live crossfade meter.
2. **`FLTFM` (`B->FLT`):** Audio-rate filter cutoff modulation from `ENG B`.
3. **`XFM` (`B<>PM`):** True sample-by-sample through-zero phase cross-modulation.
4. **`WRPS` (`WARP X`):** Wavefolder & ring-mod multiplier kernels (`MI Warps`).
5. **`VLKY` (`VEL/KY`):** Dynamic mix/crossfade driven by MIDI velocity or key pitch (`XMOD`).

> **Tip:** Search **`U L`** or **`S X`** in **`SAVE > PRST FIND`** to explore **34 `"UL ..."` + 10 `"SX ..."` Showcase patches**, browse **120 presets** in `#53 SURGE`, or use **`SAVE > FILES > PRST`** (`[ALL:... PRST]`) for the full 611-preset Surge XT library!
