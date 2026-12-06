# FrankenLucca Unleashed `v1.11` — Release Notes

**Release:** `v1.11` (`frankenlucca_unleashed-1.11.rfm1`, `NATIVE MC` Hybrid Native ARM64 Multi-Core `libfm1core_frankenlucca.so`, native `VST3` / `CLAP` / `LV2` DAW builds, `tools/dsp2felucca.py`, and `felucca_unleashed-surge_data_pack.zip`)  
**Firmware `.rfm1` Size & SHA-256:** `4,487,917` bytes · `D51234F6860352F4ACDD138D18BDB07D3BD60851DD39ECEAF8C32C17F46ED388`  
**Companion Data Pack Size & SHA-256:** `2,945,489` bytes (`felucca_unleashed-surge_data_pack.zip`) · `AD39EA0E780A4870950C0A45890E3DC246C98BBC63412D2AD46440BD7ACC47BD`  
**Target Mobile Host:** **FrankenLucca Studio `v1.1.1+`** (`org.frankenlucca.studio`, `versionCode = 18`)  
**Desktop / SBC DAW Targets:** Windows 11 (`x86_64-win`), Linux (`x86_64-linux`, `aarch64-linux` Raspberry Pi 5)  
**Licence:** `GPL-3.0-only` (see [`LICENSE`](../LICENSE), [`CREDITS.md`](../CREDITS.md), [`LICENSING.md`](../LICENSING.md), [`LICENSES/`](../LICENSES/))

---

## Highlights

**FrankenLucca Unleashed `v1.11`** upgrades **`#56 VA PRO`** into a **Tri-VCO** nonlinear virtual-analog workstation engine with **36 calibrated presets** (bringing the built-in browsable preset library across all **64 selectable engines** to **1,929 presets**), introduces **3 hardware-inspired display palettes** (`FREAK` default, `LEVIA`, and `TITAN`, expanding `UI_PALETTES` to **21** palettes), and launches the online **[Manuals & Tutorials Hub (`#docs`)](https://cibernakaq.github.io/Felucca-Unleashed/#docs)** linking every manual, tutorial, cookbook volume, and Android/DAW guide.

See the **[User Manual](MANUAL.md)**, **[Sound Design Cookbook Hub (`64` Engines)](tutorials/cookbook/00_sound_design_cookbook_hub.md)**, and **[Online `#docs` Hub](https://cibernakaq.github.io/Felucca-Unleashed/#docs)** for complete guides and recipes.

---

## What's New in `v1.11`

### 1. `#56 VA PRO` Tri-VCO Upgrade (`eng_vapro.c`, `GR_VAPRO_PRO`, `36` Presets)
- **Three PolyBLEP / PolyBLAMP VCOs + Simultaneous Noise + X-Mod:**
  - **`VCO2` Independent Shape / Link (`V2 SHP`):** Sweep `TRI -> SAW -> PULSE + PWM` independently (`0..127`) or lock to `VCO1` (`LINK`).
  - **`VCO3` (`V3 ST`, `V3 SHP`, `V3 LVL`, `V3 DTN`, `V3 MOD`):** Tune freely across `-24..+24` semitones (`FREE`) or lock to `-12` / `-24` st (`SUB-1` / `SUB-2`), with dedicated waveshape, detune, and level alongside simultaneous Pink/White analog noise (`NOISE`).
  - **Linear FM & Ring `X-MOD`:** Bipolar cross-modulation (`OFF`, `VCO3 -> VCO1` linear `FM`, or `VCO1 × VCO3` `RM`), paired with all **8 WDF/ZDF & TPT filter models** (`WDF-LAD`, `DIODE`, `K35-SK`, `OB-OTA`, `WDF-LP12`, `COMB`, `FORMNT`, `ST-MRPH`).
- **`VA PRO+` (`GR_VAPRO_PRO`) 4 Sub-Pages (`PG 1..4`) & `ED_CRV op 106 sub 4/5`:**
  - `1:WDF` (`MODEL`, `WDFDRV`, `BIAS`/`MORPH`, `DRIFT`), `2:FLT` (`MODEL`, `BASS`, `SLOPE`, `DRIFT`), `3:VCO3` (`V3 ST`, `V3 SHP`, `V3 LVL`, `V3 DTN`), and `4:TRIO` (`V2 SHP`, `NOISE`, `X-MOD`, `V3 MOD`), rendered alongside live Bode magnitude, nonlinear transfer curves, WDF topology, and Tri-VCO status meters.
  - Bidirectional `ED_CRV op 106 sub 4/5` SysEx synchronization drives the live **`VA PRO TRI-VCO`** panel inside **FrankenLucca Studio `1.1.1`**.
- **36 Curated Presets (`1,929` Total Built-In):** Preserves all `24` classic `VA PRO` patches (`0..23`) and adds `12` Tri-VCO presets (`24..35`): `TRIVCO BS`, `TRI CHORD`, `SYNC SUB`, `TRI DETUN`, `RING WDF`, `K35 TRIO`, `MINI 3X`, `OB TRIAD`, `DIODE 3X`, `SUB+AIR`, `5TH BRAS`, and `WDF 3OSC`.

### 2. Hardware-Inspired Display Palettes (`21` Total in `UI_PALETTES`)
- **`FREAK` (`UI_DEFAULT_INDEX`):** New default matte-charcoal studio palette with signal orange (`#FF8430`) and cyan (`#34E0FF`) accents.
- **`LEVIA` (`UI_LEVIA_INDEX`):** Dark teal-slate surface with luminous turquoise (`#2CE2D0`) and amber (`#FFBA34`) accents.
- **`TITAN` (`UI_TITAN_INDEX`):** Satin slate-gray theme with silver-white (`#C8D2E0`) and amber (`#FFA230`) highlights.
- Paired directly with **`Stellar Freak`**, **`Leviathan Teal`**, and **`Titanium MK2`** chassis themes in **FrankenLucca Studio `1.1.1`**, while preserving all existing palettes including **`SOFT SLATE`** (`UI_SLATE_INDEX = 17`).

### 3. Online Manuals & Tutorials Hub (`#docs`)
- Added the filterable **`#docs` Manuals & Tutorials Hub** at **[`https://cibernakaq.github.io/Felucca-Unleashed/#docs`](https://cibernakaq.github.io/Felucca-Unleashed/#docs)** indexing core manuals, Tutorials `01..09`, Cookbook `00..06`, and Android Studio / DAW documentation.

---

## Core Capability Summary (`v1.11`)

| Metric | Value |
| --- | --- |
| **Shared Polyphony / Parts** | **32 voices** (`23 ms` soft steal, DC clamp, `STEAL`/`ACTIVE`, `VOICE SPREAD`) / **4 parts** (`MONO`, `LAYER`, `SPLIT`, `R-RBN`, `RND-R`, `XFADE`, `DUEL`) |
| **Synthesis Engines** | **64 selectable** (`65` total incl. retired `#1 DIGITAL`) across `15 + 7 + 15 + 10 + 14 + 3` + `ENG B` Dual-Engine (incl. **`#56 VA PRO` Tri-VCO**) |
| **Built-In & Pack Presets** | **1,929** browsable built-in presets + **64/64 Universal `INIT`** (+ **611** Surge XT `.u1p`, **177** `.wt`, **14** EN/ES `text/*.txt`, **4** `.scl` + **2** `.kbm`) |
| **Display Palettes & Themes** | **21** `UI_PALETTES` (`FREAK` default, `LEVIA`, `TITAN`, `SOFT SLATE`, etc.) + `FULL` / `SOFT` / `NIGHT` Display Tone |
| **Insert FX / Twin Filter / Reverbs** | **50** Insert FX (`CONVL`, `MBSPLT`, `NNTUBE`, `USER`, etc.) / **19** Twin Filter modes + **`DRAW FLT`** 16-band EQ / **17** stereo Reverbs + `RE-201` Echo |
| **Modulation & Sequencing** | **40-slot `SMAT 40`** (`PATHX`, `PATHY`, `CHAOS`), `LORENZ`/`ROSSLER`/`PATH 2D`, `PERLIN`, `512`-step `Skiff` + `13` `Tessera` generators + **`SCENE MATRIX 4×4`** |
| **Runtime, DSP ABI & DAW** | **`NATIVE MC` ARM64 + `.rfm1`**, **`#63 USER DSP` + `dsp2felucca.py` `.wasm`**, **`ED_CRV 106 / 112–124`**, **`VST3` / `CLAP` / `LV2`** |
