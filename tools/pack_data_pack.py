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


def validate_pack(pack_dir: Path, expansion: bool = False) -> list[Path]:
    readme = pack_dir / "README.md"
    manifest = pack_dir / "surge_manifest.json"
    u2p = sorted((pack_dir / "presets").glob("*.u2p"))
    u1p = sorted((pack_dir / "presets").glob("*.u1p"))
    presets = u2p + u1p
    wavetables = sorted((pack_dir / "wavetables").glob("*.wt"))
    tunings_dir = pack_dir / "tunings"
    tunings = sorted(list(tunings_dir.rglob("*.scl")) + list(tunings_dir.rglob("*.kbm"))) if tunings_dir.is_dir() else []
    texts_dir = pack_dir / "text"
    texts = sorted(texts_dir.glob("*.txt")) if texts_dir.is_dir() else []

    if not expansion and not readme.is_file():
        raise FileNotFoundError(f"Missing {readme}")
    if not manifest.is_file():
        raise FileNotFoundError(f"Missing {manifest}")
    if len(presets) < 15:
        raise ValueError(f"Expected >=15 preset banks in {pack_dir / 'presets'}, got {len(presets)}")
    for p_path in u2p:
        hdr = p_path.read_bytes()[:4]
        if hdr not in (b"ULB2", b"ULP2"):
            raise ValueError(f"Invalid ULP2/ULB2 magic {hdr!r} in {p_path}")
    for p_path in u1p:
        hdr = p_path.read_bytes()[:4]
        if hdr not in (b"ULB1", b"ULP1"):
            raise ValueError(f"Invalid ULP1/ULB1 magic {hdr!r} in {p_path}")
    if len(wavetables) < 177:
        raise ValueError(f"Expected >=177 .wt files in {pack_dir / 'wavetables'}, got {len(wavetables)}")
    for wt_path in wavetables:
        if wt_path.read_bytes()[:4] != b"vawt":
            raise ValueError(f"Invalid 'vawt' magic in {wt_path}")
    if len(tunings) < 4:
        raise ValueError(f"Expected >=4 .scl/.kbm files in {tunings_dir}, got {len(tunings)}")
    if not expansion and len(texts) < 14:
        raise ValueError(f"Expected >=14 .txt files in {texts_dir}, got {len(texts)}")
    for txt_path in texts:
        phrase = txt_path.read_text(encoding="ascii").strip()
        if not phrase or len(phrase) > 60:
            raise ValueError(f"Invalid VOX SING text length ({len(phrase)}) in {txt_path}")

    json.loads(manifest.read_text(encoding="utf-8"))
    for cat_name in ("surge_catalog.json", "surge_full_catalog.json", "factory_catalog.json"):
        cat_path = pack_dir / cat_name
        if cat_path.is_file():
            json.loads(cat_path.read_text(encoding="utf-8"))

    files = sorted(p for p in pack_dir.rglob("*") if p.is_file())
    return files


def build_zip(pack_dir: Path, out_zip: Path, expansion: bool = False) -> tuple[int, str, int]:
    files = validate_pack(pack_dir, expansion=expansion)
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
    ap.add_argument("--expansion", action="store_true", help="Package Full Surge XT Expansion Pack")
    args = ap.parse_args()

    size, sha, count = build_zip(args.src.resolve(), args.out.resolve(), expansion=args.expansion)
    print(f"[OK] Packaged {args.out} ({count} files, {size:,} bytes, sha256:{sha})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
