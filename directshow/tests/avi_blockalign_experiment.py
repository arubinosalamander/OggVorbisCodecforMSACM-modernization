"""Prepare an encoded OVCM AVI for the canonical cross-component test corpus.

This is run only during corpus authoring. The prepared AVI is then committed
and consumed unchanged by FFmpeg, Media Foundation/CLI, and DirectShow tests.
"""
import struct
import sys
from pathlib import Path

path = Path(sys.argv[1])
data = bytearray(path.read_bytes())
assert data[:4] == b"RIFF" and data[8:12] == b"AVI "
end = min(len(data), 8 + struct.unpack_from("<I", data, 4)[0])

def chunks(start, end):
    pos = start
    while pos + 8 <= end:
        name = bytes(data[pos:pos+4])
        size = struct.unpack_from("<I", data, pos+4)[0]
        payload = pos+8
        assert payload+size <= end, (name, size)
        yield name, payload, size
        pos = payload+size+(size & 1)

tag = None
for name, p, size in chunks(12, end):
    if name == b"LIST" and data[p:p+4] == b"hdrl":
        for hn, hb, hs in chunks(p+4, p+size):
            if hn != b"LIST" or data[hb:hb+4] != b"strl":
                continue
            parts = {n: (q, z) for n, q, z in chunks(hb+4, hb+hs)}
            h, hn = parts[b"strh"]
            if data[h:h+4] == b"auds":
                f, fn = parts[b"strf"]
                tag, = struct.unpack_from("<H", data, f)
                break
        if tag is not None:
            break
assert tag in (0x674f, 0x6750, 0x6751, 0x676f, 0x6770, 0x6771)

audio_entries = []
idx1_payload = None
idx1_size = None
movi_payload = None
movi_size = None
for name, p, size in chunks(12, end):
    if name == b"idx1":
        assert size % 16 == 0
        idx1_payload, idx1_size = p, size
        for i in range(p, p+size, 16):
            if data[i+2:i+4] == b"wb":
                chunk_id = bytes(data[i:i+4])
                flags = struct.unpack_from("<I", data, i+4)[0]
                chunk_size = struct.unpack_from("<I", data, i+12)[0]
                audio_entries.append((i, chunk_id, flags, chunk_size))
    elif name == b"LIST" and data[p:p+4] == b"movi":
        movi_payload, movi_size = p, size
assert idx1_payload is not None and movi_payload is not None
audio_bytes = sum(entry[3] for entry in audio_entries)
assert len(audio_entries) > 2 and audio_bytes > 0

def movi_audio_chunks(start, stop):
    pos = start
    while pos + 8 <= stop:
        name = bytes(data[pos:pos+4])
        size = struct.unpack_from("<I", data, pos+4)[0]
        payload = pos + 8
        assert payload + size <= stop, (name, size)
        if name == b"LIST":
            if size >= 4 and data[payload:payload+4] == b"rec ":
                yield from movi_audio_chunks(payload+4, payload+size)
        elif name[2:4] == b"wb":
            yield pos, name, size
        pos = payload + size + (size & 1)

movi_audio = list(movi_audio_chunks(movi_payload+4, movi_payload+movi_size))
assert len(movi_audio) == len(audio_entries), (len(movi_audio), len(audio_entries))
for movi_entry, index_entry in zip(movi_audio, audio_entries):
    assert movi_entry[1] == index_entry[1] and movi_entry[2] == index_entry[3], (movi_entry, index_entry)

# Mode 1 (674f) carries duplicate setup pages at the head of the AVI stream.
# The DirectShow decoder reconstructs these headers from WAVEFORMATEX, so keep
# their bytes as JUNK (not indexed audio) and exclude them from the byte clock.
header_entries = audio_entries[:2] if tag == 0x674f else []
header_bytes = sum(entry[3] for entry in header_entries)
timed_audio_bytes = audio_bytes - header_bytes
assert timed_audio_bytes > 0
if tag == 0x674f:
    assert len(movi_audio) >= 3
    for pos, _, _ in movi_audio[:2]:
        data[pos:pos+4] = b"JUNK"
    header_index_positions = {entry[0] for entry in header_entries}
    new_index = b"".join(
        bytes(data[pos:pos+16])
        for pos in range(idx1_payload, idx1_payload+idx1_size, 16)
        if pos not in header_index_positions
    )
    idx1_header = bytearray(data[idx1_payload-8:idx1_payload])
    struct.pack_into("<I", idx1_header, 4, len(new_index))
    suffix = data[idx1_payload+idx1_size:]
    data = data[:idx1_payload-8] + idx1_header + new_index + suffix
    struct.pack_into("<I", data, 4, len(data)-8)

found = 0
for name, p, size in list(chunks(12, len(data))):
    if name != b"LIST" or data[p:p+4] != b"hdrl":
        continue
    for name, q, n in chunks(p+4, p+size):
        if name != b"LIST" or data[q:q+4] != b"strl":
            continue
        parts = {name: (s, length) for name, s, length in chunks(q+4, q+n)}
        h, hn = parts[b"strh"]
        if data[h:h+4] != b"auds":
            continue
        f, fn = parts[b"strf"]
        assert hn >= 56 and fn >= 18
        tag, channels, rate, avg, align, bits, cb = struct.unpack_from("<HHIIHHH", data, f)
        assert tag in (0x674f, 0x6750, 0x6751, 0x676f, 0x6770, 0x6771)
        assert avg > 0
        scale, stream_rate, _, length, _, _, _ = struct.unpack_from("<IIIIIII", data, h+20)
        assert scale > 0 and stream_rate > 0 and length > 0
        byte_rate = round(timed_audio_bytes * stream_rate / (length * scale))
        assert byte_rate > 0
        before = struct.unpack_from("<IIIIIII", data, h+20)
        struct.pack_into("<H", data, f+12, 1)
        struct.pack_into("<IIII", data, h+20, 1, byte_rate, 0, timed_audio_bytes)
        struct.pack_into("<I", data, h+44, 0)
        after = struct.unpack_from("<IIIIIII", data, h+20)
        print(f"{path}: tag={tag:04x} align={align}->1 audio_bytes={audio_bytes} preserved_header_bytes={header_bytes} timed_audio_bytes={timed_audio_bytes} format_avg_bytes_per_sec={avg} avi_byte_clock={byte_rate} strh={before}->{after}", flush=True)
        found += 1
assert found == 1, f"Expected one audio stream, found {found}"
path.write_bytes(data)
