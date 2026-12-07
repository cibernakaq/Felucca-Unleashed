# FrankenLucca Unleashed `v2.30` — Release Notes

**Release:** `v2.30` (**Standard-APK Qualcomm Hexagon NPU `Neural-INR` + 3 Cutting-Edge Engines `#68 MOSAIC`, `#69 ATTRACTOR`, `#70 SPECTRA` + Clean-Room Serum-Inspired UI Renovation**)  
**Native DAW & SBC Bundle Size & SHA-256:** `10,956,604` bytes (`FrankenLucca-Unleashed-v2.30-native-daw-bundle.zip`) · `6fb08a747aca98acc909f3ea433cec51856a5d3c7b531cbeabefadb4f6defb71`  
**Companion Data Pack 1 (Surge XT) Size & SHA-256:** `2,945,489` bytes (`felucca_unleashed-surge_data_pack.zip`) · `ad39ea0e780a4870950c0a45890e3dc246c98bbc63412d2ad46440bd7acc47bd`  
**Companion Data Pack 2 (SoundFont `CC0 1.0`) Size & SHA-256:** `6,296,075` bytes (`felucca_unleashed-soundfont_pack.zip`) · `8fe176e855cd961d6de24ff2689d306a8bd59365bfd3a1e7a26db48431bd5841`  
**User DSP Example Size & SHA-256:** `456` bytes (`demo_sine.wasm`) · `8d13e75c10eb9328dc24b617f36dc0120724452d52b63cdf67888b336af0add6`  
**Target Mobile Host:** **FrankenLucca Studio `2.3.0`** (`org.frankenlucca.studio`, `versionCode = 27`, pure native `arm64-v8a` `float32` + LiteRT/QNN HTP)  
**Showcase & Live Browser `/demo/`:** [`https://cibernakaq.github.io/FrankenLucca/`](https://cibernakaq.github.io/FrankenLucca/) · [`https://cibernakaq.github.io/FrankenLucca/demo/`](https://cibernakaq.github.io/FrankenLucca/demo/)  
**Desktop / SBC DAW Targets:** Windows 11 (`x86_64-win`), Linux (`x86_64-linux`, `aarch64-linux` Raspberry Pi 5 `2027+`)  
**Licence:** `GPL-3.0-only` (see [`LICENSE`](../LICENSE), [`CREDITS.md`](../CREDITS.md), [`LICENSING.md`](../LICENSING.md), [`LICENSES/`](../LICENSES/))

---

## Highlights

1. **Three New Cutting-Edge Synthesis Engines (`NENG_SHOWN = 70` Selectable / `71` Total / `2,081` Built-In Preset Slots):**
   - **`#68 MOSAIC` (`eng_mosaic.c`, `24` curated presets):** Corpus-based concatenative granular synthesis (`FluCoMa` / `CataRT`-inspired) across `11` corpora (`VOCAL CHOP`, `GLASS BELL`, `ACOUST PLK`, `BRASS BITE`, `INDUST MTL`, `TAPE FIELD`, `LIVE AIN`, `USR1..USR4`), indexing `64` analyzed centroid/pitch atoms with `240×241` scatter map & grain telemetry.
   - **`#69 ATTRACTOR` (`eng_attractor.c`, `24` curated presets):** Real-time `44.1 kHz` chaotic ODE systems (`LORENZ`, `CHUA`, `ROSSLER`, `HALVOR`) and lattice automata (`CA-R110`, `GRAY-RD` reaction-diffusion) with RK2 pitch-tracked orbital integration and phase orbit / cellular lattice UI visualizers.
   - **`#70 SPECTRA` (`eng_spectra_sms.c`, `24` curated presets):** Sinusoidal + Bark Noise Residual + Transient (`SMS`) resynthesis with `32` log-spaced stretched partials, formant shifting, `ODD/EVEN` spectral balance, `SMEAR`, and impact transient punch.

2. **Hexagon NPU `Neural-INR` Wavetable Bridge & Expanded `NN-AMP` Models (`0..4`):**
   - Extended `#67 NEURAL` (`eng_neural.c`, `ul_neural_ddsp.cc`) with **`NRL_NEUR_WT` (`#8`)** (Catmull-Rom 32-node → 256-sample wavetable streamed asynchronously via `ED_CRV op 127` / `0x7F`) and **`NRL_DDSP_PERC` (`#9`)** (`24`-mode DDSP inharmonic percussion resonators), expanding `#67 NEURAL` to **`28` curated presets**.
   - Expanded `NN-AMP` (`ul_v100_serum2.{h,c}`, `editor_crv.c op 122`) to **`5` models (`UL_NN_MODEL_N = 5`)**: `OFF`, `NN-TUBE`, `NN-TAPE`, `NN-FUZZ`, and `NN-CRISP`.

3. **Clean-Room Serum-Inspired `480×360` UI Renovation (`ul_v230_ui_panels.h`):**
   - **Multi-Mode Oscillator Switcher (`[W | 3D | SP | XY]`):** Inside `VITALIS`, tap or send `op 82` (`0x52`) to switch live between `WAVE`, `3D-WT` (12-slice isometric waterfall), `SPEC` (32-bin spectrum + `[LO..HI]` focus brackets), and `XY` (stereo `L+R` / `L-R` Lissajous goniometer).
   - **Dual-Filter Routing Diagram & `MIXER BUS` Card (`GR_FILT` right pane):** Live `IN -> FLT 1 (Orange) / FLT 2 (Cyan) -> OUT` routing schematic (`SER` / `PAR` / `SPLIT L/R`) paired with a compact 4-Track + 16ch `GM Bus` fader card (`INS / DLY / REV` indicators).
   - Added **[Tutorial 13 — Hexagon NPU AI & `Neural-INR`](tutorials/13_hexagon_npu_neural_inr_ai_guide.md)** and **[Tutorial 14 — `#68 MOSAIC`, `#69 ATTRACTOR`, `#70 SPECTRA` & UI Renovation](tutorials/14_mosaic_attractor_spectra_engines_guide.md)**.

---

## Verification (`v2.30`)

- **All-70-Engine RMS Audit (`tests/test_all64_rms_audit.c` + `mi_dsp.lib`):** `70` engines / `2,143` audited slots (`2,081` factory presets across `NENGINES = 71`), **`grand_avg_rms = 0.1860`**, `0` silent, `0` NaN, `0` clipping, `0` quiet (`<0.08`), `0` hot (`>0.35`), `0` peak (`>=0.90`).
- **All-70-Engine Melody & Polyphonic Stress Audit (`tests/test_all_engines_melody_poly_audit.c`):** `70` engines × `2` heaviest presets (`140` presets tested across legato melody, staccato retrigger, 4-note triad/7th, 6-note cluster, and param sweep), **`grand_avg_rms = 0.2353`**, `0` silent, `0` NaN, `0` clipping, `0` clicks, `0` RMS OOR, `0` peak (`>=0.90`).
- **New `v2.30` Full-Stack Integration Suite (`tests/test_v230_ui_engines.c`):** `19/19` passed (`#67..#70`, `op 127`, `op 122 NN-CRISP`, `op 82`, `[3D]` touch pill, and `GR_FILT` Dual-Filter + Mixer Bus cards).
- **Existing Host C Suites (`0` Failures):** `test_v100_ui_480_fx_arp` (`130/130`, `ink=0, oob=0, ovl=0`), `test_vocoder_decoders_w3` (`84/84`), `test_lote2_fx_ui_480` (`26/26`), `test_dsp_aliasing_upgrade` (`58/58`), `test_drone_poly_squeal` (`PASS`), `test_v100_serum2_dsp` (`64/64`), `test_ocarina_phys2` (`89/89`), `test_hyper8_dahdsr` (`27/27`), `test_lote22_noisepro` (`48/48`).
- **Native DAW & Platform (`daw/` & `platform/`):** `ctest --test-dir build/daw -C Release` -> `2/2` Passed; `ctest --test-dir build/platform -C Release` -> `1/1` Passed.
- **Browser WebAssembly (`web/emu/`):** `build/emu/felucca.wasm` (`5,380,232` bytes, `v2.30`), `emu_test.mjs` -> all checks passed; Chrome CDP screenshot capture -> `0` runtime exceptions / console errors.
