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
    # The legacy Mode 3 WAVE header may carry only the 8-byte version
    # prefix. The optional 8-byte OVM3 hint is present only in some
    # normalized/Repair outputs; absence is not malformed.
    assert cb in (8, 16), (hex(tag), cb)
    if cb == 16:
        assert fmt[26:30] == b"OVM3", (hex(tag), cb, fmt[26:30])
        profile_average = struct.unpack_from("<I", fmt, 30)[0]
        assert profile_average > 0, ("invalid Mode 3 profile hint", profile_average)
else:
    assert cb == 8, (hex(tag), cb)
assert b"fact" in chunks and len(chunks[b"fact"]) == 4, "missing compressed-WAVE sample count"
sample_frames = struct.unpack("<I", chunks[b"fact"])[0]
assert sample_frames > 0 and sample_rate > 0
if len(sys.argv) > 3:
    assert sample_frames == int(sys.argv[3]), (sample_frames, int(sys.argv[3]))
# Legacy Vorbis.acm uses nAvgBytesPerSec as a profile selector, not as
# a payload-duration estimate. Accept only values from its original table.
profile_rates = {
    (48000, 2): (8000, 10000, 12000, 14000, 16000, 20000, 24000, 30000, 32000, 43750, 56250),
    (48000, 1): (6000, 8000, 9000, 10000, 11000, 12000, 14000, 16000, 18000, 24000, 32000),
    (44100, 2): (8000, 10000, 12000, 14000, 16000, 20000, 24000, 30000, 32000, 43750, 56250),
    (44100, 1): (6000, 8000, 9000, 10000, 11000, 12000, 14000, 16000, 18000, 24000, 32000),
    (22050, 2): (7000, 9000, 10000, 11000, 12000, 14000, 18000, 22000, 24000, 32000, 40000),
    (22050, 1): (4500, 5250, 6000, 6500, 7000, 8000, 10000, 11000, 12000, 16000, 21000),
    (11025, 2): (4500, 5500, 6250, 6500, 7000, 8000, 10000, 12000, 14000, 18000, 21000),
    (11025, 1): (2750, 3250, 3500, 3750, 4000, 4250, 5000, 6000, 7000, 9000, 11000),
}
assert average_rate in profile_rates.get((sample_rate, struct.unpack_from("<H", fmt, 2)[0]), ()), (
    "WAVEFORMATEX average byte rate is not a legacy ACM profile selector",
    average_rate, sample_rate, struct.unpack_from("<H", fmt, 2)[0],
)
if tag in (0x6751, 0x6771) and cb == 16:
    # Compare the optional OVM3 hint only when the extension is present.
    profile_average = struct.unpack_from("<I", fmt, 30)[0]
    assert profile_average == average_rate, (
        "Mode 3 profile metadata and legacy WAVEFORMATEX byte rate must agree",
        profile_average, average_rate,
    )
assert chunks[b"data"][:4] == b"OggS", (hex(tag), chunks[b"data"][:4])
