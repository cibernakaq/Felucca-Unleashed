#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Felucca Unleashed Contributors
"""Synchronize the GitHub Repository 'About' description from live firmware sources.

Reads verified capabilities directly from:
  - versions.lock.json
  - firmware/src/core.h
  - firmware/src/fx.c
  - firmware/src/seq.c
  - firmware/src/unleashed/lote18/ul_vapro_wdf.h
  - firmware/src/unleashed/lote13/ul_view.h (optional native 480x360 geometry check)

Generates a concise <=350-character GitHub Repository About description and
updates it via `gh repo edit <owner/repo> -d <desc>`.

Usage:
  python tools/sync_github_about.py --dry-run
  python tools/sync_github_about.py --repo cibernakaq/Felucca-Unleashed
  python tools/sync_github_about.py --host /path/to/repo --dry-run
"""

from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path

GITHUB_ABOUT_MAX_LEN = 350


class CapabilityParseError(RuntimeError):
    """Raised when required capability metadata cannot be parsed."""


@dataclass(frozen=True)
class RepoCapabilities:
    version: str
    android_target: str
    voices: int
    parts: int
    steps: int
    selectable_engines: int
    total_engines: int
    vapro_filters: int
    inserts: int
    arp_modes: int
    width: int
    height: int
    sbc_target: str


def _strip_c_comments(text: str) -> str:
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.DOTALL)
    text = re.sub(r"//[^\n]*", "", text)
    return text


def _extract_unleashed_block(text: str, marker_pattern: str) -> str:
    """Return the #if FELUCCA_UNLEASHED block matching marker_pattern."""
    for match in re.finditer(r"#if\s+FELUCCA_UNLEASHED\b(.*?)(?:#else\b|#endif\b)", text, flags=re.DOTALL):
        block = match.group(1)
        if re.search(marker_pattern, block):
            return block
    raise CapabilityParseError(f"Could not find #if FELUCCA_UNLEASHED block matching {marker_pattern!r}")


def _parse_int_define(text: str, name: str) -> int:
    match = re.search(rf"^\s*#define\s+{re.escape(name)}\s+(\d+)u?\b", text, flags=re.MULTILINE)
    if not match:
        raise CapabilityParseError(f"Missing #define {name} integer macro")
    return int(match.group(1))


def _parse_versions(lock_path: Path) -> tuple[str, str]:
    if not lock_path.is_file():
        raise CapabilityParseError(f"Missing file: {lock_path}")
    data = json.loads(lock_path.read_text(encoding="utf-8"))
    fu = data.get("felucca_unleashed", {})
    rfm = data.get("remote_fm1_android", {})
    version = str(fu.get("current", "")).strip()
    android_target = str(rfm.get("current_name", "")).strip()
    if not version:
        raise CapabilityParseError(f"{lock_path}: missing felucca_unleashed.current")
    if not android_target:
        raise CapabilityParseError(f"{lock_path}: missing remote_fm1_android.current_name")
    return version, android_target


def _parse_core_h(core_path: Path) -> tuple[int, int, int, int, int]:
    if not core_path.is_file():
        raise CapabilityParseError(f"Missing file: {core_path}")
    raw = core_path.read_text(encoding="utf-8")
    clean = _strip_c_comments(raw)

    ul_sizes = _extract_unleashed_block(clean, r"#define\s+NVOICE\b")
    voices = _parse_int_define(ul_sizes, "NVOICE")
    steps = _parse_int_define(ul_sizes, "NSTEP")
    parts = _parse_int_define(clean, "NPART")

    has_slice = _parse_int_define(clean, "FELUCCA_SLICE")
    has_fm4 = _parse_int_define(clean, "FELUCCA_FM4")
    has_adpcm = _parse_int_define(clean, "FELUCCA_ADPCM")

    m_ul_eng = re.search(
        r"^\s*#define\s+UNLEASHED_NENG\s*\(\s*FELUCCA_UNLEASHED\s*\?\s*(\d+)\s*:\s*\d+\s*\)",
        clean,
        flags=re.MULTILINE,
    )
    if not m_ul_eng:
        raise CapabilityParseError(f"{core_path}: could not parse UNLEASHED_NENG")
    unleashed_neng = int(m_ul_eng.group(1))

    if not re.search(
        r"^\s*#define\s+NENGINES\s*\(\s*13\s*\+\s*FELUCCA_SLICE\s*\+\s*FELUCCA_ADPCM\s*\+\s*UNLEASHED_NENG\s*\)",
        clean,
        flags=re.MULTILINE,
    ):
        raise CapabilityParseError(f"{core_path}: unexpected NENGINES formula")
    if not re.search(
        r"^\s*#define\s+NENG_SHOWN\s*\(\s*NENGINES\s*-\s*!FELUCCA_FM4\s*\)",
        clean,
        flags=re.MULTILINE,
    ):
        raise CapabilityParseError(f"{core_path}: unexpected NENG_SHOWN formula")

    total_engines = 13 + (1 if has_slice else 0) + (1 if has_adpcm else 0) + unleashed_neng
    selectable_engines = total_engines - (0 if has_fm4 else 1)
    return voices, parts, steps, selectable_engines, total_engines


def _parse_fx_inserts(fx_path: Path) -> int:
    if not fx_path.is_file():
        raise CapabilityParseError(f"Missing file: {fx_path}")
    clean = _strip_c_comments(fx_path.read_text(encoding="utf-8"))
    ul_block = _extract_unleashed_block(clean, r"\bIT_ORBIT360\b|\bIT_N\b")
    m_enum = re.search(r"\benum\s*\{([^}]*)\}", ul_block, flags=re.DOTALL)
    if not m_enum:
        raise CapabilityParseError(f"{fx_path}: could not find Unleashed insert enum")
    tokens = re.findall(r"\bIT_[A-Z0-9_]+\b", m_enum.group(1))
    inserts = [t for t in tokens if t not in ("IT_OFF", "IT_N")]
    if not inserts:
        raise CapabilityParseError(f"{fx_path}: no IT_* insert entries parsed")
    return len(inserts)


def _parse_seq_arp_modes(seq_path: Path) -> int:
    if not seq_path.is_file():
        raise CapabilityParseError(f"Missing file: {seq_path}")
    clean = _strip_c_comments(seq_path.read_text(encoding="utf-8"))
    m_enum = re.search(r"\benum\s*\{\s*AM_OFF\b([^}]*)\}", clean, flags=re.DOTALL)
    if not m_enum:
        raise CapabilityParseError(f"{seq_path}: could not find AM_OFF arpeggiator enum")
    body = re.sub(r"^\s*#.*$", "", "AM_OFF" + m_enum.group(1), flags=re.MULTILINE)
    tokens = re.findall(r"\bAM_[A-Z0-9_]+\b", body)
    if len(tokens) < 2:
        raise CapabilityParseError(f"{seq_path}: failed to parse AM_* modes")
    # Matches N_AMODE[] count (OFF + 25 active modes = 26).
    return len(tokens)


def _parse_vapro_filters(vapro_path: Path) -> int:
    if not vapro_path.is_file():
        raise CapabilityParseError(f"Missing file: {vapro_path}")
    clean = _strip_c_comments(vapro_path.read_text(encoding="utf-8"))
    m_enum = re.search(r"\benum\s*\{\s*VP_FLT_LAD\b([^}]*)\}", clean, flags=re.DOTALL)
    if not m_enum:
        raise CapabilityParseError(f"{vapro_path}: could not find VP_FLT_* enum")
    tokens = re.findall(r"\bVP_FLT_[A-Z0-9_]+\b", "VP_FLT_LAD" + m_enum.group(1))
    filters = [t for t in tokens if t != "VP_FLT_N"]
    if not filters:
        raise CapabilityParseError(f"{vapro_path}: no VP_FLT_* filter models parsed")
    return len(filters)


def _parse_widescreen_and_sbc(repo_root: Path) -> tuple[int, int, str]:
    view_h = repo_root / "firmware" / "src" / "unleashed" / "lote13" / "ul_view.h"
    width, height = 480, 360
    if view_h.is_file():
        clean = _strip_c_comments(view_h.read_text(encoding="utf-8"))
        width = _parse_int_define(clean, "UL_NATIVE_W")
        height = _parse_int_define(clean, "UL_NATIVE_H")

    sbc_target = "Raspberry Pi 5 / DIY MIDI SBC"
    manual = repo_root / "docs" / "MANUAL.md"
    if manual.is_file():
        manual_text = manual.read_text(encoding="utf-8", errors="ignore")
        if "Raspberry Pi 5" in manual_text and "DIY MIDI" in manual_text:
            sbc_target = "Raspberry Pi 5 / DIY MIDI SBC"
    return width, height, sbc_target


def gather_capabilities(repo_root: Path) -> RepoCapabilities:
    version, android_target = _parse_versions(repo_root / "versions.lock.json")
    voices, parts, steps, selectable_engines, total_engines = _parse_core_h(
        repo_root / "firmware" / "src" / "core.h"
    )
    inserts = _parse_fx_inserts(repo_root / "firmware" / "src" / "fx.c")
    arp_modes = _parse_seq_arp_modes(repo_root / "firmware" / "src" / "seq.c")
    vapro_filters = _parse_vapro_filters(
        repo_root / "firmware" / "src" / "unleashed" / "lote18" / "ul_vapro_wdf.h"
    )
    width, height, sbc_target = _parse_widescreen_and_sbc(repo_root)

    return RepoCapabilities(
        version=version,
        android_target=android_target,
        voices=voices,
        parts=parts,
        steps=steps,
        selectable_engines=selectable_engines,
        total_engines=total_engines,
        vapro_filters=vapro_filters,
        inserts=inserts,
        arp_modes=arp_modes,
        width=width,
        height=height,
        sbc_target=sbc_target,
    )


def build_about_description(cap: RepoCapabilities) -> str:
    desc = (
        f"FrankenLucca Unleashed v{cap.version}: Open-source {cap.voices}-voice, "
        f"{cap.parts}-part fantasy synth CFW (WASM/RFM1) for FrankenLucca Studio (Android) & "
        f"{cap.sbc_target}. {cap.selectable_engines} selectable engines, "
        f"{cap.vapro_filters} VA PRO WDF/ZDF filters, {cap.inserts} insert FX, "
        f"{cap.arp_modes} ARP modes, {cap.steps}-step sequencer & native "
        f"{cap.width}x{cap.height} widescreen touch UI."
    )
    if len(desc) > GITHUB_ABOUT_MAX_LEN:
        raise CapabilityParseError(
            f"Generated About description is {len(desc)} chars (max {GITHUB_ABOUT_MAX_LEN}): {desc}"
        )
    return desc


def parse_owner_repo(remote_url: str) -> str:
    url = remote_url.strip()
    patterns = (
        r"^https?://[^/]+/([^/]+/[^/]+?)(?:\.git)?/?$",
        r"^ssh://[^@]+@[^/]+/([^/]+/[^/]+?)(?:\.git)?/?$",
        r"^[^@]+@[^:]+:([^/]+/[^/]+?)(?:\.git)?/?$",
    )
    for pat in patterns:
        match = re.match(pat, url)
        if match:
            return match.group(1)
    raise CapabilityParseError(f"Unsupported git origin URL format: {remote_url!r}")


def detect_owner_repo(repo_dir: Path) -> str:
    proc = subprocess.run(
        ["git", "-C", str(repo_dir), "remote", "get-url", "origin"],
        capture_output=True,
        text=True,
        check=False,
    )
    if proc.returncode != 0:
        err = proc.stderr.strip() or proc.stdout.strip() or "unknown git error"
        raise CapabilityParseError(f"Failed to read git remote origin in {repo_dir}: {err}")
    return parse_owner_repo(proc.stdout)


def update_github_about(
    owner_repo: str,
    description: str,
    *,
    gh_host: str | None = None,
    dry_run: bool = False,
) -> None:
    cmd = ["gh", "repo", "edit", owner_repo, "-d", description]
    if dry_run:
        prefix = f"GH_HOST={gh_host} " if gh_host else ""
        print(f"[dry-run] {prefix}{' '.join(cmd[:-1])} {description!r}")
        return

    if shutil.which("gh") is None:
        raise CapabilityParseError("GitHub CLI ('gh') is not installed or not on PATH")

    env = os.environ.copy()
    if gh_host:
        env["GH_HOST"] = gh_host

    proc = subprocess.run(cmd, env=env, capture_output=True, text=True, check=False)
    if proc.returncode != 0:
        err = proc.stderr.strip() or proc.stdout.strip() or f"exit code {proc.returncode}"
        raise CapabilityParseError(f"gh repo edit failed for {owner_repo}: {err}")


def main(argv: list[str] | None = None) -> int:
    default_root = Path(__file__).resolve().parents[1]
    ap = argparse.ArgumentParser(
        description="Sync GitHub Repository About description from verified FrankenLucca Unleashed capabilities."
    )
    ap.add_argument(
        "--root",
        type=Path,
        default=default_root,
        help="Path to FrankenLucca Unleashed repository root (default: auto-detected)",
    )
    ap.add_argument(
        "--host",
        default=None,
        help="Host repo path (local directory) or GitHub hostname (GH_HOST)",
    )
    ap.add_argument(
        "--repo",
        default=None,
        help="Target GitHub repository in owner/repo format (default: detected via git origin)",
    )
    ap.add_argument(
        "--dry-run",
        action="store_true",
        help="Print parsed capabilities, generated description, and gh command without editing GitHub",
    )
    args = ap.parse_args(argv)

    repo_root = args.root.resolve()
    gh_host: str | None = None
    git_probe_dir = repo_root

    if args.host:
        host_path = Path(args.host)
        if host_path.is_dir():
            resolved_host = host_path.resolve()
            if (resolved_host / "firmware" / "src" / "core.h").is_file():
                repo_root = resolved_host
            git_probe_dir = resolved_host
        else:
            gh_host = args.host

    try:
        cap = gather_capabilities(repo_root)
        desc = build_about_description(cap)
        owner_repo = args.repo or detect_owner_repo(git_probe_dir)
    except CapabilityParseError as exc:
        sys.stderr.write(f"ERROR: {exc}\n")
        return 1

    print(f"Repository : {owner_repo}")
    print(
        f"Capabilities: v{cap.version} | {cap.voices}v/{cap.parts}p | "
        f"{cap.selectable_engines} engines ({cap.total_engines} total) | "
        f"{cap.vapro_filters} VA PRO filters | {cap.inserts} inserts | "
        f"{cap.arp_modes} ARP modes | {cap.steps} steps | "
        f"{cap.width}x{cap.height} | {cap.sbc_target}"
    )
    print(f"Description ({len(desc)}/{GITHUB_ABOUT_MAX_LEN} chars):")
    print(f"  {desc}")

    try:
        update_github_about(owner_repo, desc, gh_host=gh_host, dry_run=args.dry_run)
    except CapabilityParseError as exc:
        sys.stderr.write(f"ERROR: {exc}\n")
        return 1

    if not args.dry_run:
        print(f"Updated GitHub About description for {owner_repo}.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
