#!/usr/bin/env python3
"""Create a valid RIFF/WAVE file whose Ogg payload ends before a chosen audio granule."""
from __future__ import annotations

import argparse
import struct
from pathlib import Path


def parse_chunks(data: bytes) -> tuple[int, int, int]:
    if len(data) < 12 or data[:4] != b"RIFF" or data[8:12] != b"WAVE":
        raise ValueError("input must be a RIFF/WAVE file")
    pos = 12
    data_start = data_size_offset = data_size = -1
    riff_end = min(len(data), struct.unpack_from("<I", data, 4)[0] + 8)
    while pos + 8 <= riff_end:
        chunk_id = data[pos:pos + 4]
        size = struct.unpack_from("<I", data, pos + 4)[0]
        body = pos + 8
        end = body + size
        if end > riff_end:
            raise ValueError(f"truncated WAVE chunk {chunk_id!r}")
        if chunk_id == b"data":
            data_start, data_size_offset, data_size = body, pos + 4, size
            break
        pos = end + (size & 1)
    if data_start < 0 or data_size <= 0:
        raise ValueError("WAVE data chunk not found")
    return data_start, data_size_offset, data_size


def page_size(data: bytes, pos: int, end: int) -> int:
    if pos + 27 > end or data[pos:pos + 4] != b"OggS":
        raise ValueError("invalid Ogg page boundary")
    segments = data[pos + 26]
    table_end = pos + 27 + segments
    if table_end > end:
        raise ValueError("truncated Ogg lacing table")
    body = sum(data[pos + 27:table_end])
    size = 27 + segments + body
    if pos + size > end:
        raise ValueError("truncated Ogg page body")
    return size


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--target-fraction", type=float, default=0.8)
    args = parser.parse_args()
    if not 0.2 <= args.target_fraction <= 0.95:
        raise ValueError("target fraction must be in the range 0.2..0.95")

    source = args.input.read_bytes()
    data_start, data_size_offset, data_size = parse_chunks(source)
    data_end = data_start + data_size

    audio_pages: list[tuple[int, int, int]] = []
    frames = 0
    pos = data_start
    while pos < data_end:
        size = page_size(source, pos, data_end)
        serial = struct.unpack_from("<I", source, pos + 14)[0]
        granule = struct.unpack_from("<Q", source, pos + 6)[0]
        sequence = struct.unpack_from("<I", source, pos + 18)[0]
        flags = source[pos + 5]
        if serial == 0:
            audio_pages.append((pos, granule, sequence))
            if flags & 0x04:
                frames = granule
        pos += size

    if frames <= 0:
        raise ValueError("audio EOS granule not found in Ogg data")
    target_granule = int(frames * args.target_fraction)
    cut_at = -1
    cut_sequence = -1
    retained_audio_pages = 0
    for page_offset, granule, sequence in audio_pages:
        if granule != 0xFFFFFFFFFFFFFFFF and granule >= target_granule:
            cut_at = page_offset
            cut_sequence = sequence
            break
        retained_audio_pages += 1

    if cut_at < 0 or retained_audio_pages < 3:
        raise ValueError(
            f"could not find an audio page at target granule {target_granule}; "
            f"retained_audio_pages={retained_audio_pages}, total_audio_pages={len(audio_pages)}"
        )

    new_payload_size = cut_at - data_start
    output = bytearray(source[:cut_at])
    if new_payload_size & 1:
        output.append(0)
    struct.pack_into("<I", output, data_size_offset, new_payload_size)
    struct.pack_into("<I", output, 4, len(output) - 8)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(output)
    print(
        f"PASS frames={frames} target_granule={target_granule} "
        f"retained_audio_pages={retained_audio_pages} cut_before_sequence={cut_sequence} "
        f"data_bytes={new_payload_size} output={args.output}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
