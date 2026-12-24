"""DirectShow-only AVI fixture experiment: byte clock and block alignment.

This does not modify the canonical FFmpeg VBR fixtures.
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

audio_entries = []
for name, p, size in chunks(12, end):
    if name == b"idx1":
        assert size % 16 == 0
        for i in range(p, p+size, 16):
            if data[i+2:i+4] == b"wb":
                flags = struct.unpack_from("<I", data, i+4)[0]
                chunk_size = struct.unpack_from("<I", data, i+12)[0]
                audio_entries.append((i, flags, chunk_size))
audio_bytes = sum(entry[2] for entry in audio_entries)
assert len(audio_entries) > 2 and audio_bytes > 0
# The first two Ogg chunks carry Vorbis setup/header data and produce no PCM.
# AVIIF_NOTIME keeps those chunks from consuming the byte-clock segment time.
header_entries = audio_entries[:2]
header_bytes = sum(entry[2] for entry in header_entries)
timed_audio_bytes = audio_bytes - header_bytes
assert timed_audio_bytes > 0

found = 0
for name, p, size in chunks(12, end):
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
        for entry_offset, flags, _ in header_entries:
            struct.pack_into("<I", data, entry_offset+4, flags | 0x00000100)  # AVIIF_NOTIME
        struct.pack_into("<H", data, f+12, 1)
        struct.pack_into("<I", data, f+8, byte_rate)
        struct.pack_into("<II", data, h+20, 1, byte_rate)
        struct.pack_into("<I", data, h+32, timed_audio_bytes)
        struct.pack_into("<I", data, h+44, 0)
        after = struct.unpack_from("<IIIIIII", data, h+20)
        print(f"{path}: tag={tag:04x} align={align}->1 audio_bytes={audio_bytes} header_bytes={header_bytes} no_time_chunks={len(header_entries)} timed_audio_bytes={timed_audio_bytes} byte_rate={byte_rate} strh={before}->{after}", flush=True)
        found += 1
assert found == 1, f"Expected one audio stream, found {found}"
path.write_bytes(data)
