#!/usr/bin/env python3
"""Classify historical/source/EOF-drain ACM output after one Ogg page CRC is damaged."""
from __future__ import annotations

import argparse
import hashlib
from pathlib import Path


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()[:16]


def describe(label: str, path: Path) -> tuple[bytes, int]:
    data = path.read_bytes()
    if not data:
        raise ValueError(f"{label} produced empty PCM: {path}")
    if len(data) % 4:
        raise ValueError(f"{label} produced a partial stereo PCM16 frame: {path}")
    return data, len(data) // 4


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    for name in (
        "valid_historical", "valid_baseline", "valid_eof_drain",
        "corrupt_historical", "corrupt_baseline", "corrupt_eof_drain",
    ):
        parser.add_argument("--" + name.replace("_", "-"), required=True, type=Path)
    parser.add_argument("--tag", required=True)
    parser.add_argument("--source-chunk", required=True, type=int)
    parser.add_argument("--destination-bytes", required=True, type=int)
    args = parser.parse_args()

    valid = {
        "historical": describe("valid historical", args.valid_historical)[0],
        "baseline": describe("valid source baseline", args.valid_baseline)[0],
        "eof_drain": describe("valid EOF-drain", args.valid_eof_drain)[0],
    }
    corrupt = {
        "historical": describe("corrupt historical", args.corrupt_historical)[0],
        "baseline": describe("corrupt source baseline", args.corrupt_baseline)[0],
        "eof_drain": describe("corrupt EOF-drain", args.corrupt_eof_drain)[0],
    }

    if valid["historical"] != valid["baseline"]:
        raise ValueError("valid control mismatch: historical binary != source-built baseline")
    if corrupt["historical"] != corrupt["baseline"]:
        raise ValueError("CRC behavior mismatch: historical binary != source-built baseline")
    if corrupt["historical"] == valid["historical"]:
        raise ValueError("CRC mutation had no observable effect on historical decode output")
    if corrupt["baseline"] == valid["baseline"]:
        raise ValueError("CRC mutation had no observable effect on source-built baseline output")

    print(
        f"PASS tag=0x{args.tag} buffers={args.source_chunk}/{args.destination_bytes} "
        f"valid_frames={len(valid['historical']) // 4} "
        f"corrupt_frames={len(corrupt['historical']) // 4} "
        f"historical_baseline_crc_parity=exact "
        f"eof_drain_valid_vs_historical={'exact' if valid['eof_drain'] == valid['historical'] else 'different'} "
        f"eof_drain_corrupt_vs_historical={'exact' if corrupt['eof_drain'] == corrupt['historical'] else 'different'} "
        f"valid_sha={digest(valid['historical'])} "
        f"corrupt_sha={digest(corrupt['historical'])}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
