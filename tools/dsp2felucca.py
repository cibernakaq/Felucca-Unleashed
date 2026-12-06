#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Felucca Unleashed contributors
"""
dsp2felucca.py — Inspect, validate, and compile Faust (.dsp), Plugdata/Pd (.pd via hvcc),
or C (.c) audio DSP modules into standalone WebAssembly (.wasm) binaries implementing the
Felucca User DSP ABI:

  void fl_dsp_init(int sr);
  void fl_dsp_set_param(int idx, float v01);
  void fl_dsp_process(float *inL, float *inR, float *outL, float *outR, int nframes);

Built-in self-test / demo generator:
  python tools/dsp2felucca.py --demo-sine --verify
  python tools/dsp2felucca.py --demo-sine -o build/demo_sine.wasm --verify
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import shutil
import struct
import subprocess
import sys
import tempfile
from dataclasses import dataclass, field
from pathlib import Path
from typing import Dict, List, Optional, Sequence, Tuple

WASM_MAGIC = b"\x00asm"
WASM_VERSION = 1

VAL_I32 = 0x7F
VAL_I64 = 0x7E
VAL_F32 = 0x7D
VAL_F64 = 0x7C

VAL_NAMES = {
    VAL_I32: "i32",
    VAL_I64: "i64",
    VAL_F32: "f32",
    VAL_F64: "f64",
}

REQUIRED_EXPORTS: Dict[str, Tuple[Tuple[int, ...], Tuple[int, ...]]] = {
    "fl_dsp_init": ((VAL_I32,), ()),
    "fl_dsp_set_param": ((VAL_I32, VAL_F32), ()),
    "fl_dsp_process": ((VAL_I32, VAL_I32, VAL_I32, VAL_I32, VAL_I32), ()),
}


def _u32_leb(n: int) -> bytes:
    if n < 0:
        raise ValueError(f"Negative u32 LEB128: {n}")
    out = bytearray()
    while True:
        b = n & 0x7F
        n >>= 7
        if n:
            out.append(b | 0x80)
        else:
            out.append(b)
            break
    return bytes(out)


def _s32_leb(n: int) -> bytes:
    out = bytearray()
    more = True
    while more:
        b = n & 0x7F
        n >>= 7
        if (n == 0 and (b & 0x40) == 0) or (n == -1 and (b & 0x40) != 0):
            more = False
        else:
            b |= 0x80
        out.append(b)
    return bytes(out)


def _f32_le(v: float) -> bytes:
    return struct.pack("<f", v)


def _section(sec_id: int, payload: bytes) -> bytes:
    return bytes([sec_id]) + _u32_leb(len(payload)) + payload


def _str_bytes(s: str) -> bytes:
    b = s.encode("utf-8")
    return _u32_leb(len(b)) + b


class _WasmReader:
    def __init__(self, data: bytes) -> None:
        self.data = data
        self.pos = 0

    def remaining(self) -> int:
        return len(self.data) - self.pos

    def read_bytes(self, n: int) -> bytes:
        if self.pos + n > len(self.data):
            raise ValueError(f"WASM underrun at {self.pos} (need {n}, have {self.remaining()})")
        out = self.data[self.pos : self.pos + n]
        self.pos += n
        return out

    def u8(self) -> int:
        return self.read_bytes(1)[0]

    def u32(self) -> int:
        val = 0
        shift = 0
        for _ in range(5):
            b = self.u8()
            val |= (b & 0x7F) << shift
            if not (b & 0x80):
                return val
            shift += 7
        raise ValueError("LEB128 u32 overflow")

    def s32(self) -> int:
        val = 0
        shift = 0
        for _ in range(5):
            b = self.u8()
            val |= (b & 0x7F) << shift
            shift += 7
            if not (b & 0x80):
                if shift < 32 and (b & 0x40):
                    val |= -(1 << shift)
                return val
        raise ValueError("LEB128 s32 overflow")

    def name(self) -> str:
        n = self.u32()
        return self.read_bytes(n).decode("utf-8")


@dataclass
class WasmInspectReport:
    ok: bool
    size_bytes: int
    sha256: str
    memory_pages_min: int = 0
    memory_pages_max: Optional[int] = None
    memory_exported: bool = False
    imports: List[str] = field(default_factory=list)
    exports: Dict[str, str] = field(default_factory=dict)
    errors: List[str] = field(default_factory=list)

    def to_dict(self) -> dict:
        return {
            "ok": self.ok,
            "size_bytes": self.size_bytes,
            "sha256": self.sha256,
            "memory_pages_min": self.memory_pages_min,
            "memory_pages_max": self.memory_pages_max,
            "memory_exported": self.memory_exported,
            "imports": self.imports,
            "exports": self.exports,
            "errors": self.errors,
        }


def inspect_wasm(data: bytes) -> WasmInspectReport:
    """Parse a .wasm binary and validate the Felucca User DSP ABI exports and memory."""
    sha = hashlib.sha256(data).hexdigest()
    rep = WasmInspectReport(ok=False, size_bytes=len(data), sha256=sha)
    if len(data) < 8 or data[:4] != WASM_MAGIC:
        rep.errors.append("Missing WASM magic header (\\0asm)")
        return rep
    ver = struct.unpack("<I", data[4:8])[0]
    if ver != WASM_VERSION:
        rep.errors.append(f"Unsupported WASM version {ver} (expected {WASM_VERSION})")
        return rep

    types: List[Tuple[Tuple[int, ...], Tuple[int, ...]]] = []
    import_func_types: List[int] = []
    func_types: List[int] = []
    memories: List[Tuple[int, Optional[int]]] = []
    exports_raw: List[Tuple[str, int, int]] = []

    r = _WasmReader(data[8:])
    try:
        while r.remaining() > 0:
            sec_id = r.u8()
            sec_len = r.u32()
            sec_bytes = r.read_bytes(sec_len)
            sr = _WasmReader(sec_bytes)

            if sec_id == 1:  # Type
                cnt = sr.u32()
                for _ in range(cnt):
                    form = sr.u8()
                    if form != 0x60:
                        raise ValueError(f"Invalid func type form 0x{form:02x}")
                    np = sr.u32()
                    params = tuple(sr.u8() for _ in range(np))
                    nr = sr.u32()
                    results = tuple(sr.u8() for _ in range(nr))
                    types.append((params, results))
            elif sec_id == 2:  # Import
                cnt = sr.u32()
                for _ in range(cnt):
                    mod = sr.name()
                    nm = sr.name()
                    kind = sr.u8()
                    rep.imports.append(f"{mod}.{nm}")
                    if kind == 0:
                        import_func_types.append(sr.u32())
                    elif kind == 1:
                        sr.u8()
                        flags = sr.u8()
                        sr.u32()
                        if flags & 1:
                            sr.u32()
                    elif kind == 2:
                        flags = sr.u8()
                        sr.u32()
                        if flags & 1:
                            sr.u32()
                    elif kind == 3:
                        sr.u8()
                        sr.u8()
                    else:
                        raise ValueError(f"Unknown import kind {kind}")
            elif sec_id == 3:  # Function
                cnt = sr.u32()
                for _ in range(cnt):
                    func_types.append(sr.u32())
            elif sec_id == 5:  # Memory
                cnt = sr.u32()
                for _ in range(cnt):
                    flags = sr.u8()
                    init_p = sr.u32()
                    max_p = sr.u32() if (flags & 1) else None
                    memories.append((init_p, max_p))
            elif sec_id == 7:  # Export
                cnt = sr.u32()
                for _ in range(cnt):
                    nm = sr.name()
                    kind = sr.u8()
                    idx = sr.u32()
                    exports_raw.append((nm, kind, idx))
    except Exception as exc:
        rep.errors.append(f"Malformed WASM binary: {exc}")
        return rep

    if not memories:
        rep.errors.append("Module declares no linear memory")
    else:
        rep.memory_pages_min, rep.memory_pages_max = memories[0]

    all_func_types = import_func_types + func_types

    def fmt_sig(sig: Tuple[Tuple[int, ...], Tuple[int, ...]]) -> str:
        p = ", ".join(VAL_NAMES.get(x, f"0x{x:02x}") for x in sig[0])
        res = ", ".join(VAL_NAMES.get(x, f"0x{x:02x}") for x in sig[1])
        return f"({p}) -> ({res})"

    for nm, kind, idx in exports_raw:
        if kind == 2:
            rep.exports[nm] = "memory"
            if nm == "memory" and idx == 0:
                rep.memory_exported = True
        elif kind == 0:
            if idx < len(all_func_types) and all_func_types[idx] < len(types):
                sig = types[all_func_types[idx]]
                rep.exports[nm] = fmt_sig(sig)
            else:
                rep.exports[nm] = "func(invalid_type)"
        elif kind == 1:
            rep.exports[nm] = "table"
        elif kind == 3:
            rep.exports[nm] = "global"

    if not rep.memory_exported:
        rep.errors.append("Linear memory is not exported as 'memory'")

    export_map = {nm: (kind, idx) for nm, kind, idx in exports_raw}
    for fn_name, expected_sig in REQUIRED_EXPORTS.items():
        if fn_name not in export_map:
            rep.errors.append(f"Missing required export '{fn_name}'")
            continue
        kind, idx = export_map[fn_name]
        if kind != 0:
            rep.errors.append(f"Export '{fn_name}' is not a function")
            continue
        if idx >= len(all_func_types) or all_func_types[idx] >= len(types):
            rep.errors.append(f"Export '{fn_name}' has out-of-range type index")
            continue
        actual_sig = types[all_func_types[idx]]
        if actual_sig != expected_sig:
            rep.errors.append(
                f"Export '{fn_name}' signature {fmt_sig(actual_sig)} != expected {fmt_sig(expected_sig)}"
            )

    if rep.imports:
        rep.errors.append(f"Standalone User DSP must have zero host imports (found: {', '.join(rep.imports)})")

    rep.ok = len(rep.errors) == 0
    return rep


def build_demo_sine_wasm() -> bytes:
    """
    Emit a standalone, zero-import WebAssembly MVP binary implementing the Felucca User DSP ABI.

    Memory layout (fixed 2 pages = 128 KiB, leaving upper bytes free for host audio scratch buffers):
      offset 0   : f32 sample_rate (default 48000.0)
      offset 4   : f32 phase in [-1.0, 1.0)
      offset 16  : f32 params[0] (freq norm 0..1 -> 110..880 Hz, default 0.5)
      offset 20  : f32 params[1] (osc level 0..1, default 0.35)
      offset 24  : f32 params[2] (dry throughput 0..1, default 1.0)
      offset 28..44 : f32 params[3..7]
    """
    # Section 1: Types
    # 0: (i32) -> ()
    # 1: (i32, f32) -> ()
    # 2: (i32, i32, i32, i32, i32) -> ()
    type_sec = _section(
        1,
        _u32_leb(3)
        + bytes([0x60, 1, VAL_I32, 0])
        + bytes([0x60, 2, VAL_I32, VAL_F32, 0])
        + bytes([0x60, 5, VAL_I32, VAL_I32, VAL_I32, VAL_I32, VAL_I32, 0]),
    )

    # Section 3: Functions [0, 1, 2]
    func_sec = _section(3, _u32_leb(3) + bytes([0, 1, 2]))

    # Section 5: Memory (1 memory, flags=1, min=2 pages, max=2 pages = 128 KiB)
    mem_sec = _section(5, _u32_leb(1) + bytes([0x01]) + _u32_leb(2) + _u32_leb(2))

    # Section 7: Exports
    exports = [
        ("memory", 0x02, 0),
        ("fl_dsp_init", 0x00, 0),
        ("fl_dsp_set_param", 0x00, 1),
        ("fl_dsp_process", 0x00, 2),
    ]
    exp_payload = bytearray(_u32_leb(len(exports)))
    for nm, kind, idx in exports:
        exp_payload.extend(_str_bytes(nm))
        exp_payload.append(kind)
        exp_payload.extend(_u32_leb(idx))
    exp_sec = _section(7, bytes(exp_payload))

    # Helpers for Code section opcodes
    def i32_const(v: int) -> bytes:
        return bytes([0x41]) + _s32_leb(v)

    def f32_const(v: float) -> bytes:
        return bytes([0x43]) + _f32_le(v)

    def f32_store(offset: int = 0) -> bytes:
        return bytes([0x38, 0x02]) + _u32_leb(offset)

    def f32_load(offset: int = 0) -> bytes:
        return bytes([0x2A, 0x02]) + _u32_leb(offset)

    def local_get(idx: int) -> bytes:
        return bytes([0x20]) + _u32_leb(idx)

    def local_set(idx: int) -> bytes:
        return bytes([0x21]) + _u32_leb(idx)

    def local_tee(idx: int) -> bytes:
        return bytes([0x22]) + _u32_leb(idx)

    # Func 0: fl_dsp_init(int sr) [local 0 = sr]
    # if sr <= 0 -> sr = 48000; mem[0] = (float)sr; mem[4] = 0.0f; params[0]=0.5; params[1]=0.35; params[2]=1.0
    b0 = bytearray()
    b0.append(0x00)  # 0 locals
    # if (sr <= 0) sr = 48000
    b0.extend(local_get(0) + i32_const(0) + bytes([0x4C]))  # i32.le_s
    b0.extend(bytes([0x04, 0x40]))  # if void
    b0.extend(i32_const(48000) + local_set(0))
    b0.append(0x0B)  # end if
    # mem[0] = f32.convert_i32_s(sr)
    b0.extend(i32_const(0) + local_get(0) + bytes([0xB2]) + f32_store(0))
    # mem[4] = 0.0f (phase)
    b0.extend(i32_const(0) + f32_const(0.0) + f32_store(4))
    # mem[16] = 0.5f, mem[20] = 0.35f, mem[24] = 1.0f
    b0.extend(i32_const(0) + f32_const(0.5) + f32_store(16))
    b0.extend(i32_const(0) + f32_const(0.35) + f32_store(20))
    b0.extend(i32_const(0) + f32_const(1.0) + f32_store(24))
    b0.append(0x0B)  # end func

    # Func 1: fl_dsp_set_param(int idx, float v01) [local 0 = idx, local 1 = v01]
    # if (idx >= 0 && idx < 8) mem[16 + idx * 4] = clamp(v01, 0.0f, 1.0f)
    b1 = bytearray()
    b1.append(0x00)  # 0 locals
    # (u32)idx < 8
    b1.extend(local_get(0) + i32_const(8) + bytes([0x49]))  # i32.lt_u
    b1.extend(bytes([0x04, 0x40]))  # if void
    # clamp v01 to [0.0, 1.0]: f32.max(0.0, f32.min(1.0, v01))
    b1.extend(i32_const(16) + local_get(0) + i32_const(2) + bytes([0x74, 0x6A]))  # 16 + (idx << 2)
    b1.extend(local_get(1) + f32_const(1.0) + bytes([0x96]))  # f32.min
    b1.extend(f32_const(0.0) + bytes([0x97]))  # f32.max
    b1.extend(f32_store(0))
    b1.append(0x0B)  # end if
    b1.append(0x0B)  # end func

    # Func 2: fl_dsp_process(inL=0, inR=1, outL=2, outR=3, nframes=4)
    # Extra locals:
    #   5: i32 i
    #   6: i32 byte_off
    #   7: f32 phase
    #   8: f32 dp
    #   9: f32 osc_gain
    #  10: f32 dry_gain
    #  11: f32 u
    #  12: f32 osc
    b2 = bytearray()
    b2.extend(_u32_leb(2))  # 2 local decl groups
    b2.extend(_u32_leb(2) + bytes([VAL_I32]))  # locals 5, 6 = i32
    b2.extend(_u32_leb(6) + bytes([VAL_F32]))  # locals 7..12 = f32

    # if (nframes <= 0) return
    b2.extend(local_get(4) + i32_const(0) + bytes([0x4C]))  # i32.le_s
    b2.extend(bytes([0x04, 0x40, 0x0F, 0x0B]))  # if void -> return -> end

    # sr = mem[0]; if sr <= 0 -> sr = 48000.0
    # dp = 2.0 * (110.0 + mem[16] * 770.0) / max(1.0, sr)
    b2.extend(f32_const(2.0))
    b2.extend(f32_const(110.0) + i32_const(0) + f32_load(16) + f32_const(770.0) + bytes([0x94, 0x92]))  # 110 + p0*770
    b2.extend(bytes([0x94]))  # * 2.0
    b2.extend(i32_const(0) + f32_load(0) + f32_const(1.0) + bytes([0x97]))  # f32.max(sr, 1.0)
    b2.extend(bytes([0x95]))  # f32.div
    b2.extend(local_set(8))  # dp

    # phase = mem[4]
    b2.extend(i32_const(0) + f32_load(4) + local_set(7))
    # osc_gain = mem[20] * 0.5
    b2.extend(i32_const(0) + f32_load(20) + f32_const(0.5) + bytes([0x94]) + local_set(9))
    # dry_gain = mem[24]
    b2.extend(i32_const(0) + f32_load(24) + local_set(10))
    # i = 0
    b2.extend(i32_const(0) + local_set(5))

    # loop
    b2.extend(bytes([0x03, 0x40]))  # loop void
    # byte_off = i << 2
    b2.extend(local_get(5) + i32_const(2) + bytes([0x74]) + local_set(6))

    # u = phase * (1.0 - abs(phase)) * 4.0
    b2.extend(local_get(7))
    b2.extend(f32_const(1.0) + local_get(7) + bytes([0x8B, 0x93]))  # 1.0 - f32.abs(phase)
    b2.extend(bytes([0x94]) + f32_const(4.0) + bytes([0x94]) + local_tee(11))
    # osc = u * (0.775 + 0.225 * abs(u)) * osc_gain
    b2.extend(f32_const(0.775) + f32_const(0.225) + local_get(11) + bytes([0x8B, 0x94, 0x92, 0x94]))
    b2.extend(local_get(9) + bytes([0x94]) + local_set(12))

    # outL[i] = (inL ? inL[i] * dry_gain : 0.0) + osc
    b2.extend(local_get(2) + local_get(6) + bytes([0x6A]))  # outL + off
    b2.extend(local_get(0) + bytes([0x45]))  # i32.eqz(inL)
    b2.extend(bytes([0x04, VAL_F32]))  # if -> f32
    b2.extend(f32_const(0.0))
    b2.append(0x05)  # else
    b2.extend(local_get(0) + local_get(6) + bytes([0x6A]) + f32_load(0) + local_get(10) + bytes([0x94]))
    b2.append(0x0B)  # end if
    b2.extend(local_get(12) + bytes([0x92]) + f32_store(0))

    # outR[i] = (inR ? inR[i] * dry_gain : 0.0) + osc
    b2.extend(local_get(3) + local_get(6) + bytes([0x6A]))  # outR + off
    b2.extend(local_get(1) + bytes([0x45]))  # i32.eqz(inR)
    b2.extend(bytes([0x04, VAL_F32]))  # if -> f32
    b2.extend(f32_const(0.0))
    b2.append(0x05)  # else
    b2.extend(local_get(1) + local_get(6) + bytes([0x6A]) + f32_load(0) + local_get(10) + bytes([0x94]))
    b2.append(0x0B)  # end if
    b2.extend(local_get(12) + bytes([0x92]) + f32_store(0))

    # phase += dp; if (phase >= 1.0) phase -= 2.0
    b2.extend(local_get(7) + local_get(8) + bytes([0x92]) + local_tee(7))
    b2.extend(f32_const(1.0) + bytes([0x60]))  # f32.ge
    b2.extend(bytes([0x04, 0x40]))
    b2.extend(local_get(7) + f32_const(2.0) + bytes([0x93]) + local_set(7))
    b2.append(0x0B)  # end if

    # i = i + 1; br_if 0 (i < nframes)
    b2.extend(local_get(5) + i32_const(1) + bytes([0x6A]) + local_tee(5))
    b2.extend(local_get(4) + bytes([0x48]))  # i32.lt_s
    b2.extend(bytes([0x0D, 0x00]))  # br_if 0
    b2.append(0x0B)  # end loop

    # mem[4] = phase
    b2.extend(i32_const(0) + local_get(7) + f32_store(4))
    b2.append(0x0B)  # end func

    bodies = [bytes(b0), bytes(b1), bytes(b2)]
    code_payload = bytearray(_u32_leb(len(bodies)))
    for body in bodies:
        code_payload.extend(_u32_leb(len(body)))
        code_payload.extend(body)
    code_sec = _section(10, bytes(code_payload))

    return WASM_MAGIC + struct.pack("<I", WASM_VERSION) + type_sec + func_sec + mem_sec + exp_sec + code_sec


C_SCAFFOLD_TEMPLATE = """\
/* Felucca Unleashed User DSP ABI C Template (compile via dsp2felucca.py) */
#include <stdint.h>

static float s_sr = 48000.0f;
static float s_params[8] = {0.5f, 0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};

__attribute__((visibility("default")))
void fl_dsp_init(int sr) {
    s_sr = (sr > 0) ? (float)sr : 48000.0f;
}

__attribute__((visibility("default")))
void fl_dsp_set_param(int idx, float v01) {
    if (idx >= 0 && idx < 8) {
        if (v01 < 0.0f) v01 = 0.0f;
        if (v01 > 1.0f) v01 = 1.0f;
        s_params[idx] = v01;
    }
}

__attribute__((visibility("default")))
void fl_dsp_process(float *inL, float *inR, float *outL, float *outR, int nframes) {
    const float drive = 1.0f + s_params[0] * 4.0f;
    const float mix = s_params[1];
    for (int i = 0; i < nframes; i++) {
        const float l = inL ? inL[i] : 0.0f;
        const float r = inR ? inR[i] : 0.0f;
        const float wl = (l * drive) / (1.0f + (l * drive < 0 ? -l * drive : l * drive));
        const float wr = (r * drive) / (1.0f + (r * drive < 0 ? -r * drive : r * drive));
        outL[i] = l * (1.0f - mix) + wl * mix;
        outR[i] = r * (1.0f - mix) + wr * mix;
    }
}
"""


def _find_clang() -> Optional[str]:
    for cand in ("clang", "clang-19", "clang-18", "clang-17", "clang-16"):
        p = shutil.which(cand)
        if p:
            return p
    return None


def _compile_c_to_wasm(c_files: Sequence[Path], include_dirs: Sequence[Path], out_wasm: Path) -> None:
    clang = _find_clang()
    if not clang:
        raise RuntimeError(
            "clang with wasm32 target not found in PATH. Install LLVM/Clang (with wasm32-unknown-unknown & lld) "
            "or use --demo-sine for built-in standalone WASM generation."
        )
    cmd = [
        clang,
        "--target=wasm32",
        "-O3",
        "-nostdlib",
        "-Wl,--no-entry",
        "-Wl,--export=fl_dsp_init",
        "-Wl,--export=fl_dsp_set_param",
        "-Wl,--export=fl_dsp_process",
        "-Wl,--export-memory",
        "-Wl,--allow-undefined",
    ]
    for inc in include_dirs:
        cmd.extend(["-I", str(inc)])
    cmd.extend(str(p) for p in c_files)
    cmd.extend(["-o", str(out_wasm)])
    proc = subprocess.run(cmd, capture_output=True, text=True)
    if proc.returncode != 0:
        raise RuntimeError(f"clang wasm32 failed:\n{proc.stderr or proc.stdout}")


def _compile_faust(dsp_path: Path, out_wasm: Path) -> None:
    faust = shutil.which("faust")
    if not faust:
        raise RuntimeError("faust compiler not found in PATH. Install Faust or compile a .c DSP / use --demo-sine.")
    with tempfile.TemporaryDirectory(prefix="fl_faust_") as td:
        td_path = Path(td)
        gen_c = td_path / "faust_dsp.c"
        proc = subprocess.run([faust, "-lang", "c", "-cn", "mydsp", str(dsp_path), "-o", str(gen_c)], capture_output=True, text=True)
        if proc.returncode != 0:
            raise RuntimeError(f"faust failed:\n{proc.stderr or proc.stdout}")
        wrapper = td_path / "fl_faust_wrapper.c"
        wrapper.write_text(
            '#include "faust_dsp.c"\n'
            "static mydsp g_dsp;\n"
            "static float *g_in_ptrs[2];\n"
            "static float *g_out_ptrs[2];\n"
            "static float g_params[8];\n"
            "void fl_dsp_init(int sr) {\n"
            "    initmydsp(&g_dsp, sr > 0 ? sr : 48000);\n"
            "}\n"
            "void fl_dsp_set_param(int idx, float v01) {\n"
            "    if (idx >= 0 && idx < 8) g_params[idx] = v01;\n"
            "}\n"
            "void fl_dsp_process(float *inL, float *inR, float *outL, float *outR, int nframes) {\n"
            "    g_in_ptrs[0] = inL; g_in_ptrs[1] = inR;\n"
            "    g_out_ptrs[0] = outL; g_out_ptrs[1] = outR;\n"
            "    computemydsp(&g_dsp, nframes, g_in_ptrs, g_out_ptrs);\n"
            "}\n",
            encoding="utf-8",
        )
        _compile_c_to_wasm([wrapper], [td_path], out_wasm)


def _compile_hvcc(pd_path: Path, out_wasm: Path) -> None:
    hvcc = shutil.which("hvcc")
    if not hvcc:
        raise RuntimeError("hvcc (Heavy Compiler Collection for Pure Data / Plugdata) not found in PATH.")
    with tempfile.TemporaryDirectory(prefix="fl_hvcc_") as td:
        td_path = Path(td)
        gen_dir = td_path / "hv_out"
        proc = subprocess.run([hvcc, str(pd_path), "-o", str(gen_dir), "-n", "felucca"], capture_output=True, text=True)
        if proc.returncode != 0:
            raise RuntimeError(f"hvcc failed:\n{proc.stderr or proc.stdout}")
        c_dir = gen_dir / "c"
        c_files = sorted(c_dir.glob("*.c"))
        if not c_files:
            raise RuntimeError("hvcc produced no C source files")
        wrapper = td_path / "fl_hvcc_wrapper.c"
        wrapper.write_text(
            '#include "Heavy_felucca.h"\n'
            "static HeavyContextInterface *g_ctx = 0;\n"
            "void fl_dsp_init(int sr) {\n"
            "    if (!g_ctx) g_ctx = hv_felucca_new((double)(sr > 0 ? sr : 48000));\n"
            "}\n"
            "void fl_dsp_set_param(int idx, float v01) {\n"
            "    (void)idx; (void)v01;\n"
            "}\n"
            "void fl_dsp_process(float *inL, float *inR, float *outL, float *outR, int nframes) {\n"
            "    if (!g_ctx) return;\n"
            "    float *ins[2] = {inL, inR};\n"
            "    float *outs[2] = {outL, outR};\n"
            "    hv_process(g_ctx, ins, outs, nframes);\n"
            "}\n",
            encoding="utf-8",
        )
        _compile_c_to_wasm([wrapper, *c_files], [c_dir], out_wasm)


def run_self_test(out_path: Optional[Path]) -> int:
    wasm_bytes = build_demo_sine_wasm()
    rep = inspect_wasm(wasm_bytes)
    if out_path is not None:
        out_path.parent.mkdir(parents=True, exist_ok=True)
        out_path.write_bytes(wasm_bytes)
    payload = rep.to_dict()
    if out_path is not None:
        payload["output"] = str(out_path)
    print(json.dumps(payload, indent=2))
    return 0 if rep.ok else 1


def main(argv: Optional[Sequence[str]] = None) -> int:
    parser = argparse.ArgumentParser(
        description="Compile or validate Faust (.dsp), Plugdata/Pd (.pd), or C (.c/.wasm) User DSP modules for Felucca Unleashed."
    )
    parser.add_argument("input", nargs="?", type=Path, help="Input .dsp, .pd, .c, or .wasm file")
    parser.add_argument("-o", "--output", type=Path, help="Output .wasm file path")
    parser.add_argument("--demo-sine", action="store_true", help="Generate a standalone demo sine/insert .wasm without external tools")
    parser.add_argument("--verify", action="store_true", help="Validate Felucca User DSP ABI exports and WASM binary structure")
    parser.add_argument("--scaffold-c", action="store_true", help="Print a starter C template for Felucca User DSP ABI")
    args = parser.parse_args(argv)

    if args.scaffold_c:
        print(C_SCAFFOLD_TEMPLATE)
        return 0

    if args.demo_sine or (args.verify and args.input is None):
        return run_self_test(args.output)

    if args.input is None:
        parser.print_help()
        return 2

    in_path: Path = args.input
    if not in_path.is_file():
        print(f"Error: input file not found: {in_path}", file=sys.stderr)
        return 1

    ext = in_path.suffix.lower()
    if ext == ".wasm":
        rep = inspect_wasm(in_path.read_bytes())
        print(json.dumps(rep.to_dict(), indent=2))
        return 0 if rep.ok else 1

    out_path = args.output or in_path.with_suffix(".wasm")
    out_path.parent.mkdir(parents=True, exist_ok=True)
    try:
        if ext == ".dsp":
            _compile_faust(in_path, out_path)
        elif ext == ".pd":
            _compile_hvcc(in_path, out_path)
        elif ext == ".c":
            _compile_c_to_wasm([in_path], [in_path.parent], out_path)
        else:
            raise RuntimeError(f"Unsupported input extension '{ext}' (expected .dsp, .pd, .c, or .wasm)")
    except Exception as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 1

    if args.verify:
        rep = inspect_wasm(out_path.read_bytes())
        payload = rep.to_dict()
        payload["output"] = str(out_path)
        print(json.dumps(payload, indent=2))
        return 0 if rep.ok else 1

    print(f"Built {out_path} ({out_path.stat().st_size} bytes)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
