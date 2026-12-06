# Tutorial 03 — Sound Sculpting: ZDF Filters, Envelopes, LFOs & Super-Matrix

Every track in **FrankenLucca Unleashed** shares a unified modulation architecture ordered strictly along the audio signal path (**Signal → Filter → Envelopes → LFOs → Super-Matrix**), paired with **8 under-LCD knobs (`KN1..K8` w/ live `op 113` telemetry)**, instant **`MUTATE` / `UNDO` / `Compare A/B` / `RST` reset** (`ED_CRV ops 112–116`), direct touchscreen editing (`FILTER`, `SHAPER`, `MSEG`, `XYZ PAD`, `WAYPNTS` w/ `FAVS 1-8`, `SAVE > TAPE MOT`), live **F1 + Twin F2 overlaid Bode curves**, **40-slot Super-Matrix (`SMAT 40`)**, **`KOMPLEX` 4D LFO**, and **`NOTE LOCK`**.

![EDIT FILTER Live Bode Curve](../images/fw_edit_filter.png)

---

## 1. Filters: Engine Filter to Universal ZDF / Z-Plane Twin Filter

### Per-Engine Filter (`EDIT > FILTER`)
On engines with dedicated filter controls (such as `ANALOG`, `VA PRO` with **8 WDF/TPT models incl. `ST-MRPH` `LP->BP->HP->NOTCH`**, `RODEO`, `MARE`, `P5 REV4`, `JUNO`, `P600` with **12 dB / 24 dB ladder slope switch**, `BS-MONO` with **12/24 dB OTA & Diode ladder**, `DWAVE`, `SURGE`, `SEEDS`, `VITALIS`, or `GRNSM`), **`EDIT > FILTER`** displays a live interactive **Bode magnitude curve** (`LP`, `BP`, `HP`, plus **Twin F2 response**) showing cutoff position, slope, and resonant peaking in real time.

### Universal Twin Filter (`EDIT > TWIN FLT` & `TWIN 2/2`)
Available **on all 61 engines** at the voice output stage:
- **19 Modes (`TYPE` — `OFF` + 18 Filter Algorithms):** `OFF`, `LP`, `BP`, `HP`, `NOTCH`, `LADDR` (4-pole Moog), `COMB`, `OBX12`, `OBX24` (Oberheim ZDF), `K35` (MS-20 Sallen-Key), `DIODE` (303/EMS ladder), `ZPLAN` (Airwindows 4-stage op-amp Z-Plane), `COMBB` (bipolar Comb), `CWARP`, `RWARP`, `TRIPL` (Surge nonlinear modes), `VOWEL` (morphing 3-band A→E→I→O→U formant), `V.LPG` (Vactrol Low-Pass Gate), and **`8P-48`** (cascaded 8-pole `48 dB/oct` ZDF ladder).
- **Routing (`TWIN 2/2`):** Toggle **`SERI`** (series after the engine filter) or **`PARA`** (parallel `BLEND`), plus **`LINK ON`** to track primary cutoff moves proportionally.

### `EDIT > VOICE PRO`: Stereo Panner Maps, VoiceMod, Snap & Sostenuto
- **16 Panner Maps (`K1 PANMAP`):** `OFF`, `ALT`, `ALT50`, `ROT4`, `ROT8`, `SIDES`, `MIROR`, `REV`, `SPRD`, `CNTR+`, `PING3`, `TRIO`, `SWARM`, `WIDE2`, `STEP2`, and `OCTLR`.
- **VoiceMod (`K2 VMOD`, `K3 VM.AMT`):** Per-voice micro-pitch/cutoff offsets (`ANLG`, `SPRD`, `HARM`, `CUST`) across voices 1–16 + **`SM_SRC_VMOD`** in Super-Matrix.
- **`SNAP` (`K4 SNAP`):** Instant DCA transient attack (`ON`) on snappy plucks (`P_ATK <= 24`).
- **Sostenuto Pedal (`MIDI CC 66`):** Sustains held notes without catching subsequent notes.

### Audio-Rate Filter FM, Ring Mod & 6 ADAA Waveshapers (`EDIT > AUDIO FM`)
- **`FM SRC` (`OFF`, `OSC`, `SUB`, `TIDES`, `NOISE`) & `FM AMT` (`-100..+100%`):** Modulates Twin Filter cutoff sample-by-sample at **44.1 kHz** up to `±48` semitones.
- **`FOLD` (`FolderADAA` — hold `GLO + K3` to choose shape):** **6 antiderivative anti-aliased (`ADAA`) waveshapers** (`FOLD`, `ASYM`, `SIN`, `WEST`, `CHEB`, `SOFT`).

---

## 2. Envelopes in Signal-Flow Order (`ENV`)

![ENV Shaded Envelope](../images/fw_env.png)

Tap **`ENV`** to step cleanly through all envelope generators:
1. **`ENV`:** Main Amp/Mod ADSR (`ATK / DEC / SUS / REL`) with shaded polygonal envelope view (or **3D relief envelope** in `3D = AUTO`).
2. **`ENV DEST`:** Fast routing to `PITCH`, `CUTOFF`, `SHAPE`, and tempo-synced `ESYNC`.
3. **`ENV 2`:** Secondary ADSR modulator (`MS_ENV2`).
4. **`CYCLE` / `CYCLE 2`:** Universal cyclic looping envelope (`LOOP` / `ONCE`, `RISE`, `FALL`, quadratic `CURVE`).
5. **`MSEG` (`ENV > MSEG`):** Editable **8-node multi-segment envelope** (`OFF` / `ONE` / `LOOP` / `PING`) with per-segment concavity curves.
6. **`TIDES 2` (`ENV > TIDES 2`):** Mutable Instruments slope generator (`AD`, `AR`, `LOOP`, and **`AUDI`** `1V/oct` audio-rate oscillator from `20 Hz` to `10 kHz`).
7. **`#55 HYPER8` Per-Operator `DAHDSR` (`GR_H8_TMPL` Banks `3/4` & `4/4`):** Per-operator **`DELAY`** (`0..2s`), peak **`HOLD`** (`0..2s`), **`ENV LOOP`** (`OFF` / `STAGE` D→A / `FULL` A..D while gate held), and **`ENV QUANT`** (`1..15` amplitude staircase steps).

---

## 3. LFOs, 16-Node Shaper & 40-Slot Super-Matrix (`LFO`)

![LFO 3D Lissajous & Routing](../images/fw_lfo.png)

Tap **`LFO`** in signal-flow order:
1. **`LFO` → `LFO 2` → `LFO DEST` → `LFO 2A` / `LFO 2B` (`+ LFO B` on `P600`):** Two full LFOs per track including **`CHAO`** (non-repeating chaotic wave) and **`SHAP`** (custom waveform).
2. **`SHAPER` (`LFO > SHAPER`):** Interactive **16-node curve editor** (`RAMP`, `STEP`, `SMTH`) usable by both `LFO 1` and `LFO 2`.
3. **`LFO STEP`:** Clocked or Note-On advancing **64-step LFO** (`STEP` or **`SEMI`** `-24..+24` st lock), **`STAGGR 0..100%`** (up to `360°` per-voice LFO phase stagger), plus `ENVQNT` / `ELOOP+`.
4. **`KOMPLEX`:** 4D chaotic/quantized morphing LFO (`3/4`) + **`FLAVOUR`** analog micro-variance.
5. **`MOD 40` (`SMAT 40`) & `MOD ADV`:** **40 per-track modulation slots** (with bulk `ED_CRV op 115` read/write/clear/meta), `57+` sources (LFOs, Envelopes, `TIDE 1..3`, `SWARM 1..8`, `ENVF`, `ALT`, `VMOD`, `SLFO`, `MAC 1..8`, `PAD X/Y/Z`, `POLY AT`, `CC74`), `LIN`/`EXP`/`LOG`/`S-CRV`/`STEP` curves, `BI`/`UNI`/`ABS`/`GATE` polarity, and `ADD`/`VCA` slot cross-modulation.
6. **`CORDS`, `TIDE SWM` & `NOTE LOCK`:** `16` modular cables driven by Sprott `TIDE 1..3` & `SWARM 1..8`, plus per-note pitch-class parameter locks (`NOTE LOCK`).

---

## 4. Macros, `WAYPNTS`, `TAPE MOT`, `XYZ PAD` & Scala Microtuning

![SAVE WAYPNTS 4-Corner Bilinear Morph](../images/fw_save_waypoints.png)

- **8 Universal Macros (`SAVE > MACROS 1..3`, `CC 56..63`), `WAYPNTS` & `TAPE MOT`:** Shape any engine via **`TIMBR`**, **`ENV`**, **`FILTR`**, **`CHAR`**, **`MOTN`**, **`SPACE`**, **`DRIVE`**, and **`PITCH`**; morph 4 snapshots (`A/B/C/D`) + Orbit LFO + **`FAVS 1-8`** on **`SAVE > WAYPNTS`**; record 4 lanes of synchronized knob motion (`FILT`/`TIMB`/`MOD`/`FX`) on **`SAVE > TAPE MOT`**; toggle **`Compare A/B`** (`op 114`); or reset edits cleanly with **`[ENV] + [HOME]`** (`op 116`).
- **Scala `.scl` & `.kbm` Microtuning (`SCL > MICRO 61` & `SAVE > FILES > TUNE`):** Import up to `16` `.scl` scales and `16` `.kbm` keyboard mappings from `/data/frankenlucca_unleashed/tunings/`.
- **`XYZ PAD` (`CC 85..88`):** Expressive 3-axis performance surface with **`HOLD`** freeze, 3 quick routes on `XYZ MAP`, and Super-Matrix sources `PADX`, `PADY`, `PADZ`.
