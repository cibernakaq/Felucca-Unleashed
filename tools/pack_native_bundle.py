#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Package the FrankenLucca Unleashed Native DAW & ARM64 SBC SDK Bundle ZIP.

Produces:
  build/FrankenLucca-Unleashed-v<version>-native-daw-bundle.zip

Contains:
  - DAW Plugins (VST3, CLAP, LV2) built in build/daw/
  - Platform / POSIX multi-core & ARM64 SBC porting files (platform/, cmake/, CMakePresets.json, docs/SBC-ARM64-PORT-2027.md)
  - C/C++ DAW host header (daw/include/fl_daw_core.h)
  - License & README manifest
"""

from __future__ import annotations

import argparse
import json
import pathlib
import sys
import zipfile


def add_path(zf: zipfile.ZipFile, src: pathlib.Path, arc_prefix: str) -> int:
    count = 0
    if src.is_file():
        zf.write(src, arc_prefix)
        return 1
    if src.is_dir():
        for item in sorted(src.rglob("*")):
            if item.is_file():
                rel = item.relative_to(src).as_posix()
                zf.write(item, f"{arc_prefix}/{rel}")
                count += 1
    return count


def main() -> int:
    root = pathlib.Path(__file__).resolve().parent.parent
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--daw-dir", type=pathlib.Path, default=root / "build" / "daw")
    ap.add_argument("--out", type=pathlib.Path, default=None)
    args = ap.parse_args()

    lock = json.loads((root / "versions.lock.json").read_text(encoding="utf-8"))
    ver = lock["felucca_unleashed"]["current"]
    daw_dir = args.daw_dir.resolve()
    out_zip = (args.out or (root / "build" / f"FrankenLucca-Unleashed-v{ver}-native-daw-bundle.zip")).resolve()

    clap = daw_dir / "FrankenLucca.clap"
    lv2 = daw_dir / "frankenlucca.lv2"
    vst3 = daw_dir / "FrankenLucca.vst3"
    missing = [p for p in (clap, lv2, vst3) if not p.exists()]
    if missing:
        sys.stderr.write("Missing DAW build artifacts:\n")
        for m in missing:
            sys.stderr.write(f"  - {m}\n")
        return 1

    out_zip.parent.mkdir(parents=True, exist_ok=True)
    files_added = 0
    with zipfile.ZipFile(out_zip, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
        files_added += add_path(zf, clap, "plugins/CLAP/FrankenLucca.clap")
        files_added += add_path(zf, lv2, "plugins/LV2/frankenlucca.lv2")
        files_added += add_path(zf, vst3, "plugins/VST3/FrankenLucca.vst3")

        sdk_items = [
            (root / "daw" / "include" / "fl_daw_core.h", "sdk/include/fl_daw_core.h"),
            (root / "platform" / "fl_mc_posix.h", "sdk/platform/fl_mc_posix.h"),
            (root / "platform" / "fl_mc_posix.c", "sdk/platform/fl_mc_posix.c"),
            (root / "platform" / "sbc_host_stub.c", "sdk/platform/sbc_host_stub.c"),
            (root / "platform" / "CMakeLists.txt", "sdk/platform/CMakeLists.txt"),
            (root / "CMakePresets.json", "sbc/CMakePresets.json"),
            (root / "cmake" / "toolchains" / "aarch64-linux-gnu.cmake", "sbc/cmake/toolchains/aarch64-linux-gnu.cmake"),
            (root / "docs" / "SBC-ARM64-PORT-2027.md", "sbc/docs/SBC-ARM64-PORT-2027.md"),
            (root / "LICENSE", "LICENSE"),
            (root / "CREDITS.md", "CREDITS.md"),
            (root / "LICENSING.md", "LICENSING.md"),
        ]
        for src, arc in sdk_items:
            if src.is_file():
                zf.write(src, arc)
                files_added += 1

        manifest_txt = (
            f"FrankenLucca Unleashed v{ver} - Native DAW & ARM64 SBC Bundle\n"
            "================================================================\n\n"
            "Included Components:\n"
            "  - plugins/VST3/FrankenLucca.vst3\n"
            "  - plugins/CLAP/FrankenLucca.clap\n"
            "  - plugins/LV2/frankenlucca.lv2\n"
            "  - sdk/ (fl_daw_core.h, POSIX MC worker pool fl_mc_posix, sbc_host_stub.c)\n"
            "  - sbc/ (CMakePresets.json, aarch64-linux-gnu toolchain, SBC-ARM64-PORT-2027.md)\n\n"
            "Note: Android users receive the native ARM64 engine directly inside\n"
            "FrankenLucca Studio APK (v2.0.0+), plus optional Surge & SoundFont Data Packs.\n"
        )
        zf.writestr("MANIFEST.txt", manifest_txt)
        files_added += 1

    print(f"Wrote {out_zip} ({out_zip.stat().st_size:,} bytes, {files_added} files)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
