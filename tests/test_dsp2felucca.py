#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS_DIR = Path(__file__).resolve().parents[1] / "tools"
sys.path.insert(0, str(TOOLS_DIR))
import dsp2felucca  # noqa: E402


class Dsp2FeluccaTest(unittest.TestCase):
    def test_demo_sine_wasm_valid_abi(self) -> None:
        data = dsp2felucca.build_demo_sine_wasm()
        self.assertGreater(len(data), 100)
        self.assertEqual(data[:4], b"\x00asm")
        rep = dsp2felucca.inspect_wasm(data)
        self.assertTrue(rep.ok, msg=f"Unexpected errors: {rep.errors}")
        self.assertTrue(rep.memory_exported)
        self.assertEqual(rep.imports, [])
        self.assertEqual(rep.exports["fl_dsp_init"], "(i32) -> ()")
        self.assertEqual(rep.exports["fl_dsp_set_param"], "(i32, f32) -> ()")
        self.assertEqual(rep.exports["fl_dsp_process"], "(i32, i32, i32, i32, i32) -> ()")

    def test_rejects_corrupt_and_missing_exports(self) -> None:
        bad_magic = dsp2felucca.inspect_wasm(b"notwasm!")
        self.assertFalse(bad_magic.ok)
        self.assertTrue(bad_magic.errors)

        # Minimal empty WASM module with no exports/memory
        empty_mod = b"\x00asm\x01\x00\x00\x00"
        rep_empty = dsp2felucca.inspect_wasm(empty_mod)
        self.assertFalse(rep_empty.ok)
        self.assertIn("Module declares no linear memory", rep_empty.errors)

    def test_cli_demo_sine_verify(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            out_wasm = Path(td) / "demo.wasm"
            proc = subprocess.run(
                [sys.executable, str(TOOLS_DIR / "dsp2felucca.py"), "--demo-sine", "--verify", "-o", str(out_wasm)],
                capture_output=True,
                text=True,
                check=False,
            )
            self.assertEqual(proc.returncode, 0, msg=proc.stderr)
            self.assertTrue(out_wasm.is_file())
            parsed = json.loads(proc.stdout)
            self.assertTrue(parsed["ok"])
            self.assertEqual(parsed["output"], str(out_wasm))


if __name__ == "__main__":
    unittest.main()
