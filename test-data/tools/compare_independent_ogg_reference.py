#!/usr/bin/env python3
"""Compare OVCM decoded PCM against FFmpeg's independent native Ogg/Vorbis decoder."""
from __future__ import annotations

import argparse
import array
import math
import struct
import subprocess
import sys
import tempfile
import wave
from pathlib import Path


def read_ovcm_data(path: Path) -> bytes:
    raw = path.read_bytes()
    if len(raw) < 12 or raw[:4] != b"RIFF" or raw[8:12] != b"WAVE":
        raise ValueError(f"{path}: not a RIFF/WAVE file")
    riff_end = min(len(raw), struct.unpack_from("<I", raw, 4)[0] + 8)
    pos = 12
    while pos + 8 <= riff_end:
        name = raw[pos:pos + 4]
        size = struct.unpack_from("<I", raw, pos + 4)[0]
        start = pos + 8
        if size > riff_end - start:
            raise ValueError(f"{path}: truncated RIFF chunk")
        if name == b"data":
            return raw[start:start + size]
        pos = start + size + (size & 1)
    raise ValueError(f"{path}: no data chunk")


def primary_ogg_stream(data: bytes) -> bytes:
    """Keep the serial-0 Vorbis stream; discard the auxiliary empty/padding stream."""
    pos = 0
    output = bytearray()
    serial_counts: dict[int, int] = {}
    while pos < len(data):
        if pos + 27 > len(data) or data[pos:pos + 4] != b"OggS":
            raise ValueError(f"invalid Ogg page capture at byte {pos}")
        segment_count = data[pos + 26]
        header_size = 27 + segment_count
        if pos + header_size > len(data):
            raise ValueError(f"truncated Ogg lacing table at byte {pos}")
        body_size = sum(data[pos + 27:pos + header_size])
        page_size = header_size + body_size
        if pos + page_size > len(data):
            raise ValueError(f"truncated Ogg page at byte {pos}")
        serial = struct.unpack_from("<I", data, pos + 14)[0]
        serial_counts[serial] = serial_counts.get(serial, 0) + 1
        if serial == 0:
            output.extend(data[pos:pos + page_size])
        pos += page_size
    if not output.startswith(b"OggS"):
        raise ValueError("serial-0 Ogg stream not found")
    if b"\x01vorbis" not in output[:8192]:
        raise ValueError("serial-0 stream does not contain an in-band Vorbis identification header")
    print(f"Ogg page streams: {serial_counts}; primary serial-0 bytes={len(output)}")
    return bytes(output)


def decode_native_vorbis(ffmpeg: str, ogg_data: bytes, destination: Path) -> array.array:
    with tempfile.TemporaryDirectory(prefix="ovcm-native-reference-") as temp:
        source = Path(temp) / "primary.ogg"
        output = Path(temp) / "reference.pcm"
        source.write_bytes(ogg_data)
        command = [
            ffmpeg, "-hide_banner", "-v", "error",
            "-c:a", "vorbis", "-f", "ogg", "-i", str(source),
            "-map", "0:a:0", "-c:a", "pcm_s16le",
            "-ar", "44100", "-ac", "2", "-f", "s16le", str(output), "-y",
        ]
        result = subprocess.run(command, capture_output=True, text=True)
        if result.returncode:
            raise RuntimeError(f"native FFmpeg Vorbis decode failed: {result.stderr.strip()}")
        pcm = array.array("h")
        pcm.frombytes(output.read_bytes())
        if sys.byteorder != "little":
            pcm.byteswap()
        destination.write_bytes(pcm.tobytes())
        return pcm


def read_decoded_wav(path: Path) -> array.array:
    with wave.open(str(path), "rb") as wav:
        if (wav.getnchannels(), wav.getsampwidth(), wav.getframerate()) != (2, 2, 44100):
            raise ValueError(f"{path}: expected stereo PCM16 at 44100 Hz")
        pcm = array.array("h")
        pcm.frombytes(wav.readframes(wav.getnframes()))
        if sys.byteorder != "little":
            pcm.byteswap()
        return pcm


def compare(reference: array.array, candidate: array.array) -> dict[str, float | int]:
    if len(reference) != len(candidate):
        raise ValueError(f"frame count mismatch: reference={len(reference)//2}, candidate={len(candidate)//2}")
    count = len(reference)
    differences = [int(a) - int(b) for a, b in zip(reference, candidate)]
    mae = sum(abs(x) for x in differences) / count
    rmse = math.sqrt(sum(x * x for x in differences) / count)
    mean_ref = sum(reference) / count
    mean_candidate = sum(candidate) / count
    variance_ref = sum((x - mean_ref) ** 2 for x in reference)
    variance_candidate = sum((x - mean_candidate) ** 2 for x in candidate)
    covariance = sum((reference[i] - mean_ref) * (candidate[i] - mean_candidate) for i in range(count))
    correlation = covariance / math.sqrt(variance_ref * variance_candidate) if variance_ref and variance_candidate else 0.0
    return {
        "frames": count // 2,
        "mae": mae,
        "rmse": rmse,
        "max_abs": max(abs(x) for x in differences),
        "correlation": correlation,
        "exact_fraction": sum(x == 0 for x in differences) / count,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ffmpeg", required=True, help="FFmpeg CLI with the native vorbis decoder enabled")
    parser.add_argument("--reference-wavs", nargs="+", type=Path, required=True,
                        help="Mode-1 OVCM WAV fixtures with in-band Vorbis headers (e.g. 674f and 676f)")
    parser.add_argument("--decoded-wavs", nargs="+", type=Path, required=True,
                        help="PCM WAV outputs produced by the OVCM integration")
    parser.add_argument("--max-abs", type=int, default=2)
    parser.add_argument("--max-rmse", type=float, default=1.5)
    parser.add_argument("--min-correlation", type=float, default=0.9999999)
    args = parser.parse_args()

    with tempfile.TemporaryDirectory(prefix="ovcm-independent-ogg-") as temp:
        for reference_wav in args.reference_wavs:
            ogg = primary_ogg_stream(read_ovcm_data(reference_wav))
            raw_reference = Path(temp) / f"{reference_wav.stem}-native-reference.pcm"
            reference = decode_native_vorbis(args.ffmpeg, ogg, raw_reference)
            print(f"Independent reference: {reference_wav} -> {len(reference)//2} frames")
            for decoded_wav in args.decoded_wavs:
                metrics = compare(reference, read_decoded_wav(decoded_wav))
                passed = (
                    metrics["max_abs"] <= args.max_abs
                    and metrics["rmse"] <= args.max_rmse
                    and metrics["correlation"] >= args.min_correlation
                )
                print(
                    f"{'PASS' if passed else 'FAIL'} {decoded_wav.name} vs {reference_wav.name}: "
                    f"frames={metrics['frames']} MAE={metrics['mae']:.6f} "
                    f"RMSE={metrics['rmse']:.6f} max_abs={metrics['max_abs']} "
                    f"correlation={metrics['correlation']:.12f} "
                    f"exact={metrics['exact_fraction']:.6f}"
                )
                if not passed:
                    return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
