# Tutorial 03 — Sound Sculpting: ZDF Filters, Envelopes, LFOs & Super-Matrix

Every track in **Felucca Unleashed (`v0.34`)** shares a unified modulation architecture laid out in logical signal-flow order (**Signal → Filter → Envelopes → LFOs → Super-Matrix**).

---

## 1. Filters: Engine Filter to Universal ZDF / Z-Plane Twin Filter

### Per-Engine Filter (`EDIT > FILTER`)
On engines with dedicated filter controls (such as `ANALOG`, `RODEO`, `MARE`, `P5 REV4`, `JUNO`, `P600`, `DWAVE`, `SURGE`, or `GRNSM`), **`EDIT > FILTER`** displays a live interactive **Bode magnitude curve** (`LP`, `BP`, `HP`) showing cutoff position, slope, and resonant peaking in real time (and in **3D** mode when active!).

### Universal Twin Filter (`EDIT > TWIN FLT` & `TWIN 2/2`)
Available **on all 53 engines** right at the voice output stage:
- **16 Modes (`TYPE`):** `OFF`, `LP`, `BP`, `HP`, `NOTCH`, `LADDR` (4-pole Moog), `COMB`, **`OBX12`**, **`OBX24`** (Oberheim ZDF with Newton-Raphson damping), **`K35`** (aggressive MS-20 Sallen-Key), **`DIODE`** (TB-303/EMS ladder), **`ZPLAN`** (Airwindows 4-stage op-amp Z-Plane cascade), **`COMBB`** (bipolar Comb), plus Surge XT nonlinear modes **`CWARP`** (Cutoff Warp), **`RWARP`** (Resonance Warp), and **`TRIPL`** (3-pole asymmetric multimode).
- **Routing (`TWIN 2/2`):** Toggle **`SERI`** (series shaping after the primary engine filter) or **`PARA`** (parallel dual-filter `BLEND`), plus **`LINK ON`** to track primary cutoff moves proportionally.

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

---

## 3. LFOs, 16-Node Shaper & 24-Slot Super-Matrix (`LFO`)

Tap **`LFO`** in order:
1. **`LFO` → `LFO 2` → `LFO DEST` → `LFO 2A` / `LFO 2B`:** Two full LFOs per track including **`CHAO`** (non-repeating chaotic wave) and **`SHAP`** (custom waveform).
2. **`SHAPER` (`LFO > SHAPER`):** Interactive **16-node curve editor** (`RAMP`, `STEP`, `SMTH`) usable by both `LFO 1` and `LFO 2`.
3. **`CORDS` & `TIDE SWM` (`Tessera`):** `16` modular cables per track driven by **3 Sprott chaotic attractors (`TIDE 1..3`)**, an 8-oscillator **`SWARM 1..8`** chorus, and live `112`-column `MOD SCOPE`.
4. **`MOD 24` & `MOD ADV` (24-Slot Super-Matrix):**
   - **47+ Sources (`SM_SRC_*`):** LFO 1/2, ENV 1/2, `CYCLE`, `MSEG`, Mod Lanes `ML1..ML4`, `TIDE 1..3`, `SWARM 1..8`, **`ENVF`** (live audio envelope follower), **`ALT`** (per-voice alternating `-1/+1` polarity), Macros `MAC 1..5`, `PAD X/Y/Z`, Velocity, Keytrack, Mono Aftertouch, **Poly-Aftertouch (`0xA0`)**, and **MPE Slide (`CC74`)**.
   - **Shapes & Polarity (`MOD ADV`):** Select **`LIN` / `EXP` / `LOG` / `S-CRV` / `STEP`** curves and **`BI` / `UNI` / `ABS` / `GATE`** polarity, or cross-modulate another slot's **`M1..M24 AMT`** in `ADD` or `VCA` mode.

---

## 4. Universal Macros & `XYZ Touch Matrix` (`SAVE > MACROS` / `XYZ PAD`)

- **5 Universal Macros (`TIMBR`, `ENV`, `FILTR`, `CHAR`, `MOTN`):** Shape any of the 53 engines consistently from `SAVE > MACROS` or MIDI `CC 56..60`.
- **`XYZ PAD` (`CC 85..88`):** Expressive 3-axis performance surface with **`HOLD`** freeze, 3 direct bindings on `XYZ MAP`, plus `PADX`, `PADY`, `PADZ` sources inside the Super-Matrix.
