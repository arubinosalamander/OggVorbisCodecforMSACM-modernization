"""Validate an OVCM AVI's VBR WAVEFORMATEX and stream timing metadata."""
import struct
import sys
from pathlib import Path

data = Path(sys.argv[1]).read_bytes()
expected_tag = int(sys.argv[2], 16)
assert data[:4] == b"RIFF" and data[8:12] == b"AVI "

riff_end = min(len(data), 8 + struct.unpack_from("<I", data, 4)[0])

def chunks(start, end):
    pos = start
    while pos + 8 <= end:
        name = data[pos:pos + 4]
        size = struct.unpack_from("<I", data, pos + 4)[0]
        payload = pos + 8
        payload_end = payload + size
        assert payload_end <= end, (name, size, payload_end, end)
        yield name, payload, size
        pos = payload_end + (size & 1)
    assert pos == end or pos + 1 == end, (pos, end)

strh = None
strf = None
idx1_audio_count = None
movi_audio_chunks = 0

def count_audio_chunks(start, end):
    count = 0
    for name, payload, size in chunks(start, end):
        if name == b"LIST":
            kind = data[payload:payload + 4]
            if kind == b"rec ":
                count += count_audio_chunks(payload + 4, payload + size)
        elif name[2:4] == b"wb":
            count += 1
    return count

for name, payload, size in chunks(12, riff_end):
    if name == b"LIST":
        kind = data[payload:payload + 4]
        if kind == b"hdrl":
            for hname, hpayload, hsize in chunks(payload + 4, payload + size):
                if hname == b"LIST" and data[hpayload:hpayload + 4] == b"strl":
                    for sname, spayload, ssize in chunks(hpayload + 4, hpayload + hsize):
                        if sname == b"strh":
                            strh = data[spayload:spayload + ssize]
                        elif sname == b"strf":
                            strf = data[spayload:spayload + ssize]
        elif kind == b"movi":
            movi_audio_chunks = count_audio_chunks(payload + 4, payload + size)
    elif name == b"idx1":
        assert size % 16 == 0, size
        idx1_audio_count = sum(1 for pos in range(payload, payload + size, 16) if data[pos + 2:pos + 4] == b"wb")

assert strh is not None and len(strh) >= 56
assert strf is not None and len(strf) >= 18
tag, channels, sample_rate, avg_bytes, block_align, bits, cb = struct.unpack_from("<HHIIHHH", strf)
assert tag == expected_tag, (hex(tag), hex(expected_tag))
assert channels in (1, 2) and sample_rate > 0 and avg_bytes > 0
assert bits == 16 and cb == len(strf) - 18, (bits, cb, len(strf))
assert block_align == 1, ("OVCM VBR AVI must advertise nBlockAlign=1", block_align)

scale, rate, start, length, suggested, quality, sample_size = struct.unpack_from("<IIIIIII", strh, 20)
assert scale > 0 and rate > 0 and length > 0
assert sample_size == 0, ("OVCM AVI must use variable-size stream samples", sample_size)
duration = length * scale / rate
assert 10.0 <= duration <= 13.0, (length, scale, rate, duration)
assert movi_audio_chunks == length, (movi_audio_chunks, length)
assert idx1_audio_count == length, (idx1_audio_count, length)
print(f"OVCM AVI {hex(tag)}: nBlockAlign=1, {length} indexed audio pages, duration={duration:.3f}s")
