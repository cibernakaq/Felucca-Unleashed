# Tutorial 02 — Master Guide to All 61 Synthesis Engines

**FrankenLucca Unleashed** brings together **61 selectable synthesis engines (`62` total)** organized into **6 balanced sonic families (`15 + 7 + 15 + 9 + 12 + 3 = 61`)** sharing a **32-voice dynamic pool**, plus a **True Dual-Engine (`ENG B`)** system that layers or cross-modulates a second synthesis engine per voice on top of *any* main engine. Switch engines anytime via `SAVE > PRESETS`, `HOLD + EDIT`, or the host `< ENG | ENGINE | ENG >` / 61-engine picker.

---

## 1. The 6 Engine Families (`ENGINE_ORDER`)

### Family 1 — `VA/PLY`: Classic & WDF Virtual Analog Polysynths / Bass (`15` engines)
- **`VA PRO` (`#56`, 16v):** Nonlinear analog modeling powered by wave-digital filters (**WDF**), RK2/ZDF, and TPT topologies with **8 switchable filter models** (**`WDF-LAD`**, **`DIODE`**, **`K35-SK`**, **`OB-OTA`**, **`WDF-LP12`**, **`COMB`**, **`FORMNT`**, and **`ST-MRPH`** 2p/4p TPT State-Variable `LP -> BP -> HP -> NOTCH`), self-oscillation, thermal drift, asym bias/drive, 24 presets, and deep **`EDIT > VA PRO+`** view.
- **`ANALOG` (`#0`, 32v):** Dual-oscillator VA with **48 open-source presets** and live interactive **`EDIT > FILTER`** Bode magnitude graph (`LP` / `BP` / `HP`).
- **`BS-MONO` (`#59`, 8v):** Mono/paraphonic Bass & Acid engine featuring dual PolyBLEP/BLAMP DCOs (`Tri/Saw/Pulse/PWM` morph, detune, intervals, hard sync), dedicated **`K-WASUB`** sub-oscillator (`-1`/`-2` oct `SIN`/`TRI`/`PLS`/`SAW`), audio-rate `FLT FM`, 12/24 dB OTA & Diode ladder with analog overdrive, tempo-synced `LFO GRD` wobble (`1/1..1/32`, triplet/dotted), and 24 presets (Reese, Neuro, Wobble, 808 Sub, Acid 303, BS2 Classic).
- **`P600` (`#48`, 8v):** Sequential Prophet-600 emulation (dual CEM3340 VCOs, Curtis CEM3372 ladder with **12 dB / 24 dB slope switch**, **secondary `PM D2` Poly-Mod targets** `RES`/`OSC B`/`NOISE`, `LFO B`, `HPF`/`SUB`/`NOIS`, 255 factory slots & `.syx` I/O).
- **`P5 REV4` (`#32`, 16v):** Prophet-5 Rev 4 with switchable **`SSI` (Rev 1/2)** vs **`CURTIS` (Rev 3/4)** filters at 2× oversampling, `VINTAGE` drift, thermal self-oscillation, 4 deep-edit pages, and `.syx` import.
- **`RODEO` (`#44`, 32v) & `MARE` (`#45`, 16v):** OB-Xa/OB-8 dual-VCO Hard Sync/X-Mod + 6-mode SVF (`RODEO`) and 4-VCO Matriarch dual stereo TPT ladder + paraphonic (`MARE`).
- **`SEM` (`#41`, 32v) & `HADES` (`#42`, 32v):** Oberheim SEM continuous `STATE` (`LP ↔ Notch ↔ HP`) SVF and Dreadbox Hades dual divider sub-oscillators + 3-pole `18 dB/oct` LP + `120 Hz` `BODY`.
- **`JUNO` (`#26`), `PROPHET` (`#24`), `CS80` (`#18`), `SUPER` (`#20`), `ACID` (`#28`), `TRIO` (`#6`):** Calibrated polysynths, 7-saw superwave, unison chord engine, and TB-303 bassline.

![Engine #59 BS-MONO](../images/fw_bsmono.png)

---

### Family 2 — `FM/ORG`: FM, Phase-Distortion & Organ (`7` engines)
- **`WHEEL` (`#7`, 32v — OrganVave B3):** Upgraded Hammond B3 tonewheel organ featuring **32 authentic 9-drawbar B3 registrations** (`16' 5 1/3' 8' 4' 2 2/3' 2' 1 3/5' 1 1/3' 1'`), `3 dB`-per-step Q15 drawbar scaling, staggered multi-contact key-click, **9-stage Scanner Chorus/Vibrato (`V1..V3`, `C1..C3`)**, and **dual-rotor Leslie Horn/Drum stereo Doppler/AM simulation** across 32 presets.
- **`HYPER8` (`#55`, 16v):** **8-operator** `FM/PM/PW/Sync/PD1..3` synthesizer featuring 32 algorithms, continuous 8-slot `Algo Morph`, **`K-FOLD` / `K-HYPR`** kernel wavefolding + `BITE/FB` cross-feedback, **per-operator `DAHDSR`** (`Delay` `0..2s`, peak `HOLD` `0..2s`, `STAGE`/`FULL` loop, `1..15` `Quantize` in `GR_H8_TMPL` Banks `3/4` & `4/4`), **`H8 MACRO`** rigs, and an `8×8` Free Matrix.
- **`FMX` (`#46`, 16v) & `FM6` (`#12`, 16v):** 6-op multi-wave (`10` waves) `PM`/`FM`/`RING` across 40 algorithms (`FMX`), and DX7-compatible 6-op FM (`FM6`) with **FuMi-1 Japanese** + **ZEN-1** packs and `.syx` import.
- **`TONE` (`#31`), `CZ` (`#27`), `PHASE` (`#2`):** 3-op FM and phase distortion engines.

---

### Family 3 — `WT/VEC`: Wavetable, Hybrid, Vector, Additive & Strings (`15` engines)
- **`VITALIS` (`#61`, 16v):** Clean-room **Spectral Warping Wavetable Synthesizer** (inspired by Vital): 8 harmonic wavetable banks × 8 frames × 64 harmonics, real-time **256-point Real IFFT**, **8 Spectral Morphs** (`NONE`, `VOCODE`, `FORMNT`, `HARM`, `INHARM`, `SMEAR`, `PHASE`, `SHEPRD`), **7 Time-Domain Warps** (`NONE`, `SYNC`, `FM_SLF`, `BEND`, `SQUEEZ`, `PWM`, `QUANT`), `1..8` unison with spectral spread, key-tracked ZDF SVF, 24 presets, and dedicated **`EDIT > VITALIS`** live 32-bin harmonic spectrum + 64-pt warped waveform canvas.
- **`SEEDS` (`#57`, 16v):** Clean-room **4-Seed Waypoint Morph Synthesizer** scanning 4 sub-oscillator seeds (`S0..S3`) via `MORPH` across `A -> B -> C -> D` waypoints with 4 topologies (`ADD`, `RM`, `FM`, `HYBRD`), `SCATTR`, `DUST` sparkle excitation, key-tracked ZDF SVF, DC-blocked `FEEDB`, 4 seed waveforms (`SINE`, `TRI`, `SSAW`, `HARM`), and 24 presets.
- **`WAVE` (`#29`, 32v):** **32 open-source wavetables** (`8` legacy + `8` procedural PPG + `16` Surge XT) and **61 presets**, featuring `SMOOTH`/`PPG STEP`/`ZC-MORPH`/`UPPER+SUB` scan modes, 5 spectral warps, `PPG-24dB`/`DIODE` filters, **`EDIT > WAVE+`** 3D waterfall, and **`WaveDraw` (`32`-pt) / `SpecDraw` (`16`-harm)** touchscreen painters.
- **`DWAVE` (`#49`, 32v):** **26 mathematical harmonic wavetables**, `USR1..USR3` slots, plus a **192-slot `/data/wavetables/` RAM bank** for Surge XT `"vawt"` `.wt` and `.wav` files, with `BEND`, PolyBLEP `SYNC`, and `STEPS`.
- **`SURGE` (`#53`, 16v) & `HYBRID` (`#47`, 16v):** 6 synthesis modes (`CLAS`, `MODRN`, `WINDW`, `ALIAS`, `FM3`, `WTBL`) + ZDF SVF + **120 built-in presets** (`SURGE`), and 3-osc × 10 modes + dual filter + 16-slot matrix (`HYBRID`).
- **`WSEQ` (`#17`), `VECTOR` (`#22`), `VPS` (`#15`), `TERRAIN` (`#21`), `STRINGS` (`#16`), `ENSEMB` (`#43`), `ADDTV` (`#33`), `SID` (`#23`), `LOFI` (`#3`):** Step-morphing wave sequencing, 4-corner vector morphing, divide-down strings & 6-tap ensemble, 8-partial additive, and reSID 6581/8580 chiptunes.

![Engine #61 VITALIS](../images/fw_vitalis.png)

---

### Family 4 — `MI/PHY`: Mutable Instruments & Physical Modeling (`9` engines)
- **`FRODHES` (`#58`, 16v):** Clean-room **Physical-Modeling Electric Piano & Tuned Mallet** with 5 models (`MK1 TINE`, `DYNO`, `WURLI`, `VIBES`, `MARIMBA`), nonlinear Hertzian hammer exciter, asymmetric 4-mode complex-phasor modal resonator, magnetic/electrostatic pickup bark, key-tracked ZDF tone filter, and stereo suitcase tremolo/autopan across 24 presets.
- **`PHYS 2` (`#51`, 8v) & `PHYS` (`#9`, 6v):** Continuous stick-slip `STRBOW`, nonlinear `AIRJET`, dispersive `PLUCK+`, and coupled `BARBEL` + `BODY`/`SYMP` resonators (`PHYS 2`), plus DaisySP/Rings modal & sympathetic strings (`PHYS`).
- **`PRISM` (`#35`, 8–12v):** All **24 Mutable Instruments Plaits** models + `EDIT > PLAITS+`.
- **`MACRO` (`#38`, 12v):** All **48 Mutable Instruments Braids** shapes at 2× oversampling + `EDIT > BRAIDS+`.
- **`ELEM` (`#36`, 8v), `RINGS` (`#37`, 4v), `BEADS` (`#39`, 8v), `PLAITS` (`#25`, 12v):** Elements + Ominous Voice, 6-mode Rings + reverb, and 12-bank Beads wavetable granular synth.

![Engine #58 FRODHES](../images/fw_frodhes.png)

---

### Family 5 — `SMP/VX`: Samples, Granular, Vocal, Drone & Noise (`12` engines)
- **`GRIMM` (`#60`, 12v):** Clean-room **Dark Ambient, Dungeon Synth & Deathdream** engine (`ABYSS`, `CRYPT`, `DREAM`, `CHOIR`): twin detuned dark oscillators + sub-octave shadow + thermal drift, 3-band spectral ghost-choir formants (`OO -> OH -> AH -> AE -> EE`), tape hiss/vinyl dust generator, slow wow/flutter tape saturator, and 4-line cavernous Hadamard FDN stereo tail across 24 presets.
- **`GRNSM` (`#50`, 32v):** 8-mode sampler/granular/WSOLA time-stretch engine (`SAMPLE`, `SCAN`, `CLOUD`, `HIT`, `FREEZE`, `SPLAT`, `STRTCH`, `LIVEIN` via host `ain1`) across 7 ROM banks, `USR1..USR4` `/data/samples/*.wav`, and **clean-room `.sfz` (`SFZ1`) multi-sampling** up to 32 key/velocity zones inside a `4 MiB` `.pool` PCM buffer.
- **`VOX PRO` (`#52`, 12v), `VOX SING` (`#54`, 16v), `VOICE` (`#5`, 16v):** 5-formant FOF vocal synthesis across 7 tracts (`VOX PRO`), bilingual ES/EN `<= 60`-char Text-to-Singing (`VOX SING`), and 3-formant vocal synth (`VOICE`).
- **`SAMPLE` (`#4`), `ADPCM` (`#14`), `SLICE` (`#13`), `GRAIN` (`#8`), `STRETCH` (`#30`), `DRONE` (`#19`), `NOISE` (`#11`):** CC0 multi-zone samplers, SNES BRR ADPCM, transient beat slicer, PaulStretch 4096-pt FFT, and Caravel `CELL` coupled drones.

![Engine #60 GRIMM](../images/fw_grimm.png)

---

### Family 6 — `DRUMS`: Drums & Percussion (`3` engines)
- **`DRUM` (`#10`):** 44 8-lane GM kits + `LANE MIX` + `KIT USR`.
- **`DRUM-X` (`#34`):** 12 kits continuously morphable between Kit A ↔ Kit B + GW-1 Trap models.
- **`HEX` (`#40`):** Erica Synths LXR-02 derived 8-lane digital drum synth (`SNAP` clicks, SVF, drive, bitcrush).

---

## 2. True Dual-Engine Architecture (`EDIT > DUAL ENG`)

Open **`EDIT > DUAL ENG`** to layer or cross-modulate any of the 61 main engines (`ENG A`) with a per-voice secondary engine **`ENG B`** (`VA`, `WTBL`, `FM2`, `PLCK`, `PRSM`, `SAWS`, `NOIS`) across **5 sample-accurate 44.1 kHz topologies**:
1. **`LYR` (`A + B`):** Balanced parallel layering.
2. **`FLTFM` (`B->FLT`):** Audio-rate Twin Filter cutoff modulation from `ENG B`.
3. **`XFM` (`B<>PM`):** Sample-by-sample through-zero phase cross-modulation.
4. **`WRPS` (`WARP X`):** Wavefolder & ring-mod multiplier kernels (`MI Warps`).
5. **`VLKY` (`VEL/KY`):** Velocity or keyboard-pitch crossfade (`XMOD`).
