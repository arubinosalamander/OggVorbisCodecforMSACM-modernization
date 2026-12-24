#!/usr/bin/env python3
"""Reject misspelled FFmpeg --enable-<component> names before configure runs."""
from __future__ import annotations

import re
import sys
from pathlib import Path

source = Path(sys.argv[1])
workflow = Path(".github/workflows/release.yml").read_text(encoding="utf-8")

command = re.search(
    r"(?ms)^\s*\./configure\s+(.*?)^\s*--extra-libs=",
    workflow,
)
if not command:
    raise SystemExit("Could not locate the portable FFmpeg configure command")

configured = {
    kind: set(names)
    for kind, names in re.findall(
        r"--enable-(decoder|encoder|demuxer|muxer|protocol|indev|outdev|filter)=([A-Za-z0-9_]+)",
        command.group(1),
    )
}
# The comprehension above is grouped by name; rebuild the expected sets explicitly.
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
