# Tutorial 01 — Getting Started, General Controls, Navigation & DAW Plugins

Welcome to **FrankenLucca Unleashed (`v0.70`)**, a **32-voice**, **4-part multitimbral**, **57-engine** open-source workstation synthesizer designed for **FrankenLucca Studio (`v0.7.0+`, `org.frankenlucca.studio`, formerly Remote FM-1 — [`RemoteFM1Android v0.7.0`](https://github.com/cibernakaq/RemoteFM1Android/releases/tag/v0.7.0))** Android host and native **VST3 / CLAP / LV2** DAW builds (with a medium/long-term roadmap to standalone **Raspberry Pi 5** & **DIY MIDI Hardware Synthesizer** SBC hardware) — booting out of the box with the vibrant **`PRISM`** spectrum theme, **native `480×360` (4:3) `fb1` dual-pane widescreen visuals** (`1×..2×` Settings scale, default `1.50×`), **8 under-LCD rotary Workstation knobs (`KN1..K8` / Row 1 `K1..K4` + Row 2 `K5..K8` with live `op 113` 8-slot telemetry)**, **`< ENG | ENGINE | ENG >` + 57-engine picker**, **direct `T1..T4` track switching**, **`LATCH` / `TAP` / `MUTATE` / `UNDO` / `Compare A/B`** workstation controls (`ED_CRV ops 112–115`), **sculpted synthesizer keybed + `KeybedTheme`**, **direct touchscreen canvas control (`touch1`)**, **1-tap `HELP` (`GLO + EDIT`) & `PANIC` (`CC 123`)**, and **Novation Launchkey 49 MK4 Plug & Play auto-mapping**!

---

## 1. Workflow Philosophy

Since `v0.25`, the panel follows the natural audio signal flow with effortless one-handed navigation:

1. **`SELECT` knob (default):** Turns directly between pages inside the active button group without accidentally altering tempo.
2. **`GLO` + `SELECT`:** Hold **`GLO`** and turn **`SELECT`** to adjust global **`BPM`** (`40..240`) from *anywhere*. (You can also dial `BPM` directly on `HOME → CLOCK` with `K1`).
3. **Native `480×360` Widescreen, `8` Under-LCD Knobs (`KN1..K8`), Workstation Telemetry & `Compare A/B` (`v0.60–v0.70`):**
   - FrankenLucca Unleashed renders natively at **`480×360` (4:3)** with **13 visible rows** in list browsers (`SAVE > PRESETS`, `USER`, `PHRASES`, `AUTOMATION`), **`Settings → Display → Screen scale` (`1×..2×`, default `1.50×`)**, and **8 under-LCD Workstation knobs (`KN1..K8`)** directly mapped via **`ED_CRV op 112`** with live **8-slot parameter labels & values streamed via `ED_CRV op 113`**: **`KN1..K4`** drive Row 1 (`K1..K4`), while **`KN5..K8`** drive companion Row 2 (`K5..K8`, mirroring physical `[ARP] + K1..K4`), or switch seamlessly to **`MACROS 1–8` (`CC 56..63`)**.
   - **Workstation Control Strip (`ED_CRV ops 112–115`):** Use **`< ENG | ENGINE | ENG >`** to step engines cleanly or tap the center **`ENGINE`** pill to open the **57-engine picker**; tap **`T1..T4`** directly to switch the active synth part (`song.sel`), use **`LATCH`** (`ARP LATCH`), **`TAP`** (`TAP TEMPO`), **`MUTATE`**, and **`UNDO`** for instant sound-design iteration, snapshot and glitch-free audition **`Compare A/B`** (`op 114`), and bulk-sync all 40 Super-Matrix slots (`op 115`).
   - **Sculpted Synthesizer Keybed & `KeybedTheme`:** Play directly on the sculpted hardware-style synthesizer keybed with selectable **`KeybedTheme`** visual styles (`Compact Test` or `2-Row 8-Oct` `C0..C8`, zoom `8..28` keys/row) paired with left-side Pitch Bend & Mod wheels.
   - **Direct Canvas Touch (`touch1`) & Help (`GLO + EDIT`):** Touch and drag directly on screen across parameter cards (`Row 1` & `Row 2`), lower-right `T1..T4` mixer faders, `WAYPNTS` 4-corner pad, `WAVE+` waterfall/scrub, `XYZ PAD`, `FILTER`, `SHAPER`, `MSEG`, `STEP` steps, `PARTS`, lists, and menus — and press **`GLO + EDIT`** anywhere to open the **Contextual Help Overlay** (`ENG`, `FX`, `KEYS`)!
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
| **`SAVE`** | `USER` → `PRESETS` → `PRST FIND` → `PHRASES` → `PROJECT` → `FILES` (`9` `/data/` folders incl. `WTAB`/`SAMP`/`PRST`/`TXT`/`TUNE`) → `MORPH` → `MACROS 1..3` → `XYZ PAD` → **`WAYPNTS` (`FAVS 1-8`)** → **`TAPE MOT`** | `Undo` last load/edit |
| **`ARP`** | `ARP` → `ARP 2` → `ARP 3` (`TRILL`/`OROSHI`) → **`ARP PRO`** → **`ARP SEQ` (`SEQARP`)** → **`ARP TAP`** | Quick arpeggiator adjust |
| **`SEQ`** | Base **`Skiff`** (`STEP`, `DETAIL`, `NOTES`, `FEEL`, `TAKE`, `AUTOMATION`, `MOD LNS`, `SPICE`) → **`SEQ MIX`** → **`Tessera`** (`LIVE GEN`, `EVOLVE`, `TWEAK`, `LOGIC`) | Quick length, swing & gate |

---

## 3. Advanced Preset Finder (`SAVE > PRESETS`, `PRST FIND` & `FILES > PRST`)

With **1,679 built-in browsable presets** (including **`48`** OSS presets in `#0 ANALOG`, `61` in `#29 WAVE`, `24` in `#56 VA PRO`, `24` in `#57 SEEDS`, `120` in `#53 SURGE` + **611** external Surge XT presets via `/data/presets/`), finding the right sound across **13 visible browser rows** takes seconds:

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
4. For the **611 external Surge XT presets (`SX_*.u1p`)**, open **`SAVE > FILES > PRST`** — FrankenLucca Unleashed auto-syncs `/data/frankenlucca_unleashed/presets/` at startup with automatic deduplication so you can browse all synced presets directly under **`[ALL: N PRST]`** or open individual `SX_*.u1p` banks (see [Tutorial 06](06_surge_data_pack_guide.md)).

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

---

## 6. Native DAW Plugins (`VST3` + `CLAP` + `LV2`, `v0.70`)

Since **`v0.70`**, FrankenLucca Unleashed also compiles natively into clean-room, zero-SDK-dependency DAW plugins (`daw/`) for **Windows 11 (`x86_64-win`)** and **Linux (`x86_64-linux` & `aarch64-linux` Raspberry Pi 5)**:

1. **Build & Validate:**
   ```sh
   cmake -S daw -B build/daw
   cmake --build build/daw
   ctest --test-dir build/daw --output-on-failure
   ```
2. **Generated Bundles:**
   - **VST3:** `build/daw/FrankenLucca.vst3` (loadable on Windows 11 & Linux DAWs such as Reaper, Bitwig Studio, Ableton Live, Cubase, Ardour).
   - **CLAP:** `build/daw/FrankenLucca.clap` (Bitwig Studio, Reaper, FL Studio).
   - **LV2:** `build/daw/frankenlucca.lv2` (Ardour, Carla, Zynthian / Raspberry Pi 5 Linux `aarch64`).
3. **DAW Features:** Runs the exact 44.1 kHz C/C++ DSP engine with automatic host sample-rate resampling (`48 kHz`, `96 kHz`, etc.), Polyphonic Aftertouch, Pitch Bend, 12 automatable host parameters (`MACRO0..MACRO7` / `CC 56..63`, `TRACK`, `ENGINE`, `MASTER`, `BPM`), full `ED_CRV` SysEx control (`ops 112–115`), `.f11`/`.u1p` project & preset state recall, and `240×180` / `480×360` RGB565 framebuffer rendering. See [`daw/README.md`](../../daw/README.md) for details.
