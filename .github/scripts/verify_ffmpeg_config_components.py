#!/usr/bin/env python3
"""Validate FFmpeg product feature policy and component names."""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument("source", type=Path)
default_workflow = next(
    (
        candidate
        for candidate in (
            Path(".github/workflows/product-release.yml"),
            Path(".github/workflows/release.yml"),
        )
        if candidate.is_file()
    ),
    Path(".github/workflows/release.yml"),
)
parser.add_argument("--workflow", type=Path, default=default_workflow)
parser.add_argument(
    "--profile",
    choices=("product", "test"),
    default="product",
    help="product enforces upstream-default feature policy; test allows minimal CI profiles",
)
args = parser.parse_args()

source = args.source
workflow = args.workflow.read_text(encoding="utf-8")

command = re.search(
    r"(?ms)^\s*\./configure\s+(.*?)^\s*--extra-libs=",
    workflow,
)
if not command:
    raise SystemExit("Could not locate the portable FFmpeg configure command")

if args.profile == "product":
    # The distributable product profile must retain FFmpeg's upstream
    # component defaults. The focused CI test profile may use --disable-everything.
    product_args = command.group(1).split()
    allowed_disables = {
        "--disable-gpl",
        "--disable-nonfree",
        "--disable-doc",
        "--disable-static",
    }
    unexpected_disables = sorted(
        arg for arg in product_args
        if arg.startswith("--disable-") and arg not in allowed_disables
    )
    if unexpected_disables:
        print(
            "Product FFmpeg build must preserve upstream component defaults; "
            "unexpected feature disable(s): " + ", ".join(unexpected_disables),
            file=sys.stderr,
        )
        raise SystemExit(1)
    for required in (
        "--enable-shared",
        "--enable-network",
        "--enable-avdevice",
        "--enable-ffmpeg",
        "--enable-ffplay",
        "--enable-ffprobe",
        "--enable-decoder=ovcm",
        "--enable-encoder=ovcm",
    ):
        if required not in product_args:
            raise SystemExit(f"Product FFmpeg build is missing required option: {required}")

configure_text = (source / "configure").read_text(encoding="utf-8")
filter_parser_pattern = r"extern[[:space:]]\{1,\}const FFFilter"
if configure_text.count(filter_parser_pattern) != 2:
    print("FFmpeg configure filter registration parser spacing patch is missing", file=sys.stderr)
    raise SystemExit(1)

configured = {}
for kind, name in re.findall(
    r"--enable-(decoder|encoder|demuxer|muxer|protocol|indev|outdev|filter)=([A-Za-z0-9_]+)",
    command.group(1),
):
    configured.setdefault(kind, set()).add(name)

def declarations(path: str, pattern: str) -> set[str]:
    text = (source / path).read_text(encoding="utf-8")
    return set(re.findall(pattern, text, flags=re.MULTILINE))

available = {
    "decoder": declarations("libavcodec/allcodecs.c", r"^extern const FFCodec ff_([A-Za-z0-9_]+)_decoder;"),
    "encoder": declarations("libavcodec/allcodecs.c", r"^extern const FFCodec ff_([A-Za-z0-9_]+)_encoder;"),
    "demuxer": declarations("libavformat/allformats.c", r"^extern const FFInputFormat\s+ff_([A-Za-z0-9_]+)_demuxer;"),
    "muxer": declarations("libavformat/allformats.c", r"^extern const FFOutputFormat\s+ff_([A-Za-z0-9_]+)_muxer;"),
    "protocol": declarations("libavformat/protocols.c", r"^extern const URLProtocol ff_([A-Za-z0-9_]+)_protocol;"),
    "indev": declarations("libavdevice/alldevices.c", r"^extern const FFInputFormat\s+ff_([A-Za-z0-9_]+)_demuxer;"),
    "outdev": declarations("libavdevice/alldevices.c", r"^extern const FFOutputFormat\s+ff_([A-Za-z0-9_]+)_muxer;"),
    # FFmpeg's configure script intentionally maps source/sink pairs such as
    # abuffer/abuffersink to one component name (abuffer).
    "filter": declarations("libavfilter/allfilters.c", r"^extern\s+const FFFilter ff_[avfsinkrc]{2,5}_([A-Za-z0-9_]+);"),
}

failed = False
for kind, names in sorted(configured.items()):
    unknown = sorted(names - available[kind])
    if unknown:
        print(f"Unknown FFmpeg {kind} component(s): {', '.join(unknown)}", file=sys.stderr)
        failed = True
    else:
        print(f"OK {kind}: {', '.join(sorted(names))}")

if failed:
    raise SystemExit(1)

print("All portable FFmpeg component names exist in the pinned source tree.")
