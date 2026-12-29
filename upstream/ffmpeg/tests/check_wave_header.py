"""Validate the RIFF/WAVE structure of an OVCM encoder output."""
import struct
import sys
from pathlib import Path

data = Path(sys.argv[1]).read_bytes()
tag = int(sys.argv[2], 16)
assert data[:4] == b"RIFF" and data[8:12] == b"WAVE"
chunks = {}
pos = 12
while pos + 8 <= len(data):
    name = data[pos:pos + 4]
    size = struct.unpack_from("<I", data, pos + 4)[0]
    start = pos + 8
    assert size <= len(data) - start, (name, size)
    chunks[name] = data[start:start + size]
    pos = start + size + (size & 1)
fmt = chunks[b"fmt "]
assert len(fmt) >= 18
actual = struct.unpack_from("<H", fmt)[0]
block_align = struct.unpack_from("<H", fmt, 12)[0]
cb = struct.unpack_from("<H", fmt, 16)[0]
assert block_align == 1, ("legacy OVCM WAV must match the CLI nBlockAlign=1", block_align)
assert actual == tag, (hex(actual), hex(tag))
assert len(fmt) == 18 + cb and cb >= 8, (len(fmt), cb)
if tag in (0x6750, 0x6770):
    assert cb > 8 and fmt[26:30] == b"OggS", (hex(tag), cb, fmt[26:30])
else:
    assert cb == 8, (hex(tag), cb)
assert chunks[b"data"][:4] == b"OggS", (hex(tag), chunks[b"data"][:4])
