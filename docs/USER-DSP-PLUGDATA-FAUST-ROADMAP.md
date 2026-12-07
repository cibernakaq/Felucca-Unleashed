# Roadmap Note: Plugdata (`hvcc`) & Faust Compiled `.wasm` MIDI Host

> **Architectural Principle:** **FrankenLucca Unleashed / FrankenLucca Studio** must **never** bundle a `.pd`, `.dsp`, or C/C++ compiler on the Android/embedded host. Patch authors compile offline on PC/Web; the workstation validates, sandboxes (`wasm3`), and executes pre-compiled `.wasm` binaries with full real-time MIDI, MPE, Clock, and UI parameter integration.

---

## Current Baseline (`v2.30` / `Studio 2.3.1`)

- **Runtime Sandbox:** `UserDspWasm` (`RemoteFM1Android/native/rfmcore/UserDspWasm.cpp`) runs `.wasm` binaries inside `wasm3` with strict bounds checks, `SYNTH` / `INSERT` routing, `Bypass`, `8 ms` block trap protection, and 8 normalized parameters (`0..1`).
- **Offline Packager Helper (`tools/dsp2felucca.py`):** Compiles `.dsp` (via `faust -lang c`) or `.pd` (via `hvcc`) + Clang `--target=wasm32` to the `fl_dsp_init` / `fl_dsp_set_param` / `fl_dsp_process` ABI.
- **Current Gaps:**
  1. No MIDI/MPE/Clock event forwarding (`Note On/Off`, `Pitch Bend`, `CC`, `Channel/Poly Aftertouch`, `MPE`) reaches `wasm3` modules (`UserDspWasm::process` runs continuously on the bus).
  2. `_compile_hvcc()` and `_compile_faust()` wrappers in `tools/dsp2felucca.py` do not yet bind `fl_dsp_set_param` to Heavy `@hv_param` receivers (`hv_sendFloatToReceiver`) or Faust `UIGlue` zone pointers.
  3. Native exports produced directly by Heavy WASM (`hv_*`) or official Faust `-lang wasm` (`init`/`compute`/`setParamValue` + `env.*` math imports + JSON UI) are not auto-detected yet — only `fl_dsp_*` is accepted.
  4. Android UI (`Sound Lab › DSP/AI`) scans `filesDir/dsp/` only and lacks an SAF `.wasm` importer / `/sdcard/Documents/felucca_unleashed/dsp/` scanner.

---

## Planned Target Architecture (Pre-Compiled Execution Only)

1. **Zero-Lock MIDI + MPE + Clock Bridge (`RFMEngine` → `UserDspWasm`):**
   - Add an SPSC lock-free ringbuffer feeding every channel MIDI event (`Note On/Off + Velocity`, `Pitch Bend 14-bit`, `CC 0..127` incl. `RibbonStrip` `MOD/XYZ/SPICE`, `Macros CC 56..63`, `PARAM 8`, Sustain `CC 64`, `Channel AT`, `Poly-AT`, `MPE`, auto-mapped controller profiles, `MIDI Learn`, and Beat Clock/Transport) into the `.wasm` block loop before `process()`.
2. **Multi-ABI Auto-Detection inside `wasm3` (`UserDspWasm.cpp`):**
   - **Felucca ABI (`fl_dsp_*`) + optional `fl_dsp_midi(uint8 status, uint8 d1, uint8 d2)`** (and update `tools/dsp2felucca.py` `_compile_hvcc` / `_compile_faust` wrappers for creators who use the CLI).
   - **Standard Heavy (`hvcc`) WASM:** auto-bind Heavy exported entrypoints + standard receivers (`__hv_notein`, `__hv_ctlin`, `__hv_bendin`, `__hv_touchin`, `__hv_polytouchin`, `__hv_pgmin`, and `@hv_param` parameters mapped dynamically to Sound Lab sliders).
   - **Standard Faust (`faust -lang wasm` / Faust IDE Export):** host math table (`env.sinf`, `env.cosf`, `env.powf`, `env.expf`, etc.) inside `wasm3` + polyphonic/MIDI convention (`freq`, `gain`, `gate`, `[midi:ctrl]`) and dynamic slider binding.
3. **Android Tablet Import & Folder UX (`Sound Lab › DSP/AI`):**
   - Add **Import `.wasm`** (SAF picker) alongside scanning `/sdcard/Documents/felucca_unleashed/dsp/` and `filesDir/dsp/`, persisting loaded metadata (`PROG HASH`, `SYNTH`/`INSERT`, parameter names).
