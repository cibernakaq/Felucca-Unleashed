# Tutorial 07 — Spectral Wavetables, Physical Keys, Bass/Acid & Dark Ambient (`VITALIS`, `FRODHES`, `BS-MONO`, `GRIMM`, `B3`, `P600`)

This guide walks through sound design across FrankenLucca Unleashed's flagship spectral, physical electric piano, bass/acid, dark ambient, tonewheel organ, and poly-analog engines.

---

## 1. `#61 VITALIS` — Spectral Warping Wavetable Synthesizer

![Engine #61 VITALIS](../images/fw_vitalis.png)

**`#61 VITALIS`** is a clean-room 16-voice **Spectral Warping Wavetable Synthesizer** (inspired by Matt Tytel's Vital, written from first principles with zero external code). Instead of static wavetable playback, each voice synthesizes wavetable frames on the fly through a **256-point Real IFFT** with per-voice Nyquist harmonic band-limiting and click-free crossfading across **8 harmonic wavetable banks × 8 frames × 64 harmonics**.

### Core Controls (`EDIT 1` / `EDIT 2` & `EDIT > VITALIS`)
- **`FRAME` (`0..127`):** Scans continuously across the 64 morphable wavetable frames (8 banks × 8 frames).
- **`SPCT M` & `SPCT %` (8 Spectral Morph Modes):** Alters the harmonic spectrum in the frequency domain before the IFFT runs:
  1. **`NONE`:** Pure harmonic wavetable spectrum.
  2. **`VOCODE`:** Shifts even/odd harmonic formants and carves vocal-style spectral combs.
  3. **`FORMNT`:** Scales a pitch-locked spectral formant envelope across harmonics.
  4. **`HARM`:** Stretches harmonic spacing (`1×..3×`) for glassy overtones.
  5. **`INHARM`:** Introduces piano/bell partial dispersion stiffness.
  6. **`SMEAR`:** Blurs spectral magnitudes bidirectionally for atmospheric shimmer.
  7. **`PHASE`:** Applies magnitude-invariant allpass phase scatter (`PhaseDisperse`) for hollow/squelchy laser transients.
  8. **`SHEPRD`:** Continuously cycles octaves (`ShepardTone`) for endless rising/falling illusions.
- **`WARP M` & `WARP %` (7 Time-Domain Warp Modes):** Shapes the readout phase after the IFFT:
  - `NONE`, `SYNC` (`1×..6×` hard sync), `FM_SLF` (self-phase modulation), `BEND` (asymmetric midpoint bend), `SQUEEZ` (symmetric center squeeze), `PWM` (pulse-width phase compression), and `QUANT` (phase staircase quantization).
- **`UNISON` (`1..8`), `CUT` & `RES`:** Stacks up to 8 detuned unison voices with spectral warp spread through a nonlinear-damped key-tracked ZDF SVF.
- **Dedicated Visual Canvas (`EDIT > VITALIS`):** Displays a live **32-bin harmonic spectrum bar graph** above a real-time **64-point `WARPED WAVE` oscilloscope** (`UNI`, `FRM`, and active `SPCT/WARP` readout).
- **24 Built-In Presets:** Starts on showcase **`SPEC GLASS`** (`VITAL SAW`, `VOCOD CHOR`, `SHEPARD UP`, `NEURO GRWL`, `SMEAR MIST`, `ACID SQUEL`, etc.).

---

## 2. `#58 FRODHES` — Physical Electric Pianos & Tuned Mallets

![Engine #58 FRODHES](../images/fw_frodhes.png)

**`#58 FRODHES`** is a 16-voice zero-sample **Physical-Modeling Electric Piano & Tuned Mallet** synthesizer (inspired by `frodhes`). Every note excites an asymmetric 4-mode complex-phasor modal resonator via a velocity-dependent Hertzian felt/brass hammer, feeding a nonlinear magnetic/electrostatic pickup stage, key-tracked ZDF tone filter, and stereo suitcase tremolo/autopan.

### 5 Physical Models (`EDIT 1 > K1 MODEL`)
1. **`MK1 TINE`:** Warm Rhodes fork/tonebar resonance with bell tine attack (`SUITCASE`, `MK1 BARK`, `NEOSOUL`).
2. **`DYNO`:** Dyno-My-Piano scooped midrange with bright crystal overtones (`DYNO 80S`, `CHOR EP`, `GLASS DY`).
3. **`WURLI`:** 200A struck steel reed with mid-bark electrostatic pickup saturation (`WURLI200`, `SUPRTRMP`, `REED GRT`).
4. **`VIBES`:** Arch-tuned aluminum bars (`1:4:10` modal ratios) with motor-driven amplitude tremolo (`JAZZ VIB`, `SLOW VIB`).
5. **`MARIMBA`:** Rosewood bar overtones (`1:3.988:2.758:5.42`) with woody mallet transient (`ROSE MAR`, `BALAFON`).

- **Sculpting (`EDIT 1` / `EDIT 2`):** Shape **`HARD`** (hammer hardness), **`BELL`** (tine/overtone level), **`DECAY`** (modal ring time), **`TRM RT`** / **`TRM DP`** (mono vibraphone tremolo vs. suitcase L/R autopan), **`TONE`**, and **`DRIVE`** (asymmetric pickup bark) across **24 presets**.

---

## 3. `#59 BS-MONO` — Dual-DCO + `K-WASUB` Bass & Acid Synthesizer

![Engine #59 BS-MONO](../images/fw_bsmono.png)

**`#59 BS-MONO`** is an 8-voice mono/paraphonic **Bass & Acid** synthesizer (inspired by `bass-something-2` and `K-WASUB`), built around two band-limited PolyBLEP/PolyBLAMP DCOs, a dedicated sub-oscillator, audio-rate filter FM, and switchable 12/24 dB OTA & Diode ladder filters.

- **Oscillators & `K-WASUB` Sub (`EDIT 1`):**
  - **`WAVE`:** Continuously morphs DCOs across `Tri -> Saw -> Pulse -> PWM`.
  - **`DET/O2`:** Bipolar control spanning `-1` octave (`-64..-32`), negative detune + hard sync (`-31..-1`), classic Reese detune (`0..+31`), and `+7/+12` st fifth/octave intervals (`+32..+63`).
  - **`SUB` (`K-WASUB`):** Selects `OFF`, `-1 SIN/TRI/PLS/SAW`, or `-2 SIN/TRI/PLS/SAW`.
  - **`FLT FM`:** Routes DCO 2 at audio rate directly into the ladder filter cutoff.
- **Filter, Overdrive & Wobble (`EDIT 2`):**
  - **`CUT` & `RES`:** Key-tracked resonant ladder filter with bass compensation.
  - **`ACID/OD`:** Simultaneously drives analog input saturation and selects **24 dB OTA (`0..31`)**, **12 dB OTA (`32..63`)**, **24 dB Diode (`64..95`)**, or **12 dB Diode (`96..127`)** filter topologies.
  - **`LFO GRD`:** Tempo-synced LFO wobble (`OFF`, `1/1`, `1/2`, `1/2D`, `1/4`, `1/4T`, `1/4D`, `1/8`, `1/8T`, `1/16`, `1/16T`, `1/32`).
- **Stuck-Note Guard (`kwasub_voice_guard`):** Switching `VOICE` (`POLY`/`UNISON` → `MONO`/`LEGATO`) or changing transpose mid-note cleanly releases prior voices so basslines never hang.
- **24 Curated Presets:** `REESE 98`, `NEURO BS`, `WOB 1/8`, `KWASUB 8`, `808 SUB`, `ACID 303`, `DIODE SQ`, `BS2 SYNC`, and more.

---

## 4. `#60 GRIMM` — Dark Ambient, Dungeon Synth & Ghost-Choir Engine

![Engine #60 GRIMM](../images/fw_grimm.png)

**`#60 GRIMM`** is a 12-voice **Dark Ambient, Dungeon Synth & Deathdream** engine (inspired by `GRiMMBIENT/grimm`) combining twin detuned dark oscillators, sub-octave shadow, thermal drift, a **3-band spectral ghost-choir formant bank** (`OO -> OH -> AH -> AE -> EE`), tape hiss & vinyl dust/crackle, a slow **wow/flutter tape saturator**, and a **4-line cavernous Hadamard FDN stereo tail**.

- **4 Atmospheric Modes (`EDIT 2 > K4 MODE`):** **`ABYSS`** (deep sub-harmonic chasm), **`CRYPT`** (medieval dungeon organ/bell harmonics), **`DREAM`** (lo-fi VHS deathdream saturation & dust), and **`CHOIR`** (spectral ghost-formant pads).
- **24 Presets:** Start on **`VOID DRN`** (`CATACOMB`, `DEATHDRM`, `GHOST CH`, `VHS FOG`, `OBSIDIAN`, `TAPE ROT`, `ETERNUM`), and route Mid/Side output cleanly into `AFTERBURNER` or `REVERB` `SHIMR`/`CLOUD` for vast stereo atmospheres.

---

## 5. `#7 WHEEL` OrganVave B3 & `#48 P600` Guru-600 1.5 Enhancements

- **`#7 WHEEL` (OrganVave B3 Tonewheel Organ):**
  - **`REG` (`0..31`):** 32 authentic 9-drawbar B3 registrations (`JAZZ 888`, `GREEN ON`, `GOSPEL`, `FULL B3`, `BOOKER T`, `ROCK DRV`, `CATHEDRL`, etc.) across `16' 5 1/3' 8' 4' 2 2/3' 2' 1 3/5' 1 1/3' 1'` with `3 dB`-per-step Q15 drawbar scaling and **`SUB` / `BODY` / `TOP`** tonal offsets.
  - **`PERC`, `CLICK`, `DRV` & `ROTR`:** Staggered multi-contact key-click transient, **9-stage Scanner Chorus/Vibrato (`V1..V3`, `C1..C3` at ~6.9 Hz)**, and **dual-rotor Leslie Horn/Drum stereo Doppler/AM simulation**.
- **`#48 P600` (Guru-600 1.5 Analog Upgrades):**
  - **`SLOPE` (`24dB` / `12dB` on `EXTRAS 2`):** Switches the zero-delay Curtis CEM3372 ladder cleanly between tight 24 dB/oct bass/leads and airy 12 dB/oct pads.
  - **`PM D2` (`OFF`, `RES`, `OSC B`, `NOISE`, `RES+B`, `ALL`):** Secondary Poly-Mod destination matrix routing modulation to Filter Resonance, Osc B Pitch (`±24` st), and White Noise alongside classic Osc A Frequency/PW/Filter routing.
