#!/usr/bin/env python3
"""Verify that each distribution legal bundle matches its authoritative source."""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUNDLES = {
    "current-product": {
        "legal/current-product/LICENSE-project.txt": "LICENSE",
        "legal/current-product/LICENSE-libogg.txt": "src/libogg/COPYING",
        "legal/current-product/LICENSE-libvorbis.txt": "src/libvorbis/COPYING",
        "legal/current-product/ORIGINAL-VORBIS-ACM-ATTRIBUTION.txt": "docs/legal/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md",
    },
    "upstream": {
        "legal/upstream/libogg-COPYING.txt": "upstream/libogg/COPYING",
        "legal/upstream/libvorbis-COPYING.txt": "upstream/libvorbis/COPYING",
        "legal/upstream/libogg-AUTHORS.txt": "upstream/libogg/AUTHORS",
        "legal/upstream/libvorbis-AUTHORS.txt": "upstream/libvorbis/AUTHORS",
    },
}


def main() -> int:
    failed = False
    for track, files in BUNDLES.items():
        for bundled, source in files.items():
            bundled_path = ROOT / bundled
            source_path = ROOT / source
            if not bundled_path.is_file() or not source_path.is_file():
                print(f"FAIL {track}: missing {bundled if not bundled_path.is_file() else source}")
                failed = True
                continue
            if bundled_path.read_bytes() != source_path.read_bytes():
                print(f"FAIL {track}: {bundled} differs from {source}")
                failed = True
            else:
                print(f"PASS {track}: {bundled} == {source}")
    if failed:
        return 1
    print("PASS: current-product and upstream legal bundles are separate and byte-identical to their sources.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
