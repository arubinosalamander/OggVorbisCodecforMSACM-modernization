#!/usr/bin/env python3
"""Validate the canonical shared PCM WAV and six video-bearing OVCM AVI fixtures."""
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

def inspect_avi(path: Path, expected_tag: int) -> dict:
    data = path.read_bytes()
    if len(data) < 12 or data[:4] != b"RIFF" or data[8:12] != b"AVI ":
        raise ValueError(f"{path}: not a RIFF AVI")
    riff_end = 8 + struct.unpack_from("<I", data, 4)[0]
    if riff_end != len(data):
        raise ValueError(f"{path}: RIFF length mismatch ({riff_end} != {len(data)})")
    audio = None
    video = False
    movi_audio = movi_video = idx_audio = idx_video = 0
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
                for cn, cb, cs in iter_chunks(data, body+4, body+size):
                    nested = iter_chunks(data, cb+4, cb+cs) if cn == b"LIST" and data[cb:cb+4] == b"rec " else ((cn, cb, cs),)
                    for nn, nb, ns in nested:
                        if nn[2:4] == b"wb": movi_audio += 1
                        elif nn[2:4] in (b"db", b"dc"): movi_video += 1
        elif name == b"idx1":
            if size % 16: raise ValueError(f"{path}: malformed idx1")
            for off in range(body, body+size, 16):
                suffix = data[off+2:off+4]
                if suffix == b"wb": idx_audio += 1
                elif suffix in (b"db", b"dc"): idx_video += 1
    if not audio or not video:
        raise ValueError(f"{path}: expected both audio and video streams")
    sh, sf = audio
    if len(sf) < 18: raise ValueError(f"{path}: short WAVEFORMATEX")
    tag, channels, rate, avg, align, bits, cb = struct.unpack_from("<HHIIHHH", sf)
    if tag != expected_tag or channels not in (1,2) or not rate or bits != 16:
        raise ValueError(f"{path}: invalid audio format tag={tag:#06x}, channels={channels}, rate={rate}, bits={bits}")
    if align != 0 or cb != len(sf)-18:
        raise ValueError(f"{path}: invalid AVI VBR WAVEFORMATEX block-align/cbSize")
    scale, rate_time, start, length, suggested, quality, sample_size = struct.unpack_from("<IIIIIII", sh, 20)
    if not scale or not rate_time or not length or sample_size != 0:
        raise ValueError(f"{path}: invalid AVI VBR stream header")
    duration = length * scale / rate_time
    if not 10 <= duration <= 13:
        raise ValueError(f"{path}: unexpected duration {duration}")
    if not movi_audio or movi_audio != length or idx_audio != length or not movi_video or idx_video != movi_video:
        raise ValueError(f"{path}: movi/index counts disagree (audio {movi_audio}/{idx_audio}/{length}, video {movi_video}/{idx_video})")
    return {"tag": f"0x{tag:04x}", "duration_seconds": round(duration, 3),
            "audio_pages": movi_audio, "video_frames": movi_video, "bytes": len(data)}

def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("root", nargs="?", default="test-data")
    p.add_argument("--write-manifest", action="store_true")
    args = p.parse_args()
    root = Path(args.root)
    wav_path = root / "input.wav"
    with wave.open(str(wav_path), "rb") as wav:
        info = {"channels": wav.getnchannels(), "sample_width": wav.getsampwidth(),
                "sample_rate": wav.getframerate(), "frames": wav.getnframes()}
        if info != {"channels": 2, "sample_width": 2, "sample_rate": 44100, "frames": 529200}:
            raise ValueError(f"unexpected canonical WAV properties: {info}")
        pcm = wav.readframes(wav.getnframes())
        if not pcm or not any(pcm):
            raise ValueError("canonical WAV is empty or silent")
    report = {"schema": 1, "wav": {**info, "bytes": wav_path.stat().st_size},
              "avi": {}, "sha256": {}}
    for tag in TAGS:
        path = root / f"ovcm-{tag}.avi"
        report["avi"][tag] = inspect_avi(path, int(tag, 16))
    for path in [wav_path, *(root / f"ovcm-{tag}.avi" for tag in TAGS)]:
        report["sha256"][path.name] = hashlib.sha256(path.read_bytes()).hexdigest()
    manifest = root / "manifest.json"
    if args.write_manifest:
        manifest.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    else:
        recorded = json.loads(manifest.read_text(encoding="utf-8"))
        if recorded != report:
            raise ValueError("manifest.json does not match current test-data files; update it deliberately")
    print(json.dumps(report, indent=2))
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
