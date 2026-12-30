#!/usr/bin/env python3
"""Verify canonical legal files against their source/provenance files."""
from __future__ import annotations
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BUNDLES = {
    "current-product": {
        "docs/legal/current-product/LICENSE-project.txt": "LICENSE",
        "docs/legal/current-product/ORIGINAL-VORBIS-ACM-ATTRIBUTION.txt": "docs/legal/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md",
        "docs/legal/current-product/libogg/COPYING": "src/libogg/COPYING",
        "docs/legal/current-product/libogg/AUTHORS": "src/libogg/AUTHORS",
        "docs/legal/current-product/libvorbis/COPYING": "src/libvorbis/COPYING",
        "docs/legal/current-product/libvorbis/AUTHORS": "src/libvorbis/AUTHORS",
    },
    "upstream": {
        "docs/legal/upstream/libogg/COPYING": "upstream/libogg/COPYING",
        "docs/legal/upstream/libogg/AUTHORS": "upstream/libogg/AUTHORS",
        "docs/legal/upstream/libvorbis/COPYING": "upstream/libvorbis/COPYING",
        "docs/legal/upstream/libvorbis/AUTHORS": "upstream/libvorbis/AUTHORS",
    },
}

def main() -> int:
    failed = False
    for bundle, files in BUNDLES.items():
        for canonical, source in files.items():
            a, b = ROOT / canonical, ROOT / source
            if not a.is_file() or not b.is_file():
                print(f"FAIL {bundle}: missing {canonical if not a.is_file() else source}")
                failed = True
            elif a.read_bytes() != b.read_bytes():
                print(f"FAIL {bundle}: {canonical} differs from {source}")
                failed = True
            else:
                print(f"PASS {bundle}: {canonical} == {source}")
    if failed:
        return 1
    print("PASS: current-product and upstream legal files verified.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
