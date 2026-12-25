"""Prepare an encoded OVCM AVI for the canonical cross-component test corpus.

This is run only during corpus authoring. The prepared AVI is then committed
and consumed unchanged by FFmpeg, Media Foundation/CLI, and DirectShow tests.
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
idx1_payload = None
idx1_size = None
movi_payload = None
movi_size = None
for name, p, size in chunks(12, end):
    if name == b"idx1":
        assert size % 16 == 0
        idx1_payload, idx1_size = p, size
        for i in range(p, p+size, 16):
            if data[i+2:i+4] == b"wb":
                chunk_id = bytes(data[i:i+4])
                flags = struct.unpack_from("<I", data, i+4)[0]
                chunk_size = struct.unpack_from("<I", data, i+12)[0]
                audio_entries.append((i, chunk_id, flags, chunk_size))
    elif name == b"LIST" and data[p:p+4] == b"movi":
        movi_payload, movi_size = p, size
assert idx1_payload is not None and movi_payload is not None
audio_bytes = sum(entry[3] for entry in audio_entries)
assert len(audio_entries) > 2 and audio_bytes > 0

def movi_audio_chunks(start, stop):
    pos = start
    while pos + 8 <= stop:
        name = bytes(data[pos:pos+4])
        size = struct.unpack_from("<I", data, pos+4)[0]
        payload = pos + 8
        assert payload + size <= stop, (name, size)
        if name == b"LIST":
            if size >= 4 and data[payload:payload+4] == b"rec ":
                yield from movi_audio_chunks(payload+4, payload+size)
        elif name[2:4] == b"wb":
            yield pos, name, size
        pos = payload + size + (size & 1)

movi_audio = list(movi_audio_chunks(movi_payload+4, movi_payload+movi_size))
assert len(movi_audio) == len(audio_entries), (len(movi_audio), len(audio_entries))
for movi_entry, index_entry in zip(movi_audio, audio_entries):
    assert movi_entry[1] == index_entry[1] and movi_entry[2] == index_entry[3], (movi_entry, index_entry)

# The first two Mode-1 Ogg chunks are duplicate Vorbis setup headers. The
# DirectShow decoder already reconstructs those headers from WAVEFORMATEX.
# Remove them from the indexed audio stream (keep their bytes as JUNK chunks)
# so AVI Splitter does not spend segment time on data that produces no PCM.
header_entries = audio_entries[:2]
header_bytes = sum(entry[3] for entry in header_entries)
timed_audio_bytes = audio_bytes - header_bytes
assert timed_audio_bytes > 0

found = 0
for name, p, size in list(chunks(12, end)):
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
        strip_headers = tag == 0x674f
        scale, stream_rate, _, length, _, _, _ = struct.unpack_from("<IIIIIII", data, h+20)
        assert scale > 0 and stream_rate > 0 and length > 0
        byte_rate = round(timed_audio_bytes * stream_rate / (length * scale))
        assert byte_rate > 0
        before = struct.unpack_from("<IIIIIII", data, h+20)
        removed_index_entries = 0
        if strip_headers:
            for movi_entry, index_entry in zip(movi_audio[:2], header_entries):
                chunk_offset, chunk_id, chunk_size = movi_entry
                index_offset, index_id, _, index_size = index_entry
                assert chunk_size == index_size and chunk_id == index_id
                assert data[chunk_offset+8:chunk_offset+12] == b"OggS"
                data[chunk_offset:chunk_offset+4] = b"JUNK"
            # Drop the corresponding idx1 entries. They are at the end of the
            # RIFF file, so remaining movi-relative offsets stay valid.
            removed_index_offsets = {entry[0] for entry in header_entries}
            new_index = bytearray()
            for offset in range(idx1_payload, idx1_payload+idx1_size, 16):
                if offset not in removed_index_offsets:
                    new_index.extend(data[offset:offset+16])
            assert len(new_index) == idx1_size - 32
            data[idx1_payload:idx1_payload+idx1_size] = new_index
            struct.pack_into("<I", data, idx1_payload-4, len(new_index))
            struct.pack_into("<I", data, 4, struct.unpack_from("<I", data, 4)[0] - 32)
            removed_index_entries = 2
        struct.pack_into("<H", data, f+12, 1)
        struct.pack_into("<I", data, f+8, byte_rate)
        struct.pack_into("<II", data, h+20, 1, byte_rate)
        struct.pack_into("<I", data, h+32, timed_audio_bytes)
        struct.pack_into("<I", data, h+44, 0)
        after = struct.unpack_from("<IIIIIII", data, h+20)
        print(f"{path}: tag={tag:04x} align={align}->1 audio_bytes={audio_bytes} header_bytes={header_bytes} stripped_mode1_headers={strip_headers} removed_index_entries={removed_index_entries} timed_audio_bytes={timed_audio_bytes} byte_rate={byte_rate} strh={before}->{after}", flush=True)
        found += 1
assert found == 1, f"Expected one audio stream, found {found}"
path.write_bytes(data)
