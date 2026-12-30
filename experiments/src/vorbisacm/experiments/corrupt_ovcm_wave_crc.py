#!/usr/bin/env python3
"""Flip one CRC byte on a middle audio page in an OVCM RIFF/WAVE file."""
from __future__ import annotations

import argparse
import struct
from pathlib import Path


UNKNOWN_GRANULE = 0xFFFFFFFFFFFFFFFF


def parse_data_chunk(data: bytes) -> tuple[int, int]:
    if len(data) < 12 or data[:4] != b"RIFF" or data[8:12] != b"WAVE":
        raise ValueError("input must be a RIFF/WAVE file")
    riff_end = min(len(data), struct.unpack_from("<I", data, 4)[0] + 8)
    pos = 12
    while pos + 8 <= riff_end:
        chunk_id = data[pos:pos + 4]
        size = struct.unpack_from("<I", data, pos + 4)[0]
        body = pos + 8
        end = body + size
        if end > riff_end:
            raise ValueError(f"truncated WAVE chunk {chunk_id!r}")
        if chunk_id == b"data":
            if size <= 0:
                raise ValueError("WAVE data chunk is empty")
            return body, end
        pos = end + (size & 1)
    raise ValueError("WAVE data chunk not found")


def ogg_page_size(data: bytes, pos: int, end: int) -> int:
    if pos + 27 > end or data[pos:pos + 4] != b"OggS":
        raise ValueError(f"invalid Ogg page boundary at byte {pos}")
    segments = data[pos + 26]
    table_end = pos + 27 + segments
    if table_end > end:
        raise ValueError("truncated Ogg lacing table")
    body_size = sum(data[pos + 27:table_end])
    size = 27 + segments + body_size
    if pos + size > end:
        raise ValueError("truncated Ogg page body")
    return size


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--target-fraction", type=float, default=0.5)
    args = parser.parse_args()
    if not 0.1 <= args.target_fraction <= 0.9:
        raise ValueError("target fraction must be in the range 0.1..0.9")

    source = args.input.read_bytes()
    data_start, data_end = parse_data_chunk(source)
    pages: list[tuple[int, int, int, int]] = []
    final_granule = None
    pos = data_start
    while pos < data_end:
        size = ogg_page_size(source, pos, data_end)
        serial = struct.unpack_from("<I", source, pos + 14)[0]
        granule = struct.unpack_from("<Q", source, pos + 6)[0]
        sequence = struct.unpack_from("<I", source, pos + 18)[0]
        flags = source[pos + 5]
        if serial == 0:
            pages.append((pos, granule, sequence, flags))
            if flags & 0x04:
                final_granule = granule
        pos += size

    if final_granule is None or final_granule <= 0:
        raise ValueError("audio EOS granule not found in Ogg data")
    target_granule = int(final_granule * args.target_fraction)
    candidates = [
        page for page in pages
        if page[1] != UNKNOWN_GRANULE
        and page[1] >= target_granule
        and page[1] < final_granule
        and not (page[3] & 0x04)
    ]
    if not candidates:
        raise ValueError(
            f"no non-EOS audio page reaches target granule {target_granule} "
            f"(final granule {final_granule})"
        )

    page_offset, granule, sequence, _flags = candidates[0]
    output = bytearray(source)
    crc_offset = page_offset + 22
    old_crc = bytes(output[crc_offset:crc_offset + 4])
    output[crc_offset] ^= 0x01
    new_crc = bytes(output[crc_offset:crc_offset + 4])
    if old_crc == new_crc:
        raise AssertionError("CRC mutation did not change the stored checksum")

    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(output)
    print(
        f"PASS corrupted_crc_byte page_sequence={sequence} granule={granule} "
        f"target_granule={target_granule} final_granule={final_granule} "
        f"stored_crc={old_crc.hex()}->{new_crc.hex()} output={args.output}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
