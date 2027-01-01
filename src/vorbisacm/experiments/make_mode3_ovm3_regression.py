#!/usr/bin/env python3
"""Create a Mode 3 WAVE whose byte clock differs from its OVM3 profile selector."""
from __future__ import annotations

import argparse
import struct
from pathlib import Path

PROFILE_BYTES_PER_SECOND = {
    (48000, 2): (8000, 10000, 12000, 14000, 16000, 20000, 24000, 30000, 32000, 43750, 56250),
    (48000, 1): (6000, 8000, 9000, 10000, 11000, 12000, 14000, 16000, 18000, 24000, 32000),
    (44100, 2): (8000, 10000, 12000, 14000, 16000, 20000, 24000, 30000, 32000, 43750, 56250),
    (44100, 1): (6000, 8000, 9000, 10000, 11000, 12000, 14000, 16000, 18000, 24000, 32000),
    (22050, 2): (7000, 9000, 10000, 11000, 12000, 14000, 18000, 22000, 24000, 32000, 40000),
    (22050, 1): (4500, 5250, 6000, 6500, 7000, 8000, 10000, 11000, 12000, 16000, 21000),
    (11025, 2): (4500, 5500, 6250, 6500, 7000, 8000, 10000, 12000, 14000, 18000, 21000),
    (11025, 1): (2750, 3250, 3500, 3750, 4000, 4250, 5000, 6000, 7000, 9000, 11000),
}


def chunks(data: bytes):
    if len(data) < 12 or data[:4] != b"RIFF" or data[8:12] != b"WAVE":
        raise ValueError("input is not RIFF/WAVE")
    pos = 12
    while pos + 8 <= len(data):
        tag = data[pos:pos + 4]
        size = struct.unpack_from("<I", data, pos + 4)[0]
        end = pos + 8 + size
        if end > len(data):
            raise ValueError(f"truncated {tag!r} chunk")
        payload = data[pos + 8:end]
        yield tag, payload
        pos = end + (size & 1)
    if pos != len(data):
        raise ValueError("invalid trailing RIFF bytes")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()

    original = args.input.read_bytes()
    parts = list(chunks(original))
    fmt_indices = [i for i, (tag, _) in enumerate(parts) if tag == b"fmt "]
    if len(fmt_indices) != 1:
        raise ValueError("expected exactly one fmt chunk")
    index = fmt_indices[0]
    fmt = bytearray(parts[index][1])
    if len(fmt) < 26:
        raise ValueError("Mode 3 fmt chunk is too short")
    tag, channels, rate, profile_avg = struct.unpack_from("<HHII", fmt, 0)
    cb_size = struct.unpack_from("<H", fmt, 16)[0]
    if tag != 0x6751:
        raise ValueError(f"expected Mode 3 tag 0x6751, got 0x{tag:04x}")
    if cb_size < 8 or len(fmt) < 18 + cb_size:
        raise ValueError("Mode 3 fmt chunk lacks the two legacy version DWORDs")
    extra = bytes(fmt[18:18 + cb_size])
    if extra[:8] == b"\0" * 8:
        raise ValueError("legacy version metadata is unexpectedly empty")

    profiles = PROFILE_BYTES_PER_SECOND.get((rate, channels))
    if profiles is None:
        raise ValueError(f"unsupported profile tuple: {rate} Hz / {channels} ch")
    byte_clock = max(profiles, key=lambda value: abs(value - profile_avg))
    if byte_clock == profile_avg:
        raise ValueError("could not select a byte clock distinct from profile average")

    # Keep the original ACM version fields, append OVM3 + the authoritative
    # profile average, and deliberately move nAvgBytesPerSec to another profile.
    new_extra = extra[:8] + b"OVM3" + struct.pack("<I", profile_avg)
    new_fmt = bytearray(fmt[:18])
    struct.pack_into("<I", new_fmt, 8, byte_clock)
    struct.pack_into("<H", new_fmt, 16, len(new_extra))
    new_fmt.extend(new_extra)
    parts[index] = (b"fmt ", bytes(new_fmt))

    body = bytearray(b"WAVE")
    for chunk_tag, payload in parts:
        body.extend(chunk_tag)
        body.extend(struct.pack("<I", len(payload)))
        body.extend(payload)
        if len(payload) & 1:
            body.append(0)
    output = bytearray(b"RIFF" + struct.pack("<I", len(body)) + body)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(output)
    print(f"tag=0x{tag:04x} profile_avg={profile_avg} byte_clock={byte_clock} cbSize={len(new_extra)}")


if __name__ == "__main__":
    main()
