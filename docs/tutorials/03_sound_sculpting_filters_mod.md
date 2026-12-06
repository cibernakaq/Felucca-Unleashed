# Tutorial 03 — Sound Sculpting: ZDF Filters, Envelopes, LFOs & Super-Matrix

Every track in **FrankenLucca Unleashed (`v0.70`)** (hosted on **FrankenLucca Studio `0.7.0+`**, `org.frankenlucca.studio`, and native **VST3 / CLAP / LV2** DAW builds) shares a unified modulation architecture laid out in logical signal-flow order (**Signal → Filter → Envelopes → LFOs → Super-Matrix**), with **8 under-LCD knobs (`KN1..K8` w/ live `op 113` telemetry)**, instant **`MUTATE` / `UNDO` / `Compare A/B`** (`ED_CRV ops 112–114`), direct touchscreen editing (`FILTER`, `SHAPER`, `MSEG`, `XYZ PAD`, **`WAYPNTS` w/ `FAVS 1-8`**, **`SAVE > TAPE MOT` 4-track knob motion**), live **F1 + Twin F2 overlaid Bode curves**, **40-slot Super-Matrix (`SMAT 40`, bulk `op 115`)**, **`KOMPLEX` 4D LFO**, **`NOTE LOCK`**, and 8-bar Macro visualizers across the native **`480×360`** widescreen UI.

---

## 1. Filters: Engine Filter to Universal ZDF / Z-Plane Twin Filter

### Per-Engine Filter (`EDIT > FILTER`)
On engines with dedicated filter controls (such as `ANALOG`, `VA PRO` with **8 WDF/TPT models incl. `ST-MRPH` `LP->BP->HP->NOTCH`**, `RODEO`, `MARE`, `P5 REV4`, `JUNO`, `P600`, `DWAVE`, `SURGE`, `SEEDS`, or `GRNSM`), **`EDIT > FILTER`** displays a live interactive **Bode magnitude curve** (`LP`, `BP`, `HP`, plus **Twin F2 response** in `480×272` mode) showing cutoff position, slope, and resonant peaking in real time (and in **3D** mode when active!).

### Universal Twin Filter (`EDIT > TWIN FLT` & `TWIN 2/2`)
Available **on all 57 engines** right at the voice output stage:
- **19 Modes (`TYPE` — `OFF` + 18 Filter Algorithms):** `OFF`, `LP`, `BP`, `HP`, `NOTCH`, `LADDR` (4-pole Moog), `COMB`, **`OBX12`**, **`OBX24`** (Oberheim ZDF with Newton-Raphson damping), **`K35`** (aggressive MS-20 Sallen-Key), **`DIODE`** (TB-303/EMS ladder), **`ZPLAN`** (Airwindows 4-stage op-amp Z-Plane cascade), **`COMBB`** (bipolar Comb), Surge XT nonlinear modes **`CWARP`** (Cutoff Warp), **`RWARP`** (Resonance Warp), **`TRIPL`** (3-pole asymmetric multimode), Lote L4 modes **`VOWEL`** (morphing 3-band A→E→I→O→U formant resonator) and **`V.LPG`** (West Coast Vactrol Low-Pass Gate with organic strike + decay), plus **Lote L6 `8P-48`** (cascaded **8-pole `48 dB/oct`** resonant ZDF ladder).
- **Routing (`TWIN 2/2`):** Toggle **`SERI`** (series shaping after the primary engine filter) or **`PARA`** (parallel dual-filter `BLEND`), plus **`LINK ON`** to track primary cutoff moves proportionally.

### `EDIT > VOICE PRO` (`Lote L4`): Stereo Panner Maps, VoiceMod, Snap & Sostenuto
- **16 Panner Maps (`K1 PANMAP`):** `OFF`, `ALT`, `ALT50`, `ROT4`, `ROT8`, `SIDES`, `MIROR`, `REV`, `SPRD`, `CNTR+`, `PING3`, `TRIO`, `SWARM`, `WIDE2`, `STEP2`, and `OCTLR` assign dynamic per-voice stereo panning.
- **VoiceMod (`K2 VMOD`, `K3 VM.AMT`):** Applies per-voice micro-pitch/cutoff offsets (`ANLG`, `SPRD`, `HARM`, `CUST`) across voices 1–16 and exposes **`SM_SRC_VMOD`** in the Super-Matrix.
- **`SNAP` (`K4 SNAP`):** Instant DCA transient mode (`ON`) bypasses initial ramp latency on snappy plucks (`P_ATK <= 24`).
- **Sostenuto Pedal (`MIDI CC 66`):** Catches notes currently held when pressed without sustaining later notes.

### Audio-Rate Filter FM, Ring Mod & 6 ADAA Waveshapers (`EDIT > AUDIO FM`)
- **`FM SRC` (`OFF`, `OSC`, `SUB`, `TIDES`, `NOISE`) & `FM AMT` (`-100..+100%`):** Modulates Twin Filter cutoff sample-by-sample at **44.1 kHz** up to `±48` semitones for metallic, vocal, and bell overtones.
- **`FOLD` (`FolderADAA` — hold `GLO + K3` to choose shape):** **6 antiderivative anti-aliased (`ADAA`) waveshapers** (**`FOLD`**, **`ASYM`**, **`SIN`**, **`WEST`**, **`CHEB`**, **`SOFT`**) that fatten harmonics cleanly without digital aliasing.

---

## 2. Envelopes in Signal-Flow Order (`ENV`)

Tap **`ENV`** to step cleanly through all envelope generators:
1. **`ENV`:** Main Amp/Mod ADSR (`ATK / DEC / SUS / REL`) with shaded polygonal envelope view (or **3D relief envelope** in `3D = AUTO`).
2. **`ENV DEST`:** Fast routing to `PITCH`, `CUTOFF`, `SHAPE`, and tempo-synced `ESYNC`.
3. **`CYCLE` / `CYCLE 2`:** Universal cyclic looping envelope (`LOOP` / `ONCE`, `RISE`, `FALL`, quadratic `CURVE`).
4. **`ENV 2`:** Secondary ADSR modulator (`MS_ENV2`).
5. **`TIDES 2` (`ENV > TIDES 2`):** Mutable Instruments slope generator (`AD`, `AR`, `LOOP`, and **`AUDI`** `1V/oct` audio-rate oscillator from `20 Hz` to `10 kHz`).
6. **`MSEG` (`ENV > MSEG`):** Editable **8-node multi-segment envelope** with **`OFF` / `ONE` / `LOOP` / `PING`** modes and independent per-segment concavity curves.
7. **`#55 HYPER8` Per-Operator `DAHDSR` (`GR_H8_TMPL` Banks `3/4` & `4/4`):** Adds per-operator **`DELAY`** (`0..2s`), peak **`HOLD`** (`0..2s`), **`ENV LOOP`** (`OFF` / `STAGE` D→A / `FULL` A..D while gate held), and **`ENV QUANT`** (`1..15` discrete amplitude steps) across all 8 FM/PM/PD operators.

---

## 3. LFOs, 16-Node Shaper & 24-Slot Super-Matrix (`LFO`)

Tap **`LFO`** in order:
1. **`LFO` → `LFO 2` → `LFO DEST` → `LFO 2A` / `LFO 2B`:** Two full LFOs per track including **`CHAO`** (non-repeating chaotic wave) and **`SHAP`** (custom waveform).
2. **`SHAPER` (`LFO > SHAPER`):** Interactive **16-node curve editor** (`RAMP`, `STEP`, `SMTH`) usable by both `LFO 1` and `LFO 2`.
3. **`CORDS` & `TIDE SWM` (`Tessera`):** `16` modular cables per track driven by **3 Sprott chaotic attractors (`TIDE 1..3`)**, an 8-oscillator **`SWARM 1..8`** chorus, and live `112`-column `MOD SCOPE`.
4. **`LFO STEP` (`LFO` Last Page — *Lote L5*):**
   - **64-Step LFO (`SLFO`, `LENGTH 2..64`, `SLFO ADV`):** Clocked or Note-On advancing 64-step modulator (`STEP`), or **Semi Lock (`SEMI`)** locking steps cleanly to **`-24..+24` semitones** + exposing **`SM_SRC_SLFO`** in Super-Matrix.
   - **Per-Voice Phase Stagger (`STAGGR 0..100%`):** Spreads LFO phase evenly up to `360°` across voices for living chorus/filter motion.
   - **Envelope Quantize & AD Loop (`ENVQNT` / `ELOOP+`):** Stepped "spit" ADSR quantization (`1..64`) or continuously looping Attack→Decay envelopes while held.
5. **`MOD 24` & `MOD ADV` (24-Slot Super-Matrix):**
   - **57 Sources (`SM_SRC_*`, `OFF` + 56 Active Sources):** LFO 1/2, ENV 1/2, `CYCLE`, `MSEG`, Mod Lanes `ML1..ML4`, `TIDE 1..3`, `SWARM 1..8`, **`ENVF`** (live audio envelope follower), **`ALT`** (per-voice alternating `-1/+1` polarity), **`VMOD`** (per-voice VoiceMod), **`SLFO`** (64-Step LFO), Macros **`MAC 1..8`**, `PAD X/Y/Z`, Velocity, Keytrack, Mono Aftertouch, **Poly-Aftertouch (`0xA0`)**, and **MPE Slide (`CC74`)**.
   - **Shapes & Polarity (`MOD ADV`):** Select **`LIN` / `EXP` / `LOG` / `S-CRV` / `STEP`** curves and **`BI` / `UNI` / `ABS` / `GATE`** polarity, or cross-modulate another slot's **`M1..M24 AMT`** in `ADD` or `VCA` mode (plus Lote L6 destinations `ARP_ENT`, `ARP_OFF`, `SLFO_RTE`, and `SCMP`).

---

## 4. Universal Hardware Macros, Scala `.scl` & `XYZ Touch Matrix`

- **8 Universal Macros (`SAVE > MACROS 1..3`, `CC 56..63`), `H8 MACRO` & `WAYPNTS`:** Shape any of the **57 engines** consistently via **`TIMBR`**, **`ENV`**, **`FILTR`**, **`CHAR`**, **`MOTN`**, plus **`SPACE`** (`CC61`), **`DRIVE`** (`CC62`), and **`PITCH`** (`CC63`) with live 8-bar visualizers (`480×360`), morph 4 captured snapshots (`A/B/C/D`) + Orbit LFO on **`SAVE > WAYPNTS`**, apply **`EDIT > H8 MACRO`** curated templates on `#55 HYPER8`, toggle per-track **`Compare A/B`** (`ED_CRV op 114`), bulk-sync **`SMAT 40`** (`op 115`), or trigger bounded `FX`/`ENV` styles via **`Mutator Smart Explorer`**.
- **Scala `.scl` & `.kbm` Microtuning (`SCL > MICRO 61` & `SAVE > FILES > TUNE`):** Import up to `16` Huygens-Fokker `.scl` scales (including non-octave periods such as Bohlen-Pierce `3/1` or Carlos Alpha) and `16` complementary `.kbm` keyboard mappings (non-linear key assignments, `'x'` unmapped keys, formal octaves, and `Hz` reference frequency anchoring such as `432 Hz`) from `/data/frankenlucca_unleashed/tunings/`, selecting scales on `K1` and `.kbm` maps on `K4` inside `MICRO 61`.
- **`XYZ PAD` (`CC 85..88`):** Expressive 3-axis performance surface with **`HOLD`** freeze, 3 direct bindings on `XYZ MAP`, plus `PADX`, `PADY`, `PADZ` sources inside the Super-Matrix.
