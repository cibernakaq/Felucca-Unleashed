#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import ctypes
import json
import math
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from typing import List, Optional, Tuple

REPO_ROOT = Path(__file__).resolve().parents[1]
TOOLS_DIR = REPO_ROOT / "tools"
EXAMPLES_DIR = REPO_ROOT / "tests" / "dsp_examples"
ANDROID_DSP_DIR = REPO_ROOT.parent / "RemoteFM1Android" / "app" / "src" / "main" / "assets" / "dsp"

sys.path.insert(0, str(TOOLS_DIR))
import dsp2felucca  # noqa: E402


EXPECTED_12_STEMS = [
    "bubbling_stream",
    "chalkboard_nails",
    "child_giggle",
    "creaking_door",
    "dog_whimper",
    "exhausted_panting",
    "glass_shatter_shards",
    "leaf_wind_aero",
    "rooster_crow",
    "thunder_lightning",
    "tin_roof_rain",
    "wood_knock_modal",
]


def _build_synthetic_wasm(
    types: List[Tuple[Tuple[int, ...], Tuple[int, ...]]],
    imports: List[Tuple[str, str, int, bytes]],
    func_type_indices: List[int],
    exports: List[Tuple[str, int, int]],
    has_memory: bool = True,
) -> bytes:
    """Construct a minimal valid WASM binary with specified imports, exports, and types."""
    type_payload = bytearray(dsp2felucca._u32_leb(len(types)))
    for params, results in types:
        type_payload.append(0x60)
        type_payload.extend(dsp2felucca._u32_leb(len(params)))
        type_payload.extend(bytes(params))
        type_payload.extend(dsp2felucca._u32_leb(len(results)))
        type_payload.extend(bytes(results))
    secs = bytearray(dsp2felucca._section(1, bytes(type_payload)))

    if imports:
        imp_payload = bytearray(dsp2felucca._u32_leb(len(imports)))
        for mod, nm, kind, desc in imports:
            imp_payload.extend(dsp2felucca._str_bytes(mod))
            imp_payload.extend(dsp2felucca._str_bytes(nm))
            imp_payload.append(kind)
            imp_payload.extend(desc)
        secs.extend(dsp2felucca._section(2, bytes(imp_payload)))

    if func_type_indices:
        fn_payload = bytearray(dsp2felucca._u32_leb(len(func_type_indices)))
        for ti in func_type_indices:
            fn_payload.extend(dsp2felucca._u32_leb(ti))
        secs.extend(dsp2felucca._section(3, bytes(fn_payload)))

    if has_memory:
        mem_payload = dsp2felucca._u32_leb(1) + bytes([0x00]) + dsp2felucca._u32_leb(1)
        secs.extend(dsp2felucca._section(5, mem_payload))

    if exports:
        exp_payload = bytearray(dsp2felucca._u32_leb(len(exports)))
        for nm, kind, idx in exports:
            exp_payload.extend(dsp2felucca._str_bytes(nm))
            exp_payload.append(kind)
            exp_payload.extend(dsp2felucca._u32_leb(idx))
        secs.extend(dsp2felucca._section(7, bytes(exp_payload)))

    if func_type_indices:
        code_payload = bytearray(dsp2felucca._u32_leb(len(func_type_indices)))
        for _ in func_type_indices:
            body = b"\x00\x0b"
            code_payload.extend(dsp2felucca._u32_leb(len(body)) + body)
        secs.extend(dsp2felucca._section(10, bytes(code_payload)))

    return dsp2felucca.WASM_MAGIC + b"\x01\x00\x00\x00" + bytes(secs)


class Dsp2FeluccaMidiAbisTest(unittest.TestCase):
    def test_find_clang_and_wasm_ld(self) -> None:
        clang = dsp2felucca._find_clang()
        self.assertIsNotNone(clang, "Expected clang to be detected on PATH or C:\\Program Files\\LLVM\\bin")
        self.assertTrue(Path(clang).is_file())
        wasm_ld = dsp2felucca._find_wasm_ld(clang)
        self.assertIsNotNone(wasm_ld, "Expected wasm-ld alongside clang")

    def test_custom_section_roundtrip_and_replace(self) -> None:
        base = dsp2felucca.build_demo_sine_wasm()
        meta = dsp2felucca.extract_custom_section(base, ".felucca_meta")
        self.assertIsNotNone(meta)
        self.assertEqual(meta["name"], "Demo Sine")
        self.assertEqual(meta["source"], "builtin")
        self.assertFalse(meta["midi"])

        updated_meta = {
            "name": "Custom Patch",
            "source": "c",
            "midi": True,
            "params": [{"idx": 0, "name": "Tone", "min": 0.0, "max": 1.0, "def": 0.5, "cc": 74}],
        }
        patched = dsp2felucca.append_custom_section(
            base, ".felucca_meta", json.dumps(updated_meta).encode("utf-8")
        )
        decoded = dsp2felucca.extract_custom_section(patched, ".felucca_meta")
        self.assertEqual(decoded, updated_meta)
        # Ensure replacing didn't duplicate sections or break ABI
        rep = dsp2felucca.inspect_wasm(patched)
        self.assertTrue(rep.ok, msg=rep.errors)
        self.assertEqual(rep.meta, updated_meta)
        self.assertIn("abi", rep.to_dict())
        self.assertIn("has_midi", rep.to_dict())
        self.assertIn("meta", rep.to_dict())

    def test_inspect_all_three_abis(self) -> None:
        i32 = dsp2felucca.VAL_I32
        f32 = dsp2felucca.VAL_F32
        f64 = dsp2felucca.VAL_F64

        # 1. FELUCCA_ABI with fl_dsp_midi
        felucca_w = _build_synthetic_wasm(
            types=[
                ((i32,), ()),
                ((i32, f32), ()),
                ((i32, i32, i32, i32, i32), ()),
                ((i32, i32, i32), ()),
            ],
            imports=[],
            func_type_indices=[0, 1, 2, 3],
            exports=[
                ("memory", 2, 0),
                ("fl_dsp_init", 0, 0),
                ("fl_dsp_set_param", 0, 1),
                ("fl_dsp_process", 0, 2),
                ("fl_dsp_midi", 0, 3),
            ],
        )
        rep_fl = dsp2felucca.inspect_wasm(felucca_w)
        self.assertTrue(rep_fl.ok, msg=rep_fl.errors)
        self.assertEqual(rep_fl.abi, "FELUCCA_ABI")
        self.assertTrue(rep_fl.has_midi)

        # Bad fl_dsp_midi signature should fail
        felucca_bad_midi = _build_synthetic_wasm(
            types=[
                ((i32,), ()),
                ((i32, f32), ()),
                ((i32, i32, i32, i32, i32), ()),
            ],
            imports=[],
            func_type_indices=[0, 1, 2, 0],
            exports=[
                ("memory", 2, 0),
                ("fl_dsp_init", 0, 0),
                ("fl_dsp_set_param", 0, 1),
                ("fl_dsp_process", 0, 2),
                ("fl_dsp_midi", 0, 3),
            ],
        )
        rep_bad = dsp2felucca.inspect_wasm(felucca_bad_midi)
        self.assertFalse(rep_bad.ok)
        self.assertEqual(rep_bad.abi, "FELUCCA_ABI")

        # 2. HVCC_HEAVY
        hvcc_w = _build_synthetic_wasm(
            types=[
                ((f64,), (i32,)),
                ((i32, i32, i32, i32), (i32,)),
                ((i32, i32, f32), ()),
            ],
            imports=[],
            func_type_indices=[0, 1, 2],
            exports=[
                ("memory", 2, 0),
                ("hv_felucca_new", 0, 0),
                ("hv_process", 0, 1),
                ("hv_sendFloatToReceiver", 0, 2),
            ],
        )
        rep_hv = dsp2felucca.inspect_wasm(hvcc_w)
        self.assertTrue(rep_hv.ok, msg=rep_hv.errors)
        self.assertEqual(rep_hv.abi, "HVCC_HEAVY")
        self.assertTrue(rep_hv.has_midi)

        # 3. FAUST_WASM with imported env.memory + env.sinf + .felucca_meta
        faust_w = _build_synthetic_wasm(
            types=[
                ((f32,), (f32,)),
                ((i32, i32), ()),
                ((i32, i32, i32, i32), ()),
                ((i32, i32, f32), ()),
                ((i32,), (i32,)),
            ],
            imports=[
                ("env", "sinf", 0, dsp2felucca._u32_leb(0)),
                ("env", "memory", 2, bytes([0x00]) + dsp2felucca._u32_leb(2)),
            ],
            func_type_indices=[1, 2, 3, 4, 4],
            exports=[
                ("init", 0, 1),
                ("compute", 0, 2),
                ("setParamValue", 0, 3),
                ("getNumInputs", 0, 4),
                ("getNumOutputs", 0, 5),
            ],
            has_memory=False,
        )
        faust_w = dsp2felucca.append_custom_section(
            faust_w,
            ".felucca_meta",
            {"name": "FaustTest", "source": "faust", "midi": True, "params": []},
        )
        rep_faust = dsp2felucca.inspect_wasm(faust_w)
        self.assertTrue(rep_faust.ok, msg=rep_faust.errors)
        self.assertEqual(rep_faust.abi, "FAUST_WASM")
        self.assertTrue(rep_faust.has_midi)
        self.assertEqual(rep_faust.memory_pages_min, 2)

    def test_faust_ui_parser_and_wrapper_compilation(self) -> None:
        mock_faust_c = """\
typedef float FAUSTFLOAT;
typedef struct {
    void *uiInterface;
    void (*openHorizontalBox)(void*, const char*);
    void (*openVerticalBox)(void*, const char*);
    void (*openTabBox)(void*, const char*);
    void (*closeBox)(void*);
    void (*addButton)(void*, const char*, FAUSTFLOAT*);
    void (*addCheckButton)(void*, const char*, FAUSTFLOAT*);
    void (*addVerticalSlider)(void*, const char*, FAUSTFLOAT*, FAUSTFLOAT, FAUSTFLOAT, FAUSTFLOAT, FAUSTFLOAT);
    void (*addHorizontalSlider)(void*, const char*, FAUSTFLOAT*, FAUSTFLOAT, FAUSTFLOAT, FAUSTFLOAT, FAUSTFLOAT);
    void (*addNumEntry)(void*, const char*, FAUSTFLOAT*, FAUSTFLOAT, FAUSTFLOAT, FAUSTFLOAT, FAUSTFLOAT);
    void (*addHorizontalBargraph)(void*, const char*, FAUSTFLOAT*, FAUSTFLOAT, FAUSTFLOAT);
    void (*addVerticalBargraph)(void*, const char*, FAUSTFLOAT*, FAUSTFLOAT, FAUSTFLOAT);
    void (*declare)(void*, FAUSTFLOAT*, const char*, const char*);
} UIGlue;

typedef struct {
    int fSampleRate;
    float fFreq;
    float fGain;
    float fGate;
    float fCutoff;
    float fPhase;
} mydsp;

static void initmydsp(mydsp* dsp, int sample_rate) {
    dsp->fSampleRate = sample_rate > 0 ? sample_rate : 48000;
    dsp->fFreq = 440.0f;
    dsp->fGain = 0.5f;
    dsp->fGate = 0.0f;
    dsp->fCutoff = 0.5f;
    dsp->fPhase = 0.0f;
}

static void buildUserInterfacemydsp(mydsp* dsp, UIGlue* ui_interface) {
    ui_interface->openVerticalBox(ui_interface->uiInterface, "synth");
    ui_interface->addNumEntry(ui_interface->uiInterface, "freq", &dsp->fFreq, 440.0f, 20.0f, 20000.0f, 0.1f);
    ui_interface->addHorizontalSlider(ui_interface->uiInterface, "gain", &dsp->fGain, 0.5f, 0.0f, 1.0f, 0.01f);
    ui_interface->addButton(ui_interface->uiInterface, "gate", &dsp->fGate);
    ui_interface->declare(ui_interface->uiInterface, &dsp->fCutoff, "midi", "ctrl 74");
    ui_interface->addHorizontalSlider(ui_interface->uiInterface, "Cutoff", &dsp->fCutoff, 0.5f, 0.0f, 1.0f, 0.01f);
    ui_interface->closeBox(ui_interface->uiInterface);
}

static void computemydsp(mydsp* dsp, int count, FAUSTFLOAT** inputs, FAUSTFLOAT** outputs) {
    (void)inputs;
    for (int i = 0; i < count; i++) {
        dsp->fPhase += dsp->fFreq / (float)dsp->fSampleRate;
        if (dsp->fPhase >= 1.0f) dsp->fPhase -= 1.0f;
        float y = sinf(dsp->fPhase * 6.2831853f) * dsp->fGain * dsp->fGate * (0.2f + 0.8f * dsp->fCutoff);
        outputs[0][i] = y;
        outputs[1][i] = y;
    }
}
"""
        ui_info = dsp2felucca._parse_faust_c_ui(mock_faust_c, module_name="MockFaust")
        self.assertTrue(ui_info["midi"])
        self.assertEqual(len(ui_info["params"]), 1)
        self.assertEqual(ui_info["params"][0]["name"], "Cutoff")
        self.assertEqual(ui_info["params"][0]["cc"], 74)

        with tempfile.TemporaryDirectory() as td:
            td_path = Path(td)
            (td_path / "faust_dsp.c").write_text(mock_faust_c, encoding="utf-8")
            wrapper = td_path / "fl_faust_wrapper.c"
            wrapper.write_text(dsp2felucca._generate_faust_wrapper_c(), encoding="utf-8")
            out_w = td_path / "mock_faust.wasm"
            meta = {k: ui_info[k] for k in ("name", "source", "midi", "params")}
            dsp2felucca._compile_c_to_wasm([wrapper], [td_path], out_w, meta=meta)
            rep = dsp2felucca.inspect_wasm(out_w.read_bytes())
            self.assertTrue(rep.ok, msg=rep.errors)
            self.assertEqual(rep.abi, "FELUCCA_ABI")
            self.assertTrue(rep.has_midi)
            self.assertEqual(rep.meta["params"][0]["name"], "Cutoff")

    def test_hvcc_metadata_parser_and_wrapper_compilation(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            td_path = Path(td)
            gen_dir = td_path / "hv_out"
            c_dir = gen_dir / "c"
            ir_dir = gen_dir / "ir"
            c_dir.mkdir(parents=True)
            ir_dir.mkdir(parents=True)

            (ir_dir / "felucca.heavy.json").write_text(
                json.dumps(
                    {
                        "control": {
                            "receivers": {
                                "Tone": {
                                    "hash": "0x1234ABCD",
                                    "extern": "param",
                                    "attributes": {"min": 100.0, "max": 4000.0, "default": 1000.0},
                                },
                                "__hv_notein": {"hash": "0x67E37CA3", "extern": None},
                            }
                        }
                    }
                ),
                encoding="utf-8",
            )
            (c_dir / "Heavy_felucca.h").write_text(
                """\
#include <stdint.h>
typedef uint32_t hv_uint32_t;
typedef struct HeavyContextInterface HeavyContextInterface;
HeavyContextInterface *hv_felucca_new(double sr);
hv_uint32_t hv_stringToHash(const char *str);
void hv_sendFloatToReceiver(HeavyContextInterface *ctx, hv_uint32_t hash, float val);
void hv_sendMessageToReceiverV(HeavyContextInterface *ctx, hv_uint32_t hash, double ts, const char *fmt, ...);
int hv_process(HeavyContextInterface *ctx, float **ins, float **outs, int nframes);
""",
                encoding="utf-8",
            )
            (c_dir / "Heavy_felucca.c").write_text(
                """\
#include "Heavy_felucca.h"
static int g_dummy = 0;
HeavyContextInterface *hv_felucca_new(double sr) { (void)sr; return (HeavyContextInterface*)&g_dummy; }
hv_uint32_t hv_stringToHash(const char *str) {
    hv_uint32_t h = 0;
    while (*str) { h = h * 31u + (unsigned char)(*str++); }
    return h;
}
void hv_sendFloatToReceiver(HeavyContextInterface *ctx, hv_uint32_t hash, float val) { (void)ctx; (void)hash; (void)val; }
void hv_sendMessageToReceiverV(HeavyContextInterface *ctx, hv_uint32_t hash, double ts, const char *fmt, ...) { (void)ctx; (void)hash; (void)ts; (void)fmt; }
int hv_process(HeavyContextInterface *ctx, float **ins, float **outs, int nframes) {
    (void)ctx; (void)ins;
    for (int i = 0; i < nframes; i++) { outs[0][i] = 0.0f; outs[1][i] = 0.0f; }
    return nframes;
}
""",
                encoding="utf-8",
            )

            hv_meta = dsp2felucca._parse_hvcc_metadata(gen_dir, module_name="MockHeavy")
            self.assertEqual(len(hv_meta["params"]), 1)
            self.assertEqual(hv_meta["params"][0]["name"], "Tone")
            self.assertEqual(hv_meta["params"][0]["hash"], 0x1234ABCD)

            wrapper = td_path / "fl_hvcc_wrapper.c"
            wrapper.write_text(dsp2felucca._generate_hvcc_wrapper_c(hv_meta), encoding="utf-8")
            out_w = td_path / "mock_hvcc.wasm"
            clean_meta = {
                "name": hv_meta["name"],
                "source": hv_meta["source"],
                "midi": True,
                "params": [{k: v for k, v in p.items() if k != "hash"} for p in hv_meta["params"]],
            }
            dsp2felucca._compile_c_to_wasm([wrapper, c_dir / "Heavy_felucca.c"], [c_dir], out_w, meta=clean_meta)
            rep = dsp2felucca.inspect_wasm(out_w.read_bytes())
            self.assertTrue(rep.ok, msg=rep.errors)
            self.assertEqual(rep.abi, "FELUCCA_ABI")
            self.assertTrue(rep.has_midi)
            self.assertEqual(rep.meta["params"][0]["name"], "Tone")

    def test_compile_and_audio_audit_all_12_curated_examples(self) -> None:
        c_files = sorted(EXAMPLES_DIR.glob("*.c"))
        self.assertEqual([p.stem for p in c_files], EXPECTED_12_STEMS)
        clang = dsp2felucca._find_clang()
        self.assertIsNotNone(clang)

        with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as td:
            td_path = Path(td)
            for c_path in c_files:
                # 1. Compile to WASM and verify binary + metadata + <15 KB
                out_w = td_path / f"{c_path.stem}.wasm"
                dsp2felucca._compile_c_to_wasm([c_path], [EXAMPLES_DIR], out_w)
                data = out_w.read_bytes()
                self.assertLess(len(data), 15360, msg=f"{c_path.name} exceeded 15 KB ({len(data)} B)")
                rep = dsp2felucca.inspect_wasm(data)
                self.assertTrue(rep.ok, msg=f"{c_path.name} ABI errors: {rep.errors}")
                self.assertEqual(rep.abi, "FELUCCA_ABI")
                self.assertTrue(rep.has_midi, msg=f"{c_path.name} missing fl_dsp_midi")
                self.assertEqual(rep.imports, [])
                self.assertIsNotNone(rep.meta, msg=f"{c_path.name} missing .felucca_meta")
                self.assertGreaterEqual(len(rep.meta.get("params", [])), 4)

                # 2. Compile native DLL and verify audio bounds + MIDI response + clean decay
                shim = td_path / f"{c_path.stem}_host.c"
                shim.write_text(f'#include "{c_path.resolve().as_posix()}"\nint _fltused = 0;\n', encoding="utf-8")
                dll = td_path / f"{c_path.stem}.dll"
                p = subprocess.run(
                    [
                        clang,
                        "-shared",
                        "-O2",
                        "-nostdlib",
                        "-I",
                        str(EXAMPLES_DIR.resolve()),
                        "-Wl,-noentry",
                        "-Wl,-export:fl_dsp_init",
                        "-Wl,-export:fl_dsp_set_param",
                        "-Wl,-export:fl_dsp_midi",
                        "-Wl,-export:fl_dsp_process",
                        str(shim),
                        "-o",
                        str(dll),
                    ],
                    capture_output=True,
                    text=True,
                )
                self.assertEqual(p.returncode, 0, msg=p.stderr)

                lib = ctypes.CDLL(str(dll))
                lib.fl_dsp_init.argtypes = [ctypes.c_int]
                lib.fl_dsp_set_param.argtypes = [ctypes.c_int, ctypes.c_float]
                lib.fl_dsp_midi.argtypes = [ctypes.c_int, ctypes.c_int, ctypes.c_int]
                f32p = ctypes.POINTER(ctypes.c_float)
                lib.fl_dsp_process.argtypes = [f32p, f32p, f32p, f32p, ctypes.c_int]

                sr = 48000
                blk = 256
                inL = (ctypes.c_float * blk)()
                inR = (ctypes.c_float * blk)()
                outL = (ctypes.c_float * blk)()
                outR = (ctypes.c_float * blk)()

                lib.fl_dsp_init(sr)
                pre_peak = 0.0
                for _ in range(4):
                    lib.fl_dsp_process(inL, inR, outL, outR, blk)
                    for k in range(blk):
                        self.assertTrue(math.isfinite(outL[k]) and math.isfinite(outR[k]))
                        pre_peak = max(pre_peak, abs(outL[k]), abs(outR[k]))
                self.assertEqual(pre_peak, 0.0, msg=f"{c_path.name} non-silent before Note On")

                lib.fl_dsp_midi(0x90, 62, 112)
                active_peak = 0.0
                for b in range(int(1.2 * sr / blk)):
                    if b == 40:
                        lib.fl_dsp_midi(0xE0, 0x00, 0x60)
                        lib.fl_dsp_midi(0xB0, 1, 100)
                        lib.fl_dsp_midi(0xB0, 74, 110)
                        lib.fl_dsp_midi(0xD0, 90, 0)
                        lib.fl_dsp_set_param(0, 0.65)
                        lib.fl_dsp_set_param(1, 0.70)
                    lib.fl_dsp_process(inL, inR, outL, outR, blk)
                    for k in range(blk):
                        self.assertTrue(math.isfinite(outL[k]) and math.isfinite(outR[k]))
                        active_peak = max(active_peak, abs(outL[k]), abs(outR[k]))
                self.assertGreater(active_peak, 0.02, msg=f"{c_path.name} weak MIDI Note On response")
                self.assertLess(active_peak, 0.90, msg=f"{c_path.name} exceeded 0.90 peak ({active_peak})")

                lib.fl_dsp_midi(0x80, 62, 0)
                for _ in range(int(4.0 * sr / blk)):
                    lib.fl_dsp_process(inL, inR, outL, outR, blk)
                    for k in range(blk):
                        self.assertTrue(math.isfinite(outL[k]) and math.isfinite(outR[k]))
                tail_peak = 0.0
                for _ in range(4):
                    lib.fl_dsp_process(inL, inR, outL, outR, blk)
                    for k in range(blk):
                        tail_peak = max(tail_peak, abs(outL[k]), abs(outR[k]))
                self.assertLess(tail_peak, 0.002, msg=f"{c_path.name} tail did not decay: {tail_peak}")

    def test_android_assets_dsp_bundle_if_accessible(self) -> None:
        try:
            exists = ANDROID_DSP_DIR.is_dir()
        except OSError:
            self.skipTest("RemoteFM1Android assets dir outside sandbox")
        if not exists:
            self.skipTest("RemoteFM1Android assets dir not present")
        for stem in [*EXPECTED_12_STEMS, "demo_sine"]:
            wpath = ANDROID_DSP_DIR / f"{stem}.wasm"
            self.assertTrue(wpath.is_file(), msg=f"Missing asset {wpath}")
            rep = dsp2felucca.inspect_wasm(wpath.read_bytes())
            self.assertTrue(rep.ok, msg=f"{wpath.name} failed verify: {rep.errors}")
            self.assertEqual(rep.abi, "FELUCCA_ABI")
            if stem != "demo_sine":
                self.assertTrue(rep.has_midi)


if __name__ == "__main__":
    unittest.main()
