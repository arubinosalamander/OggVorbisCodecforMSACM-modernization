#!/usr/bin/env python3
"""Validate the three coordinated release ZIPs before publication."""
from __future__ import annotations

import argparse
import json
import re
import sys
import zipfile
from pathlib import Path, PurePosixPath

PACKAGES = {
    "vorbis-mf-transform-x64.zip": {
        "required": {
            "vorbis_mf.dll", "vorbis.exe", "interop_wav.exe", "README.txt",
            "install.ps1", "uninstall.ps1", "MANIFEST.json", "NOTICE.txt",
            "LICENSE-project.txt", "LICENSE-libogg.txt", "LICENSE-libvorbis.txt",
        },
        "product": "OVCM Media Foundation Transform and CLI",
    },
    "vorbis-directshow-x64.zip": {
        "required": {
            "vorbis_dshow.dll", "README.txt", "install.ps1", "uninstall.ps1",
            "MANIFEST.json", "NOTICE.txt", "LICENSE-project.txt",
            "LICENSE-libogg.txt", "LICENSE-libvorbis.txt",
        },
        "product": "OVCM DirectShow filter",
    },
    "vorbis-ffmpeg-x64.zip": {
        "required": {
            "ffmpeg.exe", "README.txt", "MANIFEST.json", "NOTICE.txt",
            "LICENSE-project.txt", "LICENSE-libogg.txt", "LICENSE-libvorbis.txt",
            "LICENSE-FFmpeg-LGPLv2.1.txt", "FFmpeg-SOURCE.txt",
            "FFmpeg-OVCM-M.patch", "MSYS2-RUNTIME-LICENSES.txt",
        },
        "product": "OVCM FFmpeg 9.1 integration",
    },
}
FORBIDDEN_SUFFIXES = {".avi", ".wav", ".ogg", ".log", ".obj", ".pdb"}
FORBIDDEN_PARTS = {"test-data", "tests", "ffmpeg-src", "build", "build-mf", "build-dshow"}


def fail(message: str) -> None:
    raise SystemExit(f"release package validation failed: {message}")


def inspect_zip(path: Path, spec: dict, expected_commit: str, expected_version: str) -> dict:
    if not path.is_file() or path.stat().st_size == 0:
        fail(f"missing or empty archive: {path.name}")
    try:
        archive = zipfile.ZipFile(path)
    except zipfile.BadZipFile as exc:
        fail(f"{path.name} is not a valid ZIP: {exc}")

    with archive:
        infos = [item for item in archive.infolist() if not item.is_dir()]
        names = {item.filename for item in infos}
        if len(names) != len(infos):
            fail(f"{path.name} contains duplicate paths")
        for name in names:
            pure = PurePosixPath(name)
            if pure.is_absolute() or ".." in pure.parts or "\\" in name:
                fail(f"{path.name} contains unsafe path: {name}")
            if pure.suffix.lower() in FORBIDDEN_SUFFIXES or FORBIDDEN_PARTS.intersection(pure.parts):
                fail(f"{path.name} contains test/build content: {name}")

        missing = spec["required"] - names
        if missing:
            fail(f"{path.name} is missing required files: {', '.join(sorted(missing))}")

        try:
            manifest = json.loads(archive.read("MANIFEST.json"))
        except (KeyError, json.JSONDecodeError, UnicodeDecodeError) as exc:
            fail(f"{path.name} has invalid MANIFEST.json: {exc}")

        if manifest.get("product") != spec["product"]:
            fail(f"{path.name} has unexpected product identity: {manifest.get('product')!r}")
        if manifest.get("source_commit") != expected_commit:
            fail(f"{path.name} source_commit does not match {expected_commit}")
        if manifest.get("version") != expected_version:
            fail(f"{path.name} version does not match {expected_version}")
        if manifest.get("architecture") != "Windows x64":
            fail(f"{path.name} is not marked Windows x64")

        if path.name == "vorbis-ffmpeg-x64.zip":
            if manifest.get("ffmpeg_version") != "9.1":
                fail("FFmpeg package is not pinned to version 9.1")
            if not re.fullmatch(r"[0-9a-f]{40}", str(manifest.get("ffmpeg_commit", ""))):
                fail("FFmpeg package does not identify an immutable upstream commit")
            bridge = [name for name in names if name.lower().endswith(".dll") and "ovcm_ffmpeg_bridge" in name.lower()]
            if not bridge:
                fail("FFmpeg package is missing the OVCM bridge DLL")
            bundled = manifest.get("bundled_runtime_dlls")
            if not isinstance(bundled, list) or not bundled:
                fail("FFmpeg manifest has no bundled runtime DLL inventory")
            zip_dlls = {name for name in names if name.lower().endswith(".dll")}
            if set(bundled) != zip_dlls:
                fail("FFmpeg manifest runtime DLL inventory does not exactly match ZIP contents")
            license_entries = [
                item for item in infos
                if item.filename.startswith("licenses/msys2/")
            ]
            if not license_entries or any(item.file_size == 0 for item in license_entries):
                fail("FFmpeg package is missing non-empty bundled MSYS2 runtime license files")

        return manifest


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("directory", type=Path)
    parser.add_argument("--source-commit", required=True)
    parser.add_argument("--version", required=True)
    args = parser.parse_args()

    if not re.fullmatch(r"[0-9a-f]{40}", args.source_commit):
        fail("source commit must be a full 40-character SHA")

    actual = {item.name for item in args.directory.glob("*.zip")}
    expected = set(PACKAGES)
    if actual != expected:
        fail(f"expected exactly {sorted(expected)}, found {sorted(actual)}")

    for filename, spec in PACKAGES.items():
        manifest = inspect_zip(args.directory / filename, spec, args.source_commit, args.version)
        print(
            f"OK {filename}: {manifest['product']} | "
            f"{manifest['architecture']} | {manifest['source_commit']}"
        )
    print("All three release packages have matching source/version metadata and required contents.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
