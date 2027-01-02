"""Validate an OVCM AVI's VBR WAVEFORMATEX and stream timing metadata."""
import struct
import sys
from pathlib import Path

data = Path(sys.argv[1]).read_bytes()
expected_tag = int(sys.argv[2], 16)

if Path(sys.argv[1]).suffix.lower() == ".wav":
    assert data[:4] == b"RIFF" and data[8:12] == b"WAVE"
    pos = 12
    fmt_payload = None
    fmt_size = None
    while pos + 8 <= len(data):
        chunk_id = data[pos:pos + 4]
        chunk_size = struct.unpack_from("<I", data, pos + 4)[0]
        payload = pos + 8
        assert payload + chunk_size <= len(data), (chunk_id, chunk_size)
        if chunk_id == b"fmt ":
            fmt_payload, fmt_size = payload, chunk_size
            break
        pos = payload + chunk_size + (chunk_size & 1)
    assert fmt_payload is not None and fmt_size >= 18, "demuxed WAVE fmt chunk missing/short"
    tag, channels, sample_rate, avg_bytes = struct.unpack_from("<HHII", data, fmt_payload)
    assert tag == expected_tag, (hex(tag), hex(expected_tag))
    assert len(sys.argv) > 3, "demuxed WAVE selector check requires a reference WAVE"
    reference = Path(sys.argv[3]).read_bytes()
    ref_pos = 12
    reference_values = None
    while ref_pos + 8 <= len(reference):
        chunk_id = reference[ref_pos:ref_pos + 4]
        chunk_size = struct.unpack_from("<I", reference, ref_pos + 4)[0]
        payload = ref_pos + 8
        assert payload + chunk_size <= len(reference), (chunk_id, chunk_size)
        if chunk_id == b"fmt ":
            reference_values = struct.unpack_from("<HHII", reference, payload)
            break
        ref_pos = payload + chunk_size + (chunk_size & 1)
    assert reference_values is not None, "reference WAVE fmt chunk missing"
    assert (tag, channels, sample_rate, avg_bytes) == reference_values, (
        "nAvgBytesPerSec profile selector changed during container demux",
        reference_values, (tag, channels, sample_rate, avg_bytes), sys.argv[1])
    print(f"PASS: demuxed WAVE preserved nAvgBytesPerSec selector {avg_bytes} exactly")
    raise SystemExit(0)

if Path(sys.argv[1]).suffix.lower() == ".w64":
    # Wave64: RIFF GUID + size + WAVE GUID, then GUID/size/payload chunks.
    fmt_payload = None
    fmt_size = None
    pos = 40
    while pos + 24 <= len(data):
        chunk_id = data[pos:pos + 4]
        chunk_size = struct.unpack_from("<Q", data, pos + 16)[0]
        assert chunk_size >= 24 and pos + chunk_size <= len(data), (chunk_id, chunk_size, pos, len(data))
        if chunk_id == b"fmt ":
            fmt_payload = pos + 24
            fmt_size = chunk_size - 24
            break
        pos += (chunk_size + 7) & ~7
    assert fmt_payload is not None and fmt_size >= 18, ("Wave64 fmt chunk missing/short", fmt_size)
    tag, channels, sample_rate, avg_bytes = struct.unpack_from("<HHII", data, fmt_payload)
    assert tag == expected_tag, (hex(tag), hex(expected_tag))
    assert channels in (1, 2) and sample_rate > 0 and avg_bytes > 0
    assert len(sys.argv) > 3, "Wave64 selector check requires a reference WAVE"
    reference = Path(sys.argv[3]).read_bytes()
    assert reference[:4] == b"RIFF" and reference[8:12] == b"WAVE"
    ref_pos = 12
    reference_values = None
    while ref_pos + 8 <= len(reference):
        chunk_id = reference[ref_pos:ref_pos + 4]
        chunk_size = struct.unpack_from("<I", reference, ref_pos + 4)[0]
        payload = ref_pos + 8
        assert payload + chunk_size <= len(reference), (chunk_id, chunk_size)
        if chunk_id == b"fmt ":
            assert chunk_size >= 18
            reference_values = struct.unpack_from("<HHII", reference, payload)
            break
        ref_pos = payload + chunk_size + (chunk_size & 1)
    assert reference_values is not None, "reference WAVE fmt chunk missing"
    assert reference_values[:3] == (tag, channels, sample_rate), (reference_values[:3], (tag, channels, sample_rate))
    assert avg_bytes == reference_values[3], (
        "nAvgBytesPerSec profile selector changed across Wave64",
        reference_values[3], avg_bytes, sys.argv[1], sys.argv[3])
    print(f"PASS: Wave64 preserved nAvgBytesPerSec selector {avg_bytes} exactly")
    raise SystemExit(0)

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

# Compare the container's WAVEFORMATEX profile selector with the exact value
# emitted for the same encoder invocation as a RIFF/WAVE reference.
# nAvgBytesPerSec is a legacy Vorbis.acm profile selector, not measured bitrate.
if len(sys.argv) > 3:
    reference = Path(sys.argv[3]).read_bytes()
    assert reference[:4] == b"RIFF" and reference[8:12] == b"WAVE", sys.argv[3]
    pos = 12
    reference_avg = None
    while pos + 8 <= len(reference):
        chunk_id = reference[pos:pos + 4]
        chunk_size = struct.unpack_from("<I", reference, pos + 4)[0]
        payload = pos + 8
        assert payload + chunk_size <= len(reference), (chunk_id, chunk_size)
        if chunk_id == b"fmt ":
            assert chunk_size >= 18, chunk_size
            reference_tag, reference_channels, reference_rate, reference_avg = struct.unpack_from("<HHII", reference, payload)
            assert (reference_tag, reference_channels, reference_rate) == (tag, channels, sample_rate), (
                (reference_tag, reference_channels, reference_rate), (tag, channels, sample_rate))
            break
        pos = payload + chunk_size + (chunk_size & 1)
    assert reference_avg is not None, "reference WAVE fmt chunk missing"

    if Path(sys.argv[1]).suffix.lower() == ".avi":
        container_avg = avg_bytes
    elif Path(sys.argv[1]).suffix.lower() == ".w64":
        # Wave64 chunks use a 16-byte GUID followed by an inclusive uint64 size.
        # The four-character chunk ID is the first four bytes of each GUID.
        container_avg = None
        pos = 40  # RIFF GUID + inclusive RIFF size
        while pos + 24 <= len(data):
            chunk_id = data[pos:pos + 4]
            chunk_size = struct.unpack_from("<Q", data, pos + 16)[0]
            assert chunk_size >= 24 and pos + chunk_size <= len(data), (chunk_id, chunk_size, pos, len(data))
            if chunk_id == b"fmt ":
                fmt_payload = pos + 24
                fmt_size = chunk_size - 24
                assert fmt_size >= 18, fmt_size
                container_avg = struct.unpack_from("<I", data, fmt_payload + 8)[0]
                break
            pos += (chunk_size + 7) & ~7
        assert container_avg is not None, "Wave64 fmt chunk missing"
    else:
        raise AssertionError(f"unsupported selector comparison container: {sys.argv[1]}")
    assert container_avg == reference_avg, (
        "nAvgBytesPerSec profile selector changed across container round trip",
        hex(reference_avg), hex(container_avg), sys.argv[1], sys.argv[3])
    print(f"PASS: {Path(sys.argv[1]).suffix[1:].upper()} preserved nAvgBytesPerSec selector {reference_avg} exactly")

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
