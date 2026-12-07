# FrankenLucca Unleashed — Clean-Room Cross-Platform DAW Plugins

Clean-room, zero-SDK-dependency DAW plugin targets (**CLAP**, **LV2**, and **VST3**) wrapping the native C/C++ **Felucca Unleashed** engine (`daw/src/fl_daw_core.c`) and Mutable Instruments DSP library (`mi_dsp`).

## Licensing

- `daw/include/clap_abi.h`: **MIT**
- `daw/include/lv2_abi.h`: **ISC**
- `daw/include/vst3_abi.h`, `daw/include/fl_daw_core.h`, `daw/src/*`, `daw/tests/*`: **GPL-3.0-only**

Linking any plugin wrapper against `fl_daw_core` produces GPL-3.0-only plugin binaries (`FrankenLucca.clap`, `FrankenLucca.vst3`, `frankenlucca.lv2`).

## Features

- Native 44.1 kHz Felucca Unleashed `v2.00` DSP core (`64` selectable engines / `1,989` built-in presets, Wave 2 Frontier DSP, `MC_WORKERS` multi-core rendering, lazy `fb_dirty`, 0 Emscripten dependency) with **4-point Lagrange (`Lagrange4`)** sample-rate resampling for non-44.1 kHz DAW sample rates (e.g. 48 kHz, 96 kHz).
- Full MIDI Note On/Off, Polyphonic Aftertouch, Pitch Bend, `14-bit NRPN`, `Bank Select + Program Change`, and 8 Hardware Macros (`CC 56..63`).
- SysEx `ED_CRV` (cmd `99`, ops `112..125` and full Felucca editor protocol) request/reply routing over DAW MIDI/Event ports.
- Full `.f11` multi-track project state save/restore (plus `.u1p` preset serialization and 240x180 / 480x360 RGB565 framebuffer render hook).
- Cross-platform bundle outputs for **Windows 11 (`x86_64-win`)** and **Linux (`x86_64-linux` / `aarch64-linux` Raspberry Pi 5 / 2027+ ARM64 SBC via `CMakePresets.json`)**.

## Build & Validate

```sh
cmake -S daw -B build/daw
cmake --build build/daw
ctest --test-dir build/daw --output-on-failure
```

### Build Outputs

- **CLAP**: `build/daw/FrankenLucca.clap`
- **VST3**: `build/daw/FrankenLucca.vst3/Contents/<arch>-<os>/FrankenLucca.<vst3|so>` + `Contents/Resources/moduleinfo.json`
- **LV2**: `build/daw/frankenlucca.lv2/frankenlucca.<dll|so>` + `manifest.ttl` + `frankenlucca.ttl`
