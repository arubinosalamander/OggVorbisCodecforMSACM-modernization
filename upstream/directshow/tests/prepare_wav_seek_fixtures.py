#!/usr/bin/env python3
"""Create temporary WAVE copies with a duration-consistent average byte rate.

The canonical compressed fixtures preserve legacy nominal nAvgBytesPerSec values.
For non-pseudo-CBR VBR files that nominal rate can be far above the actual average
payload rate, causing WAVE Parser time-to-byte seeks to land at the wrong offset.
This tool adjusts only the fmt.nAvgBytesPerSec field in temporary copies; it never
modifies the checked-in corpus.
"""
from __future__ import annotations

import argparse
import json
import struct
import wave
from pathlib import Path

TAGS = ("674f", "6750", "6751", "676f", "6770", "6771")


def read_chunks(data: bytearray) -> tuple[int, int, int, int]:
    if len(data) < 12 or data[:4] != b"RIFF" or data[8:12] != b"WAVE":
        raise ValueError("not a RIFF/WAVE file")
    offset = 12
    fmt_avg_offset = data_size = sample_rate = block_align = None
    while offset + 8 <= len(data):
        chunk_id = bytes(data[offset : offset + 4])
        chunk_size = struct.unpack_from("<I", data, offset + 4)[0]
        payload = offset + 8
        if payload + chunk_size > len(data):
            raise ValueError(f"truncated {chunk_id!r} chunk")
        if chunk_id == b"fmt ":
            if chunk_size < 16:
                raise ValueError("fmt chunk is shorter than WAVEFORMATEX base fields")
            sample_rate = struct.unpack_from("<I", data, payload + 4)[0]
            fmt_avg_offset = payload + 8
            block_align = struct.unpack_from("<H", data, payload + 12)[0]
        elif chunk_id == b"data":
            data_size = chunk_size
        offset = payload + chunk_size + (chunk_size & 1)
    if None in (fmt_avg_offset, data_size, sample_rate, block_align):
        raise ValueError("missing fmt or data chunk")
    return fmt_avg_offset, data_size, sample_rate, block_align


def append_mode3_profile_average(data: bytearray, original_average: int) -> None:
    """Preserve the RC3 setup profile in a private WAVEFORMATEX test extension."""
    offset = 12
    while offset + 8 <= len(data):
        chunk_id = bytes(data[offset : offset + 4])
        chunk_size = struct.unpack_from("<I", data, offset + 4)[0]
        payload = offset + 8
        if chunk_id == b"fmt ":
            if chunk_size < 26:
                raise ValueError("Mode 3 fmt chunk is too short for its extra fields")
            cb_size = struct.unpack_from("<H", data, payload + 16)[0]
            if cb_size != 8:
                raise ValueError(f"expected 8-byte Mode 3 extra data, got {cb_size}")
            extension = b"OVM3" + struct.pack("<I", original_average)
            insert_at = payload + 18 + cb_size
            data[insert_at:insert_at] = extension
            struct.pack_into("<I", data, offset + 4, chunk_size + len(extension))
            struct.pack_into("<H", data, payload + 16, cb_size + len(extension))
            struct.pack_into("<I", data, 4, len(data) - 8)
            return
        offset = payload + chunk_size + (chunk_size & 1)
    raise ValueError("missing fmt chunk for Mode 3 profile extension")


def pcm_duration(reference_wav: Path) -> tuple[int, int, float]:
    with wave.open(str(reference_wav), "rb") as source:
        if source.getcomptype() != "NONE":
            raise ValueError("reference WAV must be uncompressed PCM")
        frames = source.getnframes()
        rate = source.getframerate()
        if frames <= 0 or rate <= 0:
            raise ValueError("reference WAV has invalid duration")
        return frames, rate, frames / rate


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input-dir", type=Path, required=True)
    parser.add_argument("--reference", type=Path, required=True)
    parser.add_argument("--output-dir", type=Path, required=True)
    parser.add_argument("--block-align-probe-dir", type=Path)
    args = parser.parse_args()

    frames, reference_rate, duration = pcm_duration(args.reference)
    args.output_dir.mkdir(parents=True, exist_ok=True)
    if args.block_align_probe_dir:
        args.block_align_probe_dir.mkdir(parents=True, exist_ok=True)
    report = []
    for tag in TAGS:
        source = args.input_dir / f"ovcm-{tag}.wav"
        output = args.output_dir / source.name
        data = bytearray(source.read_bytes())
        avg_offset, data_size, sample_rate, block_align = read_chunks(data)
        if sample_rate != reference_rate:
            raise ValueError(f"{source}: sample rate {sample_rate} != reference {reference_rate}")
        original_avg = struct.unpack_from("<I", data, avg_offset)[0]
        normalized_avg = max(1, round(data_size / duration))
        struct.pack_into("<I", data, avg_offset, normalized_avg)
        if tag in ("6751", "6771"):
            append_mode3_profile_average(data, original_avg)
        output.write_bytes(data)
        block_align_probe = None
        if args.block_align_probe_dir:
            probe = bytearray(source.read_bytes())
            probe_avg_offset, _, _, _ = read_chunks(probe)
            # Keep the nominal average rate used for codec setup reconstruction;
            # only probe whether WAVE Parser uses nBlockAlign to choose duration.
            struct.pack_into("<H", probe, probe_avg_offset + 4, 0)
            block_align_probe = args.block_align_probe_dir / source.name
            block_align_probe.write_bytes(probe)
        report.append({
            "tag": f"0x{tag}",
            "data_bytes": data_size,
            "reference_frames": frames,
            "duration_seconds": round(duration, 6),
            "original_avg_bytes_per_sec": original_avg,
            "normalized_avg_bytes_per_sec": normalized_avg,
            "preserved_mode3_profile_average": original_avg if tag in ("6751", "6771") else None,
            "block_align": block_align,
            "output": str(output),
            "block_align_zero_probe": str(block_align_probe) if block_align_probe else None,
        })
    print(json.dumps(report, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
