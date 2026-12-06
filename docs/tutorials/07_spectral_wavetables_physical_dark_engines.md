# Tutorial 07 — Flagship Sound Design: `VITALIS`, `FAUNA`, `FRODHES`, `BS-MONO`, `GRIMM`, `WHEEL` & `P600`

Prev: [06 — Surge Data Pack](06_surge_data_pack_guide.md) | [Manual Hub](../MANUAL.md) | Next: [08 — Workstation, Pads & Benchmark](08_workstation_controllers_pads_reset_benchmark.md)

This guide walks through sound design across FrankenLucca Unleashed's flagship spectral wavetable, bioacoustic, physical electric piano, bass/acid, dark ambient, tonewheel organ, and poly-analog engines.

---

## 1. `#61 VITALIS` — Spectral Warping Wavetable Synthesizer

![Engine #61 VITALIS](../images/fw_vitalis.png)

**`#61 VITALIS`** is a clean-room 16-voice **Spectral Warping Wavetable Synthesizer** computing frames live via a **256-point Real IFFT** with per-voice Nyquist band-limiting across **8 factory + `USR1..USR4` editable wavetable banks** (`8` frames × `64` harmonics):
- **Core Controls (`EDIT 1` / `EDIT 2`):** Sweep **`FRAME` (`0..127`)** across 64 morphable frames, stack `1..8` **`UNISON`** voices with spectral warp spread, and shape **`CUT` / `RES`** on the key-tracked ZDF SVF across **24 presets** (`SPEC GLASS`, `VOCOD CHOR`, `SHEPARD UP`, `NEURO GRWL`).
- **8 Spectral Morphs (`SPCT M` / `SPCT %`):**
  - **`NONE`:** Pure harmonic wavetable spectrum.
  - **`VOCODE` / `FORMNT`:** Vocal spectral comb carving and pitch-locked formant scaling.
  - **`HARM` / `INHARM`:** Harmonic stretch (`1×..3×`) for glass or stiffness dispersion for bells.
  - **`SMEAR` / `PHASE` / `SHEPRD`:** Atmospheric blur, allpass phase scatter, and Shepard octave illusions.
- **Time-Domain & Oscillator Warps (`WARP M` / `WARP %`):** `NONE`, `SYNC`, `FM_SLF`, `BEND`, `SQUEEZ`, `PWM`, `QUANT`, plus audio-rate **`FM_OSC` / `RM_OSC`** modulation selectable in `Sound Lab > VITALIS WT`.
- **Interactive Editors (`EDIT > VITALIS` & `Sound Lab`):**
  - Inspect the live **32-bin harmonic spectrum** and **64-pt `WARPED WAVE`** oscilloscope.
  - Paint custom curves with **`Wave Lines`**, sculpt partials in the **`32/64`-bar `Harmonic Editor`**, or import audio into `USR1..USR4` via **`Audio → WT`** (`Blend`, `Pitch Splice`, `Vocode`).

---

## 2. `#62 FAUNA` — Bioacoustic Animal Physical Modeling

![Engine #62 FAUNA](../images/fw_fauna.png)

**`#62 FAUNA`** is a 16-voice clean-room **Bioacoustic Physical Modeling** engine built on dynamical syrinx (`Mindlin-Laje` ODE) and tracheal waveguide resonators:
- **16 Species (`EDIT 1 > K1 SPECIES`):** `SONGBIRD`, `CICADA`, `CRICKET`, `TREEFROG`, `BULLFROG`, `WOLF HWL`, `GROWL`, `CETACEAN`, `AYAYMAMA`, `OWL HOOT`, `BARN OWL`, `LION ROAR`, `BELLOW`, `BOVINE MOO`, `CANID BARK`, and `BEE BUZZ`.
- **`PLAY` Mode (`TUNED` vs `BIO-CALL`):** Switch between **`TUNED`** (plays every species chromatically in tune as an expressive flute, horn, or mallet lead) and **`BIO-CALL`** (triggers natural self-articulated trills, chirps, calls, hoots, roars, and howls).
- **Sculpting (`EDIT 1` / `EDIT 2`):** Dial **`EXCIT`** (airflow/impulse pressure), **`TENSION`** (syrinx tension), **`TRACHEA`** (waveguide length), **`RATE`**, **`SPREAD`**, and **`DAMP`** across **32 curated presets** (`DAWN WREN`, `AYAYMAMA`, `OWL HOOT`, `LECHUZA`, `LION ROAR`, `HORNET BZZ`).

> **Try this right now:** Load **`#62 FAUNA`**, try `BIO-CALL` to hear natural bird phrases, then flip `PLAY = TUNED` and play a fifth chord into `REVERB = CLOUD`!

---

## 3. `#58 FRODHES` — Physical Electric Pianos & Tuned Mallets

![Engine #58 FRODHES](../images/fw_frodhes.png)

**`#58 FRODHES`** excites an asymmetric 4-mode complex-phasor modal resonator via a velocity-dependent Hertzian hammer, magnetic/electrostatic pickup bark, ZDF tone filter, and stereo suitcase tremolo/autopan across **5 models** (`MK1 TINE`, `DYNO`, `WURLI`, `VIBES`, `MARIMBA`) and **24 presets**. Shape **`HARD`**, **`BELL`**, **`DECAY`**, **`TRM RT` / `TRM DP`**, **`TONE`**, and **`DRIVE`**.

---

## 4. `#59 BS-MONO` — Dual-DCO + `K-WASUB` Bass & Acid Synthesizer

![Engine #59 BS-MONO](../images/fw_bsmono.png)

**`#59 BS-MONO`** combines two band-limited PolyBLEP/PolyBLAMP DCOs (`Tri -> Saw -> Pulse -> PWM`, detune, intervals, hard sync), **`K-WASUB`** (`-1`/`-2` oct `SIN`/`TRI`/`PLS`/`SAW`), audio-rate **`FLT FM`**, **`ACID/OD`** (selecting **12/24 dB OTA & Diode** ladders with analog saturation), **`LFO GRD`** wobble (`1/1..1/32`), and `kwasub_voice_guard` across **24 presets** (`REESE 98`, `NEURO BS`, `ACID 303`, `808 SUB`).

---

## 5. `#60 GRIMM` — Dark Ambient, Dungeon Synth & Ghost-Choir Engine

![Engine #60 GRIMM](../images/fw_grimm.png)

**`#60 GRIMM`** layers twin detuned dark oscillators, sub-octave shadow, thermal drift, a **3-band spectral ghost-choir formant bank** (`OO -> OH -> AH -> AE -> EE`), tape hiss/vinyl dust, slow **wow/flutter** saturation, and a **4-line Hadamard FDN stereo tail** across **4 modes** (**`ABYSS`**, **`CRYPT`**, **`DREAM`**, **`CHOIR`**) and **24 presets** (`VOID DRN`, `CATACOMB`, `DEATHDRM`).

---

## 6. `#7 WHEEL` OrganVave B3 & `#48 P600` Guru-600 1.5

- **`#7 WHEEL` (OrganVave B3):**
  - **32 authentic 9-drawbar B3 registrations** (`16'..1'`) with `3 dB`-per-step Q15 scaling (`REG 0..31`) plus `SUB` / `BODY` / `TOP` balance.
  - Staggered multi-contact key-click (`PERC`, `CLICK`), **9-stage Scanner Chorus/Vibrato (`V1..V3`, `C1..C3`)**, and **dual-rotor Leslie Horn/Drum stereo Doppler/AM simulation**.
- **`#48 P600` (Guru-600 1.5):**
  - Toggle **`SLOPE` (`24dB` / `12dB` on `EXTRAS 2`)** on the Curtis CEM3372 ladder for tight bass vs airy pads.
  - Route secondary **`PM D2`** Poly-Mod targets (`RES`, `OSC B`, `NOISE`, `RES+B`, `ALL`) alongside `LFO B`.

---

Prev: [06 — Surge Data Pack](06_surge_data_pack_guide.md) | [Manual Hub](../MANUAL.md) | Next: [08 — Workstation, Pads & Benchmark](08_workstation_controllers_pads_reset_benchmark.md)
