"""Validate OVCM AVI VBR headers when the AVI also contains video."""
import struct
import sys
from pathlib import Path

path = Path(sys.argv[1])
expected_tag = int(sys.argv[2], 16)
data = path.read_bytes()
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


def count_movi_audio(start, end):
    count = 0
    for name, payload, size in chunks(start, end):
        if name == b"LIST" and data[payload:payload + 4] == b"rec ":
            count += count_movi_audio(payload + 4, payload + size)
        elif name[2:4] == b"wb":
            count += 1
    return count


audio_strh = None
audio_strf = None
movi_audio_chunks = 0
idx1_audio_count = 0
idx1_video_count = 0
idx1_total_count = 0

for name, payload, size in chunks(12, riff_end):
    if name == b"LIST":
        kind = data[payload:payload + 4]
        if kind == b"hdrl":
            for hname, hpayload, hsize in chunks(payload + 4, payload + size):
                if hname == b"LIST" and data[hpayload:hpayload + 4] == b"strl":
                    strh = None
                    strf = None
                    for sname, spayload, ssize in chunks(hpayload + 4, hpayload + hsize):
                        if sname == b"strh":
                            strh = data[spayload:spayload + ssize]
                        elif sname == b"strf":
                            strf = data[spayload:spayload + ssize]
                    if strh and strh[:4] == b"auds":
                        audio_strh, audio_strf = strh, strf
        elif kind == b"movi":
            movi_audio_chunks = count_movi_audio(payload + 4, payload + size)
    elif name == b"idx1":
        assert size % 16 == 0, size
        idx1_total_count = size // 16
        for offset in range(payload, payload + size, 16):
            suffix = data[offset + 2:offset + 4]
            if suffix == b"wb":
                idx1_audio_count += 1
            elif suffix in (b"db", b"dc"):
                idx1_video_count += 1

assert audio_strh is not None and len(audio_strh) >= 56
assert audio_strf is not None and len(audio_strf) >= 18
tag, channels, sample_rate, avg_bytes, block_align, bits, cb = struct.unpack_from("<HHIIHHH", audio_strf)
assert tag == expected_tag, (hex(tag), hex(expected_tag))
assert channels in (1, 2) and sample_rate > 0 and avg_bytes > 0
assert bits == 16 and cb == len(audio_strf) - 18, (bits, cb, len(audio_strf))
assert block_align == 0, ("OVCM VBR AVI must advertise nBlockAlign=0", block_align)

scale, rate, start, length, suggested, quality, sample_size = struct.unpack_from("<IIIIIII", audio_strh, 20)
assert scale > 0 and rate > 0 and length > 0
assert sample_size == 0, ("OVCM AVI must use variable-size stream samples", sample_size)
duration = length * scale / rate
assert 10.0 <= duration <= 13.0, (length, scale, rate, duration)
assert movi_audio_chunks == length, (movi_audio_chunks, length)
assert idx1_audio_count == length, (idx1_audio_count, length)
assert idx1_video_count > 0, "Expected video index entries in the diagnostic fixture"
assert idx1_total_count == idx1_audio_count + idx1_video_count, (
    idx1_total_count, idx1_audio_count, idx1_video_count
)
print(
    f"Video-bearing OVCM AVI {hex(tag)}: nBlockAlign=0, "
    f"{length} audio pages, {idx1_video_count} video index entries, "
    f"duration={duration:.3f}s"
)
