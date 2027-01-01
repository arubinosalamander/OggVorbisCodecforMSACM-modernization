#!/usr/bin/env python3
"""Validate canonical PCM, six compressed OVCM WAVE fixtures, and six OVCM AVI fixtures."""
from __future__ import annotations
import argparse
import hashlib
import json
import struct
import wave
from pathlib import Path

TAGS = ("674f", "6750", "6751", "676f", "6770", "6771")

def iter_chunks(data: bytes, start: int, end: int):
    pos = start
    while pos + 8 <= end:
        tag = data[pos:pos+4]
        size = struct.unpack_from("<I", data, pos+4)[0]
        body, stop = pos+8, pos+8+size
        if stop > end:
            raise ValueError(f"chunk {tag!r} extends beyond parent")
        yield tag, body, size
        pos = stop + (size & 1)
    if pos != end and pos + 1 != end:
        raise ValueError(f"invalid RIFF padding at {pos}, expected {end}")

def validate_ogg_stream(data: bytes, label: str) -> dict:
    """Validate Ogg page boundaries, CRCs, and each multiplexed logical stream."""
    pos = 0
    streams = {}
    pages = 0
    while pos < len(data):
        if pos + 27 > len(data) or data[pos:pos+4] != b"OggS":
            raise ValueError(f"{label}: invalid/truncated Ogg page at byte {pos}")
        version, flags = data[pos+4], data[pos+5]
        if version != 0 or flags & ~0x07:
            raise ValueError(f"{label}: unsupported Ogg version/flags at byte {pos}")
        granule = struct.unpack_from("<q", data, pos+6)[0]
        serial, sequence, checksum = struct.unpack_from("<III", data, pos+14)
        segments = data[pos+26]
        header_end = pos + 27 + segments
        if header_end > len(data):
            raise ValueError(f"{label}: truncated Ogg segment table")
        page_size = sum(data[pos+27:header_end])
        page_end = header_end + page_size
        if page_end > len(data):
            raise ValueError(f"{label}: truncated Ogg page payload")
        page = bytearray(data[pos:page_end])
        page[22:26] = bytes(4)
        crc = 0
        for byte in page:
            crc ^= byte << 24
            for _ in range(8):
                crc = ((crc << 1) ^ 0x04C11DB7) & 0xffffffff if crc & 0x80000000 else (crc << 1) & 0xffffffff
        if crc != checksum:
            raise ValueError(f"{label}: Ogg CRC mismatch on page {pages} (expected {checksum:08x}, got {crc:08x})")

        state = streams.get(serial)
        if state is None:
            state = {"next_sequence": sequence, "granule": -1, "open": True, "pages": 0}
            streams[serial] = state
        elif not state["open"]:
            raise ValueError(f"{label}: page follows EOS for logical stream {serial}")
        elif flags & 0x02:
            raise ValueError(f"{label}: unexpected BOS page inside logical stream {serial}")

        if sequence != state["next_sequence"]:
            raise ValueError(f"{label}: Ogg sequence discontinuity for serial {serial} at page {pages}")
        state["next_sequence"] = (sequence + 1) & 0xffffffff
        if granule >= 0:
            if state["granule"] >= 0 and granule < state["granule"]:
                raise ValueError(f"{label}: granule position moved backwards for serial {serial}")
            state["granule"] = granule
        state["pages"] += 1
        if flags & 0x04:
            state["open"] = False
        pages += 1
        pos = page_end

    if not streams:
        raise ValueError(f"{label}: no Ogg logical streams found")
    return {"pages": pages, "logical_streams": len(streams),
            "eos_streams": sum(not state["open"] for state in streams.values()),
            "page_counts": {str(serial): state["pages"] for serial, state in streams.items()},
            "eos_granules": {str(serial): state["granule"] for serial, state in streams.items() if not state["open"]}}


def inspect_avi(path: Path, expected_tag: int) -> dict:
    data = path.read_bytes()
    if len(data) < 12 or data[:4] != b"RIFF" or data[8:12] != b"AVI ":
        raise ValueError(f"{path}: not a RIFF AVI")
    riff_end = 8 + struct.unpack_from("<I", data, 4)[0]
    if riff_end != len(data):
        raise ValueError(f"{path}: RIFF length mismatch ({riff_end} != {len(data)})")
    audio = None
    video = False
    movi_audio_sizes = []
    movi_audio_positions = []
    movi_audio_payloads = bytearray()
    movi_type_pos = None
    video_digest = hashlib.sha256()
    movi_video = movi_junk = idx_audio = idx_video = 0
    idx_audio_entries = []
    junk_payloads = []
    junk_sizes = []
    for name, body, size in iter_chunks(data, 12, riff_end):
        if name == b"LIST":
            kind = data[body:body+4]
            if kind == b"hdrl":
                for hn, hb, hs in iter_chunks(data, body+4, body+size):
                    if hn == b"LIST" and data[hb:hb+4] == b"strl":
                        sh = sf = None
                        for sn, sb, ss in iter_chunks(data, hb+4, hb+hs):
                            if sn == b"strh": sh = data[sb:sb+ss]
                            elif sn == b"strf": sf = data[sb:sb+ss]
                        if sh and len(sh) >= 56 and sf:
                            if sh[:4] == b"auds": audio = (sh, sf)
                            if sh[:4] == b"vids": video = True
            elif kind == b"movi":
                movi_type_pos = body
                for cn, cb, cs in iter_chunks(data, body+4, body+size):
                    nested = iter_chunks(data, cb+4, cb+cs) if cn == b"LIST" and data[cb:cb+4] == b"rec " else ((cn, cb, cs),)
                    for nn, nb, ns in nested:
                        if nn[2:4] == b"wb":
                            movi_audio_sizes.append(ns)
                            movi_audio_positions.append(nb-8)
                            movi_audio_payloads.extend(data[nb:nb+ns])
                        elif nn[2:4] in (b"db", b"dc"):
                            movi_video += 1
                            video_digest.update(data[nb:nb+ns])
                        elif nn == b"JUNK":
                            movi_junk += 1
                            junk_payloads.append(data[nb:nb+min(ns, 4)])
                            junk_sizes.append(ns)
                            movi_audio_payloads.extend(data[nb:nb+ns])
        elif name == b"idx1":
            if size % 16: raise ValueError(f"{path}: malformed idx1")
            for off in range(body, body+size, 16):
                suffix = data[off+2:off+4]
                if suffix == b"wb":
                    idx_audio += 1
                    flags, offset, chunk_size = struct.unpack_from("<III", data, off+4)
                    idx_audio_entries.append((offset, flags, chunk_size))
                elif suffix in (b"db", b"dc"): idx_video += 1
    if not audio or not video:
        raise ValueError(f"{path}: expected both audio and video streams")
    sh, sf = audio
    if len(sf) < 18: raise ValueError(f"{path}: short WAVEFORMATEX")
    tag, channels, sample_rate, avg, align, bits, cb = struct.unpack_from("<HHIIHHH", sf)
    if tag != expected_tag or channels not in (1,2) or not sample_rate or bits != 16:
        raise ValueError(f"{path}: invalid audio format tag={tag:#06x}, channels={channels}, rate={sample_rate}, bits={bits}")
    if align != 1 or cb != len(sf)-18 or avg <= 0:
        raise ValueError(f"{path}: expected prepared VBR WAVEFORMATEX with nBlockAlign=1 and valid cbSize")
    wave_path = path.parent.parent / "wav" / f"ovcm-{expected_tag:04x}.wav"
    wave_data = wave_path.read_bytes()
    wave_fmt = next((wave_data[body:body+size] for name, body, size in iter_chunks(wave_data, 12, 8 + struct.unpack_from("<I", wave_data, 4)[0]) if name == b"fmt "), None)
    if wave_fmt is None or len(wave_fmt) < 8 or avg != struct.unpack_from("<I", wave_fmt, 8)[0]:
        raise ValueError(f"{path}: AVI WAVEFORMATEX average byte rate differs from canonical WAV codec configuration")
    scale, byte_rate, start, timed_bytes, suggested, quality, sample_size = struct.unpack_from("<IIIIIII", sh, 20)
    if scale != 1 or byte_rate <= 0 or not timed_bytes or sample_size != 0:
        raise ValueError(f"{path}: invalid prepared AVI VBR byte clock")
    duration = timed_bytes * scale / byte_rate
    if not 10 <= duration <= 13:
        raise ValueError(f"{path}: unexpected duration {duration}")
    if not movi_audio_sizes or idx_audio != len(movi_audio_sizes) or not movi_video or idx_video != movi_video:
        raise ValueError(f"{path}: movi/index counts disagree (audio {len(movi_audio_sizes)}/{idx_audio}, video {movi_video}/{idx_video})")
    audio_bytes = sum(movi_audio_sizes)
    ogg = validate_ogg_stream(bytes(movi_audio_payloads), f"{path}: AVI audio stream")
    if movi_type_pos is None:
        raise ValueError(f"{path}: missing movi list")
    movi_index_pairs = sorted(zip(movi_audio_positions, movi_audio_sizes))
    idx_index_pairs = sorted((movi_type_pos + offset, chunk_size) for offset, flags, chunk_size in idx_audio_entries)
    if movi_index_pairs != idx_index_pairs:
        raise ValueError(f"{path}: idx1 audio offsets/sizes do not map exactly to movi audio chunks")
    no_time = [bool(flags & 0x100) for _, flags, _ in sorted(idx_audio_entries)]
    if any(no_time):
        raise ValueError(f"{path}: duplicate Ogg headers must not be indexed with AVIIF_NO_TIME")
    if expected_tag == 0x674f:
        if movi_junk != 2 or junk_payloads != [b"OggS", b"OggS"]:
            raise ValueError(f"{path}: Mode-1 requires exactly two unindexed Ogg header pages as JUNK")
        header_bytes = sum(junk_sizes)
    else:
        if movi_junk != 0:
            raise ValueError(f"{path}: unexpected unindexed JUNK chunks ({movi_junk})")
        header_bytes = 0
    expected_timed_bytes = audio_bytes
    idx_timed_bytes = sum(size for _, flags, size in idx_audio_entries)
    if timed_bytes != expected_timed_bytes or idx_timed_bytes != expected_timed_bytes:
        raise ValueError(f"{path}: AVI byte clock mismatch (timed={timed_bytes}, indexed={expected_timed_bytes}, idx1={idx_timed_bytes})")
    return {"tag": f"0x{tag:04x}", "channels": channels, "sample_rate": sample_rate,
            "bits_per_sample": bits, "duration_seconds": round(duration, 3),
            "audio_chunks": len(movi_audio_sizes), "video_frames": movi_video,
            "video_sha256": video_digest.hexdigest(),
            "unindexed_header_chunks": movi_junk, "header_bytes": header_bytes, "timed_audio_bytes": timed_bytes,
            "ogg_pages": ogg["pages"], "ogg_logical_streams": ogg["logical_streams"],
            "ogg_eos_granules": ogg["eos_granules"], "bytes": len(data)}

def inspect_compressed_wave(path: Path, expected_tag: int) -> dict:
    data = path.read_bytes()
    if len(data) < 64 or data[:4] != b"RIFF" or data[8:12] != b"WAVE":
        raise ValueError(f"{path}: not a RIFF/WAVE file")
    riff_end = 8 + struct.unpack_from("<I", data, 4)[0]
    if riff_end != len(data):
        raise ValueError(f"{path}: RIFF length mismatch ({riff_end} != {len(data)})")
    chunks = {}
    for name, body, size in iter_chunks(data, 12, riff_end):
        if name in chunks:
            raise ValueError(f"{path}: duplicate top-level {name!r} chunk")
        chunks[name] = data[body:body+size]
    fmt = chunks.get(b"fmt ")
    payload = chunks.get(b"data")
    fact = chunks.get(b"fact")
    if fmt is None or payload is None or len(fmt) < 18:
        raise ValueError(f"{path}: missing/short fmt or data chunk")
    if fact is None or len(fact) != 4:
        raise ValueError(f"{path}: missing or malformed fact chunk")
    tag, channels, sample_rate, avg, align, bits, cb = struct.unpack_from("<HHIIHHH", fmt)
    expected_fact = 9792 if tag in (0x676f, 0x6770, 0x6771) else 529200
    actual_fact = struct.unpack("<I", fact)[0]
    if actual_fact != expected_fact:
        raise ValueError(f"{path}: expected legacy fact value {expected_fact}, got {actual_fact}")
    if tag != expected_tag or channels != 2 or sample_rate != 44100 or bits != 16:
        raise ValueError(f"{path}: unexpected WAVE format tag={tag:#06x}, channels={channels}, rate={sample_rate}, bits={bits}")
    if align != 1 or avg != 56250 or cb != len(fmt)-18:
        raise ValueError(f"{path}: expected the legacy ACM 44.1 kHz stereo Q=1.0 profile (nAvgBytesPerSec=56250, nBlockAlign=1) and a valid cbSize")
    if tag in (0x6750, 0x6770):
        if cb <= 8 or fmt[26:30] != b"OggS":
            raise ValueError(f"{path}: expected embedded Mode-2 Ogg extra data")
    elif cb != 8:
        raise ValueError(f"{path}: unexpected WAVEFORMATEX extra data size {cb}")
    if len(payload) < 64 or payload[:4] != b"OggS":
        raise ValueError(f"{path}: compressed WAVE data does not begin with an Ogg page")
    ogg = validate_ogg_stream(payload, f"{path}: compressed WAVE Ogg stream")
    return {"tag": f"0x{tag:04x}", "channels": channels, "sample_rate": sample_rate,
            "bits_per_sample": bits, "nAvgBytesPerSec": avg, "nBlockAlign": align,
            "cbSize": cb, "extra_data_sha256": hashlib.sha256(fmt[18:]).hexdigest(),
            "fact_value": struct.unpack("<I", fact)[0],
            "ogg_pages": ogg["pages"], "ogg_logical_streams": ogg["logical_streams"],
            "ogg_eos_granules": ogg["eos_granules"],
            "compressed_bytes": len(payload), "bytes": len(data)}

def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("root", nargs="?", default="test-data")
    p.add_argument("--write-manifest", action="store_true")
    args = p.parse_args()
    root = Path(args.root)
    expected_wav = {"input.wav", *(f"ovcm-{tag}.wav" for tag in TAGS)}
    expected_avi = {f"ovcm-{tag}.avi" for tag in TAGS}
    actual_wav = {path.name for path in (root / "wav").glob("*") if path.is_file()}
    actual_avi = {path.name for path in (root / "avi").glob("*") if path.is_file()}
    if actual_wav != expected_wav:
        raise ValueError(f"unexpected WAV corpus membership: missing={sorted(expected_wav-actual_wav)}, extra={sorted(actual_wav-expected_wav)}")
    if actual_avi != expected_avi:
        raise ValueError(f"unexpected AVI corpus membership: missing={sorted(expected_avi-actual_avi)}, extra={sorted(actual_avi-expected_avi)}")
    wav_path = root / "wav" / "input.wav"
    with wave.open(str(wav_path), "rb") as wav:
        info = {"channels": wav.getnchannels(), "sample_width": wav.getsampwidth(),
                "sample_rate": wav.getframerate(), "frames": wav.getnframes()}
        if info != {"channels": 2, "sample_width": 2, "sample_rate": 44100, "frames": 529200}:
            raise ValueError(f"unexpected canonical WAV properties: {info}")
        pcm = wav.readframes(wav.getnframes())
        if not pcm or not any(pcm):
            raise ValueError("canonical WAV is empty or silent")
    repo_root = Path(__file__).resolve().parents[2]
    legacy_binary = repo_root / "legacy" / "vorbis.acm"
    probe_source = repo_root / "experiments" / "src" / "vorbisacm" / "experiments" / "acm_encoder_probe.cpp"
    if not legacy_binary.is_file() or not probe_source.is_file():
        raise ValueError("legacy ACM binary or process-local authoring probe source is missing")
    def git_blob_sha1(path: Path, *, text_file: bool = False) -> str:
        # Git blob identity is byte-exact. Normalize checkout line endings only
        # for known text sources; never rewrite immutable binary artifacts.
        content = path.read_bytes()
        if text_file:
            content = content.replace(b"\\r\\n", b"\\n")
        return hashlib.sha1(f"blob {len(content)}\\0".encode("ascii") + content).hexdigest()
    legacy_blob = git_blob_sha1(legacy_binary)
    expected_legacy_blob = "b3cbe91134df92b67f1201000778f98724c098a9"
    if legacy_blob != expected_legacy_blob:
        raise ValueError(f"immutable legacy ACM binary identity mismatch: {legacy_blob}")
    report = {"schema": 3,
              "provenance": {
                  "encoder": "immutable legacy/vorbis.acm",
                  "legacy_acm_git_blob_sha1": legacy_blob,
                  "profile_index": 32,
                  "quality": 1.0,
                  "nominal_nAvgBytesPerSec": 56250,
                  "pcm_source_sha256": hashlib.sha256(pcm).hexdigest(),
                  "encoder_probe_source_git_blob_sha1": git_blob_sha1(probe_source, text_file=True),
                  "audio_authoring": "process-local ACM Manager; no ACM rebuild/install/register",
                  "avi_audio_mux": "stream copy from ACM-authored compressed WAV; no audio re-encode"
              },
              "wav": {**info, "bytes": wav_path.stat().st_size},
              "compressed_wav": {}, "avi": {}, "sha256": {}}
    for tag in TAGS:
        wave_path = root / "wav" / f"ovcm-{tag}.wav"
        report["compressed_wav"][tag] = inspect_compressed_wave(wave_path, int(tag, 16))
        path = root / "avi" / f"ovcm-{tag}.avi"
        report["avi"][tag] = inspect_avi(path, int(tag, 16))
    video_hashes = {item["video_sha256"] for item in report["avi"].values()}
    audio_formats = {(item["channels"], item["sample_rate"], item["bits_per_sample"]) for item in report["avi"].values()}
    durations = [item["duration_seconds"] for item in report["avi"].values()]
    if len(video_hashes) != 1:
        raise ValueError("all six AVI files must contain the exact same video frames")
    if len(audio_formats) != 1:
        raise ValueError(f"six AVI audio formats are not consistent: {audio_formats}")
    if max(durations) - min(durations) > 0.05:
        raise ValueError(f"six AVI durations are not aligned: {durations}")
    for path in [wav_path, *(root / "wav" / f"ovcm-{tag}.wav" for tag in TAGS), *(root / "avi" / f"ovcm-{tag}.avi" for tag in TAGS)]:
        report["sha256"][path.relative_to(root).as_posix()] = hashlib.sha256(path.read_bytes()).hexdigest()
    manifest = root / "manifest.json"
    if args.write_manifest:
        manifest.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    else:
        recorded = json.loads(manifest.read_text(encoding="utf-8"))
        if recorded != report:
            mismatches = [key for key in sorted(set(recorded) | set(report)) if recorded.get(key) != report.get(key)]
            raise ValueError("manifest.json differs in sections: " + ", ".join(mismatches) + "; update it deliberately")
    print(json.dumps(report, indent=2))
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
