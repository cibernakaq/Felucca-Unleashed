# FrankenLucca Unleashed `v2.10` — Release Notes

**Release:** `v2.10` (**Wave 3 Frontier DSP + 480×360 Functional UI Overhaul + Repo Rename to `cibernakaq/FrankenLucca`**)  
**Native DAW & SBC Bundle Size & SHA-256:** `10,044,229` bytes (`FrankenLucca-Unleashed-v2.10-native-daw-bundle.zip`) · `34735f1d97648cfd1abed4713f62bff97fd4fd7b416c025a90dc5a435943fabb`  
**Companion Data Pack 1 (Surge XT) Size & SHA-256:** `2,945,489` bytes (`felucca_unleashed-surge_data_pack.zip`) · `ad39ea0e780a4870950c0a45890e3dc246c98bbc63412d2ad46440bd7acc47bd`  
**Companion Data Pack 2 (SoundFont `CC0 1.0`) Size & SHA-256:** `6,296,075` bytes (`felucca_unleashed-soundfont_pack.zip`) · `8fe176e855cd961d6de24ff2689d306a8bd59365bfd3a1e7a26db48431bd5841`  
**User DSP Example Size & SHA-256:** `456` bytes (`demo_sine.wasm`) · `8d13e75c10eb9328dc24b617f36dc0120724452d52b63cdf67888b336af0add6`  
**Target Mobile Host:** **FrankenLucca Studio `2.1.0`** (`org.frankenlucca.studio`, `versionCode = 24`, pure native `arm64-v8a` `float32`)  
**Showcase & Live Browser `/demo/`:** [`https://cibernakaq.github.io/FrankenLucca/`](https://cibernakaq.github.io/FrankenLucca/) · [`https://cibernakaq.github.io/FrankenLucca/demo/`](https://cibernakaq.github.io/FrankenLucca/demo/)  
**Desktop / SBC DAW Targets:** Windows 11 (`x86_64-win`), Linux (`x86_64-linux`, `aarch64-linux` Raspberry Pi 5 `2027+`)  
**Licence:** `GPL-3.0-only` (see [`LICENSE`](../LICENSE), [`CREDITS.md`](../CREDITS.md), [`LICENSING.md`](../LICENSING.md), [`LICENSES/`](../LICENSES/))

---

## Highlights

1. **Wave 3 Frontier DSP Across Bus, Effects, Filters, Modulators & Synthesis Engines:**
   - **End-to-End `float32` Audio Bus + ITU-R BS.1770-4 LUFS & 4× True-Peak Limiter:** Unquantized float32 signal path (`ul_f32_out_l/r`), 64-sample lookahead `-1.0 dBTP` True-Peak limiter (`4×` polyphase allpass oversampling), live `Momentary` / `Short-Term` / `Integrated LUFS` + `True Peak dBTP` + `GR dB` telemetry (`ul_ebur128.h`), and complementary **LR4 24 dB/oct** Bass-Mono / M-S Imaging.
   - **Open-Source C++17 Studio Effects (`Signalsmith DSP` & `chowdsp_wdf`):** `Signalsmith` `8×8` Hadamard/Householder FDN Reverb @ `44.1 kHz`, `Signalsmith RealFFT` zero-latency partitioned uniform convolution (`IT_CONVL`, `20` partitions / 8 IR factory bank), `4×`-oversampled `chowdsp::wdft` 12AX7 Triode class-A tube (`IT_NNTUBE`), Jiles-Atherton magnetic hysteresis (`IT_TAPE`/`IT_TAPE2`), `NE570` companded BBD chorus (`IT_JUNO`), complementary `LR4` `IT_OTT`, `44.1 kHz` `AFTER` shimmer tank, and unquantized float32 Mutable Instruments Clouds/Beads/Warps/Vocoder paths.
   - **Filter, Slew, Envelope & Engine Upgrades:** 2-iteration Newton-Raphson (`NR2`) ZDF filters (`OB-Xd 12/24`, `TB-303 Diode`, `Korg-35`), Vicanek/Orfanidis Nyquist-matched `DRAW FLT` biquads, per-sample `TPT` parameter smoothing + float32 shadow `p_f[]` (`14-bit` NRPN/mod), Analog RC charge/discharge attack curves, phase-locked STFT OLA spectral time/pitch (`Signalsmith` spectral FFT, `STRETCH`/`GRNSM`), `2×` HIIR + `ADAA2` across FM6/Surge/Drone/Phase, 7-level octave mipmaps (`DWAVE`), and 2nd-order Thiran fractional dispersion + expanded `10–24`-mode physical models (`PHYS`, `PHYS 2`, `FRODHES`, `LXR`).
2. **`CMMT` (`COMMIT`) Control Unlock (`SEQ > LIVE GEN` & `SEQ MIX`):**
   - Fixed the Row 2 `CMMT` knob/touch lockup when `LIVE GEN` is active so bar count adjusts cleanly (`1b..32b`) bidirectionally via encoder and touch drag, alongside tactile **`[COMMIT Nb]`** / **`[UNDO CMMT]`** buttons, Row 2 card tap, `[OCT+]`/`[OCT-]` commit/undo keys, and matching **`[ADD>SQ]`** / **`[UNDO]`** touch pills on `GR_TS_MIX`.
3. **`480×360` Functional UI, Animations & Unified Palette Overhaul:**
   - **Shared Theme Palette (`T_*` / `gfx_tone_rgb565`):** Eliminated hardcoded RGB literals across 3D visuals, theme widgets, draw helpers, and engine drawers so dark, soft, paper, and monochrome themes render cohesively (`ink=0, oob=0, ovl=0` across all 21 palettes × 2 styles).
   - **Functional Animations & Full `240 px` Space Usage:** Fixed 3D mode dropping `draw_graph_right_480()`, restricted 3D strictly to `HOME` / 3D spectrum modes, scaled `~100 px` legacy panels (`SAMPLE`, `WHEEL`, `SLICE`, `FM6`, `ADSR`, `LFO`, `FX`, `SCALE`, `CHORD`, `PARTS 2`) to `240 px`, removed fake `sine_i(fr)` / `DLY 3` bypass spin, added live envelope/LFO playheads, true `MSEG` duration/curve plots, 64-step `LFO STEP`, live `LUFS`/`dBTP`/`GR` meters in `MASTER 2`/`AFTER`/`FFT SPEC`, `HOLD=EDIT` touch hit-testing, bespoke `P5`/`ZDF`/`DUAL`/`AR_FM` schematics, and page-specific right-pane visualizers across all `GR_TS_*` (including real Scala cents in `GR_TS_SCL` & functional topology in `GR_TS_LAND`), `GEN`/`CAP`/`OPQ`, and engine edit pages.
4. **Repository Rename & Clean Showcase URL (`FrankenLucca` & `FrankenLucca-Studio`):**
   - Renamed repositories to `cibernakaq/FrankenLucca` and `cibernakaq/FrankenLucca-Studio`, moving GitHub Pages cleanly to `https://cibernakaq.github.io/FrankenLucca/` (`/demo/`).

---

## Verification (`v2.10`)

- **All-64-Engine RMS Audit (`tests/test_all64_rms_audit.c` + `mi_dsp.lib` bound):** `64` engines / `1,989` presets, **`grand_avg_rms = 0.1891`**, `0` silent, `0` NaN, `0` clipping, `0` quiet (`<0.08`), `0` hot (`>0.35`), `0` peak (`>=0.90`).
- **Host C Verification Suites (`0` Failures):** `test_v100_ui_480_fx_arp.c` (`130/130` incl. `CMMT` unlock & `ink=0, oob=0, ovl=0`), `test_lote2_fx_ui_480.c` (`26/26`), `test_lote1_v080_route_reset.c` (`57/57`), `test_dsp_aliasing_upgrade.c` (`58/58`), `test_hyper8_dahdsr.c` (`27/27`), `test_v100_serum2_dsp.c` (`64/64`), `test_ocarina_phys2.c` (`89/89`), and `test_drone_poly_squeal.c` (`PASS`).
- **Native DAW & Platform (`daw/` & `platform/`):** `ctest --test-dir build/daw` -> `2/2` Passed; `ctest --test-dir build/platform` -> `1/1` Passed.
- **Browser WebAssembly (`web/emu/`):** `build/emu/felucca.wasm` (`4,826,999` bytes, `v2.10`), `emu_test.mjs` -> ALL checks passed (`10.2%` real-time load on heavy multi-engine song).
