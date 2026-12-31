#!/usr/bin/env python3
"""Validate the three coordinated release ZIPs before publication."""
from __future__ import annotations

import argparse
import gzip
import json
import re
import sys
import tarfile
import zipfile
from pathlib import Path, PurePosixPath

PACKAGES = {
    "vorbis-mf-transform-x64.zip": {
        "required": {
            "vorbis_mf.dll", "vorbis.exe", "interop_wav.exe", "README.txt",
            "install.ps1", "uninstall.ps1", "MANIFEST.json", "NOTICE.txt",
            "LICENSE-project.txt", "licenses/libogg/COPYING", "licenses/libogg/AUTHORS", "licenses/libvorbis/COPYING", "licenses/libvorbis/AUTHORS", "ORIGINAL-VORBIS-ACM-ATTRIBUTION.md",
        },
        "product": "OVCM Media Foundation Transform and CLI",
    },
    "vorbis-directshow-x64.zip": {
        "required": {
            "vorbis_dshow.dll", "vorbis_dshow_asc_s.dll", "README.txt", "install.ps1", "uninstall.ps1",
            "MANIFEST.json", "NOTICE.txt", "LICENSE-project.txt",
            "licenses/libogg/COPYING", "licenses/libogg/AUTHORS", "licenses/libvorbis/COPYING", "licenses/libvorbis/AUTHORS", "ORIGINAL-VORBIS-ACM-ATTRIBUTION.md", "LICENSE-DirectShow-BaseClasses-MIT.txt",
        },
        "product": "OVCM DirectShow filter",
    },
    "ovcm-repair-x64.zip": {
        "required": {
            "ovcm-repair.exe", "README.txt", "MODE1-REPAIR.txt", "MODE3-REPAIR.txt",
            "MANIFEST.json", "NOTICE.txt", "LICENSE-project.txt",
            "licenses/libogg/COPYING", "licenses/libogg/AUTHORS",
            "licenses/libvorbis/COPYING", "licenses/libvorbis/AUTHORS",
            "licenses/upstream-libogg/COPYING", "licenses/upstream-libogg/AUTHORS",
            "licenses/upstream-libvorbis/COPYING", "licenses/upstream-libvorbis/AUTHORS",
            "ORIGINAL-VORBIS-ACM-ATTRIBUTION.md",
        },
        "product": "OVCM Repair utility",
    },
    "ovcm-mode-converter-x64.zip": {
        "required": {
            "mode-converter.exe", "README.txt", "MANIFEST.json", "NOTICE.txt",
            "LICENSE-project.txt", "licenses/libogg/COPYING", "licenses/libogg/AUTHORS",
            "licenses/libvorbis/COPYING", "licenses/libvorbis/AUTHORS",
            "licenses/upstream-libogg/COPYING", "licenses/upstream-libogg/AUTHORS",
            "licenses/upstream-libvorbis/COPYING", "licenses/upstream-libvorbis/AUTHORS",
            "ORIGINAL-VORBIS-ACM-ATTRIBUTION.md",
        },
        "product": "OVCM Mode Converter",
    },
    "vorbis-ffmpeg-x64.zip": {
        "required": {
            "ffmpeg.exe", "ffplay.exe", "ffprobe.exe", "README.txt", "WINDOWS-LIVE-PLAYBACK-TEST.txt", "MANIFEST.json", "NOTICE.txt",
            "LICENSE-project.txt", "licenses/libogg/COPYING", "licenses/libogg/AUTHORS", "licenses/libvorbis/COPYING", "licenses/libvorbis/AUTHORS", "ORIGINAL-VORBIS-ACM-ATTRIBUTION.md",
            "LICENSE-FFmpeg-LGPLv2.1.txt", "FFmpeg-SOURCE.txt",
            "FFmpeg-README.md", "FFmpeg-LICENSE.md", "FFmpeg-CONFIGURE.txt", "FFmpeg-CONFIGURE.log",
            "FFmpeg-FEATURES.txt",
            "FFmpeg-n9.1-source.tar.gz", "FFmpeg-OVCM-M.patch",
            "MSYS2-RUNTIME-LICENSES.txt",
        },
        "product": "OVCM FFmpeg 9.1 integration",
    },
}
FORBIDDEN_SUFFIXES = {
    ".avi", ".wav", ".ogg", ".obj", ".pdb", ".mp4", ".mkv",
    ".flac", ".mp3", ".yuv", ".h264", ".ivf", ".nut", ".m4a", ".raw",
}
ROOT = Path(__file__).resolve().parents[2]
CURRENT_PRODUCT_LEGAL = {
    "LICENSE-project.txt": "docs/legal/current-product/LICENSE",
    "licenses/libogg/COPYING": "docs/legal/current-product/libogg/COPYING",
    "licenses/libogg/AUTHORS": "docs/legal/current-product/libogg/AUTHORS",
    "licenses/libvorbis/COPYING": "docs/legal/current-product/libvorbis/COPYING",
    "licenses/libvorbis/AUTHORS": "docs/legal/current-product/libvorbis/AUTHORS",
    "ORIGINAL-VORBIS-ACM-ATTRIBUTION.md": "docs/legal/current-product/ORIGINAL-VORBIS-ACM-ATTRIBUTION.md",
}
FORBIDDEN_PARTS = {
    "test", "tests", "test-data", "fixtures", "diagnostics", "logs",
    "ffmpeg-src", "build", "build-mf", "build-dshow",
}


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
        info_by_name = {item.filename: item for item in infos}

        for name in names:
            pure = PurePosixPath(name)
            if pure.is_absolute() or ".." in pure.parts or "\\" in name:
                fail(f"{path.name} contains unsafe path: {name}")
            if pure.suffix.lower() in FORBIDDEN_SUFFIXES or FORBIDDEN_PARTS.intersection(pure.parts):
                fail(f"{path.name} contains test/build payload: {name}")

        missing = spec["required"] - names
        if missing:
            fail(f"{path.name} is missing required files: {', '.join(sorted(missing))}")

        for package_name, source_relative in CURRENT_PRODUCT_LEGAL.items():
            expected = (ROOT / source_relative).read_bytes()
            if archive.read(package_name) != expected:
                fail(f"{path.name} {package_name} does not match the current-product legal bundle")

        empty_required = sorted(name for name in spec["required"] if info_by_name[name].file_size == 0)
        if empty_required:
            fail(f"{path.name} contains empty required files: {', '.join(empty_required)}")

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

        notice_text = archive.read("NOTICE.txt").decode("utf-8")
        attribution_text = archive.read("ORIGINAL-VORBIS-ACM-ATTRIBUTION.md").decode("utf-8")
        for required_notice in (
            "modernization of Ogg Vorbis CODEC for MSACM",
            "Copyright (C)2001 H.Mutsuki",
            "provided the contents are not modified",
            "does not name a BSD, MIT, or LGPL license",
        ):
            if required_notice.lower() not in notice_text.lower():
                fail(f"{path.name} NOTICE.txt is missing original vorbis.acm attribution/terms: {required_notice}")
        for required_attribution in (
            "Copyright (C)2001 H.Mutsuki",
            "provided that the contents are not modified",
            "OSI-approved license",
        ):
            if required_attribution.lower() not in attribution_text.lower():
                fail(f"{path.name} original codec attribution file is missing: {required_attribution}")
        if path.name == "vorbis-mf-transform-x64.zip":
            if manifest.get("runtime") != "Microsoft Visual C++ 2015-2022 Redistributable (x64)":
                fail("MFT manifest does not identify the required VC++ x64 runtime")
            if names != spec["required"]:
                fail(f"MFT package has unexpected files: {', '.join(sorted(names - spec['required']))}")

        elif path.name == "vorbis-directshow-x64.zip":
            if manifest.get("runtime") != "Microsoft Visual C++ 2015-2022 Redistributable (x64)":
                fail("DirectShow manifest does not identify the required VC++ x64 runtime")
            if manifest.get("baseclasses_commit") != "434f6002bdf9cf9829406c3ff2b33387982d6168":
                fail("DirectShow manifest does not identify the pinned BaseClasses revision")
            if manifest.get("decoder_variants") != [
                {"dll": "vorbis_dshow.dll", "clsid": "8c6c71a1-9c7b-4f2a-915d-366a2f704311", "mode": "baseline"},
                {"dll": "vorbis_dshow_asc_s.dll", "clsid": "6d4a2f91-3b87-4e12-a56c-718e229d40b3", "mode": "ASC_S"},
            ]:
                fail("DirectShow manifest does not inventory both decoder variants and CLSIDs")
            if names != spec["required"]:
                fail(f"DirectShow package has unexpected files: {', '.join(sorted(names - spec['required']))}")

        elif path.name == "ovcm-mode-converter-x64.zip":
            if manifest.get("runtime") != "Microsoft Visual C++ 2015-2022 Redistributable (x64)":
                fail("Mode Converter manifest does not identify the required VC++ x64 runtime")
            expected_directions = [
                "mode1-to-mode2", "mode1-to-mode3", "mode2-to-mode1",
                "mode2-to-mode3", "mode3-to-mode1", "mode3-to-mode2",
            ]
            if manifest.get("conversion_directions") != expected_directions:
                fail("Mode Converter manifest does not identify all six conversion directions")
            if manifest.get("profile_tables") != ["ACM/V1", "upstream V2"]:
                fail("Mode Converter manifest does not identify both profile tables")
            if manifest.get("compressed_audio_reencoded") is not False:
                fail("Mode Converter must explicitly state that compressed audio is not re-encoded")
            if names != spec["required"]:
                fail(f"Mode Converter package has unexpected files: {', '.join(sorted(names - spec['required']))}")
            upstream_legal = {
                "licenses/upstream-libogg/COPYING": "upstream/libogg/COPYING",
                "licenses/upstream-libogg/AUTHORS": "upstream/libogg/AUTHORS",
                "licenses/upstream-libvorbis/COPYING": "upstream/libvorbis/COPYING",
                "licenses/upstream-libvorbis/AUTHORS": "upstream/libvorbis/AUTHORS",
            }
            for package_name, source_relative in upstream_legal.items():
                packaged = archive.read(package_name)
                source = (ROOT / source_relative).read_bytes()
                canonical_packaged = packaged.replace(b"\\r\\n", b"\\n").replace(b"\\r", b"\\n")
                canonical_source = source.replace(b"\\r\\n", b"\\n").replace(b"\\r", b"\\n")
                if canonical_packaged != canonical_source:
                    fail(f"Mode Converter package {package_name} differs from bundled upstream source")
        elif path.name == "ovcm-repair-x64.zip":
            if manifest.get("runtime") != "Microsoft Visual C++ 2015-2022 Redistributable (x64)":
                fail("Repair manifest does not identify the required VC++ x64 runtime")
            if manifest.get("repair_modes") != ["mode1-to-mode2", "mode3-to-mode2"]:
                fail("Repair manifest does not identify both supported repair paths")
            if manifest.get("mode3_profile_tables") != ["ACM/V1", "upstream V2"]:
                fail("Repair manifest does not identify both enabled Mode 3 profile providers")
            if manifest.get("compressed_audio_reencoded") is not False:
                fail("Repair package must explicitly state that compressed audio is not re-encoded")
            if manifest.get("experimental_converter_included") is not False:
                fail("Experimental Mode converter must not be included in the Repair package")
            if names != spec["required"]:
                fail(f"Repair package has unexpected files: {', '.join(sorted(names - spec['required']))}")
            upstream_legal = {
                "licenses/upstream-libogg/COPYING": "upstream/libogg/COPYING",
                "licenses/upstream-libogg/AUTHORS": "upstream/libogg/AUTHORS",
                "licenses/upstream-libvorbis/COPYING": "upstream/libvorbis/COPYING",
                "licenses/upstream-libvorbis/AUTHORS": "upstream/libvorbis/AUTHORS",
            }
            for package_name, source_relative in upstream_legal.items():
                packaged = archive.read(package_name)
                source = (ROOT / source_relative).read_bytes()
                # Windows PowerShell staging may preserve CRLF while the Git
                # checkout/source tree is LF. License text is line-ending
                # agnostic; compare canonical LF bytes without weakening any
                # other content check.
                canonical_packaged = packaged.replace(b"\\r\\n", b"\\n").replace(b"\\r", b"\\n")
                canonical_source = source.replace(b"\\r\\n", b"\\n").replace(b"\\r", b"\\n")
                if canonical_packaged != canonical_source:
                    fail(
                        f"Repair package {package_name} differs from bundled upstream source "
                        f"beyond line endings (package={len(packaged)} bytes, source={len(source)} bytes)"
                    )
        else:
            if manifest.get("ffmpeg_version") != "9.1":
                fail("FFmpeg package is not pinned to version 9.1")
            if manifest.get("ffmpeg_linkage") != "shared":
                fail("FFmpeg package must use replaceable shared-library linking")
            if manifest.get("feature_profile") != "upstream-default-without-gpl-or-nonfree":
                fail("FFmpeg package must retain upstream default features (excluding GPL/nonfree components)")
            if manifest.get("feature_policy") != "FFmpeg configure defaults; optional components enabled when detected":
                fail("FFmpeg package feature policy is missing or unexpected")
            if manifest.get("executables") != ["ffmpeg.exe", "ffplay.exe", "ffprobe.exe"]:
                fail("FFmpeg package executable inventory must include ffmpeg, ffplay, and ffprobe")
            if manifest.get("ffplay_audio_backend") != "SDL2":
                fail("FFplay package does not identify its SDL2 audio backend")
            if manifest.get("ffplay_windows_audio_drivers") != ["wasapi", "directsound"]:
                fail("FFplay package does not declare the required Windows SDL2 audio drivers")
            if manifest.get("capture_input_devices") != ["dshow"]:
                fail("FFmpeg package does not identify its DirectShow capture input")
            if manifest.get("network_protocols") != ["http", "https", "tcp", "udp", "rtp", "tls"]:
                fail("FFmpeg package does not declare the required live network protocols")
            if manifest.get("live_demuxers") != ["rtsp", "sdp", "rtp", "ogg"]:
                fail("FFmpeg package does not declare the required live stream demuxers")
            if manifest.get("native_audio_output_devices") != []:
                fail("FFmpeg package must accurately report that upstream FFmpeg 9.1 has no Windows native audio outdev")
            expected_ffmpeg_commit = "74e4393595cf2b5857f0da925c4e0dd74ea306e5"
            if manifest.get("ffmpeg_commit") != expected_ffmpeg_commit:
                fail("FFmpeg manifest does not match the approved immutable 9.1 source commit")
            source_info = archive.read("FFmpeg-SOURCE.txt").decode("utf-8")
            if "FFmpeg version: 9.1" not in source_info:
                fail("FFmpeg source attribution does not identify version 9.1")
            if f"Immutable upstream commit: {expected_ffmpeg_commit}" not in source_info:
                fail("FFmpeg source attribution does not match the approved immutable commit")

            dlls = {name for name in names if name.lower().endswith(".dll")}
            if not any("ovcm_ffmpeg_bridge" in name.lower() for name in dlls):
                fail("FFmpeg package is missing the OVCM bridge DLL")
            for library in ("avcodec-63.dll", "avformat-63.dll", "avutil-61.dll",
                            "avdevice-63.dll", "avfilter-12.dll", "swresample-7.dll",
                            "swscale-10.dll"):
                if library not in dlls:
                    fail(f"FFmpeg package is missing required shared library: {library}")
            configure_recipe = archive.read("FFmpeg-CONFIGURE.txt").decode("utf-8")
            if not configure_recipe.startswith("./configure ") or "--enable-shared" not in configure_recipe or "--disable-static" not in configure_recipe:
                fail("FFmpeg configure recipe is missing or does not specify shared-only linking")
            if "--disable-everything" in configure_recipe:
                fail("FFmpeg product configure recipe disables upstream default components")
            if "--enable-decoder=ovcm" not in configure_recipe or "--enable-encoder=ovcm" not in configure_recipe:
                fail("FFmpeg product configure recipe does not enable both OVCM directions")
            configure_log = archive.read("FFmpeg-CONFIGURE.log")
            if b"--enable-shared" not in configure_log or b"--disable-static" not in configure_log:
                fail("FFmpeg configure output does not confirm shared-only linking")
            if b"--disable-everything" in configure_log:
                fail("FFmpeg configure log shows that upstream default components were disabled")
            feature_inventory = archive.read("FFmpeg-FEATURES.txt").decode("utf-8", errors="replace")
            for feature in ("h264", "aac", "matroska", "mp4", "scale", "aresample", "http", "https", "ovcm"):
                if feature.lower() not in feature_inventory.lower():
                    fail(f"FFmpeg feature inventory is missing expected upstream capability: {feature}")
            if info_by_name["FFmpeg-n9.1-source.tar.gz"].file_size < 1_000_000:
                fail("FFmpeg corresponding-source archive is unexpectedly small")
            # Check gzip integrity and the source inventory without extracting.
            try:
                with archive.open("FFmpeg-n9.1-source.tar.gz") as source:
                    with gzip.GzipFile(fileobj=source) as compressed:
                        while compressed.read(1024 * 1024):
                            pass
                with archive.open("FFmpeg-n9.1-source.tar.gz") as source:
                    with tarfile.open(fileobj=source, mode="r|gz") as source_tar:
                        source_files = set()
                        for member in source_tar:
                            name = member.name.removeprefix("./")
                            if name.startswith("/") or ".." in PurePosixPath(name).parts:
                                fail(f"unsafe corresponding-source path: {member.name}")
                            if member.isfile():
                                source_files.add(name)
                        required_source = {
                            "configure", "COPYING.LGPLv2.1", "libavcodec/avcodec.h",
                            "libavformat/avformat.h", "libavutil/avutil.h",
                        }
                        if not required_source <= source_files:
                            fail("FFmpeg corresponding-source archive lacks: "
                                 + ", ".join(sorted(required_source - source_files)))
            except (OSError, EOFError, tarfile.TarError) as exc:
                fail(f"invalid FFmpeg corresponding-source archive: {exc}")
            notice = archive.read("NOTICE.txt").decode("utf-8")
            if "GNU Lesser General Public License (LGPL) v2.1" not in notice:
                fail("FFmpeg package NOTICE lacks a prominent LGPL v2.1 notice")
            if "replaceable DLLs" not in notice:
                fail("FFmpeg package NOTICE does not identify shared-library linking")
            bundled = manifest.get("bundled_runtime_dlls")
            if not isinstance(bundled, list) or not bundled:
                fail("FFmpeg manifest has no bundled runtime DLL inventory")
            if set(bundled) != dlls:
                fail("FFmpeg manifest runtime DLL inventory does not exactly match ZIP contents")

            root_files = {name for name in names if "/" not in name}
            expected_root_files = {
                name for name in spec["required"] if "/" not in name
            } | dlls
            if root_files != expected_root_files:
                unexpected = sorted(root_files - expected_root_files)
                missing_root = sorted(expected_root_files - root_files)
                fail(
                    "FFmpeg package root-file inventory mismatch: "
                    f"unexpected={unexpected}, missing={missing_root}"
                )
            nested = names - root_files
            expected_nested = {
                name for name in spec["required"] if "/" in name
            }
            unexpected_nested = sorted(
                name for name in nested
                if name not in expected_nested
                and not name.startswith("licenses/msys2/")
            )
            if unexpected_nested:
                fail(
                    "FFmpeg package contains unexpected nested files: "
                    + ", ".join(unexpected_nested)
                )

            license_entries = [
                item for item in infos
                if item.filename.startswith("licenses/msys2/")
            ]
            if not license_entries or any(item.file_size == 0 for item in license_entries):
                fail("FFmpeg package is missing non-empty bundled MSYS2 runtime license files")
            if info_by_name["MSYS2-RUNTIME-LICENSES.txt"].file_size == 0:
                fail("FFmpeg package runtime license inventory is empty")
            runtime_inventory = archive.read("MSYS2-RUNTIME-LICENSES.txt").decode("utf-8")
            ffmpeg_library_prefixes = (
                "avcodec", "avdevice", "avfilter", "avformat", "avutil",
                "swresample", "swscale",
            )
            runtime_dlls = {
                name for name in dlls
                if "ovcm_ffmpeg_bridge" not in name.lower()
                and not name.lower().startswith(ffmpeg_library_prefixes)
            }
            if not runtime_dlls:
                fail("FFmpeg package contains no redistributable runtime DLLs")
            missing_inventory = sorted(
                name for name in runtime_dlls if f"DLL: {name}" not in runtime_inventory
            )
            if missing_inventory:
                fail(
                    "FFmpeg runtime DLLs are missing package/license inventory entries: "
                    + ", ".join(missing_inventory)
                )
            # Match every runtime DLL to a package with bundled license text.
            records = re.split(r"(?m)^DLL: ", runtime_inventory)
            package_by_dll = {}
            for record in records[1:]:
                lines = record.splitlines()
                if not lines:
                    continue
                package = next((line.removeprefix("Package: ").strip()
                                for line in lines[1:] if line.startswith("Package: ")), None)
                if not package or not re.fullmatch(r"[A-Za-z0-9@._+-]+", package):
                    fail(f"invalid runtime package inventory for {lines[0]}")
                if lines[0] in package_by_dll:
                    fail(f"duplicate runtime inventory entry: {lines[0]}")
                package_by_dll[lines[0]] = package
            for dll in runtime_dlls:
                package = package_by_dll.get(dll)
                prefix = f"licenses/msys2/{package}/"
                if not package or not any(item.filename.startswith(prefix) for item in license_entries):
                    fail(f"no bundled license text for runtime DLL: {dll}")

        return manifest


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("directory", type=Path)
    parser.add_argument("--source-commit", required=True)
    parser.add_argument("--version", required=True)
    parser.add_argument(
        "--packages",
        nargs="+",
        choices=("mft", "directshow", "ffmpeg", "repair", "converter"),
        default=("mft", "directshow", "ffmpeg", "repair", "converter"),
        help="validate only the selected component packages (default: all four)",
    )
    args = parser.parse_args()

    if not re.fullmatch(r"[0-9a-f]{40}", args.source_commit):
        fail("source commit must be a full 40-character SHA")

    package_filenames = {
        "mft": "vorbis-mf-transform-x64.zip",
        "directshow": "vorbis-directshow-x64.zip",
        "ffmpeg": "vorbis-ffmpeg-x64.zip",
        "repair": "ovcm-repair-x64.zip",
        "converter": "ovcm-mode-converter-x64.zip",
    }
    selected = {package_filenames[name] for name in args.packages}
    actual = {item.name for item in args.directory.glob("*.zip")}
    if actual != selected:
        fail(f"expected exactly {sorted(selected)}, found {sorted(actual)}")

    for filename in sorted(selected):
        spec = PACKAGES[filename]
        manifest = inspect_zip(args.directory / filename, spec, args.source_commit, args.version)
        print(
            f"OK {filename}: {manifest['product']} | "
            f"{manifest['architecture']} | {manifest['source_commit']}"
        )
    print(f"All {len(selected)} selected release package(s) have matching source/version metadata and required contents.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
