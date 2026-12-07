# FrankenLucca Unleashed `v2.21` — Release Notes

**Release:** `v2.21` (**Anti-Silence Vocoder & Boot Safety Guards + IEEE-754 Float32 Mix Protection + `#65 PULSAR` Cleanliness & Headroom Calibration + Expanded Compressed Vocoder Audit**)  
**Native DAW & SBC Bundle Size & SHA-256:** `10,719,242` bytes (`FrankenLucca-Unleashed-v2.21-native-daw-bundle.zip`) · `f5195e88ad07abba28858880a3445f2f99c6cf5b47cf111c788003ed925020b8`  
**Companion Data Pack 1 (Surge XT) Size & SHA-256:** `2,945,489` bytes (`felucca_unleashed-surge_data_pack.zip`) · `ad39ea0e780a4870950c0a45890e3dc246c98bbc63412d2ad46440bd7acc47bd`  
**Companion Data Pack 2 (SoundFont `CC0 1.0`) Size & SHA-256:** `6,296,075` bytes (`felucca_unleashed-soundfont_pack.zip`) · `8fe176e855cd961d6de24ff2689d306a8bd59365bfd3a1e7a26db48431bd5841`  
**User DSP Example Size & SHA-256:** `456` bytes (`demo_sine.wasm`) · `8d13e75c10eb9328dc24b617f36dc0120724452d52b63cdf67888b336af0add6`  
**Target Mobile Host:** **FrankenLucca Studio `2.2.1`** (`org.frankenlucca.studio`, `versionCode = 26`, pure native `arm64-v8a` `float32`)  
**Showcase & Live Browser `/demo/`:** [`https://cibernakaq.github.io/FrankenLucca/`](https://cibernakaq.github.io/FrankenLucca/) · [`https://cibernakaq.github.io/FrankenLucca/demo/`](https://cibernakaq.github.io/FrankenLucca/demo/)  
**Desktop / SBC DAW Targets:** Windows 11 (`x86_64-win`), Linux (`x86_64-linux`, `aarch64-linux` Raspberry Pi 5 `2027+`)  
**Licence:** `GPL-3.0-only` (see [`LICENSE`](../LICENSE), [`CREDITS.md`](../CREDITS.md), [`LICENSING.md`](../LICENSING.md), [`LICENSES/`](../LICENSES/))

---

## Highlights

1. **Anti-Silence Audio Safety Fail-Safe (`Vocoder` + Flash Boot + `float32` NaN/Inf Guard):**
   - **Passive Vocoder Fail-Safe (`VOC_EXT` & `VOC_FILE`):** When `FX > VOCODER` has `VOC_EXT` selected without active microphone/sidechain samples (`ul_voc_ext_active_frames == 0`) or `VOC_FILE` without a loaded/playing audio deck, `ul_vocoder_track_process` and `fx.c` keep the dry carrier signal passively transparent (`ul_voc_bypassed`) so instruments never go silently muted on a stale saved state.
   - **Boot & Project Load Sanitization (`project.c`):** Clears stale `VOC_EXT` or unloaded `VOC_FILE` flags to `VOC_OFF` on project load and resets `ul_ain_w/r` cleanly.
   - **IEEE-754 Fast-Math-Safe `float32` Master Guard (`fx.c`):** Bit-level `ul_f32_isfinite()` and block sanitization around `duell_bass_mono_f32` and master output reset poisoned states instead of latching app-wide silence.
   - **Bidirectional LCD `MIC` Sync (`ED_CRV op 126 sub 2`):** Tapping `MIC` on the `480×360` Vocoder screen notifies Android via telemetry (`ed_crv_telem_poll`) so runtime microphone permission & input capture arm immediately.

2. **`#65 PULSAR` Cleanliness & Headroom Calibration (`eng_pulsar.c`):**
   - Removed the redundant second `fm_tanh_adaa2` saturation stage before `voice_amp(...)`, tamed `drv_gain` (`1.0f + 1.35f * drive01`) with `drv_comp`, soft-clamped pre-drive inputs to `[-2.0f, 2.0f]`, and calibrated low-duty/high-mask presets (`LASER FOF`, `EUCLID BELL`, `STOCH SPARK`, `CHIRP PLUCK`, `HOLLOW PIPE`, `CRYSTAL DROP`, `MICRO RAIN`).
   - All `25` `#65 PULSAR` slots (24 factory presets + INIT) now achieve `MIN_RMS = 0.0807`, `AVG_RMS = 0.1235`, `MAX_PK = 0.8769`, `0` NaN, and `0` clipping.

3. **Real Compressed CC0 Vocoder Suite (`WAV`, `FLAC`, `MP3`, `OGG`) & New Tutorials (`11` & `12`):**
   - Added real compressed CC0 test fixtures (`voc_test_44k.wav`, `voc_test_48k.flac` w/ 48→44.1 kHz resample, `voc_test_44k.mp3`, `voc_test_44k.ogg`) in `tests/fixtures/`, expanding `tests/test_vocoder_decoders_w3.c` to `84/84` checks.
   - Added **[Tutorial 11 — Ordered Installation & Tablet Specs](tutorials/11_installation_setup_order_guide.md)** and **[Tutorial 12 — Complete 20-Band Vocoder Guide](tutorials/12_vocoder_wav_mp3_mic_sidechain_guide.md)**.

---

## Verification (`v2.21`)

- **All-67-Engine RMS Audit (`tests/test_all64_rms_audit.c` + `mi_dsp.lib`):** `67` engines / `2,064` audited slots (`2,005` curated presets), **`grand_avg_rms = 0.1868`**, `0` silent, `0` NaN, `0` clipping, `0` quiet (`<0.08`), `0` hot (`>0.35`), `0` peak (`>=0.90`).
- **All-67-Engine Melody & Polyphonic Stress Audit (`tests/test_all_engines_melody_poly_audit.c`):** `67` engines × `2` heaviest presets (`134` presets tested across legato melody, staccato retrigger, 4-note triad/7th, 6-note cluster, and param sweep), **`grand_avg_rms = 0.2363`**, `0` silent, `0` NaN, `0` clipping, `0` clicks, `0` RMS OOR, `0` peak (`>=0.90`).
- **Host C Suites (`0` Failures):** `test_vocoder_decoders_w3` (`84/84`), `test_v100_ui_480_fx_arp` (`130/130`, `ink=0, oob=0, ovl=0`), `test_lote2_fx_ui_480` (`26/26`), `test_dsp_aliasing_upgrade` (`58/58`), `test_drone_poly_squeal` (`PASS`), `test_v100_serum2_dsp` (`64/64`), `test_ocarina_phys2` (`89/89`), `test_hyper8_dahdsr` (`27/27`), `test_lote22_noisepro` (`48/48`).
- **Native DAW & Platform (`daw/` & `platform/`):** `ctest --test-dir build/daw -C Release` -> `2/2` Passed; `ctest --test-dir build/platform -C Release` -> `1/1` Passed.
- **Browser WebAssembly (`web/emu/`):** `build/emu/felucca.wasm` (`5,244,196` bytes, `v2.21`), `emu_test.mjs` -> all checks passed; Chrome CDP `/demo/` audit -> `0` console errors, `0` failed network requests.
