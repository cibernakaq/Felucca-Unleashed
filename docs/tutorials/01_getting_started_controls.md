# Tutorial 01 — Getting Started, General Controls & Fast Navigation

Welcome to **Felucca Unleashed (`v0.40`)**, a **32-voice**, **4-part multitimbral**, **56-engine** open-source workstation synthesizer designed exclusively for **Remote FM-1 (`v0.4.0+` / [`RemoteFM1Android v0.4.0`](https://github.com/cibernakaq/RemoteFM1Android/releases/tag/v0.4.0))** on Android — booting out of the box with the vibrant **`PRISM`** spectrum theme, **native `480×360` (4:3) `fb1` dual-pane widescreen visuals**, **direct touchscreen canvas control (`touch1`)**, **`GLO + EDIT` contextual Help Overlay**, and live **3D audio/waveform visualizers (`AUTO`)** active!

---

## 1. Workflow Philosophy

Since `v0.25`, the panel follows the natural audio signal flow with effortless one-handed navigation:

1. **`SELECT` knob (default):** Turns directly between pages inside the active button group without accidentally altering tempo.
2. **`GLO` + `SELECT`:** Hold **`GLO`** and turn **`SELECT`** to adjust global **`BPM`** (`40..240`) from *anywhere*. (You can also dial `BPM` directly on `HOME → CLOCK` with `K1`).
3. **Native `480×360` Widescreen, Companion Knobs & Direct Touch (`touch1`, `GLO + HOME`):**
   - Since `v0.40`, Felucca Unleashed renders natively at **`480×360` (4:3)** with **`8` simultaneous knobs (`K1..K4` + `[ARP]+K1..K4`)** across Android tablets (`RemoteFM1Android v0.4.0+`) and SBC screens, while **`GLO + HOME`** toggles top-row dual-card visibility (`VIEW: DUAL/STD`).
   - You can **touch and drag directly on screen** across parameter cards (`Row 1` & `Row 2`), lower-right `T1..T4` mixer faders, `WAYPNTS` 4-corner pad, `WAVE+` waterfall/scrub, `XYZ PAD`, `FILTER`, `SHAPER`, `MSEG`, `STEP` steps, `PARTS`, lists, and menus — and press **`GLO + EDIT`** anywhere to open the **Contextual Help Overlay** (`ENG`, `FX`, `KEYS`)!
4. **Bottom Family Color Bar:** Every button group (`ENV`, `LFO`, `FX`, `SCL`, `EDIT`, `SAVE`, `ARP`, `SEQ`, `HOME`) displays a themed color stripe above the footer so you always know which family you are editing.
5. **Vibrant Default Look (`MENU > DISPLAY`):** Ships with **`PRISM`** as default theme (alongside **`AURORA`**, **`SOLAR`**, `NEON`, `QUARK`, `SKIFF`, `CRYPT`, etc.) and **`3D = AUTO`** spectrum/envelope/filter/LFO visualizers enabled by default.

---

## 2. Panel Layout & Button Families

| Button / Group | Page Cycle | Hold (`HOLD`) Shortcut |
| --- | --- | --- |
| **`HOME`** | `HOME` → `MIXER` → `CLOCK` → `PARTS` → `PARTS 2` | System **`MENU`** (Audio, MIDI, Display, System, Info, About) |
| **`EDIT`** | Engine controls (`EDIT 1/2`), `FILTER`, `VOICE`, `DUAL ENG` | Quick engine family picker (`SAVE > PRESETS`) |
| **`ENV`** | `ENV` → `ENV DEST` → `CYCLE` → `ENV 2` → `TIDES 2` → `MSEG` | `ENV + PRESETS` (×10 preset jump) / `ENV + KNOB` (reset) |
| **`LFO`** | `LFO` → `LFO 2` → `LFO DEST` → `LFO 2A/B` → `SHAPER` → `CORDS` → `MOD 24` | Momentary live LFO trigger |
| **`FX`** | `FX` → `SLICER` → `INSERT 1` → `INSRT 1M` → `INSERT 2..3` → `DLY` → `REVERB` → `CHORUS` → `MASTER` | Live **FX Punch-In** performance layer (white keys) + Track Mutes |
| **`SCL`** | `SCL` → `CHORD` (`LATCH`/`MEM`) → `TUNING` → `MICRO` → `STRUM` → `FOLLOW` → `MICRO 61` (Scala `.scl`) | Quick root/transpose on keyboard |
| **`SAVE`** | `USER` → `PRESETS` → `PRST FIND` → `PHRASES` → `PROJECT` → `FILES` (`9` `/data/` folders incl. `WTAB`/`SAMP`/`PRST`/`TXT`/`TUNE`) → `MORPH` → `MACROS 1..3` (`8` Macros) → `XYZ PAD` | `Undo` last load/edit |
| **`ARP`** | `ARP` → `ARP 2` → `ARP 3` (`TRILL`/`OROSHI`) → **`ARP PRO`** → **`ARP SEQ` (`SEQARP`)** → **`ARP TAP`** | Quick arpeggiator adjust |
| **`SEQ`** | Base **`Skiff`** (`STEP`, `DETAIL`, `NOTES`, `FEEL`, `TAKE`, `AUTOMATION`, `MOD LNS`, `SPICE`) → **`SEQ MIX`** → **`Tessera`** (`LIVE GEN`, `EVOLVE`, `TWEAK`, `LOGIC`) | Quick length, swing & gate |

---

## 3. Advanced Preset Finder (`SAVE > PRESETS`, `PRST FIND` & `FILES > PRST`)

With **1,531 built-in browsable presets** (`1,361` core engine patches + **611** external Surge XT presets via `/data/presets/`), finding the right sound takes seconds:

### Step A: Browse by Engine or Category (`SAVE > PRESETS`)
- `K1`: Scrolls filtered presets.
- `K2`: Changes synthesis engine.
- `K3`: Toggles **Favorite (`FAV`)**.
- `K4`: Switches category filter (`ALL`, `FAV`, `BASS`, `LEAD`, `PAD`, `PLUCK`, `KEYS`, `DRUM`, `FX`, `INIT`, etc.).
- Press **`OCT+`** inside `PRESETS` or `PRST FIND` to toggle **Alphabetical Sort (`SORT: A-Z` / `DEFAULT`)**.

### Step B: Search by up to 4 Letters (`PRST FIND`)
1. Tap `SAVE` to open **`PRST FIND`**.
2. Turn **`K1` (`CH 1`)**, **`K2` (`CH 2`)**, **`K3` (`CH 3`)**, **`K4` (`CH 4`)** for letters/digits (`A-Z`, `0-9`, wildcard space).
   - For example: type **`B E L L`** for bells, **`U L`** for the **34 `"UL ..."` Showcase presets**, or **`S X`** for **Surge XT Showcases**.
3. Return to **`PRESETS`** to audition the filtered list with `K1`, or press **`OCT-`** inside `PRST FIND` to clear the query.
4. For the **611 external Surge XT presets (`SX_*.u1p`)**, open **`SAVE > FILES > PRST`** — Felucca Unleashed auto-syncs `/data/presets/` at startup with automatic deduplication so you can browse all synced presets directly under **`[ALL: N PRST]`** or open individual `SX_*.u1p` banks (see [Tutorial 06](06_surge_data_pack_guide.md)).

---

## 4. 4-Track Multitimbrality (`PARTS` & `PARTS 2`)

Tap `HOME` to reach **`PARTS`**:
- **`MONO`:** Plays only the selected track.
- **`LAYER`:** Stacks 2, 3, or all 4 tracks simultaneously, with optional velocity crossfade (`XFADE`) on `MACROS 2`.
- **`SPLIT`:** Splits the keyboard into `LOW` and `HI` zones around **`SPLIT`** (`C1..C7`).
- **`PARTS 2`:** Independently toggle `PART ON/OFF` per track without losing sound settings or spending CPU on muted parts.

---

## 5. Perceptual Parameter Curves (`MENU > AUDIO > CURVE`)

**`PRO`** mode is active by default: `LEVEL`, `DIST`, `FX` sends, resonance `RES`, and `ADSR` envelopes follow smooth musical logarithmic/quadratic response curves. Switch to **`STOCK`** at any time if loading legacy projects requiring raw linear math.
