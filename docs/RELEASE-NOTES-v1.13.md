# FrankenLucca Unleashed `v1.13` — Release Notes

**Release:** `v1.13` (`frankenlucca_unleashed-1.13.rfm1`, `NATIVE MC` Hybrid Native ARM64 Multi-Core `libfm1core_frankenlucca.so`, `web/emu/` live browser WebAssembly workstation, native `VST3` / `CLAP` / `LV2` DAW builds, `tools/dsp2felucca.py`, `felucca_unleashed-surge_data_pack.zip`, and `felucca_unleashed-soundfont_pack.zip`)  
**Firmware `.rfm1` Size & SHA-256:** `4,506,157` bytes · `662a84ac95e6fd273ee5a2d7ce13071c3e68ee70a57c084dda1bf11cdc3ba54c`  
**Companion Data Pack 1 (Surge XT) Size & SHA-256:** `2,945,489` bytes (`felucca_unleashed-surge_data_pack.zip`) · `ad39ea0e780a4870950c0a45890e3dc246c98bbc63412d2ad46440bd7acc47bd`  
**Companion Data Pack 2 (SoundFont `CC0 1.0`) Size & SHA-256:** `6,296,075` bytes (`felucca_unleashed-soundfont_pack.zip`) · `8fe176e855cd961d6de24ff2689d306a8bd59365bfd3a1e7a26db48431bd5841`  
**Target Mobile Host:** **FrankenLucca Studio `v1.1.3+`** (`org.frankenlucca.studio`, `versionCode = 20`)  
**Desktop / SBC DAW Targets:** Windows 11 (`x86_64-win`), Linux (`x86_64-linux`, `aarch64-linux` Raspberry Pi 5)  
**Licence:** `GPL-3.0-only` (see [`LICENSE`](../LICENSE), [`CREDITS.md`](../CREDITS.md), [`LICENSING.md`](../LICENSING.md), [`LICENSES/`](../LICENSES/))

---

## Highlights

**FrankenLucca Unleashed `v1.13`** modernizes **`#12 SAMPLE` (`SAMPLE PRO`)** with 4-point Cubic Hermite interpolation, a multimode TSVF filter, 64-sample raised-cosine loop crossfades, a clean-room **SoundFont 2.04 (`.sf2` `RIFF 'sfbk'`) + `.sfz` parser**, **`64` curated presets**, and the **2nd Open-Source `CC0 1.0` SoundFont Data Pack** (`felucca_unleashed-soundfont_pack.zip`); adds the **Helmholtz `OCARNA` vessel flute model + 6 Ocarina presets** to **`#51 PHYS 2`**; upgrades **`#19 DRONE`** to **8-voice per-voice polyphony**; ensures the **[Live `480×360` WebAssembly Browser Workstation (`/demo/`)](https://cibernakaq.github.io/Felucca-Unleashed/demo/)** runs cleanly; and passes full **64-engine / 1,989-slot** RMS loudness verification alongside **FrankenLucca Studio `1.1.3`** (`Always show touch strip` toggle & taller `4×4 RGB Pads` / `16-Step Skiff`).

See the **[User Manual](MANUAL.md)**, **[Tutorial 06 — Surge & SoundFont Data Packs](tutorials/06_surge_data_pack_guide.md)**, **[Tutorial 07 — Flagship Sound Design](tutorials/07_spectral_wavetables_physical_dark_engines.md)**, and **[Online `#docs` Hub](https://cibernakaq.github.io/Felucca-Unleashed/#docs)** for complete guides.

---

## What's New in `v1.13`

### 1. `#12 SAMPLE` (`SAMPLE PRO`) + 2nd Open-Source `CC0 1.0` SoundFont Data Pack
- **High-Purity Sample DSP (`firmware/src/eng_sample.c`):**
  - **4-Point Cubic Hermite (Catmull-Rom) Interpolation:** Smooth pitch transposition across wide keyboard spans without linear-interpolation aliasing haze.
  - **64-Sample Raised-Cosine Loop Crossfade (`SMP_XFADE_Q15`):** Eliminates loop-boundary clicks across both `.sf2`/`.sfz` PCM16 zones (`OFF`, `LOOP`, `SUS`, `1SHOT`) and internal ADPCM sets.
  - **TSVF Multimode Filter & Stereo `WID`:** Adds key-tracked `LP` / `BP` / `HP` Topology-Preserving State Variable filtering (`CUT` / `RES`), bit reduction (`BITS`), analog saturation (`DRV`), and Haas micro-decorrelation stereo width (`WID`).
- **Clean-Room SoundFont 2.04 (`.sf2` `RIFF 'sfbk'`) + `.sfz` Parser (`ul_multisample.c`):**
  - Parses standard SoundFont 2.04 `INFO` / `sdta` / `pdta` chunks into an `8 MiB` PCM16 sample pool (`128` zones, velocity + key splits, round-robin lookup, loop points, fine/coarse tuning, pan, exclusive-class choke).
  - Automatically resolves `.sf2` files from **`/data/soundfonts/`** (`fs1_ul.c`, falling back to `/data/samples/` or manual `SAVE > FILES > SAMP` loading).
- **64 Curated Presets (`sample_pro_presets.h`) & Data Pack 2 (`felucca_unleashed-soundfont_pack.zip`):**
  - Preserves legacy presets `0..11` and adds `52` acoustic, orchestral, mallet, brass, woodwind, and lo-fi/ambient presets (`12..63`: `CNCRT GRND`, `FELT UPRGT`, `WARM RHODS`, `PIPE ORGAN`, `CHMBR STGS`, `FRNCH HORN`, `OCARINA`, `CONCRT FLT`, `CLARINET`, `TENOR SAX`, `CNCRT HARP`, `VIBRAPHONE`, `TUBLR BELL`, `UPRGT ACOU`, etc.), with automatic fallback to matched built-in CC0 sets when Data Pack 2 is absent.
  - **Data Pack 2 (`data_pack_sf2/`, `CC0 1.0` Universal):** Ships **19 SoundFont 2.04 (`.sf2`) instruments** plus **3 flagship `.sfz` + `.wav` banks** (`GrandPiano`, `ChamberStrings`, `Ocarina`) from Versilian Studios' **VCSL** and **VSCO-2-CE**.

### 2. `#51 PHYS 2` — Helmholtz `OCARNA` Model & 6 Curated Ocarina Presets
- **5th Physical Topology (`WG_OCARINA` / `OCARNA` in `eng_wguide.c`):** Models a Helmholtz vessel flute cavity with velocity-scaled onset edge-tone chiff (`EXCT`), subtle breath-pressure pitch inflection settling cleanly into tune, odd-harmonic warmth (`TIMB`), ceramic chamber body resonance (`BODY`), and dual-chamber harmonic fifth coupling (`SYMP`).
- **6 New Ocarina Presets (`32` Total in `PHYS 2`):** **`ALTO C OC`**, **`SOPRNO OC`**, **`BASS C OC`**, **`PRECOLUMB`**, **`DBL OCARN`**, and **`FAIRYWIND`**.

### 3. `#19 DRONE` — 8-Voice Polyphonic Per-Voice Engine
- **True 8-Voice Polyphony (`DRONE_POLY = 8` in `eng_drone.c`):** Replaces the single shared oscillator network with per-voice `drone_vpt[NPART][NVOICE]` state so chords, intervals, and held notes (`HOLD = ON`) sustain independently across all 6 topologies (`PAIRS`, `CHAIN`, `RING`, `CELLPR`, `CELLCH`, `CELLRG`).
- **Dynamic Polyphony Gain Scaling (`POLY_G[9]`):** Smoothly normalizes output level as active voices stack from `1` to `8`, preventing buildup or clipping while preserving stereo binaural detuning (`BEAT`).

### 4. Live `480×360` WebAssembly Workstation (`/demo/`) & All-64-Engine (`1,989`-Slot) Verification
- **Live Browser Wasm `/demo/` Working Cleanly:** Built with Emscripten (`-DFELUCCA_UNLEASHED=1 -msimd128`, full Mutable Instruments C++ DSP linkage, `64 MiB` initial memory, `touch1` canvas input, and quick engine buttons) for immediate browser auditioning at **[`https://cibernakaq.github.io/Felucca-Unleashed/demo/`](https://cibernakaq.github.io/Felucca-Unleashed/demo/)**.
- **All-64-Engine / `1,989` Audit Slots (`tests/test_all64_rms_audit.c`):** Audited across all `64` selectable engines and `1,989` preset slots (`0` silent engines, `0` NaNs, `0` clipping).
- **Paired Studio `1.1.3` Ergonomics:** Pairs with **FrankenLucca Studio `1.1.3`** (`versionCode = 20`), which hides `RibbonStrip` by default in `4×4 RGB Pads` and `16-Step Skiff` modes for taller tactile pads/steps (with **Settings › Keys › `Always show touch strip`** to restore the ribbon).

---

## Core Capability Summary (`v1.13`)

| Metric | Value |
| --- | --- |
| **Shared Polyphony / Parts** | **32 voices** (`23 ms` soft steal, DC clamp, `STEAL`/`ACTIVE`, `VOICE SPREAD`) / **4 parts** (`MONO`, `LAYER`, `SPLIT`, `R-RBN`, `RND-R`, `XFADE`, `DUEL`) |
| **Synthesis Engines** | **64 selectable** (`65` total incl. `#1 DIGITAL`) across `15 + 7 + 15 + 10 + 14 + 3` + `ENG B` Dual-Engine |
| **Built-In & Pack Presets** | **1,989 audited preset slots** across `64` engines (`64` `#12 SAMPLE`, `32` `#51 PHYS 2`, `0` silent/NaN/clip) + **611** Surge XT `.u1p` + **19 CC0 `.sf2` + 3 `.sfz`** SoundFont banks + **177** `.wt` + **14** EN/ES `text/*.txt` + **4** `.scl` + **2** `.kbm` |
| **Browser & Mobile Host** | **Live `480×360` Wasm Demo (`/demo/`)** + **FrankenLucca Studio `1.1.3`** (`NATIVE MC` ARM64 + `.rfm1` + taller `PADS`/`SKIFF` + Launchkey MK4 RGB/OLED sync) |
| **Display Palettes & Themes** | **21** `UI_PALETTES` (`FREAK` default, `LEVIA`, `TITAN`, `SOFT SLATE`, etc.) + `FULL` / `SOFT` / `NIGHT` Display Tone |
| **Insert FX / Twin Filter / Reverbs** | **50** Insert FX (`CONVL`, `MBSPLT`, `NNTUBE`, `USER`, etc.) / **19** Twin Filter modes + **`DRAW FLT`** 16-band EQ / **17** stereo Reverbs + `RE-201` Echo |
| **Modulation & Sequencing** | **40-slot `SMAT 40`** (`PATHX`, `PATHY`, `CHAOS`), `LORENZ`/`ROSSLER`/`PATH 2D`, `PERLIN`, `512`-step `Skiff` + `13` `Tessera` generators + **`SCENE MATRIX 4×4`** |
| **Runtime, DSP ABI & DAW** | **`NATIVE MC` ARM64 + `.rfm1`**, **`#63 USER DSP` + `dsp2felucca.py` `.wasm`**, **`ED_CRV 106 / 112–124`**, **`VST3` / `CLAP` / `LV2`** |
