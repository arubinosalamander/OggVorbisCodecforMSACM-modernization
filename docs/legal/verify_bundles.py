#!/usr/bin/env python3
"""Verify the canonical current-product and upstream legal bundles byte-for-byte."""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

BUNDLES = {
    "current-product": {
        "docs/legal/current-product/LICENSE": "LICENSE",
        "docs/legal/current-product/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md": (
            "docs/legal/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md"
        ),
        "docs/legal/current-product/libogg/COPYING": "src/libogg/COPYING",
        "docs/legal/current-product/libogg/AUTHORS": "src/libogg/AUTHORS",
        "docs/legal/current-product/libvorbis/COPYING": "src/libvorbis/COPYING",
        "docs/legal/current-product/libvorbis/AUTHORS": "src/libvorbis/AUTHORS",
    },
    "upstream": {
        "docs/legal/upstream/LICENSE": "LICENSE",
        "docs/legal/upstream/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md": (
            "docs/legal/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md"
        ),
        "docs/legal/upstream/libogg/COPYING": "upstream/libogg/COPYING",
        "docs/legal/upstream/libogg/AUTHORS": "upstream/libogg/AUTHORS",
        "docs/legal/upstream/libvorbis/COPYING": "upstream/libvorbis/COPYING",
        "docs/legal/upstream/libvorbis/AUTHORS": "upstream/libvorbis/AUTHORS",
    },
}

EXPECTED_COMPONENT_FILES = {"COPYING", "AUTHORS"}
EXPECTED_BUNDLE_ENTRIES = {
    "current-product": {
        "README.md",
        "LICENSE",
        "ORIGINAL-VORBIS-ACM-ATTRIBUTION.md",
        "libogg",
        "libvorbis",
    },
    "upstream": {"README.md", "LICENSE", "ORIGINAL-VORBIS-ACM-ATTRIBUTION.md", "libogg", "libvorbis"},
}


def main() -> int:
    failed = False
    for bundle, files in BUNDLES.items():
        bundle_root = ROOT / "docs/legal" / bundle
        actual_entries = {p.name for p in bundle_root.iterdir()} if bundle_root.is_dir() else set()
        expected_entries = EXPECTED_BUNDLE_ENTRIES[bundle]
        if actual_entries != expected_entries:
            print(
                f"FAIL {bundle}: expected top-level entries {sorted(expected_entries)}, "
                f"found {sorted(actual_entries)}"
            )
            failed = True
        else:
            print(f"PASS {bundle}: exact top-level layout")

        for canonical, source in files.items():
            canonical_path = ROOT / canonical
            source_path = ROOT / source
            if not canonical_path.is_file():
                print(f"FAIL {bundle}: missing canonical file {canonical}")
                failed = True
            elif not source_path.is_file():
                print(f"FAIL {bundle}: missing authoritative source {source}")
                failed = True
            elif canonical_path.read_bytes().replace(b"\r\n", b"\n") != source_path.read_bytes().replace(b"\r\n", b"\n"):
                print(f"FAIL {bundle}: {canonical} differs from {source}")
                failed = True
            else:
                print(f"PASS {bundle}: {canonical} == {source}")

        for component in ("libogg", "libvorbis"):
            folder = ROOT / "docs/legal" / bundle / component
            actual = {p.name for p in folder.iterdir()} if folder.is_dir() else set()
            if actual != EXPECTED_COMPONENT_FILES:
                print(
                    f"FAIL {bundle}: {component} must contain exactly "
                    f"COPYING and AUTHORS (found {sorted(actual)})"
                )
                failed = True
            else:
                print(f"PASS {bundle}: {component} has exactly COPYING and AUTHORS")

    if failed:
        return 1
    print("PASS: both product-specific legal bundles are complete and byte-identical.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
