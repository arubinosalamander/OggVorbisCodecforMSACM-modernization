"""Diagnostic only: inspect AVI stream headers and set audio nBlockAlign to 1.

Do not use this to replace the canonical FFmpeg fixtures: it tests whether
Windows AVI Splitter rejects the zero-block-align VBR audio stream.
"""
import struct
import sys
from pathlib import Path

path = Path(sys.argv[1])
data = bytearray(path.read_bytes())
assert data[:4] == b"RIFF" and data[8:12] == b"AVI "

def chunks(start, end):
    pos = start
    while pos + 8 <= end:
        name = bytes(data[pos:pos+4])
        size = struct.unpack_from("<I", data, pos+4)[0]
        payload = pos+8
        assert payload+size <= end, (name, size)
        yield name, payload, size
        pos = payload+size+(size & 1)

# Probe the legacy byte clock used by the Windows AVI Splitter.
audio_bytes = 0
for name, p, size in chunks(12, min(len(data), 8+struct.unpack_from("<I", data, 4)[0])):
    if name == b"idx1":
        assert size % 16 == 0
        for i in range(p, p+size, 16):
            if data[i+2:i+4] == b"wb":
                audio_bytes += struct.unpack_from("<I", data, i+12)[0]
assert audio_bytes > 0

found = 0
for name, p, size in chunks(12, min(len(data), 8+struct.unpack_from("<I", data, 4)[0])):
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
        assert fn >= 18
        tag, channels, rate, avg, align, bits, cb = struct.unpack_from("<HHIIHHH", data, f)
        scale, stream_rate, start, length, suggested, quality, sample_size = struct.unpack_from("<IIIIIII", data, h+20)
        print(f"{path}: tag={tag:04x} channels={channels} rate={rate} align={align} bits={bits} cb={cb} scale={scale} stream_rate={stream_rate} length={length} sample_size={sample_size}", flush=True)
        assert tag in (0x674f, 0x6750, 0x6751, 0x676f, 0x6770, 0x6771)
        struct.pack_into("<H", data, f+12, 1)
        struct.pack_into("<II", data, h+20, 1, avg)
        struct.pack_into("<I", data, h+32, audio_bytes)
        struct.pack_into("<I", data, h+44, 1)
        found += 1
assert found == 1, f"Expected one audio stream, found {found}"
path.write_bytes(data)
