#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Felucca Unleashed Contributors
"""Build the reproducible 2nd Open-Source Data Pack (CC0 1.0 SoundFont 2.04 + SFZ Pack)
into data_pack_sf2/ and build/felucca_unleashed-soundfont_pack.zip.

Sources (100% CC0 1.0 Universal Public Domain):
  - Versilian Studios Community Sample Library (VCSL): https://github.com/sgossner/VCSL
  - Versilian Studios Chamber Orchestra 2 CE (VSCO-2-CE): https://github.com/sgossner/VSCO-2-CE
"""
from __future__ import annotations

import argparse
import array
import datetime
import hashlib
import json
import math
import re
import struct
import sys
import urllib.parse
import urllib.request
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_PACK_DIR = ROOT / "data_pack_sf2"
DEFAULT_CACHE_DIR = ROOT / "build" / "cc0_sf2_cache"
DEFAULT_OUT_ZIP = ROOT / "build" / "felucca_unleashed-soundfont_pack.zip"
TARGET_SR = 22050
RANGE_BYTES = 600_000
FIXED_TIME = (2026, 1, 1, 0, 0, 0)

NOTE_BASE = {"C": 0, "C#": 1, "DB": 1, "D": 2, "D#": 3, "EB": 3, "E": 4,
             "F": 5, "F#": 6, "GB": 6, "G": 7, "G#": 8, "AB": 8, "A": 9, "A#": 10, "BB": 10, "B": 11}
NOTE_RX = re.compile(r"(?:^|[_-])([A-Ga-g][#bB]?)(-?\d)(?:[_.]|$)")


def parse_note_midi(filename: str) -> int | None:
    stem = Path(filename).stem
    for m in NOTE_RX.finditer(stem):
        letter = m.group(1).upper()
        octv = int(m.group(2))
        if letter in NOTE_BASE:
            midi = (octv + 1) * 12 + NOTE_BASE[letter]
            if 0 <= midi <= 127:
                return midi
    return None


# Curated 19 iconic CC0 instruments matching sample_pro_presets.h
# Each entry: (sf2_stem, display_name, repo, folder, loop_mode (0=oneshot, 1=loop), max_sec, layers_spec)
# layers_spec: list of (lovel, hivel, filter_regex, max_zones_per_layer)
INSTRUMENTS = [
    ("GrandPiano", "Steinway Concert Grand", "VCSL",
     "Chordophones/Zithers/Grand Piano, Steinway B/Sus", 0, 1.4,
     [(0, 79, r"_vl2_rr1", 5), (80, 127, r"_vl4_rr1", 5)]),
    ("UprightPiano", "Knight Felt Upright", "VCSL",
     "Chordophones/Zithers/Upright Piano, Knight/Sustains", 0, 1.3,
     [(0, 127, r"_vl1_rr1_", 5)]),
    ("FMPiano", "TX81Z FM Electric Piano", "VCSL",
     "Electrophones/TX81Z/FM Piano", 0, 1.2,
     [(0, 79, r"_vl1\.", 5), (80, 127, r"_vl3\.", 5)]),
    ("PipeOrgan", "Pipe Organ Full", "VCSL",
     "Aerophones/Edge-blown Aerophones/Pipe Organ/Loud", 1, 1.5,
     [(0, 127, r"\.wav$", 5)]),
    ("ChamberStrings", "Chamber Violin Section", "VSCO-2-CE",
     "Strings/Violin Section/susVib", 1, 1.5,
     [(0, 127, r"_v1\.", 5)]),
    ("Pizzicato", "Violin Section Pizzicato", "VSCO-2-CE",
     "Strings/Violin Section/Pizz", 0, 0.9,
     [(0, 127, r"_v1_rr1\.", 5)]),
    ("CelloSection", "Cello Section Sustain", "VSCO-2-CE",
     "Strings/Cello Section/susvib", 1, 1.5,
     [(0, 127, r"_v1_1\.", 5)]),
    ("FrenchHorn", "French Horn Sustain", "VSCO-2-CE",
     "Brass/F Horn/sus", 1, 1.5,
     [(0, 79, r"_v1_1\.", 4), (80, 127, r"_v3_1\.", 4)]),
    ("Trumpet", "Solo Trumpet Sustain", "VSCO-2-CE",
     "Brass/Trumpet/sus", 1, 1.5,
     [(0, 79, r"_v1_rr1\.", 4), (80, 127, r"_v3_rr1\.", 4)]),
    ("Ocarina", "Ceramic Ocarina", "VCSL",
     "Aerophones/Edge-blown Aerophones/Ocarina, Typical/Sustains/Sus", 1, 1.4,
     [(0, 127, r"\.wav$", 5)]),
    ("ConcertFlute", "Concert Flute SusVib", "VSCO-2-CE",
     "Woodwinds/Flute/susvib", 1, 1.5,
     [(0, 127, r"_v1_1\.", 4)]),
    ("Clarinet", "Concert Clarinet Sustain", "VSCO-2-CE",
     "Woodwinds/Clarinet/susLong", 1, 1.5,
     [(0, 127, r"_v1_rr1", 5)]),
    ("TenorSax", "Tenor Saxophone", "VCSL",
     "Aerophones/Reed Aerophones/Tenor Saxophone/Non-Vibrato", 1, 1.5,
     [(0, 127, r"_vl2_rr1\.", 4)]),
    ("ConcertHarp", "Concert Harp", "VCSL",
     "Chordophones/Composite Chordophones/Concert Harp", 0, 1.5,
     [(0, 127, r"_mf1\.", 5)]),
    ("Marimba", "Concert Marimba", "VCSL",
     "Idiophones/Struck Idiophones/Marimba", 0, 1.1,
     [(0, 127, r"_med_", 5)]),
    ("Vibraphone", "Vibraphone Soft Mallets", "VCSL",
     "Idiophones/Struck Idiophones/Vibraphone/Soft Mallets", 0, 1.4,
     [(0, 127, r"_v1_rr1_", 4)]),
    ("Glockenspiel", "Orchestral Glockenspiel", "VCSL",
     "Idiophones/Struck Idiophones/Glockenspiel", 0, 1.4,
     [(0, 127, r"medium_", 4)]),
    ("TubularBells", "Tubular Bells Chimes", "VCSL",
     "Idiophones/Struck Idiophones/Tubular Bells 1", 0, 1.8,
     [(0, 127, r"_rr1\.", 4)]),
    ("DoubleBass", "Contrabass Pizzicato", "VSCO-2-CE",
     "Strings/Solo Contrabass/Pizz", 0, 1.1,
     [(0, 127, r"_v1_rr1\.", 5)]),
]

SFZ_FLAGSHIP = {"Ocarina", "GrandPiano", "ChamberStrings"}


def get_repo_tree(repo: str, cache: dict[str, list[str]]) -> list[str]:
    if repo not in cache:
        url = f"https://api.github.com/repos/sgossner/{repo}/git/trees/master?recursive=1"
        with urllib.request.urlopen(url, timeout=30) as r:
            cache[repo] = [e["path"] for e in json.load(r)["tree"] if e["path"].lower().endswith(".wav")]
    return cache[repo]


def fetch_wav_cached(repo: str, repo_path: str, dest: Path) -> bool:
    if dest.is_file() and dest.stat().st_size >= 1024:
        return False
    dest.parent.mkdir(parents=True, exist_ok=True)
    url = f"https://raw.githubusercontent.com/sgossner/{repo}/master/" + urllib.parse.quote(repo_path)
    last_err: Exception | None = None
    for attempt in range(4):
        try:
            req = urllib.request.Request(url, headers={"Range": f"bytes=0-{RANGE_BYTES - 1}"})
            with urllib.request.urlopen(req, timeout=45) as r:
                data = r.read()
            dest.write_bytes(data)
            return True
        except Exception as exc:
            last_err = exc
    raise RuntimeError(f"Failed fetching {url}: {last_err}")


def pick_even_notes(cand_list: list[tuple[int, str]], max_n: int) -> list[tuple[int, str]]:
    by_midi: dict[int, str] = {}
    for m, p in sorted(cand_list):
        if m not in by_midi:
            by_midi[m] = p
    items = sorted(by_midi.items())
    if len(items) <= max_n:
        return items
    picks = []
    for k in range(max_n):
        idx = round(k * (len(items) - 1) / (max_n - 1))
        if not picks or items[idx][0] != picks[-1][0]:
            picks.append(items[idx])
    return picks


def resolve_fetch(cache_dir: Path) -> list[dict]:
    """Fetch CC0 source WAVs from GitHub (online step) and save an index JSON in cache_dir."""
    from concurrent.futures import ThreadPoolExecutor

    trees: dict[str, list[str]] = {}
    index = []
    jobs = []
    for stem, disp, repo, folder, loop_mode, max_sec, layers in INSTRUMENTS:
        files = get_repo_tree(repo, trees)
        dir_files = sorted(f for f in files if f.rsplit("/", 1)[0] == folder)
        for li, (lovel, hivel, filter_rx, max_n) in enumerate(layers):
            cands: list[tuple[int, str]] = []
            for f in dir_files:
                fname = f.rsplit("/", 1)[1]
                if re.search(filter_rx, fname, re.IGNORECASE):
                    midi = parse_note_midi(fname)
                    if midi is not None:
                        cands.append((midi, f))
            if not cands:
                for f in dir_files:
                    midi = parse_note_midi(f.rsplit("/", 1)[1])
                    if midi is not None:
                        cands.append((midi, f))
            chosen = pick_even_notes(cands, max_n)
            if not chosen:
                print(f"[WARN] {stem}: no pitched WAVs found in {repo}/{folder}")
                continue
            for midi, src in chosen:
                fname = src.rsplit("/", 1)[1]
                local = cache_dir / stem / f"L{li}_{fname}"
                jobs.append((repo, src, local))
                index.append({
                    "stem": stem,
                    "display": disp,
                    "repo": repo,
                    "repo_path": src,
                    "local": local.relative_to(cache_dir).as_posix(),
                    "midi": midi,
                    "lovel": lovel,
                    "hivel": hivel,
                    "loop_mode": loop_mode,
                    "max_sec": max_sec,
                })

    fetched_bytes = 0
    with ThreadPoolExecutor(max_workers=6) as ex:
        results = list(ex.map(lambda j: (j[2], fetch_wav_cached(*j)), jobs))
    for local, did_fetch in results:
        if did_fetch:
            fetched_bytes += local.stat().st_size
    cache_dir.mkdir(parents=True, exist_ok=True)
    (cache_dir / "fetch_index.json").write_text(json.dumps(index, indent=2), encoding="utf-8")
    print(f"[fetch] {len(index)} zones indexed ({fetched_bytes / 1e6:.2f} MB newly downloaded into {cache_dir})")
    return index


def decode_wav_mono_float(raw: bytes) -> tuple[int, list[float]]:
    if len(raw) < 44 or raw[:4] != b"RIFF" or raw[8:12] != b"WAVE":
        raise ValueError("Invalid RIFF WAVE")
    pos = 12
    fmt_tag = nch = sr = bps = 0
    data_off = data_sz = 0
    while pos + 8 <= len(raw):
        cid = raw[pos:pos + 4]
        csz = struct.unpack_from("<I", raw, pos + 4)[0]
        avail = len(raw) - (pos + 8)
        cuse = min(csz, avail)
        if cid == b"fmt " and cuse >= 16:
            fmt_tag, nch, sr, _, _, bps = struct.unpack_from("<HHIIHH", raw, pos + 8)
            if fmt_tag == 0xFFFE and cuse >= 26:
                fmt_tag = struct.unpack_from("<H", raw, pos + 32)[0]
        elif cid == b"data":
            data_off = pos + 8
            data_sz = cuse
            break
        if csz > avail:
            break
        pos += 8 + ((csz + 1) & ~1)
    if not data_off or not data_sz or not nch or sr < 4000:
        raise ValueError("Missing fmt/data in WAV")

    byps = bps // 8
    frame_b = byps * nch
    nframes = data_sz // frame_b
    out = [0.0] * nframes
    buf = memoryview(raw)[data_off:data_off + nframes * frame_b]

    if fmt_tag == 1 and bps == 16:
        arr = array.array("h")
        arr.frombytes(buf)
        if sys.byteorder != "little":
            arr.byteswap()
        if nch == 1:
            out = [s / 32768.0 for s in arr]
        else:
            for i in range(nframes):
                out[i] = sum(arr[i * nch + c] for c in range(nch)) / (nch * 32768.0)
    elif fmt_tag == 1 and bps == 24:
        b = buf.tobytes()
        for i in range(nframes):
            acc = 0.0
            base = i * frame_b
            for c in range(nch):
                o = base + c * 3
                v = b[o] | (b[o + 1] << 8) | (b[o + 2] << 16)
                if v & 0x800000:
                    v -= 0x1000000
                acc += v / 8388608.0
            out[i] = acc / nch
    elif fmt_tag == 3 and bps == 32:
        arr = array.array("f")
        arr.frombytes(buf)
        if nch == 1:
            out = [max(-1.0, min(1.0, float(s))) for s in arr]
        else:
            for i in range(nframes):
                out[i] = sum(arr[i * nch + c] for c in range(nch)) / nch
    elif fmt_tag == 1 and bps == 32:
        arr = array.array("i")
        arr.frombytes(buf)
        for i in range(nframes):
            out[i] = sum(arr[i * nch + c] for c in range(nch)) / (nch * 2147483648.0)
    else:
        raise ValueError(f"Unsupported WAV format tag={fmt_tag} bps={bps}")
    return sr, out


def condition_pcm(samples: list[float], sr: int, loop_mode: int, max_sec: float) -> tuple[list[int], int, int, int]:
    """Condition audio -> 22050 Hz 16-bit mono PCM + clean zero-cross loop points."""
    if sr != TARGET_SR:
        ratio = sr / TARGET_SR
        # Simple 3-tap anti-alias pre-filter if downsampling ~2x
        if ratio > 1.5 and len(samples) > 4:
            filt = [0.0] * len(samples)
            filt[0] = samples[0]
            for i in range(1, len(samples) - 1):
                filt[i] = 0.25 * samples[i - 1] + 0.5 * samples[i] + 0.25 * samples[i + 1]
            filt[-1] = samples[-1]
            samples = filt
        new_n = int(len(samples) / ratio)
        resamp = [0.0] * new_n
        n_src = len(samples)
        for i in range(new_n):
            p = i * ratio
            idx = int(p)
            f = p - idx
            s0 = samples[idx] if idx < n_src else 0.0
            s1 = samples[idx + 1] if idx + 1 < n_src else s0
            resamp[i] = s0 + (s1 - s0) * f
        samples = resamp

    # Trim leading silence
    pk = max((abs(x) for x in samples), default=0.0)
    if pk < 1e-6:
        return [0] * 1024, 0, 0, 0
    thresh = pk * 0.006
    onset = 0
    for i, x in enumerate(samples):
        if abs(x) >= thresh:
            onset = max(0, i - 24)
            break
    samples = samples[onset:]
    max_n = int(max_sec * TARGET_SR)
    if len(samples) > max_n:
        samples = samples[:max_n]
    if len(samples) < 2048:
        samples += [0.0] * (2048 - len(samples))

    # DC remove + tiny 2ms attack de-click + normalize to -1.5 dBFS
    mean = sum(samples) / len(samples)
    samples = [x - mean for x in samples]
    pk = max((abs(x) for x in samples), default=1.0)
    scale = 27500.0 / pk if pk > 1e-6 else 1.0
    for i in range(min(44, len(samples))):
        samples[i] *= (i + 1) / 44.0

    pcm = [max(-32767, min(32767, int(round(x * scale)))) for x in samples]

    if loop_mode == 1 and len(pcm) >= int(0.75 * TARGET_SR):
        # Find upward zero crossings for seamless loop [ls, le)
        ls_target = int(0.32 * TARGET_SR)
        le_target = min(len(pcm) - 128, int(1.15 * TARGET_SR))
        if le_target <= ls_target + int(0.25 * TARGET_SR):
            ls_target = len(pcm) // 4
            le_target = len(pcm) - 128

        def find_up_zc(approx: int, span: int = 800) -> int:
            lo = max(96, approx - span)
            hi = min(len(pcm) - 96, approx + span)
            best = approx
            best_score = 1e18
            for k in range(lo, hi):
                if pcm[k - 1] <= 0 and pcm[k] >= 0:
                    score = abs(pcm[k]) + abs(k - approx) * 0.1
                    if score < best_score:
                        best_score = score
                        best = k
            return best

        ls = find_up_zc(ls_target)
        le = find_up_zc(le_target)
        if le > ls + 4096 and ls >= 64:
            # Raised-cosine 64-sample splice right into pcm so external SF2 players also loop click-free
            xf = 64
            for k in range(xf):
                w = 0.5 * (1.0 - math.cos(math.pi * (k + 0.5) / xf))
                dst_i = le - xf + k
                pre_i = ls - xf + k
                pcm[dst_i] = max(-32767, min(32767, int(round(pcm[dst_i] * (1.0 - w) + pcm[pre_i] * w))))
            # Keep short post-loop release tail
            pcm = pcm[:min(len(pcm), le + 256)]
            fade = min(192, len(pcm) - le)
            for k in range(fade):
                pcm[le + k] = int(round(pcm[le + k] * (1.0 - (k + 1) / fade)))
            return pcm, ls, le, 1

    # One-shot smooth exponential/cosine tail fadeout
    fade_n = min(int(0.12 * TARGET_SR), len(pcm) // 4)
    start_f = len(pcm) - fade_n
    for k in range(fade_n):
        g = 0.5 * (1.0 + math.cos(math.pi * (k + 1) / fade_n))
        pcm[start_f + k] = int(round(pcm[start_f + k] * g))
    return pcm, 0, 0, 0


def key_split_ranges(roots: list[int]) -> list[tuple[int, int]]:
    if len(roots) == 1:
        return [(0, 127)]
    ranges = []
    for i, r in enumerate(roots):
        lo = 0 if i == 0 else (roots[i - 1] + r) // 2 + 1
        hi = 127 if i == len(roots) - 1 else (r + roots[i + 1]) // 2
        ranges.append((max(0, lo), min(127, hi)))
    return ranges


def chunk(cid: bytes, payload: bytes) -> bytes:
    pad = b"\x00" if (len(payload) & 1) else b""
    return cid + struct.pack("<I", len(payload)) + payload + pad


def list_chunk(ltype: bytes, body: bytes) -> bytes:
    return chunk(b"LIST", ltype + body)


def zstr20(s: str) -> bytes:
    b = s.encode("ascii", "replace")[:19]
    return b + b"\x00" * (20 - len(b))


def write_sf2(out_path: Path, bank_name: str, zones: list[dict]) -> None:
    """Write a spec-compliant SoundFont 2.04 (.sf2) file from conditioned PCM zones."""
    smpl_buf = bytearray()
    shdr_rec = bytearray()
    igen_rec = bytearray()
    ibag_rec = bytearray()

    for idx, z in enumerate(zones):
        pcm = z["pcm"]
        dw_start = len(smpl_buf) // 2
        dw_end = dw_start + len(pcm)
        arr = array.array("h", pcm)
        if sys.byteorder != "little":
            arr.byteswap()
        smpl_buf += arr.tobytes()
        smpl_buf += b"\x00" * (46 * 2)  # SF2.04 46 zero-sample padding

        if z["loop_on"]:
            dw_ls = dw_start + z["ls"]
            dw_le = dw_start + z["le"]
        else:
            dw_ls = dw_start
            dw_le = dw_start

        sname = f"{bank_name[:12]}_{z['midi']:03d}_{idx}"
        shdr_rec += struct.pack("<20sIIIIIBbHH", zstr20(sname),
                                dw_start, dw_end, dw_ls, dw_le,
                                TARGET_SR, z["midi"], 0, 0, 1)

        gen_idx = len(igen_rec) // 4
        ibag_rec += struct.pack("<HH", gen_idx, 0)
        # keyRange (43), velRange (44), overridingRootKey (58), sampleModes (54), sampleID (53)
        igen_rec += struct.pack("<HBB", 43, z["lokey"], z["hikey"])
        igen_rec += struct.pack("<HBB", 44, z["lovel"], z["hivel"])
        igen_rec += struct.pack("<HH", 58, z["midi"])
        igen_rec += struct.pack("<HH", 54, 1 if z["loop_on"] else 0)
        igen_rec += struct.pack("<HH", 53, idx)

    # Terminal EOS, terminal ibag, terminal igen
    shdr_rec += struct.pack("<20sIIIIIBbHH", zstr20("EOS"), 0, 0, 0, 0, 0, 0, 0, 0, 0)
    ibag_rec += struct.pack("<HH", len(igen_rec) // 4, 0)
    igen_rec += struct.pack("<HH", 0, 0)

    inst_rec = struct.pack("<20sH", zstr20(bank_name), 0) + struct.pack("<20sH", zstr20("EOI"), len(zones))
    imod_rec = b"\x00" * 10
    pgen_rec = struct.pack("<HH", 41, 0) + struct.pack("<HH", 0, 0)
    pbag_rec = struct.pack("<HH", 0, 0) + struct.pack("<HH", 1, 0)
    pmod_rec = b"\x00" * 10
    phdr_rec = (
        struct.pack("<20sHHHIII", zstr20(bank_name), 0, 0, 0, 0, 0, 0) +
        struct.pack("<20sHHHIII", zstr20("EOP"), 0, 0, 1, 0, 0, 0)
    )

    info_body = (
        chunk(b"ifil", struct.pack("<HH", 2, 4)) +
        chunk(b"isng", b"EMU8000\x00") +
        chunk(b"INAM", bank_name.encode("ascii", "replace") + b"\x00") +
        chunk(b"ISFT", b"Felucca Unleashed pack_soundfont_pack.py\x00") +
        chunk(b"ICOP", b"CC0 1.0 Universal (VSCO-2-CE / VCSL)\x00")
    )
    sdta_body = chunk(b"smpl", bytes(smpl_buf))
    pdta_body = (
        chunk(b"phdr", phdr_rec) +
        chunk(b"pbag", pbag_rec) +
        chunk(b"pmod", pmod_rec) +
        chunk(b"pgen", pgen_rec) +
        chunk(b"inst", inst_rec) +
        chunk(b"ibag", ibag_rec) +
        chunk(b"imod", imod_rec) +
        chunk(b"igen", igen_rec) +
        chunk(b"shdr", shdr_rec)
    )
    sfbk = b"sfbk" + list_chunk(b"INFO", info_body) + list_chunk(b"sdta", sdta_body) + list_chunk(b"pdta", pdta_body)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_bytes(chunk(b"RIFF", sfbk))


def write_wav16_mono(out_path: Path, pcm: list[int], sr: int = TARGET_SR) -> None:
    arr = array.array("h", pcm)
    if sys.byteorder != "little":
        arr.byteswap()
    data = arr.tobytes()
    hdr = struct.pack("<4sI4s4sIHHIIHH4sI",
                      b"RIFF", 36 + len(data), b"WAVE", b"fmt ", 16,
                      1, 1, sr, sr * 2, 2, 16, b"data", len(data))
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_bytes(hdr + data)


def build_pack(cache_dir: Path, pack_dir: Path, out_zip: Path) -> None:
    idx_file = cache_dir / "fetch_index.json"
    if not idx_file.is_file():
        raise FileNotFoundError(f"Missing {idx_file}; run with --fetch first")
    entries = json.loads(idx_file.read_text(encoding="utf-8"))

    by_stem: dict[str, list[dict]] = {}
    for e in entries:
        by_stem.setdefault(e["stem"], []).append(e)

    sf_dir = pack_dir / "soundfonts"
    smp_dir = pack_dir / "samples"
    sf_dir.mkdir(parents=True, exist_ok=True)
    smp_dir.mkdir(parents=True, exist_ok=True)

    manifest_banks = []
    attribution_lines = [
        "Felucca Unleashed - 2nd Open-Source Data Pack (SoundFont 2.04 + SFZ Pack)",
        "License: CC0 1.0 Universal (Public Domain Dedication)",
        "  https://creativecommons.org/publicdomain/zero/1.0/",
        "",
        "Source Repositories (Sam Gossner / Versilian Studios):",
        "  - VCSL (Versilian Community Sample Library): https://github.com/sgossner/VCSL (CC0-1.0)",
        "  - VSCO-2-CE (Versilian Studios Chamber Orchestra 2 Community Edition): https://github.com/sgossner/VSCO-2-CE (CC0-1.0)",
        "",
        "Included SoundFont 2.04 (.sf2) & SFZ Banks:",
    ]

    for stem, disp, repo, folder, loop_mode, max_sec, _ in INSTRUMENTS:
        raw_zones = by_stem.get(stem, [])
        if not raw_zones:
            continue

        # Group by velocity layer to compute non-overlapping key ranges per layer
        by_vel: dict[tuple[int, int], list[dict]] = {}
        for rz in raw_zones:
            by_vel.setdefault((rz["lovel"], rz["hivel"]), []).append(rz)

        built_zones = []
        for (lovel, hivel), lzones in sorted(by_vel.items()):
            # Deduplicate identical midi notes in same velocity layer
            uniq = {}
            for z in lzones:
                uniq[z["midi"]] = z
            ordered = [uniq[m] for m in sorted(uniq)]
            splits = key_split_ranges([z["midi"] for z in ordered])
            for z, (lo, hi) in zip(ordered, splits):
                wav_path = cache_dir / z["local"]
                sr, mono = decode_wav_mono_float(wav_path.read_bytes())
                pcm, ls, le, loop_on = condition_pcm(mono, sr, z["loop_mode"], z["max_sec"])
                built_zones.append({
                    "midi": z["midi"],
                    "lokey": lo,
                    "hikey": hi,
                    "lovel": lovel,
                    "hivel": hivel,
                    "pcm": pcm,
                    "ls": ls,
                    "le": le,
                    "loop_on": loop_on,
                    "repo": z["repo"],
                    "repo_path": z["repo_path"],
                })

        sf2_path = sf_dir / f"{stem}.sf2"
        write_sf2(sf2_path, disp, built_zones)

        # Also export flagship .sfz + .wav banks
        sfz_rel = None
        if stem in SFZ_FLAGSHIP:
            sub = smp_dir / stem.lower()
            sfz_lines = [f"// {disp} (CC0 1.0 - {repo})", f"<control>", f"default_path={stem.lower()}/", "<global>"]
            for zi, bz in enumerate(built_zones):
                wname = f"z{zi:02d}_{bz['midi']:03d}.wav"
                write_wav16_mono(sub / wname, bz["pcm"], TARGET_SR)
                lm = "loop_continuous" if bz["loop_on"] else "one_shot"
                lp = f" loop_start={bz['ls']} loop_end={bz['le']}" if bz["loop_on"] else ""
                sfz_lines.append(
                    f"<region> lokey={bz['lokey']} hikey={bz['hikey']} pitch_keycenter={bz['midi']} "
                    f"lovel={bz['lovel']} hivel={bz['hivel']} loop_mode={lm}{lp} sample={wname}"
                )
            sfz_path = smp_dir / f"{stem}.sfz"
            sfz_path.write_text("\n".join(sfz_lines) + "\n", encoding="utf-8")
            sfz_rel = f"samples/{stem}.sfz"

        sf2_sz = sf2_path.stat().st_size
        manifest_banks.append({
            "file": f"soundfonts/{stem}.sf2",
            "name": disp,
            "source_repo": repo,
            "zones": len(built_zones),
            "looped": bool(loop_mode),
            "sample_rate": TARGET_SR,
            "size_bytes": sf2_sz,
            "sfz": sfz_rel,
        })
        attribution_lines.append(f"\n[{stem}.sf2] {disp} ({len(built_zones)} zones, {sf2_sz // 1024} KiB)")
        for bz in built_zones:
            attribution_lines.append(
                f"  midi={bz['midi']:3d} ({bz['lokey']:3d}..{bz['hikey']:3d}) vel={bz['lovel']:3d}..{bz['hivel']:3d} <- sgossner/{bz['repo']}: {bz['repo_path']}"
            )
        print(f"[sf2] {stem + '.sf2':20s} {len(built_zones):2d} zones  {sf2_sz // 1024:4d} KiB")

    manifest = {
        "pack_id": "felucca_unleashed-soundfont_pack",
        "format": "SoundFont 2.04 (.sf2) + SFZ (.sfz/.wav)",
        "license": "CC0-1.0",
        "generated": "2026-01-01",
        "sample_rate_hz": TARGET_SR,
        "target_dirs": ["/data/soundfonts/", "/data/samples/"],
        "banks": manifest_banks,
    }
    (pack_dir / "SOUND_PACK_MANIFEST.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    (pack_dir / "ATTRIBUTION.txt").write_text("\n".join(attribution_lines) + "\n", encoding="utf-8")
    (pack_dir / "README.md").write_text(
        "# Felucca Unleashed — Open-Source SoundFont 2.04 Data Pack\n\n"
        "A curated collection of **19 CC0 1.0 acoustic & electric multi-sampled instruments** in **SoundFont 2.04 (`.sf2`)** "
        "(plus flagship `.sfz` + `.wav` banks) built from Versilian Studios' **VCSL** and **VSCO-2-CE**.\n\n"
        "## Quick Install\n\n"
        "1. Copy `soundfonts/*.sf2` into your `/data/soundfonts/` folder (on Android: `/sdcard/Documents/felucca_unleashed/soundfonts/` or inside your RemoteFM1 `/data/soundfonts/` folder).\n"
        "2. Optionally copy `samples/*` into `/data/samples/` for `.sfz` loading in `#12 SAMPLE` and `#50 GRNSM`.\n"
        "3. In `#12 SAMPLE`, browse presets `12..63` (`CNCRT GRND`, `OCARINA`, `CHMBR STGS`, `FRNCH HORN`, `PIPE ORGAN`, `VIBRAPHONE`, etc.) or load any `.sf2` directly via `SAVE > FILES > SAMP`.\n\n"
        "## License\n\n"
        "All audio samples are dedicated to the public domain under **CC0 1.0 Universal** (`ATTRIBUTION.txt`).\n",
        encoding="utf-8",
    )

    files = sorted(p for p in pack_dir.rglob("*") if p.is_file())
    out_zip.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(out_zip, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
        for path in files:
            rel = path.relative_to(pack_dir).as_posix()
            info = zipfile.ZipInfo(rel, date_time=FIXED_TIME)
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o644 << 16
            zf.writestr(info, path.read_bytes())
    zdata = out_zip.read_bytes()
    sha = hashlib.sha256(zdata).hexdigest()
    print(f"[OK] Packaged {out_zip} ({len(files)} files, {len(zdata):,} bytes, sha256:{sha})")


def main() -> int:
    ap = argparse.ArgumentParser(description="Fetch CC0 samples and build SoundFont 2.04 Data Pack.")
    ap.add_argument("--fetch-only", action="store_true", help="Only download CC0 source WAVs into cache")
    ap.add_argument("--build-only", action="store_true", help="Only build .sf2/.sfz/.zip from cached WAVs")
    ap.add_argument("--cache", type=Path, default=DEFAULT_CACHE_DIR)
    ap.add_argument("--pack-dir", type=Path, default=DEFAULT_PACK_DIR)
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT_ZIP)
    args = ap.parse_args()

    if not args.build_only:
        resolve_fetch(args.cache.resolve())
    if not args.fetch_only:
        build_pack(args.cache.resolve(), args.pack_dir.resolve(), args.out.resolve())
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
