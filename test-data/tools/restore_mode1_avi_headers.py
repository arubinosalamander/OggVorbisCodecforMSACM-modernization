#!/usr/bin/env python3
"""Restore preserved Mode-1 Vorbis BOS pages to the indexed AVI audio stream.

Some AVI files retain the two Mode-1 Vorbis header pages as unindexed JUNK
chunks inside LIST 'movi'. DirectShow's AVI Splitter does not deliver those
chunks to the audio decoder. This utility makes a separate playable fixture by
renaming those exact chunks to the audio stream chunk ID and adding idx1
entries. It never changes page payloads or the source file.
"""
from __future__ import annotations

import struct
import sys
from pathlib import Path


def read_u32(data: bytearray, pos: int) -> int:
    return struct.unpack_from("<I", data, pos)[0]


def chunks(data: bytearray, start: int, end: int):
    pos = start
    while pos + 8 <= end:
        name = bytes(data[pos:pos + 4])
        size = read_u32(data, pos + 4)
        body = pos + 8
        stop = body + size
        if stop > end:
            raise ValueError(f"{name!r} chunk at {pos} overruns parent")
        yield name, pos, body, size
        pos = stop + (size & 1)
    if pos != end and pos + 1 != end:
        raise ValueError(f"invalid RIFF padding at {pos}, expected {end}")


def find_audio_stream(data: bytearray, hdrl):
    _, _, body, size = hdrl
    stream_index = 0
    for name, _, list_body, list_size in chunks(data, body + 4, body + size):
        if name != b"LIST" or data[list_body:list_body + 4] != b"strl":
            continue
        entries = list(chunks(data, list_body + 4, list_body + list_size))
        strh = next((x for x in entries if x[0] == b"strh"), None)
        strf = next((x for x in entries if x[0] == b"strf"), None)
        if strh and strf and data[strh[2]:strh[2] + 4] == b"auds":
            return stream_index, strh, strf
        stream_index += 1
    raise ValueError("AVI audio stream headers not found")


def page_info(page: bytes):
    if len(page) < 27 or page[:4] != b"OggS" or page[4] != 0:
        raise ValueError("Mode-1 JUNK chunk is not an Ogg version-0 page")
    segments = page[26]
    header_size = 27 + segments
    if len(page) < header_size:
        raise ValueError("truncated Ogg lacing table")
    body_size = sum(page[27:header_size])
    if header_size + body_size != len(page):
        raise ValueError("JUNK chunk does not contain exactly one Ogg page")
    stored_crc = read_u32(bytearray(page), 22)
    crc = 0
    for offset, value in enumerate(page):
        if 22 <= offset < 26:
            value = 0
        crc ^= value << 24
        for _ in range(8):
            crc = ((crc << 1) ^ 0x04C11DB7) & 0xFFFFFFFF if crc & 0x80000000 else (crc << 1) & 0xFFFFFFFF
    if crc != stored_crc:
        raise ValueError("Mode-1 header page has an invalid Ogg CRC")
    serial = read_u32(bytearray(page), 14)
    sequence = read_u32(bytearray(page), 18)
    return page[5], serial, sequence


def restore(source: Path, destination: Path) -> None:
    data = bytearray(source.read_bytes())
    if len(data) < 12 or data[:4] != b"RIFF" or data[8:12] != b"AVI ":
        raise ValueError("input is not RIFF/AVI")
    riff_end = 8 + read_u32(data, 4)
    if riff_end != len(data):
        raise ValueError("RIFF size does not match file size")

    top = list(chunks(data, 12, riff_end))
    hdrl = next((x for x in top if x[0] == b"LIST" and data[x[2]:x[2] + 4] == b"hdrl"), None)
    movi = next((x for x in top if x[0] == b"LIST" and data[x[2]:x[2] + 4] == b"movi"), None)
    idx1 = next((x for x in top if x[0] == b"idx1"), None)
    if not hdrl or not movi or not idx1:
        raise ValueError("AVI must contain hdrl, movi and idx1")
    if idx1[1] < movi[1] + 8 + movi[3]:
        raise ValueError("idx1 must follow movi for safe in-place index expansion")

    stream_index, strh, strf = find_audio_stream(data, hdrl)
    audio_id = f"{stream_index:02d}wb".encode("ascii")
    movi_type_pos = movi[2]
    movi_end = movi[2] + movi[3]
    movi_chunks = list(chunks(data, movi[2] + 4, movi_end))
    junk = [x for x in movi_chunks if x[0] == b"JUNK"]
    audio = [x for x in movi_chunks if x[0] == audio_id]

    if not junk:
        if len(audio) < 2:
            raise ValueError("no preserved Mode-1 header pages found")
        first = page_info(bytes(data[audio[0][2]:audio[0][2] + audio[0][3]]))
        second = page_info(bytes(data[audio[1][2]:audio[1][2] + audio[1][3]]))
        if not (first[0] & 0x02 and first[2] == 0 and second[1] == first[1] and second[2] == 1):
            raise ValueError("already-indexed audio does not begin with the expected BOS/header pages")
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_bytes(data)
        print(f"{destination}: Mode-1 BOS pages were already indexed")
        return

    if len(junk) != 2 or len(audio) < 1:
        raise ValueError(f"expected two preserved JUNK header pages, found {len(junk)}")
    first = page_info(bytes(data[junk[0][2]:junk[0][2] + junk[0][3]]))
    second = page_info(bytes(data[junk[1][2]:junk[1][2] + junk[1][3]]))
    if not (first[0] & 0x02 and first[2] == 0 and
            second[1] == first[1] and second[2] == 1 and
            not (second[0] & 0x02)):
        raise ValueError("preserved JUNK pages are not the expected Mode-1 BOS/sequence-1 headers")

    idx_pos, idx_body, idx_size = idx1[1], idx1[2], idx1[3]
    if idx_size % 16:
        raise ValueError("malformed idx1 size")
    existing = []
    indexed_offsets = set()
    for pos in range(idx_body, idx_body + idx_size, 16):
        entry = bytes(data[pos:pos + 16])
        offset = struct.unpack_from("<I", entry, 8)[0]
        indexed_offsets.add(offset)
        existing.append((offset, entry))

    additions = []
    for _, chunk_pos, _, chunk_size in junk:
        offset = chunk_pos - movi_type_pos
        if offset in indexed_offsets:
            raise ValueError("preserved header chunk unexpectedly already indexed")
        # AVIIF_KEYFRAME; Ogg BOS/header pages are independently restartable
        # initialization data and must be delivered before the first audio page.
        entry = struct.pack("<4sIII", audio_id, 0x10, offset, chunk_size)
        additions.append((offset, entry))
        data[chunk_pos:chunk_pos + 4] = audio_id

    entries = sorted(existing + additions, key=lambda item: item[0])
    new_index = b"".join(entry for _, entry in entries)
    new_chunk = bytearray(data[idx_pos:idx_pos + 8])
    struct.pack_into("<I", new_chunk, 4, len(new_index))
    suffix_start = idx_pos + 8 + idx_size
    suffix = data[suffix_start:]
    data = data[:idx_pos] + new_chunk + new_index + suffix
    struct.pack_into("<I", data, 4, len(data) - 8)

    # The repository's canonical AVI uses a byte clock (dwScale=1 and
    # dwLength=compressed bytes). Add the two newly indexed header pages to
    # the stream length and preserve its original playback duration.
    scale, rate, start, length = struct.unpack_from("<IIII", data, strh[2] + 20)
    if not scale or not rate or not length:
        raise ValueError("invalid AVI audio stream byte clock")
    duration = length * scale / rate
    total_audio_bytes = sum(x[3] for x in audio) + sum(x[3] for x in junk)
    new_rate = max(1, round(total_audio_bytes / duration))
    struct.pack_into("<IIII", data, strh[2] + 20, 1, new_rate, 0, total_audio_bytes)

    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_bytes(data)
    print(f"{destination}: restored {len(additions)} indexed BOS/header pages, "
          f"audio_bytes={total_audio_bytes}, duration={total_audio_bytes / new_rate:.3f}s")


def main() -> int:
    if len(sys.argv) != 3:
        print("usage: restore_mode1_avi_headers.py <input.avi> <output.avi>", file=sys.stderr)
        return 2
    restore(Path(sys.argv[1]), Path(sys.argv[2]))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
