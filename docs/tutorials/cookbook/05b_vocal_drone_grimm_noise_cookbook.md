# Sound Design Cookbook — Volume 5B: Vocal, Drone, Grimm, `#63 USER DSP`, `#64 NOISE PRO`, `#65 PULSAR` & `#67 NEURAL` (`10` Engines)

Prev: [Vol 5A — Samples, Granular & Slicer](05a_samples_granular_slicer_cookbook.md) | [Cookbook Hub](00_sound_design_cookbook_hub.md) | Next: [Vol 6 — Drums & Percussion](06_drums_percussion_cookbook.md)

Build choirs, singing lyrics, pulsar/FOF formant trains, real-time `RTNeural` DDSP timbres, self-evolving oscillator networks, dungeon-synth catacombs, programmable micro-DSP patches, and procedural Foley textures across Family 5B (`#5`, `#52`, `#54`, `#19`, `#60`, `#11`, `#63`, `#64`, `#65`, `#67`).

| Engine | Poly | Signature Architecture | Key `EDIT 1` / `EDIT 2` Controls |
| --- | --- | --- | --- |
| **`#5 VOICE`** | 16 | Calibrated 3-formant vowel synthesizer | `VOWL`, `VOWL2`, `TALK`, `SHIFT`, `BUZZ`, `BRTH`, `Q`, `RAND` |
| **`#52 VOX PRO`** | 12 | FOF wavelets + 5-formant across **11 vocal tracts** | `TRACT`, `VOWEL`, `GLIDE`, `NASAL`, `FSHFT`, `CONS`, `GROWL`, `CHOIR` |
| **`#54 VOX SING`** | 12 | Bilingual ES/EN Text-to-Singing (`14` `text/*.txt` packs) | `TRACT`, `MODE`, `LANG`, `SPEED`, `FSHFT`, `BREAT`, `GROWL`, `CHOIR` |
| **`#19 DRONE`** | 1 | Coupled network (`PAIRS..CELLRG`) + `HOLD` | `SPREAD`, `COUPLE`, `TOPO`, `CHAR`, `DRIFT`, `TONE`, `BEAT`, `HOLD` |
| **`#60 GRIMM`** | 12 | Dark Ambient, ghost choir & 4-line Hadamard FDN | `DARKNS`, `DETUNE`, `GHOST`, `DUST`, `TONE`, `WOW/FL`, `CAVERN`, `MODE` |
| **`#11 NOISE`** | 32 | Analog, Dust & clocked LFSR/META noise | `MODE`, `COLR`, `FREQ`, `RES`, `TRK`, `DENS`/`LEN`, `DRFT`, `CRSH`/`CLK` |
| **`#63 USER DSP`** | 32 | 8 micro-DSP topologies + Faust/Plugdata `.wasm` ABI | `ALGO`, `SHAPE`, `MOD`, `SUB`, `CUT`, `RES`, `DRIVE`, `TONE` |
| **`#64 NOISE PRO`** | 32 | 8 procedural noise algos (`VELVET`, `PERLIN`, `RESO-3`..`DUST3D`) | `ALGO`, `COLOR`, `DENS`, `CUT`, `RES`, `TRK`, `TURB`, `SPACE` |
| **`#65 PULSAR`** | 16 | Pulsar/FOF/VOSIM trains (`SINE`..`GLOTT`) + 16-step `MASK` | `MODE`, `DUTY`, `FORMANT`, `SHAPE`, `MASK`, `JITTER`, `SPREAD`, `DRIVE` |
| **`#67 NEURAL`** | 16 | `RTNeural::ModelT` DDSP + Hexagon NPU latent bridge (`8` models) | `MODEL`, `MORPH`, `RESO`, `NOISE`, `BRIGHT`, `DRIVE`, `HEX-MIX`, `STEREO` |

---

## 1. `#5 VOICE` — 3-Formant Vowel Synthesizer (`16` Voices)
- **🌱 Simple (Classic Choir Aah):**
  Load `CHOIR AAH` (`VOWL = 0`, `VOWL2 = 12`). Adjust `TALK` (`76`) for smooth vowel glide on every note and soften `Q` (`74`) for warm choral blend.
- **🎛️ Moderate & Expressive (Talking Acid Formant):**
  Switch to `VOX LEAD`, push `BUZZ` (`92`) and `Q` (`96`), then map `ENV 2` to `E1` (`VOWL`) and `LFO` (`TRI`) to `E4` (`SHIFT`) in `MOD 40` for rubbery vocal talk-box sweeps.
- **🚀 Complex & Fascinating (20-Band Vocoder Hybrid):**
  Layer `ENG B = SAWS` (`XFM` cross-PM), feed `VOICE` into `TWIN FLT = VOWEL` (`PARA`), route `FX > VOCODER` (`TRK 1..4` or `ain1`), and drench in `INSERT 1 = JUNO` (`I+II`) + `REVERB = HALL`.

---

## 2. `#52 VOX PRO` — 11-Tract FOF & 5-Formant Vocal Synth (`12` Voices)
- **🌱 Simple (Cathedral Soprano & Monster Bass):**
  Load `SOPR ARIA` (`TRACT = SOPRAN`) or `CATHDRAL` (`TRACT = ALTO`, `CHOIR = 108`), or audition the new `BARITN`, `CONTRL`, `MONSTR`, and `SPECTR` tracts. Sweep `VOWEL` and `GLIDE` for operatic portamento lines.
- **🎛️ Moderate & Expressive (Tuvan Throat Overtone):**
  Load `THRT TUVA` (`TRACT = BASS`, `NASAL = 68`, `GROWL = 108`). Map `AT` to `E5` (`FSHFT`) and `MODW` to `E2` (`VOWEL`) so harmonic overtones whistle above a growling fundamental.
- **🚀 Complex & Fascinating (Cybernetic Choir Arp):**
  Pick `TRACT = CYBRG`, dial `CONS = 40` for crisp consonant bursts, engage `ARP = POLY` (`ARP PRO` `RATCH%`), process via `INSERT 1 = FREQS` → `INSERT 2 = ORBIT360`, and echo through `DLY 3` (`RE-201` `H123`).

---

## 3. `#54 VOX SING` — Bilingual ES/EN Text-to-Singing (`12` Voices)
- **🌱 Simple (Instant Lyric Choir):**
  Load `ESPA CORO` (`LANG = ESPA`, `MODE = SYLL`) or `ENGL CHOR` (`LANG = ENGL`). Each key press advances the active `<= 60`-char phrase cleanly in sync with your melody.
- **🎛️ Moderate & Expressive (Legato Word Flow):**
  Load `WORD FLOW` (`MODE = WORD`) or `AUTO PHRS` (`MODE = AUTO`), tune `SPEED` (`64`) to your tempo, and add `LFO` (`PERLIN` + `FADE = 40`) to `PITCH` for lifelike singer vibrato.
- **🚀 Complex & Fascinating (Custom Lyrics & Robot Choir):**
  Load a custom `.txt` from `/data/text/`, switch to `TRACT = CYBRG` (`GROWL = 44`, `CHOIR = 60`), split `PARTS = LAYER` (`1+2`) with `FRODHES`, and send into `REVERB = CLD:LP` + `AFTER`.

---

## 4. `#19 DRONE` — Coupled Oscillator Network (`1` Voice + `HOLD`)
- **🌱 Simple (Open Fifth Meditations):**
  Load `OPEN FIFTH` (`TOPO = PAIRS`, `SPREAD = 127`). Engage `HOLD = ON` (`K8`) and turn `TONE` slowly for hands-free harmonic drift.
- **🎛️ Moderate & Expressive (Binaural Cell Network):**
  Switch `TOPO = CELLRG`, raise `COUPLE` (`64`) and `CHAR` (`58`), dial `BEAT` (`18..36`) for hypnotic binaural pulsing, and map `LFO 2` (`SHAP`) to `E5` (`DRIFT`) in `MOD 40`.
- **🚀 Complex & Fascinating (Self-Modulating Abyss):**
  Run `DRONE` into `TWIN FLT = COMBB` (`AUDIO FM` driven by `TIDES`, `TIDES 2 = LOOP`), add `INSERT 1 = WARPS` → `INSERT 2 = TAPE+`, and wash into `REVERB = RESO` + `AFTER` (`40s`).

---

## 5. `#60 GRIMM` — Dark Ambient, Dungeon Synth & Deathdream (`12` Voices)

![Engine #60 GRIMM](../../images/fw_grimm.png)

- **🌱 Simple (Crypt Dungeon Pad):**
  Load `CATACOMB` (`MODE = CRYPT`, `CAVERN = 92`). Sweep `GHOST` (`72`) across the 3-band spectral choir (`OO -> OH -> AH -> AE -> EE`) while `DARKNS` warms the low end.
- **🎛️ Moderate & Expressive (Tape-Worn Deathdream):**
  Load `DEATHDRM` (`MODE = DREAM`, `DUST = 78`, `WOW/FL` up to `64`). Map `MSEG` to `E3` (`GHOST`) and `VEL` to `E5` (`TONE`) for haunted VHS melancholy.
- **🚀 Complex & Fascinating (Abyssal Ghost Choir):**
  Pick `MODE = ABYSS` or `CHOIR`, layer `ENG B = PLCK` (`VLKY` crossfade), sculpt with `TWIN FLT = 8P-48`, insert `INSERT 1 = VINYL` → `INSERT 2 = ROTRY`, and bloom in `REVERB = CLOUD` + `HOLD = FX` (`FREEZE`).

---

## 6. `#11 NOISE` — Analog, Dust & Clocked LFSR Noise (`32` Voices)
- **🌱 Simple (Cinematic Wind & Rain):**
  Load `WIND` (`MODE = ANLG`, `RES = 100`, `TRK = 127`) or `RAIN` (`MODE = DUST`, `DENS = 105`). Sweep `FREQ` and `DRFT` for rolling surf or storm gusts.
- **🎛️ Moderate & Expressive (Chiptune LFSR Buzz):**
  Switch to `MODE = META` (or `LFSR`), where `K6` becomes `LEN` (`127`, `93`, `31`, `7`) and `K8` becomes `CLK` (`st` above the key). Set `CLK = 84 st` (`LEN = 127`) for pitched NES/C64 buzz leads!
- **🚀 Complex & Fascinating (Rhythmic Industrial Noise):**
  Keep `MODE = LFSR`, assign `LFO STEP` (`STEP` curve) to `E6` (`LEN`) and `E3` (`FREQ`) in `MOD 40`, slice with `FX > SLICER` (`GATE` `1/16`), and crush through `INSERT 1 = FOLD` → `REVERB = SPRING`.

---

## 7. `#63 USER DSP` — Custom Faust / Plugdata `.wasm` & 8 Built-In Topologies (`32` Voices)

![Engine #63 USER DSP](../../images/userdsp_480.png)

- **8 Built-In Micro-DSP Topologies (`ALGO`):** Switch seamlessly between `VA-FOLD`, `PM-BELL`, `SUPR-WT`, `PHAS-PD`, `FORMNT`, `ADD-TLT`, `RING-FM`, and `NOISRES` across 16 curated presets (`SERUM FOLD`, `GLASS BELL`, `HYPER SAW`, `ACID BITE`, etc.), routed through a per-voice ZDF SVF + `tanh` drive stage.
- **Faust / Plugdata / C `.wasm` Pipeline (`tools/dsp2felucca.py`):** Compile `.dsp` (Faust), `.pd` (Plugdata/Pure Data via `hvcc`), or `.c` modules into standalone WebAssembly binaries exporting `fl_dsp_init(int sr)`, `fl_dsp_set_param(int idx, float v01)`, and `fl_dsp_process(inL, inR, outL, outR, nframes)`:
  ```sh
  python tools/dsp2felucca.py my_synth.dsp -o my_synth.wasm --verify
  ```
- **🌱 Simple (Folded Serum Lead):** Load `SERUM FOLD` (`ALGO = VA-FOL`), sweep `SHAPE` and `CUT`, and push `DRIVE` (`48..72`) for punchy harmonic saturation.
- **🎛️ Moderate & Expressive (Multiband Neural Chain):** Pick `HYPER SAW` (`SUPR-WT`), route `INSERT 1 = MBSPLT` (`LP/HP`) into `INSERT 2 = NNTUBE` (`TUBE`) and `INSERT 3 = CONVL` (`HALL`), and map `LFO` (`LORENZ` or `PATH2D`) to `E2` (`SHAPE`) in `MOD 40`.
- **🚀 Complex & Fascinating (Custom `.wasm` + `IT_USER` Bridge):** Pair `#63 USER DSP` with Insert `#50 USER` (`IT_USER`) over `ED_CRV op 124`, sculpt 16 EQ peaks with `DRAW FLT`, and trigger live clips on `SCENE MATRIX 4×4`.

---

## 8. `#64 NOISE PRO` — Procedural Noise, Velvet Air & Modal Foley (`32` Voices)

![Engine #64 NOISE PRO](../../images/fw_noisepro.png)

- **🌱 Simple (Velvet Air & Silk Wind):**
  Load `VELV AIR` (`ALGO = VELVET`, `DENS = 112`) for silky decorrelated impulse hiss, or `SILK WIND` (`ALGO = PERLIN`, `TURB = 64`) for aerodynamic canyon gusts with dual sweeping ZDF resonators.
- **🎛️ Moderate & Expressive (Tuned Bamboo & Glass Foley):**
  Select `GLASS FRIC` or `BAMBOO RN` (`ALGO = RESO-3`, `TRK = 104..116`). Map `VEL` to `E3` (`DENS`) and `LFO` (`PERLIN`) to `E7` (`TURB`) in `MOD 40` so chords excite resonant 3-band tuned Foley bodies.
- **🚀 Complex & Fascinating (Shepard Abyss & 3D Spark Clouds):**
  Pick `RISE SHPRD` (`SHPRD`) or `AURORA CLD` (`DUST3D`, `SPACE = 96`), pair `ENG B = WTBL` (`VLKY` crossfade), filter through `TWIN FLT = COMB`, and wash into `DLY 3` (`RE-201` `H12R`) + `REVERB = CLOUD`.

---

## 9. `#65 PULSAR` — Pulsar / FOF / VOSIM Trains (`16` Voices)

![Engine #65 PULSAR](../../images/fw_pulsar.png)

- **🌱 Simple (Pulsar Choir):** Load `PULSAR CHOIR` (`MODE = DUAL-F`), sweep `FORMANT` slowly while watching the live 8-bar spectrum.
- **🎛️ Moderate & Expressive (Gated VOSIM Brass):** Select `MODE = VOSIM`, engage `MASK` (`48..96`) for rhythmic burst patterns, and add `JITTER` (`24`) + stereo `SPREAD` (`72`).
- **🚀 Complex & Fascinating (Vocoded Glottal Train):** Choose `MODE = GLOTT`, push `ADAA2` `DRIVE` (`48`), modulate `DUTY` with `LFO` (`PATH 2D`), and route into `FX > VOCODER` (`VOC_FILE` `WAV/MP3`) or `CONVL`.

---

## 10. `#67 NEURAL` — Real-Time Neural DDSP & Hexagon NPU (`16` Voices)

![Engine #67 NEURAL](../../images/fw_neural.png)

- **🌱 Simple (Cello Bow Model):** Load `CELLO BOW` (`MODEL = CELLO`), sweep `MORPH` (`20..85`) across the 16-bar DDSP harmonic profile.
- **🎛️ Moderate & Expressive (Hexagon Latent Brass/Sax):** Pick `SAX` or `TRUMPET`, blend `HEX-MIX` (`50..90`) after generating a latent profile in `Sound Lab > DSP/AI` (`L0..L3` vector), and dial `RESO` + `NOISE`.
- **🚀 Complex & Fascinating (Neural Hybrid Stack):** Layer `VOCAL` + `ENG B = WTBL` (`XFM`), sculpt with `DRAW FLT` + `TWIN FLT = DIODE`, and polish with `INSERT 1 = NNTUBE` + `DLY 3` (`H12R`) + `REVERB = FDN8`.

---

## 11. Quick Tip — Dark & Atmospheric Layering
- **Haunted Cathedral (`LAYER 1+2`):** Combine `GRIMM` (`CATACOMB`) on `T1` with `VOX PRO` (`GREGO BAS`) on `T2`, plus `Compare A/B` (`op 114`) to audition dark vs bright formant snapshots live.
- **Bilingual Lyrics & Vocoding:** Copy any of the `14` EN/ES `.txt` lyric packs from `data_pack/text/` into `/data/frankenlucca_unleashed/text/` for `VOX SING`, or feed `NOISE` / `NOISE PRO` through `FX > VOCODER` (`TRK 1..4`) for whispered robotic pads.

---

Prev: [Vol 5A — Samples, Granular & Slicer](05a_samples_granular_slicer_cookbook.md) | [Cookbook Hub](00_sound_design_cookbook_hub.md) | Next: [Vol 6 — Drums & Percussion](06_drums_percussion_cookbook.md)
