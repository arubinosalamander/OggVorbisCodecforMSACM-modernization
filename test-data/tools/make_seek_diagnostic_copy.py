#!/usr/bin/env python3
"""Create a duration-normalized diagnostic copy of a canonical OVCM WAV."""
import argparse
import struct
from pathlib import Path

def normalize(data: bytes) -> bytes:
    if len(data) < 12 or data[:4] != b"RIFF" or data[8:12] != b"WAVE":
        raise ValueError("expected RIFF WAVE")
    if struct.unpack_from("<I", data, 4)[0] + 8 != len(data):
        raise ValueError("RIFF size mismatch")
    chunks = {}
    pos = 12
    while pos < len(data):
        if pos + 8 > len(data):
            raise ValueError("truncated chunk header")
        name, size = struct.unpack_from("<4sI", data, pos)
        start = pos + 8
        end = start + size
        if end + (size & 1) > len(data):
            raise ValueError("truncated chunk")
        if name in (b"fmt ", b"fact", b"data"):
            if name in chunks:
                raise ValueError("duplicate required chunk")
            chunks[name] = (start, size)
        pos = end + (size & 1)
    if not all(k in chunks for k in (b"fmt ", b"fact", b"data")):
        raise ValueError("missing fmt, fact or data")
    fmt, fmt_size = chunks[b"fmt "]
    fact, fact_size = chunks[b"fact"]
    _, data_size = chunks[b"data"]
    if fmt_size < 18 or fact_size < 4:
        raise ValueError("short fmt or fact")
    tag, channels, rate = struct.unpack_from("<HHI", data, fmt)
    if tag not in (0x674f, 0x6750, 0x6751, 0x676f, 0x6770, 0x6771):
        raise ValueError("not an OVCM tag")
    samples = struct.unpack_from("<I", data, fact)[0]
    # Plus fixtures have a legacy fact value of 9792; their known corpus
    # duration is 12 seconds, not fact/rate. Do not generalize to other files.
    expected_fact = 9792 if tag in (0x676f, 0x6770, 0x6771) else 529200
    if (channels, rate, samples) != (2, 44100, expected_fact):
        raise ValueError(f"unexpected corpus tuple: {tag:04x}, {channels}, {rate}, {samples}")
    avg = round(data_size / 12)
    if not avg:
        raise ValueError("empty data")
    result = bytearray(data)
    struct.pack_into("<I", result, fmt + 8, avg)
    return bytes(result)

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("source", type=Path)
    p.add_argument("destination", type=Path)
    a = p.parse_args()
    if a.source.resolve() == a.destination.resolve():
        p.error("source and destination must differ")
    result = normalize(a.source.read_bytes())
    a.destination.parent.mkdir(parents=True, exist_ok=True)
    with a.destination.open("xb") as out:
        out.write(result)

if __name__ == "__main__":
    main()
