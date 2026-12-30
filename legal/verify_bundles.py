#!/usr/bin/env python3
"""Verify the current-product and consolidated upstream distribution notices."""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CURRENT_PRODUCT = {
    "legal/current-product/LICENSE-project.txt": "LICENSE",
    "legal/current-product/LICENSE-libogg.txt": "src/libogg/COPYING",
    "legal/current-product/LICENSE-libvorbis.txt": "src/libvorbis/COPYING",
    "legal/current-product/ORIGINAL-VORBIS-ACM-ATTRIBUTION.txt": "docs/legal/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md",
}
UPSTREAM_BUNDLE = "legal/upstream/LICENSE-upstream.txt"
UPSTREAM_SOURCES = ("upstream/libogg/COPYING", "upstream/libvorbis/COPYING")
SEPARATOR = (
    "\\n\\n================================================================\\n"
    "LIBVORBIS 1.3.7 — ORIGINAL UPSTREAM COPYING TEXT\\n"
    "================================================================\\n\\n"
)


def main() -> int:
    failed = False
    for bundled, source in CURRENT_PRODUCT.items():
        bundled_path, source_path = ROOT / bundled, ROOT / source
        if not bundled_path.is_file() or not source_path.is_file():
            print(f"FAIL current-product: missing {bundled if not bundled_path.is_file() else source}")
            failed = True
        elif bundled_path.read_bytes() != source_path.read_bytes():
            print(f"FAIL current-product: {bundled} differs from {source}")
            failed = True
        else:
            print(f"PASS current-product: {bundled} == {source}")

    upstream_paths = [ROOT / path for path in UPSTREAM_SOURCES]
    bundle_path = ROOT / UPSTREAM_BUNDLE
    if not bundle_path.is_file() or not all(path.is_file() for path in upstream_paths):
        print("FAIL upstream: combined license bundle or source COPYING file is missing")
        failed = True
    else:
        expected = upstream_paths[0].read_bytes().rstrip(b"\\r\\n")
        expected += SEPARATOR.encode("utf-8")
        expected += upstream_paths[1].read_bytes()
        if bundle_path.read_bytes() != expected:
            print(f"FAIL upstream: {UPSTREAM_BUNDLE} does not contain both complete source notices in order")
            failed = True
        else:
            print(f"PASS upstream: {UPSTREAM_BUNDLE} contains both complete source notices")

    if failed:
        return 1
    print("PASS: current-product bundle and single-file upstream license bundle verified.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
