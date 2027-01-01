#!/usr/bin/env python3
"""Repair canonical AVI stream headers and restore indexed Mode-1 Vorbis headers."""
from __future__ import annotations
import struct
import sys
from pathlib import Path

TAGS = ("674f", "6750", "6751", "676f", "6770", "6771")

def chunks(data: bytearray, start: int, end: int):
    result = []
    pos = start
    while pos + 8 <= end:
        name = bytes(data[pos:pos+4])
        size = struct.unpack_from("<I", data, pos+4)[0]
        body = pos + 8
        stop = body + size
        if stop > end:
            raise ValueError(f"{name!r} chunk overruns its parent")
        result.append((name, pos, body, size))
        pos = stop + (size & 1)
    if pos != end and pos + 1 != end:
        raise ValueError(f"invalid RIFF padding at {pos}, expected {end}")
    return result

def repair(path: Path, wave_path: Path, tag: str) -> None:
    data = bytearray(path.read_bytes())
    if data[:4] != b"RIFF" or data[8:12] != b"AVI ":
        raise ValueError(f"{path}: not RIFF AVI")
    riff_end = 8 + struct.unpack_from("<I", data, 4)[0]
    if riff_end != len(data):
        raise ValueError(f"{path}: RIFF size mismatch")

    top = chunks(data, 12, riff_end)
    hdrl = next((x for x in top if x[0] == b"LIST" and data[x[2]:x[2]+4] == b"hdrl"), None)
    movi = next((x for x in top if x[0] == b"LIST" and data[x[2]:x[2]+4] == b"movi"), None)
    idx1 = next((x for x in top if x[0] == b"idx1"), None)
    if not hdrl or not movi or not idx1:
        raise ValueError(f"{path}: missing hdrl, movi, or idx1")

    strh = strf = None
    for name, pos, body, size in chunks(data, hdrl[2]+4, hdrl[2]+hdrl[3]):
        if name != b"LIST" or data[body:body+4] != b"strl":
            continue
        stream_chunks = chunks(data, body+4, body+size)
        sh = next((x for x in stream_chunks if x[0] == b"strh"), None)
        sf = next((x for x in stream_chunks if x[0] == b"strf"), None)
        if sh and data[sh[2]:sh[2]+4] == b"auds":
            strh, strf = sh, sf
            break
    if not strh or not strf or strf[3] < 18 or strh[3] < 56:
        raise ValueError(f"{path}: missing/short audio stream headers")

    movi_chunks = chunks(data, movi[2]+4, movi[2]+movi[3])
    junk = [x for x in movi_chunks if x[0] == b"JUNK"]
    audio = [x for x in movi_chunks if x[0][2:4] == b"wb"]
    header_chunks = []
    if tag == "674f":
        if len(junk) not in (0, 2):
            raise ValueError(f"{path}: expected either two preserved Mode-1 headers or an already repaired stream")
        if junk:
            header_chunks = junk
            if any(data[x[2]:x[2]+4] != b"OggS" for x in junk):
                raise ValueError(f"{path}: Mode-1 JUNK chunks do not contain Ogg pages")
        else:
            if len(audio) < 3 or any(data[x[2]:x[2]+4] != b"OggS" for x in audio[:2]):
                raise ValueError(f"{path}: expected two leading Mode-1 Ogg header pages")
            header_chunks = audio[:2]
            for _, pos, _, _ in header_chunks:
                data[pos:pos+4] = b"JUNK"
        header_positions = {x[1] for x in header_chunks}
        kept_entries = []
        idx_pos, idx_body, idx_size = idx1[1], idx1[2], idx1[3]
        if idx_size % 16:
            raise ValueError(f"{path}: malformed idx1")
        removed = 0
        for pos in range(idx_body, idx_body+idx_size, 16):
            entry = bytes(data[pos:pos+16])
            offset = struct.unpack_from("<I", entry, 8)[0]
            absolute = movi[2] + offset
            if entry[0:4][2:4] == b"wb" and absolute in header_positions:
                removed += 1
                continue
            kept_entries.append((offset, entry))
        if removed or len(junk) == 0:
            kept_entries.sort(key=lambda item: item[0])
            new_index = b"".join(entry for _, entry in kept_entries)
            new_chunk_header = bytearray(data[idx_pos:idx_pos+8])
            struct.pack_into("<I", new_chunk_header, 4, len(new_index))
            suffix = data[idx_pos+8+idx_size:]
            data = data[:idx_pos] + new_chunk_header + new_index + suffix
            struct.pack_into("<I", data, 4, len(data)-8)
        audio_remaining = [x for x in audio if x[1] not in header_positions]
    elif tag in ("6750", "6751", "6770", "6771"):
        # Modes 2/3 and PLUS variants provide decoder setup out-of-band through WAVEFORMATEX.
        # Mode 2/2+ embed setup pages; Mode 3/3+ carry compact profile metadata.
        # The first two in-band BOS pages are duplicate transport headers,
        # not timed audio. The decoder skips them, but AVI byte-clock timing
        # still counts them unless they are unindexed in the private fixture.
        if junk:
            if len(junk) != 2 or any(data[x[2]:x[2]+4] != b"OggS" for x in junk):
                raise ValueError(f"{path}: expected exactly two previously normalized Vorbis header pages")
            header_chunks = junk
        else:
            if len(audio) < 3 or any(data[x[2]:x[2]+4] != b"OggS" for x in audio[:2]):
                raise ValueError(f"{path}: expected two leading duplicate Vorbis header pages")
            header_chunks = audio[:2]
            for _, pos, _, _ in header_chunks:
                data[pos:pos+4] = b"JUNK"
        header_positions = {x[1] for x in header_chunks}
        kept_entries = []
        idx_pos, idx_body, idx_size = idx1[1], idx1[2], idx1[3]
        if idx_size % 16:
            raise ValueError(f"{path}: malformed idx1")
        removed = 0
        for pos in range(idx_body, idx_body+idx_size, 16):
            entry = bytes(data[pos:pos+16])
            offset = struct.unpack_from("<I", entry, 8)[0]
            absolute = movi[2] + offset
            if entry[0:4][2:4] == b"wb" and absolute in header_positions:
                removed += 1
                continue
            kept_entries.append((offset, entry))
        if removed not in (0, len(header_positions)):
            raise ValueError(f"{path}: expected both duplicate header index entries or neither")
        if removed:
            kept_entries.sort(key=lambda item: item[0])
            new_index = b"".join(entry for _, entry in kept_entries)
            new_chunk_header = bytearray(data[idx_pos:idx_pos+8])
            struct.pack_into("<I", new_chunk_header, 4, len(new_index))
            suffix = data[idx_pos+8+idx_size:]
            data = data[:idx_pos] + new_chunk_header + new_index + suffix
            struct.pack_into("<I", data, 4, len(data)-8)
        audio_remaining = [x for x in audio if x[1] not in header_positions]
    else:
        if junk:
            raise ValueError(f"{path}: unexpected JUNK chunks: {len(junk)}")
        audio_remaining = audio

    wave_data = wave_path.read_bytes()
    if wave_data[:4] != b"RIFF" or wave_data[8:12] != b"WAVE":
        raise ValueError(f"{wave_path}: not RIFF/WAVE")
    wave_chunks = chunks(bytearray(wave_data), 12, 8 + struct.unpack_from("<I", wave_data, 4)[0])
    wave_fmt = next((x for x in wave_chunks if x[0] == b"fmt "), None)
    if not wave_fmt or wave_fmt[3] < 18:
        raise ValueError(f"{wave_path}: missing WAVEFORMATEX")
    expected_tag, = struct.unpack_from("<H", wave_data, wave_fmt[2])
    if expected_tag != int(tag, 16):
        raise ValueError(f"{wave_path}: wrong tag {expected_tag:#06x}")
    avg_bytes, = struct.unpack_from("<I", wave_data, wave_fmt[2]+8)
    struct.pack_into("<I", data, strf[2]+8, avg_bytes)

    audio_bytes = sum(x[3] for x in audio_remaining)
    header_bytes = sum(x[3] for x in header_chunks)
    scale, old_rate, _, old_length = struct.unpack_from("<IIII", data, strh[2]+20)
    if not scale or not old_rate or not old_length:
        raise ValueError(f"{path}: invalid original AVI byte clock")
    duration = old_length * scale / old_rate
    new_rate = round(audio_bytes / duration)
    struct.pack_into("<IIII", data, strh[2]+20, 1, new_rate, 0, audio_bytes)

    path.write_bytes(data)
    print(f"{path}: audio_chunks={len(audio_remaining)}, unindexed_header_bytes={header_bytes}, "
          f"timed_audio_bytes={audio_bytes}, WAVEFORMATEX.avg={avg_bytes}, "
          f"AVI.byte_clock={new_rate} B/s, duration={audio_bytes/new_rate:.3f}s", flush=True)

def main() -> int:
    root = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("test-data")
    for tag in TAGS:
        repair(root / "avi" / f"ovcm-{tag}.avi",
               root / "wav" / f"ovcm-{tag}.wav", tag)
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
