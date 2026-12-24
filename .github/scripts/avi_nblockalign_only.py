"""DirectShow diagnostic: change only WAVEFORMATEX.nBlockAlign.

The AVI stream timebase, stream length, sample size, average byte rate, and all
other headers remain byte-for-byte unchanged. This is not canonical FFmpeg output.
"""
import struct
import sys
from pathlib import Path

path = Path(sys.argv[1])
data = bytearray(path.read_bytes())
assert data[:4] == b"RIFF" and data[8:12] == b"AVI "
end = min(len(data), 8 + struct.unpack_from("<I", data, 4)[0])


def chunks(start, stop):
    pos = start
    while pos + 8 <= stop:
        name = bytes(data[pos:pos + 4])
        size = struct.unpack_from("<I", data, pos + 4)[0]
        payload = pos + 8
        assert payload + size <= stop, (name, size)
        yield name, payload, size
        pos = payload + size + (size & 1)


found = 0
for name, p, size in chunks(12, end):
    if name != b"LIST" or data[p:p + 4] != b"hdrl":
        continue
    for child, q, n in chunks(p + 4, p + size):
        if child != b"LIST" or data[q:q + 4] != b"strl":
            continue
        parts = {kind: (offset, length) for kind, offset, length in chunks(q + 4, q + n)}
        h, hn = parts[b"strh"]
        if data[h:h + 4] != b"auds":
            continue
        f, fn = parts[b"strf"]
        assert hn >= 56 and fn >= 18
        fmt_before = struct.unpack_from("<HHIIHHH", data, f)
        tag, channels, rate, avg, align, bits, cb = fmt_before
        assert tag in (0x674F, 0x6750, 0x6751, 0x676F, 0x6770, 0x6771)
        assert avg > 0 and align == 0, (tag, avg, align)
        strh_before = struct.unpack_from("<IIIIIII", data, h + 20)

        # Change exactly the block-alignment field.
        struct.pack_into("<H", data, f + 12, 1)

        fmt_after = struct.unpack_from("<HHIIHHH", data, f)
        strh_after = struct.unpack_from("<IIIIIII", data, h + 20)
        assert fmt_after == (tag, channels, rate, avg, 1, bits, cb)
        assert strh_after == strh_before
        print(
            f"{path}: tag={tag:04x} nBlockAlign=0->1 "
            f"nAvgBytesPerSec={avg} strh={strh_before} (unchanged)",
            flush=True,
        )
        found += 1

assert found == 1, f"Expected one audio stream, found {found}"
path.write_bytes(data)
