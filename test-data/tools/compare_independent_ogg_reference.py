#!/usr/bin/env python3
"""Compare every OVCM WAV decode with FFmpeg's independent native Ogg/Vorbis decoder."""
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


def read_ovcm_wav(path: Path) -> tuple[int, bytes, bytes]:
    raw = path.read_bytes()
    if len(raw) < 12 or raw[:4] != b"RIFF" or raw[8:12] != b"WAVE":
        raise ValueError(f"{path}: not a RIFF/WAVE file")
    riff_end = min(len(raw), struct.unpack_from("<I", raw, 4)[0] + 8)
    pos = 12
    fmt = None
    data = None
    while pos + 8 <= riff_end:
        name = raw[pos:pos + 4]
        size = struct.unpack_from("<I", raw, pos + 4)[0]
        start = pos + 8
        if size > riff_end - start:
            raise ValueError(f"{path}: truncated RIFF chunk")
        if name == b"fmt ":
            fmt = raw[start:start + size]
        elif name == b"data":
            data = raw[start:start + size]
        pos = start + size + (size & 1)
    if fmt is None or data is None or len(fmt) < 26:
        raise ValueError(f"{path}: missing or short OVCM fmt/data chunk")
    format_tag = struct.unpack_from("<H", fmt, 0)[0]
    return format_tag, fmt, data


def complete_ogg_pages(data: bytes, context: str) -> bytes:
    """Trim only the single zero alignment byte after a WAVEFORMATEX Ogg header."""
    pos = 0
    while pos < len(data):
        if pos + 27 > len(data) or data[pos:pos + 4] != b"OggS":
            if data[pos:] in (b"", b"\x00"):
                return data[:pos]
            raise ValueError(f"{context}: unexpected bytes after Ogg pages at offset {pos}")
        segment_count = data[pos + 26]
        header_size = 27 + segment_count
        if pos + header_size > len(data):
            raise ValueError(f"{context}: truncated Ogg lacing table")
        body_size = sum(data[pos + 27:pos + header_size])
        page_size = header_size + body_size
        if pos + page_size > len(data):
            raise ValueError(f"{context}: truncated Ogg page")
        pos += page_size
    return data


def primary_ogg_stream(data: bytes, context: str) -> bytes:
    """Keep the primary serial-0 Vorbis stream; discard the auxiliary padding stream."""
    pos = 0
    output = bytearray()
    serial_counts: dict[int, int] = {}
    while pos < len(data):
        if pos + 27 > len(data) or data[pos:pos + 4] != b"OggS":
            raise ValueError(f"{context}: invalid Ogg page capture at byte {pos}")
        segment_count = data[pos + 26]
        header_size = 27 + segment_count
        if pos + header_size > len(data):
            raise ValueError(f"{context}: truncated Ogg lacing table")
        body_size = sum(data[pos + 27:pos + header_size])
        page_size = header_size + body_size
        if pos + page_size > len(data):
            raise ValueError(f"{context}: truncated Ogg page")
        serial = struct.unpack_from("<I", data, pos + 14)[0]
        serial_counts[serial] = serial_counts.get(serial, 0) + 1
        if serial == 0:
            output.extend(data[pos:pos + page_size])
        pos += page_size
    if not output.startswith(b"OggS") or b"\x01vorbis" not in output[:8192]:
        raise ValueError(f"{context}: primary stream has no in-band Vorbis identification header")
    print(f"{context}: Ogg streams={serial_counts}; primary bytes={len(output)}")
    return bytes(output)


def has_inband_vorbis_headers(data: bytes, label: str) -> bool:
    offset = 0
    while offset + 27 <= len(data):
        if data[offset:offset + 4] != b"OggS":
            raise ValueError(f"{label}: invalid Ogg capture pattern while checking in-band headers")
        segments = data[offset + 26]
        header_end = offset + 27 + segments
        if header_end > len(data):
            raise ValueError(f"{label}: truncated Ogg lacing while checking in-band headers")
        body_size = sum(data[offset + 27:header_end])
        page_end = header_end + body_size
        if page_end > len(data):
            raise ValueError(f"{label}: truncated Ogg page while checking in-band headers")
        serial = struct.unpack_from("<I", data, offset + 14)[0]
        if serial == 0:
            flags = data[offset + 5]
            body = data[header_end:page_end]
            return bool(flags & 0x02) and body.startswith(b"\x01vorbis")
        offset = page_end
    return False


def build_ogg_stream(path: Path, formats: dict[int, bytes]) -> tuple[int, bytes, str]:
    format_tag, fmt, data = read_ovcm_wav(path)
    inband = has_inband_vorbis_headers(data, path.name)
    if format_tag in (0x674F, 0x676F):
        if not inband:
            raise ValueError(f"{path}: Mode 1 is missing its required in-band BOS/header pages")
        joined = data
        header_source = "in-band Mode 1 headers"
    elif format_tag in (0x6750, 0x6770):
        extra = complete_ogg_pages(fmt[26:], f"{path} fmt header")
        if not extra:
            raise ValueError(f"{path}: Mode 2 WAVEFORMATEX extra data has no complete Ogg headers")
        if inband:
            joined = data
            header_source = "in-band headers (Mode 2 extra pages also present)"
        else:
            joined = extra + data
            header_source = "Mode 2 WAVEFORMATEX extra pages (headerless payload)"
    elif format_tag in (0x6751, 0x6771):
        companion_tag = format_tag - 1
        companion_fmt = formats.get(companion_tag)
        if companion_fmt is None:
            raise ValueError(f"{path}: matching Mode-2 companion {companion_tag:04x} was not supplied")
        fields = struct.unpack_from("<HHIIHH", fmt, 0)
        companion_fields = struct.unpack_from("<HHIIHH", companion_fmt, 0)
        if fields[1:6] != companion_fields[1:6] or fmt[18:26] != companion_fmt[18:26]:
            raise ValueError(f"{path}: Mode-2 companion format tuple does not match")
        if inband:
            joined = data
            header_source = "in-band headers (Mode 3 setup remains profile-derived for seek)"
        else:
            header = complete_ogg_pages(companion_fmt[26:], f"{path} companion header")
            joined = header + data
            header_source = f"matching Mode-2 companion {companion_tag:04x} (headerless payload)"
    else:
        raise ValueError(f"{path}: unsupported OVCM WAVE tag 0x{format_tag:04x}")
    return format_tag, primary_ogg_stream(joined, path.name), header_source


def decode_native_vorbis(ffmpeg: str, ogg_data: bytes) -> array.array:
    with tempfile.TemporaryDirectory(prefix="ovcm-native-reference-") as temp:
        source = Path(temp) / "primary.ogg"
        output = Path(temp) / "reference.wav"
        source.write_bytes(ogg_data)
        command = [
            ffmpeg, "-hide_banner", "-v", "error",
            "-c:a", "vorbis", "-f", "ogg", "-i", str(source),
            "-map", "0:a:0", "-c:a", "pcm_s16le", "-f", "wav", str(output), "-y",
        ]
        result = subprocess.run(command, capture_output=True, text=True)
        if result.returncode:
            raise RuntimeError(f"native FFmpeg Vorbis decode failed: {result.stderr.strip()}")
        return read_decoded_wav(output)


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
        raise ValueError(f"sample count mismatch: reference={len(reference)}, candidate={len(candidate)}")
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
    parser.add_argument("--ffmpeg", required=True, help="FFmpeg CLI with native vorbis decoder and ogg demuxer enabled")
    parser.add_argument("--reference-wavs", nargs="+", type=Path, required=True,
                        help="All six canonical OVCM compressed-WAV fixtures")
    parser.add_argument("--decoded-wavs", nargs="+", type=Path, required=True,
                        help="Matching PCM WAV outputs produced by the OVCM integration")
    parser.add_argument("--max-abs", type=int, default=2)
    parser.add_argument("--max-rmse", type=float, default=1.5)
    parser.add_argument("--min-correlation", type=float, default=0.9999999)
    args = parser.parse_args()

    format_chunks = {}
    parsed = {}
    for path in args.reference_wavs:
        format_tag, fmt, _ = read_ovcm_wav(path)
        format_chunks[format_tag] = fmt
        parsed[format_tag] = path

    decoded_by_tag = {path.stem[-4:].lower(): path for path in args.decoded_wavs}
    if len(decoded_by_tag) != len(args.decoded_wavs):
        raise ValueError("decoded output names must end in their four-character OVCM tag")

    failures = 0
    for format_tag, path in parsed.items():
        tag = f"{format_tag:04x}"
        try:
            decoded_path = decoded_by_tag.get(tag.lower())
            if decoded_path is None:
                raise ValueError(f"no decoded PCM output supplied for tag {tag}")
            _, ogg, header_source = build_ogg_stream(path, format_chunks)
            reference = decode_native_vorbis(args.ffmpeg, ogg)
            metrics = compare(reference, read_decoded_wav(decoded_path))
            passed = (
                metrics["max_abs"] <= args.max_abs
                and metrics["rmse"] <= args.max_rmse
                and metrics["correlation"] >= args.min_correlation
            )
            print(
                f"{'PASS' if passed else 'FAIL'} {tag} ({header_source}): "
                f"frames={metrics['frames']} MAE={metrics['mae']:.6f} "
                f"RMSE={metrics['rmse']:.6f} max_abs={metrics['max_abs']} "
                f"correlation={metrics['correlation']:.12f} "
                f"exact={metrics['exact_fraction']:.6f}"
            )
            if not passed:
                failures += 1
        except Exception as error:
            failures += 1
            print(f"FAIL {tag}: {error}", file=sys.stderr)
    if failures:
        print(f"Independent reference comparison failures: {failures}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
