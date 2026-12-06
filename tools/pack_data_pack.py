#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build and validate the reproducible external Surge Data Pack archive
(build/felucca_unleashed-surge_data_pack.zip) from data_pack/.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_OUT = ROOT / "build" / "felucca_unleashed-surge_data_pack.zip"
FIXED_TIME = (2026, 1, 1, 0, 0, 0)


def validate_pack(pack_dir: Path) -> list[Path]:
    readme = pack_dir / "README.md"
    manifest = pack_dir / "surge_manifest.json"
    presets = sorted((pack_dir / "presets").glob("*.u1p"))
    wavetables = sorted((pack_dir / "wavetables").glob("*.wt"))
    tunings = sorted((pack_dir / "tunings").glob("*.scl"))
    texts = sorted((pack_dir / "text").glob("*.txt"))

    if not readme.is_file():
        raise FileNotFoundError(f"Missing {readme}")
    if not manifest.is_file():
        raise FileNotFoundError(f"Missing {manifest}")
    if len(presets) < 15:
        raise ValueError(f"Expected >=15 preset banks in {pack_dir / 'presets'}, got {len(presets)}")
    if len(wavetables) < 177:
        raise ValueError(f"Expected >=177 .wt files in {pack_dir / 'wavetables'}, got {len(wavetables)}")
    if len(tunings) < 4:
        raise ValueError(f"Expected >=4 .scl files in {pack_dir / 'tunings'}, got {len(tunings)}")
    if len(texts) < 14:
        raise ValueError(f"Expected >=14 .txt files in {pack_dir / 'text'}, got {len(texts)}")
    for txt_path in texts:
        phrase = txt_path.read_text(encoding="ascii").strip()
        if not phrase or len(phrase) > 60:
            raise ValueError(f"Invalid VOX SING text length ({len(phrase)}) in {txt_path}")

    json.loads(manifest.read_text(encoding="utf-8"))
    files = sorted(p for p in pack_dir.rglob("*") if p.is_file())
    return files


def build_zip(pack_dir: Path, out_zip: Path) -> tuple[int, str, int]:
    files = validate_pack(pack_dir)
    out_zip.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(out_zip, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
        for path in files:
            rel = path.relative_to(pack_dir).as_posix()
            info = zipfile.ZipInfo(rel, date_time=FIXED_TIME)
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            zf.writestr(info, path.read_bytes())

    data = out_zip.read_bytes()
    sha = hashlib.sha256(data).hexdigest()
    return len(data), sha, len(files)


def main() -> int:
    ap = argparse.ArgumentParser(description="Package Felucca Unleashed Surge Data Pack zip cleanly.")
    ap.add_argument("--src", type=Path, default=ROOT / "data_pack", help="Source data_pack directory")
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT, help="Destination .zip path")
    args = ap.parse_args()

    size, sha, count = build_zip(args.src.resolve(), args.out.resolve())
    print(f"[OK] Packaged {args.out} ({count} files, {size:,} bytes, sha256:{sha})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
