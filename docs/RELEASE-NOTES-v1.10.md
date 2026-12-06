# FrankenLucca Unleashed `v1.10` — Release Notes

**Release:** `v1.10` (`frankenlucca_unleashed-1.10.rfm1`, `NATIVE MC` Hybrid Native ARM64 Multi-Core `libfm1core_frankenlucca.so`, native `VST3` / `CLAP` / `LV2` DAW builds, `tools/dsp2felucca.py`, and `felucca_unleashed-surge_data_pack.zip`)  
**Firmware `.rfm1` Size & SHA-256:** `4,478,874` bytes · `6188616553C0D487EA29086CA1C424C6E82D3783E152A8996E01FC91B4348E62`  
**Companion Data Pack Size & SHA-256:** `2,945,489` bytes (`felucca_unleashed-surge_data_pack.zip`) · `AD39EA0E780A4870950C0A45890E3DC246C98BBC63412D2AD46440BD7ACC47BD`  
**Target Mobile Host:** **FrankenLucca Studio `v1.1.0+`** (`org.frankenlucca.studio`)  
**Desktop / SBC DAW Targets:** Windows 11 (`x86_64-win`), Linux (`x86_64-linux`, `aarch64-linux` Raspberry Pi 5)  
**Licence:** `GPL-3.0-only` (see [`LICENSE`](../LICENSE), [`CREDITS.md`](../CREDITS.md), [`LICENSING.md`](../LICENSING.md), [`LICENSES/`](../LICENSES/))

---

## Highlights

**FrankenLucca Unleashed `v1.10`** expands the workstation to **64 selectable synthesis engines (`65` total including retired `#1 DIGITAL`)** and **1,917 built-in browsable presets** (+ **611** Surge XT `.u1p` presets, **177** `.wt` wavetables, and **14** EN/ES `data_pack/text/*.txt` singing lyric files). It introduces the new **`#64 NOISE PRO`** procedural noise engine (`8` algorithms, `24` presets), doubles **`#62 FAUNA`** to **16 bioacoustic species / 32 presets**, expands **`#52 VOX PRO`** to **11 vocal tracts** and **`#54 VOX SING`** with bundled EN/ES lyric packs, adds the **`site/` GitHub Pages showcase**, and delivers clean, toast-free `480×360` per-engine manual screenshots.

See the **[User Manual](MANUAL.md)** and **[Sound Design Cookbook Hub (`64` Engines)](tutorials/cookbook/00_sound_design_cookbook_hub.md)** for complete guides and recipes.

---

## What's New in `v1.10`

### 1. `#64 NOISE PRO` Procedural Noise Synthesizer (`eng_noisepro.c`)
- **8 Procedural Noise Topologies (`32` Voices, `24` Curated Presets):**
  - `VELVET`: Decorrelated ternary `{-1, 0, +1}` velvet-noise grid impulses.
  - `PERLIN`: Continuous 1D Perlin / fBm aerodynamic turbulence + dual sweeping ZDF resonators.
  - `WDF-NZ`: Wave-digital pink, red, violet, and tube-saturated noise shaping.
  - `RESO-3`: 3-band tuned modal Foley resonator bank excited by impulse + turbulence.
  - `SHPRD`, `CRACKL`, `BITGLCH`, `DUST3D`: Shepard tonal noise, stochastic crackle, XOR bit-glitch, and 3D spatial particle dust.

### 2. `#62 FAUNA` 16-Species Expansion & `#52 VOX PRO` / `#54 VOX SING` Upgrades
- **`#62 FAUNA` (`16` Species / `32` Presets, `eng_fauna.c`):** Adds 8 new physical-modeled bioacoustic species and 16 new presets (`AYAYMAMA` / `POTOO FLT`, `OWL HOOT` / `HOOT OCARN`, `BARN OWL` / `LECHUZA`, `LION ROAR` / `ROAR BASS`, `STAG BELLO` / `HORN PAD`, `PASTOR MOO` / `NASAL KEYS`, `CANID BARK` / `PLOSIV PLK`, `HORNET BZZ`) alongside the original 8 species (`SONGBIRD`, `CICADA`, `CRICKET`, `TREEFROG`, `BULLFROG`, `WOLF HWL`, `GROWL`, `CETACEAN`).
- **`#52 VOX PRO` (`11` Vocal Tracts):** Expands pitch-synchronous FOF + 5-formant synthesis to 11 tracts (`SOPRAN`, `ALTO`, `TENOR`, `BASS`, `CHILD`, `ROBOT`, `CYBRG`, `BARITN`, `CONTRL`, `MONSTR`, `SPECTR`).
- **`#54 VOX SING` (`12` Voices + EN/ES Lyric Pack):** Ships **14** ready-to-sing English & Spanish lyric templates in `data_pack/text/*.txt` (`en_01..en_07`, `es_01..es_07`).

### 3. Visual Documentation, `site/` Showcase & Clean `480×360` Captures
- **Toast-Free `480×360` Screenshot Pipeline (`tools/render_fb480.c`, `tools/render_manual_screens.py`):** Pumps `ui_draw()` frames cleanly and suppresses first-tap `HOLD [...] QUICK` overlays so every firmware capture shows its true header and dedicated `EDIT 1` / `VITALIS` / `FX` / `PRESETS` view, adding `fw_noisepro.png`.
- **GitHub Pages Showcase (`site/`):** Static showcase page highlighting `NATIVE MC`, all 64 engines, `Sound Lab`, Visual Tour gallery, comparison table, and DAW build instructions.

---

## Core Capability Summary (`v1.10`)

| Metric | Value |
| --- | --- |
| **Shared Polyphony / Parts** | **32 voices** (`23 ms` soft steal, DC clamp, `STEAL`/`ACTIVE`, `VOICE SPREAD`) / **4 parts** (`MONO`, `LAYER`, `SPLIT`, `R-RBN`, `RND-R`, `XFADE`, `DUEL`) |
| **Synthesis Engines** | **64 selectable** (`65` total incl. retired `#1 DIGITAL`) across `15 + 7 + 15 + 10 + 14 + 3` + `ENG B` Dual-Engine |
| **Built-In & Pack Presets** | **1,917** browsable built-in presets + **64/64 Universal `INIT`** (+ **611** Surge XT `.u1p`, **177** `.wt`, **14** EN/ES `text/*.txt`, **4** `.scl` + **2** `.kbm`) |
| **Insert FX / Twin Filter / Reverbs** | **50** Insert FX (`CONVL`, `MBSPLT`, `NNTUBE`, `USER`, etc.) / **19** Twin Filter modes + **`DRAW FLT`** 16-band EQ / **17** stereo Reverbs + `RE-201` Echo |
| **Modulation & Sequencing** | **40-slot `SMAT 40`** (`PATHX`, `PATHY`, `CHAOS`), `LORENZ`/`ROSSLER`/`PATH 2D`, `PERLIN`, `512`-step `Skiff` + `13` `Tessera` generators + **`SCENE MATRIX 4×4`** |
| **Runtime, DSP ABI & DAW** | **`NATIVE MC` ARM64 + `.rfm1`**, **`#63 USER DSP` + `dsp2felucca.py` `.wasm`**, **`ED_CRV 112–124`**, **`VST3` / `CLAP` / `LV2`** |
