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
sample_rate, average_rate = struct.unpack_from("<II", fmt, 4)
block_align = struct.unpack_from("<H", fmt, 12)[0]
cb = struct.unpack_from("<H", fmt, 16)[0]
assert block_align == 1, ("legacy OVCM WAV must match the CLI nBlockAlign=1", block_align)
assert actual == tag, (hex(actual), hex(tag))
assert len(fmt) == 18 + cb and cb >= 8, (len(fmt), cb)
if tag in (0x6750, 0x6770):
    assert cb > 8 and fmt[26:30] == b"OggS", (hex(tag), cb, fmt[26:30])
elif tag in (0x6751, 0x6771):
    assert cb == 16 and fmt[26:30] == b"OVM3", (hex(tag), cb, fmt[26:30])
    profile_average = struct.unpack_from("<I", fmt, 30)[0]
    assert profile_average == average_rate == 56250, (
        "Mode 3 profile metadata and legacy WAVEFORMATEX byte rate must agree",
        profile_average, average_rate,
    )
else:
    assert cb == 8, (hex(tag), cb)
assert b"fact" in chunks and len(chunks[b"fact"]) == 4, "missing compressed-WAVE sample count"
sample_frames = struct.unpack("<I", chunks[b"fact"])[0]
assert sample_frames > 0 and sample_rate > 0
if len(sys.argv) > 3:
    assert sample_frames == int(sys.argv[3]), (sample_frames, int(sys.argv[3]))
# The canonical encoder invocation selects 450 kb/s (56,250 bytes/s).
# Legacy Vorbis.acm uses this field as its profile selector, especially when
# reconstructing Mode 3 setup headers; it is not a payload-duration estimate.
expected_average = 56250
assert average_rate == expected_average, (
    "WAVEFORMATEX average byte rate must retain the legacy ACM profile selector",
    average_rate, expected_average, sample_frames, sample_rate,
)
assert chunks[b"data"][:4] == b"OggS", (hex(tag), chunks[b"data"][:4])
