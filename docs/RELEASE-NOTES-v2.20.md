# FrankenLucca Unleashed `v2.20` — Release Notes

**Release:** `v2.20` (**Wave 4 Frontier DSP + Expanded `WAV/MP3/FLAC/OGG`/Mic Vocoder + `#65 PULSAR` / `#66 SCANNED` / `#67 NEURAL` + Tessera Interactive UI**)  
**Native DAW & SBC Bundle Size & SHA-256:** `10,717,858` bytes (`FrankenLucca-Unleashed-v2.20-native-daw-bundle.zip`) · `696f8d44b0981864a6f275bd8fa7cb012c72c2a9e4c2ce5c63bf38458f85033d`  
**Companion Data Pack 1 (Surge XT) Size & SHA-256:** `2,945,489` bytes (`felucca_unleashed-surge_data_pack.zip`) · `ad39ea0e780a4870950c0a45890e3dc246c98bbc63412d2ad46440bd7acc47bd`  
**Companion Data Pack 2 (SoundFont `CC0 1.0`) Size & SHA-256:** `6,296,075` bytes (`felucca_unleashed-soundfont_pack.zip`) · `8fe176e855cd961d6de24ff2689d306a8bd59365bfd3a1e7a26db48431bd5841`  
**User DSP Example Size & SHA-256:** `456` bytes (`demo_sine.wasm`) · `8d13e75c10eb9328dc24b617f36dc0120724452d52b63cdf67888b336af0add6`  
**Target Mobile Host:** **FrankenLucca Studio `2.2.0`** (`org.frankenlucca.studio`, `versionCode = 25`, pure native `arm64-v8a` `float32`)  
**Showcase & Live Browser `/demo/`:** [`https://cibernakaq.github.io/FrankenLucca/`](https://cibernakaq.github.io/FrankenLucca/) · [`https://cibernakaq.github.io/FrankenLucca/demo/`](https://cibernakaq.github.io/FrankenLucca/demo/)  
**Desktop / SBC DAW Targets:** Windows 11 (`x86_64-win`), Linux (`x86_64-linux`, `aarch64-linux` Raspberry Pi 5 `2027+`)  
**Licence:** `GPL-3.0-only` (see [`LICENSE`](../LICENSE), [`CREDITS.md`](../CREDITS.md), [`LICENSING.md`](../LICENSING.md), [`LICENSES/`](../LICENSES/))

---

## Highlights

1. **Wave 4 Frontier DSP Fixes, Authentic `SignalsmithStretch` & Float32 Mixing:**
   - **Genuine C++17 `SignalsmithStretch<float, std::minstd_rand>`:** Enabled across `STRETCH` (slots `0..23`) and `GRNSM` (slots `24..151`) across `256` stretch slots, eliminating click artifacts in `GRNSM` (6-slot 32-sample grain fade, loop/wrap crossfades, slewed SVF/fb), `DRONE` (ordered `snap_mode` reset, smoothed `BEAT`/`CHAR`/`TOPO` transitions, primed stereo `HIIR`/`ADAA2`, 64-sample fade steal), and `NOISE PRO` (`NP_VELVET`/`NP_DUST3D` impulse damping).
   - **Full `float32` Stereo Track & Master Mixing + `#8 GRAIN` / `#35 PLAITS` Loudness Balance:** Unquantized float32 stereo accumulation across tracks and master bus, plus fixed polyphonic grain overlap compensation on `#8 GRAIN` and boosted `#35 PLAITS` Model 12 `GRAIN`.
2. **Expanded 20-Band Float32 Vocoder (`WAV` / `MP3` / `FLAC` / `OGG` + Live Mic + DAW Sidechain):**
   - Zero-dependency in-memory decoders (`dr_wav`, `dr_mp3`, `dr_flac`, `stb_vorbis`) decode stereo/mono audio into 44.1 kHz `VOC_FILE` modulator decks (`/data/vocoder/`), paired with **`w3_vocoder_f32`** (`kBlk = 24`), live **`EXT` (`ain1` Mic)**, optional stereo **Sidechain Input** in **`VST3` / `CLAP` / `LV2`**, Web `/demo/` `#loadVocBtn` dropzone, and real 20-band `MOD vs CARRIER` telemetry + touch pills (`MIC`/`FILE`/`LOOP`/`MUTE`/`G-`/`G+`).
3. **Three Cutting-Edge Engines (`64 → 67` Selectable Engines, `2,005` Curated Presets):**
   - **`#65 PULSAR`:** Formant/FOF/VOSIM pulsar synthesis (`SINE`, `GAUSS`, `DUAL-F`, `VOSIM`, `GLOTT`) with 16-step `MASK` patterns, jitter, stereo formant spread, `ADAA2` drive & 24 presets.
   - **`#66 SCANNED`:** 64-node 2D mass-spring membrane simulation across 5 topologies (`RING`, `SHEET`, `PIPE`, `BAR`, `DRUM`) with direct touchscreen **touch-to-pluck** excitation, 64-mass scanner oscilloscope & 24 presets.
   - **`#67 NEURAL`:** Real-time `RTNeural::ModelT` static MLP waveshaper + harmonic DDSP synced with Android's on-device **Hexagon NPU latent morph vector (`L0..L3`)** across 8 models (`CELLO`..`LEAD`) & 24 presets.
4. **Tessera-Inspired `480×360` Interactive Visual Upgrades:**
   - Added live **`[SCOPE]`** (`CORDS` transfer view), **`[EDIT CORD]`** (`MATRIX` 4×4 patching), 4-quadrant XY drag pads (`TWEAK` / `LOGIC`), live trajectories (`EVOLVE`), **`CONSTEL` / `FALL`**, and mountain/Torii/moon/rain-ripple topology (`LANDSCPE`), plus `240×241` left/right panes across `#65–#67`.

---

## Verification (`v2.20`)

- **All-67-Engine RMS Audit (`tests/test_all64_rms_audit.c` + `mi_dsp.lib`):** `67` engines / `2,064` audited slots (`2,005` curated presets), **`grand_avg_rms = 0.1868`**, `0` silent, `0` NaN, `0` clipping, `0` quiet (`<0.08`), `0` hot (`>0.35`), `0` peak (`>=0.90`).
- **All-67-Engine Melody & Polyphonic Stress Audit (`tests/test_all_engines_melody_poly_audit.c`):** `67` engines × `2` heaviest presets (`134` presets tested across legato melody, staccato retrigger, 4-note triad/7th, 6-note cluster, and param sweep), **`grand_avg_rms = 0.2359`**, `0` silent, `0` NaN, `0` clipping, `0` clicks, `0` RMS OOR, `0` peak (`>=0.90`).
- **Host C Suites (`0` Failures):** `test_vocoder_decoders_w3` (`52/52`), `test_v100_ui_480_fx_arp` (`130/130`, `ink=0, oob=0, ovl=0`), `test_lote2_fx_ui_480` (`26/26`), `test_dsp_aliasing_upgrade` (`58/58`), `test_drone_poly_squeal` (`PASS`), `test_v100_serum2_dsp` (`64/64`), `test_ocarina_phys2` (`89/89`), `test_hyper8_dahdsr` (`27/27`), `test_lote22_noisepro` (`48/48`).
- **Native DAW & Platform (`daw/` & `platform/`):** `ctest --test-dir build/daw` -> `2/2` Passed; `ctest --test-dir build/platform` -> `1/1` Passed.
- **Browser WebAssembly (`web/emu/`):** `build/emu/felucca.wasm` (`5,241,408` bytes, `v2.20`), `emu_test.mjs` -> all checks passed (`15.2%` real-time load on heavy multi-engine song).
