#!/usr/bin/env python3
"""Verify that separately staged upstream license files match their originals."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
PAIRS = (
    ("libogg/COPYING", "licenses/libogg-COPYING.txt"),
    ("libvorbis/COPYING", "licenses/libvorbis-COPYING.txt"),
    ("libogg/AUTHORS", "licenses/libogg-AUTHORS.txt"),
    ("libvorbis/AUTHORS", "licenses/libvorbis-AUTHORS.txt"),
)


def main() -> int:
    failed = False
    for source_name, bundle_name in PAIRS:
        source = ROOT / source_name
        bundle = ROOT / bundle_name
        if not source.is_file() or not bundle.is_file():
            print(f"FAIL missing file: {source_name if not source.is_file() else bundle_name}")
            failed = True
            continue
        if source.read_bytes() != bundle.read_bytes():
            print(f"FAIL bundle differs from source: {bundle_name} != {source_name}")
            failed = True
        else:
            print(f"PASS {bundle_name} matches {source_name}")
    if failed:
        return 1
    print("PASS all separate upstream license and attribution bundle files are byte-identical")
    return 0


if __name__ == "__main__":
    sys.exit(main())
