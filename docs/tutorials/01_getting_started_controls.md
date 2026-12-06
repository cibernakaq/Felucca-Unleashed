# Tutorial 01 — Getting Started, General Controls, Navigation & DAW Plugins

Welcome to **FrankenLucca Unleashed**, a **32-voice**, **4-part multitimbral**, **61-engine** open-source workstation synthesizer running inside **FrankenLucca Studio** (`org.frankenlucca.studio`, via **Hybrid Native ARM64 Multi-Core `libfm1core_frankenlucca.so`** or portable **`.rfm1`** WebAssembly cores) and natively as **`VST3` / `CLAP` / `LV2` DAW plugins**. It boots directly with the vibrant **`PRISM`** spectrum theme, **native `480×360` (4:3) dual-pane widescreen visuals**, **8 under-LCD rotary knobs (`KN1..K8` w/ live `op 113` telemetry)**, **`< ENG | ENGINE | ENG >` + 61-engine picker**, **direct `T1..T4` track switching**, **`LATCH` / `TAP` / `MUTATE` / `UNDO` / `Compare A/B` / `RST` reset**, **direct touchscreen canvas control (`touch1`)**, **1-tap `HELP` (`GLO + EDIT`) & `PANIC` (`CC 123`)**, and **plug-and-play MIDI controller profiles**!

![Home Overview](../images/fw_home.png)

---

## 1. Workflow Philosophy & Signal-Flow Navigation

Every button group follows the natural left-to-right audio signal chain (`Osc / Source ─▶ Sub / Dual ─▶ Mix ─▶ Filter / ZDF / AudioFM ─▶ Envelopes ─▶ LFO / Matrices ─▶ Sends / Inserts ─▶ Chorus / Delay / Reverb / After ─▶ Master ─▶ Out`):

1. **`SELECT` knob (default):** Steps smoothly across pages inside the active button group without altering tempo.
2. **`GLO` + `SELECT`:** Hold **`GLO`** and turn **`SELECT`** to adjust global **`BPM`** (`40..240`) from anywhere, or dial `BPM` directly on `HOME → CLOCK` (`K1`).
3. **Native `480×360` Widescreen, `8` Under-LCD Knobs (`KN1..K8`), `Compare A/B` & 1-Tap Reset:**
   - Lists (`SAVE > PRESETS`, `USER`, `PHRASES`, `AUTOMATION`) render **13 visible rows** across the full **`480×360`** canvas.
   - **`KN1..K4`** control Row 1 (`K1..K4`), while **`KN5..K8`** control companion Row 2 (`K5..K8`, hardware `[ARP] + K1..K4`), or switch seamlessly to **`MACROS 1–8` (`CC 56..63`)**.
   - **Workstation Strip (`ED_CRV ops 112–117`):** Step engines with **`< ENG | ENGINE | ENG >`**, open the **61-engine picker**, switch active parts with **`T1..T4`**, use **`LATCH`**, **`TAP`**, **`MUTATE`**, **`UNDO`**, **`Compare A/B`**, or tap **`RST`** (or hardware **`[ENV] + [HOME]`**) to reset the active page, family, or track to its captured preset baseline (`op 116`).
   - **Direct Canvas Touch (`touch1`) & Help (`GLO + EDIT`):** Touch and drag directly across parameter cards (`Row 1` & `Row 2`), lower-right `T1..T4` mixer faders, `FX > FX` vertical LED faders, `HOLD = FX` 4×4 pads, `WAYPNTS`, `WAVE+` waterfall/scrub, `XYZ PAD`, `FILTER` Bode curve, `SHAPER`, `MSEG`, `STEP`, `PARTS`, lists, and menus — and press **`GLO + EDIT`** anywhere to open the 3-tab **Contextual Help Overlay** (`1:ENGINE`, `2:FX CHAIN`, `3:PAGE & KEYS`).
4. **Bottom Family Color Bar & `3D = AUTO`:** A family-colored indicator stripe runs along the footer beside 16 wide step LEDs, while `PRISM` theme and `3D = AUTO` spectrum/envelope/filter/LFO visualizers are active on boot.

---

## 2. Panel Layout & Signal-Flow Button Groups

| Button / Group | Page Cycle (Signal-Flow Order) | Hold (`HOLD`) Shortcut |
| --- | --- | --- |
| **`HOME`** | `HOME` → `MIXER` → `CLOCK` → `PARTS` → `PARTS 2` | System **`MENU`** (Audio, MIDI, Display, System, Info, About) |
| **`EDIT`** | `EDIT 1` → `EDIT 2` → engine pages (`FILTER`, `VA PRO+`, `WAVE+`, `H8 MACRO`, `VITALIS`, `PLAITS+`, `BRAIDS+`, `OPERATOR`, `P5`, `P600`, `LANES`, `SLICES`) → `DUAL ENG` → `DUAL MOD` → `SUB OSC` → `AUDIO FM` (`DIGI FRM`) → `TWIN FLT` → `TWIN 2/2` → `FUMI ART`/`BND` → `VOICE` → `VOICE 2..4` → `VOICE PRO` | Quick engine family picker (`SAVE > PRESETS`) |
| **`ENV`** | `ENV` → `ENV DEST` → `ENV 2` → `CYCLE` → `CYCLE 2` → `MSEG` → `TIDES 2` | `ENV + HOME` (1-tap page reset) / `ENV + PRESETS` (×10 jump) |
| **`LFO`** | `LFO` → `LFO 2` → `LFO DEST` → `LFO 2A` → `LFO 2B` → `LFO B` → `SHAPER` → `LFO STEP` → `KOMPLEX` → `MOD` → `MOD 40` → `MOD ADV` → `CORDS` → `TIDE SWM` → `MATRIX` → `NOTE LOCK` | Momentary live LFO trigger |
| **`FX`** | `FX` → `INSERT` → `INSRT 1M` → `INSERT 2` → `INSRT 2M` → `INSERT 3` → `INSRT 3M` → `VOCODER` → `SLICER` → `CHORUS` → `MI FX` → `DLY` → `DLY 2` → `DLY 3` → `REVERB` → `AFTER` → `MASTER` → `MASTER 2` → `FFT SPEC` | `480×360` **`HOLD = FX`** (`PUNCH-IN FX` 4×4 pads + `TRACKS & SENDS`) |
| **`SCL`** | `SCL` → `CHORD` (`LATCH`/`MEM`) → `EXT` → `TUNING` → `MICRO` → `MICRO 61` (Scala `.scl`/`.kbm`) → `KEY` → `STRUM` → `FOLLOW` | Quick root/transpose on keyboard |
| **`SAVE`** | `USER` → `PRESETS` → `PRST FIND` → `PHRASES` → `PROJECT` → `TOOLS` → `FILES` (`9` `/data/` folders) → `MORPH` → `MACROS 1..3` → `PERF` → `XYZ PAD`/`MAP` → `WAYPNTS` (`FAVS 1-8`) → `TAPE MOT` | `Undo` last load/edit |
| **`ARP`** | `ARP` → `ARP 2` → `ARP 3` (`TRILL`/`OROSHI`) → `ARP PRO` → `ARP SEQ` (`SEQARP`) → `ARP TAP` | Quick arpeggiator adjust |
| **`SEQ`** | Base `Skiff` (`STEP`, `DETAIL`, `NOTES`, `FEEL`, `TAKE`, `AUTOMATION`, `MOD LNS`, `SPICE`) → `SEQ MIX` → `Tessera` (`LIVE GEN`, `GEN MOD`, `EVOLVE`, `TWEAK`, `LOGIC`, `GEN`, `GEN 2`, `CAPTURE`, `CHNCE+TX`, `FORM`, `LENGTH`, `TIMING`) | Quick length, swing & gate |

---

## 3. Preset Browser, Zero `"INIT"` Default Rule & Search

![SAVE PRESETS 13-Row Browser](../images/fw_save_presets.png)

FrankenLucca Unleashed includes **1,807 built-in browsable presets** across all **61 selectable engines** plus **611 external Surge XT presets** via `/data/frankenlucca_unleashed/presets/`:
- **Zero Default `"INIT"` Policy:** Booting or switching engines always loads an expressive, clip-free showcase preset (`first_showcase_preset()`). Neutral `"INIT"` patches live cleanly under `LIST = INIT` (`CAT_INIT`) or `SAVE > TOOLS > INIT`.
- **Browse (`SAVE > PRESETS`):** `K1` scrolls presets across **13 visible rows**, `K2` switches synthesis engine, `K3` toggles Favorite (`FAV`), `K4` filters categories (`ALL`, `FAV`, `BASS`, `LEAD`, `PAD`, `PLUCK`, `KEYS`, `DRUM`, `FX`, `INIT`), and `OCT+` toggles **`SORT: A-Z`**.
- **Search (`SAVE > PRST FIND`):** Dial up to 4 characters on `K1..K4` (`A-Z`, `0-9`, space — try **`U L`** for the `"UL ..."` Showcases or **`S X`** for Surge XT Showcases) and clear with `OCT-`.
- **External Surge XT Banks (`SAVE > FILES > PRST`):** Auto-syncs `/data/frankenlucca_unleashed/presets/` with strict deduplication under **`[ALL: N PRST]`** or individual `SX_*.u1p` banks (see [Tutorial 06](06_surge_data_pack_guide.md)).

---

## 4. 4-Track Multitimbrality (`PARTS` / `PARTS 2`), `ROUTE_FOLW` & Perceptual Curves

![4-Timbral PARTS Performance](../images/fw_parts.png)

- **`PARTS` & `PARTS 2` (`HOME → MIXER → CLOCK → PARTS → PARTS 2`):**
  - **`MONO`:** Plays the selected active track (`T1..T4`).
  - **`LAYER`:** Stacks any of the **11 combinations** of 2, 3, or all 4 parts (`1+2` .. `ALL`), with optional velocity crossfade (`XFADE`) or dual-mono (`DUEL`).
  - **`SPLIT`:** Splits the keyboard into `LOW` and `HI` zones around **`SPLIT`** (`C1..C7`).
  - **`R-RBN` / `RND-R`:** Round-robin or random-robin voice rotation across active parts.
  - **`PARTS 2`:** Independently toggle `PART ON/OFF` per track with 0% CPU on bypassed parts while keeping dimmed status cards visible.
- **`ROUTE_FOLW` Default MIDI Routing (`MENU > MIDI > MIDI IN = FOLW`):** MIDI Channel 1 automatically follows whichever active track (`T1..T4`) or `PARTS` layer/split is selected, while Channels 2–4 address `T2..T4` individually. Multi-channel (`CH1-4`, `CH5-8`, `CH9-12`, `CH13-16`), `SEL`, `TRACK`, and `MPE` modes remain one tap away, protected by `kwasub_voice_guard` anti-stuck-note release.
- **Perceptual Curves (`MENU > AUDIO > CURVE: PRO / STOCK`):** **`PRO`** (default) applies musical Audio Taper on `LEVEL`, progressive log-drive on `DIST`, Equal-Power `cos`/`sin` crossfades on inserts, concave FX sends, and log-$Q$ filter resonance sweeps.

---

## 5. Native DAW Plugins (`VST3` + `CLAP` + `LV2`)

FrankenLucca Unleashed compiles natively into clean-room, zero-SDK-dependency DAW plugins (`daw/`) for **Windows 11 (`x86_64-win`)** and **Linux (`x86_64-linux` & `aarch64-linux` Raspberry Pi 5)**:

```sh
cmake -S daw -B build/daw
cmake --build build/daw
ctest --test-dir build/daw --output-on-failure
```

- **Generated Bundles:** `build/daw/FrankenLucca.vst3`, `build/daw/FrankenLucca.clap`, and `build/daw/frankenlucca.lv2`.
- **Capabilities:** Runs the exact 44.1 kHz C/C++ DSP engine with automatic host sample-rate resampling (`48 kHz`, `96 kHz`), Polyphonic Aftertouch, Pitch Bend, 12 automatable host parameters (`MACRO0..MACRO7` / `CC 56..63`, `TRACK`, `ENGINE`, `MASTER`, `BPM`), full `ED_CRV` SysEx control (`ops 112–117`), `.f11`/`.u1p` state serialization, and `240×180` / `480×360` RGB565 framebuffer hooks. See [`daw/README.md`](../../daw/README.md).
