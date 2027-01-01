#!/usr/bin/env python3
"""Reject test-only legacy ACM binaries and probes from the Repair product ZIP."""
from __future__ import annotations
import argparse
from pathlib import PurePosixPath
from zipfile import ZipFile

FORBIDDEN = {"vorbis.acm", "acm_encoder_probe.exe", "acm_manager_probe.exe"}

def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("archive")
    args = parser.parse_args()
    with ZipFile(args.archive) as archive:
        names = [PurePosixPath(item.filename.replace("\\", "/")).name.lower()
                 for item in archive.infolist() if not item.is_dir()]
    found = sorted(set(names) & FORBIDDEN)
    if found:
        parser.error("forbidden CI-only payload(s) in product ZIP: " + ", ".join(found))
    print("PASS: Repair ZIP excludes legacy/vorbis.acm and process-local ACM test probes")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
