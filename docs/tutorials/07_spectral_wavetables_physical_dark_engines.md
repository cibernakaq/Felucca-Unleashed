# Tutorial 07 — Flagship Sound Design: `VITALIS`, `FAUNA`, `PHYS 2` (`OCARNA`), `SAMPLE PRO`, `DRONE`, `FRODHES`, `BS-MONO`, `GRIMM`, `WHEEL` & `P600`

Prev: [06 — Surge & SoundFont Data Packs](06_surge_data_pack_guide.md) | [Manual Hub](../MANUAL.md) | Next: [08 — Workstation, Pads & Benchmark](08_workstation_controllers_pads_reset_benchmark.md)

This guide walks through sound design across FrankenLucca Unleashed's flagship spectral wavetable, bioacoustic, waveguide physical modeling (including Helmholtz `OCARNA`), modernized SoundFont sampler (`SAMPLE PRO`), polyphonic `DRONE`, electric piano, bass/acid, dark ambient, tonewheel organ, and poly-analog engines.

---

## 1. `#61 VITALIS` — Spectral Warping Wavetable Synthesizer

![Engine #61 VITALIS](../images/fw_vitalis.png)

**`#61 VITALIS`** is a clean-room 16-voice **Spectral Warping Wavetable Synthesizer** computing frames live via a **256-point Real IFFT** with per-voice Nyquist band-limiting across **8 factory + `USR1..USR4` editable wavetable banks** (`8` frames × `64` harmonics):
- **Core Controls (`EDIT 1` / `EDIT 2`):** Sweep **`FRAME` (`0..127`)** across 64 morphable frames, stack `1..8` **`UNISON`** voices with spectral warp spread, and shape **`CUT` / `RES`** on the key-tracked ZDF SVF across **24 presets** (`SPEC GLASS`, `VOCOD CHOR`, `SHEPARD UP`, `NEURO GRWL`).
- **8 Spectral Morphs (`SPCT M` / `SPCT %`):** `NONE`, `VOCODE` / `FORMNT` (vocal comb & formant scaling), `HARM` / `INHARM` (harmonic stretch & bell dispersion), and `SMEAR` / `PHASE` / `SHEPRD`.
- **Time-Domain, Dual-Warp & Oscillators:** `NONE`, `SYNC`, `FM_SLF`, `BEND`, `SQUEEZ`, `PWM`, `QUANT`, plus Dual-Warp **`WARP B`** (`16` modes + `CUBIC` smooth + `A>B`/`B>A`) and audio-rate **`FM_OSC` / `RM_OSC`** in `Sound Lab > VITALIS WT`.
- **Interactive Editors (`EDIT > VITALIS` & `Sound Lab`):** Paint curves with **`Wave Lines`**, sculpt partials in the **`32/64`-bar `Harmonic Editor`**, or import audio into `USR1..USR4` via **`Audio → WT`** (`Blend`, `Pitch Splice`, `Vocode`).

---

## 2. `#62 FAUNA` — Bioacoustic Animal Physical Modeling

![Engine #62 FAUNA](../images/fw_fauna.png)

**`#62 FAUNA`** is a 16-voice clean-room **Bioacoustic Physical Modeling** engine built on dynamical syrinx (`Mindlin-Laje` ODE) and tracheal waveguide resonators:
- **16 Species (`EDIT 1 > K1 SPECIES`):** `SONGBIRD`, `CICADA`, `CRICKET`, `TREEFROG`, `BULLFROG`, `WOLF HWL`, `GROWL`, `CETACEAN`, `AYAYMAMA`, `OWL HOOT`, `BARN OWL`, `LION ROAR`, `BELLOW`, `BOVINE MOO`, `CANID BARK`, and `BEE BUZZ`.
- **`PLAY` Mode (`TUNED` vs `BIO-CALL`):** Switch between **`TUNED`** (chromatic flute/horn/mallet pitch tracking) and **`BIO-CALL`** (natural self-articulated trills, chirps, hoots, roars, and howls) across **32 curated presets** (`DAWN WREN`, `AYAYMAMA`, `OWL HOOT`, `LION ROAR`).
- **Sculpting:** Shape **`EXCIT`**, **`TENSION`**, **`TRACHEA`**, **`RATE`**, **`SPREAD`**, and **`DAMP`**.

---

## 3. `#51 PHYS 2` — Waveguide Physical Modeling & Helmholtz `OCARNA`

**`#51 PHYS 2`** pairs an 8-voice extended waveguide engine with an acoustic body resonator (`BODY`) and sympathetic string coupling (`SYMP`) across **5 models** (`STRBOW`, `AIRJET`, `PLUCK+`, `BARBEL`, **`OCARNA`**) and **32 presets**:
- **Helmholtz `OCARNA` Model (`MODEL = OCARNA`):** Models a ceramic vessel flute cavity with an onset edge-tone chiff transient (`EXCT`), subtle breath-pressure pitch scoop settling into tune, odd-harmonic warmth (`TIMB`), ceramic chamber body resonance (`BODY`), and dual-chamber harmonic coupling (`SYMP`).
- **6 Curated Ocarina Presets:** Audition **`ALTO C OC`**, **`SOPRNO OC`**, **`BASS C OC`**, **`PRECOLUMB`** (earthy pre-Columbian vessel tone), **`DBL OCARN`** (coupled dual-chamber fifth), and **`FAIRYWIND`**.

> **Try this right now:** Load **`#51 PHYS 2`** → **`DBL OCARN`**, play sustained legato melodies with gentle velocity variation to trigger natural chiff transients, then raise **`SYMP`** for dual-chamber fifth resonance.

---

## 4. `#12 SAMPLE` (`SAMPLE PRO`) — Cubic Hermite, TSVF & SoundFont 2.04 (`.sf2`)

**`#12 SAMPLE`** is a 32-voice multi-sample synthesizer combining built-in CC0 sets (`PIANO`..`SCRCH`), `USR1..USR3` flash slots, and the **`SF2/Z`** slot backed by a clean-room **SoundFont 2.04 (`RIFF 'sfbk'`) & `.sfz` parser** (`8 MiB` sample pool, `128` zones):
- **High-Purity Playback:** 4-point **Cubic Hermite (Catmull-Rom)** interpolation, **64-sample raised-cosine loop crossfade** (`LOOP` `OFF`/`LOOP`/`SUS`/`1SHOT`), key-tracked **TSVF multimode filter** (`CUT` / `RES` across `LP`/`BP`/`HP`), bit-crusher (`BITS`), analog **`DRV`**, and Haas micro-decorrelation stereo **`WID`**.
- **64 Curated Presets:** Presets `0..11` preserve classic built-in patches; presets `12..63` auto-load matching instruments from **Data Pack 2 (`felucca_unleashed-soundfont_pack.zip`)** in `/data/soundfonts/` (`CNCRT GRND`, `WARM RHODS`, `PIPE ORGAN`, `CHMBR STGS`, `FRNCH HORN`, `OCARINA`, `CNCRT HARP`, `VIBRAPHONE`, `TUBLR BELL`, etc.) with automatic CC0 fallback when the pack is absent.

---

## 5. `#19 DRONE` — 8-Voice Polyphonic Coupled & `CELL` Network

**`#19 DRONE`** runs **8 independent polyphonic voices (`DRONE_POLY = 8`)**, each with its own 4-generator coupled phase-modulation network (`drone_pt_t`) and dynamic polyphony gain scaling:
- **6 Topologies (`TOPO`):** Step from classic **`PAIRS`**, **`CHAIN`**, and **`RING`** into Caravel **`CELLPR`**, **`CELLCH`**, and **`CELLRG`** reactive acoustic networks across **20 presets** (`STILL AIR`, `CELL AIR`, `GLASS CHIR`, `IRON BELLS`).
- **Polyphonic Chords & `HOLD`:** Play multi-note chords or layer held bass drones (`HOLD = ON`) beneath upper intervals; dial **`BEAT`** for stereo binaural detuning (`THETA`, `ALPHA`, `DELTA`, `GAMMA`) and **`DRIFT` / `COUPLE`** for slow harmonic evolution.

---

## 6. `#58 FRODHES`, `#59 BS-MONO`, `#60 GRIMM`, `#7 WHEEL` & `#48 P600`

- **`#58 FRODHES` (`16v`, `24` presets):** Physical electric piano & mallet (`MK1 TINE`, `DYNO`, `WURLI`, `VIBES`, `MARIMBA`) with Hertzian hammer (`HARD`, `BELL`), pickup bark (`DRIVE`), and suitcase autopan (`TRM RT`/`TRM DP`).
- **`#59 BS-MONO` (`8v`, `24` presets):** Dual PolyBLEP/BLAMP DCOs + `K-WASUB` sub-osc + audio-rate `FLT FM` + 12/24 dB OTA/Diode ladder (`ACID/OD`) + `LFO GRD` wobble (`REESE 98`, `ACID 303`).
- **`#60 GRIMM` (`12v`, `24` presets):** Dark ambient & dungeon synth (`ABYSS`, `CRYPT`, `DREAM`, `CHOIR`) with 3-band ghost-choir formants, vinyl dust, wow/flutter saturation, and 4-line cavernous FDN.
- **`#7 WHEEL` (OrganVave B3) & `#48 P600` (Guru-600 1.5):** `WHEEL` models 32 9-drawbar B3 registrations + 9-stage Scanner Chorus/Vibrato + dual-rotor Leslie; `P600` adds `SLOPE` (`24dB`/`12dB` on `EXTRAS 2`) and secondary `PM D2` Poly-Mod targets.

---

Prev: [06 — Surge & SoundFont Data Packs](06_surge_data_pack_guide.md) | [Manual Hub](../MANUAL.md) | Next: [08 — Workstation, Pads & Benchmark](08_workstation_controllers_pads_reset_benchmark.md)
