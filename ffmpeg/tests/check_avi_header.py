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
idx1_audio_bytes = None
idx1_timed_bytes = None
idx1_audio_flags = []
movi_audio_chunks = 0
movi_audio_bytes = 0
movi_audio_sizes = []
movi_junk_sizes = []
movi_junk_payloads = []

def count_audio_chunks(start, end):
    sizes = []
    for name, payload, size in chunks(start, end):
        if name == b"LIST":
            kind = data[payload:payload + 4]
            if kind == b"rec ":
                sizes.extend(count_audio_chunks(payload + 4, payload + size))
        elif name[2:4] == b"wb":
            sizes.append(size)
        elif name == b"JUNK":
            movi_junk_sizes.append(size)
            movi_junk_payloads.append(data[payload:payload+min(size, 4)])
    return sizes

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
            movi_audio_sizes = count_audio_chunks(payload + 4, payload + size)
            movi_audio_chunks = len(movi_audio_sizes)
            movi_audio_bytes = sum(movi_audio_sizes)
    elif name == b"idx1":
        assert size % 16 == 0, size
        audio_entries = [pos for pos in range(payload, payload + size, 16) if data[pos + 2:pos + 4] == b"wb"]
        idx1_audio_count = len(audio_entries)
        idx1_audio_flags = [struct.unpack_from("<I", data, pos+4)[0] for pos in audio_entries]
        idx1_audio_sizes = [struct.unpack_from("<I", data, pos+12)[0] for pos in audio_entries]
        idx1_audio_bytes = sum(idx1_audio_sizes)
        idx1_timed_bytes = sum(size for flags, size in zip(idx1_audio_flags, idx1_audio_sizes) if not (flags & 0x100))

assert strh is not None and len(strh) >= 56
assert strf is not None and len(strf) >= 18
tag, channels, sample_rate, avg_bytes, block_align, bits, cb = struct.unpack_from("<HHIIHHH", strf)
assert tag == expected_tag, (hex(tag), hex(expected_tag))
assert channels in (1, 2) and sample_rate > 0 and avg_bytes > 0
assert bits == 16 and cb == len(strf) - 18, (bits, cb, len(strf))
assert block_align == 0, ("OVCM VBR AVI must use nBlockAlign=0 for variable-size AVI pages", block_align)

scale, rate, start, length, suggested, quality, sample_size = struct.unpack_from("<IIIIIII", strh, 20)
print(f"AVI stream clock: dwScale={scale}, dwRate={rate}, dwLength={length}, sample_rate={sample_rate}, indexed_pages={idx1_audio_count}")
assert scale > 0 and rate > 0 and length > 0, (scale, rate, length)
assert sample_size == 0, ("OVCM AVI must use variable-size stream samples", sample_size)
duration = length * scale / rate
assert 10.0 <= duration <= 13.0, (length, scale, rate, duration)
assert movi_audio_chunks == idx1_audio_count and idx1_audio_count > 0, (movi_audio_chunks, idx1_audio_count)
header_bytes = sum(movi_junk_sizes)
if tag == 0x674f:
    # Canonical corpus repair may preserve duplicate Mode-1 header pages as
    # unindexed JUNK chunks. A freshly encoded AVI may instead keep every
    # header page in the indexed audio stream; both layouts are valid.
    assert not movi_junk_sizes or (
        len(movi_junk_sizes) == 2 and movi_junk_payloads == [b"OggS", b"OggS"]
    ), movi_junk_payloads
else:
    assert not movi_junk_sizes, movi_junk_sizes
assert not any(flags & 0x100 for flags in idx1_audio_flags), idx1_audio_flags
timed_audio_bytes = movi_audio_bytes
assert movi_audio_bytes == idx1_audio_bytes, (movi_audio_bytes, idx1_audio_bytes)
assert idx1_timed_bytes > 0, (idx1_timed_bytes, idx1_audio_flags)
print(f"OVCM AVI {hex(tag)}: nBlockAlign=0, {movi_audio_chunks} indexed audio pages, {timed_audio_bytes} payload bytes, {header_bytes} unindexed header bytes, duration={duration:.3f}s")
