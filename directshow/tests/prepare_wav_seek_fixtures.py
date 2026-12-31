#!/usr/bin/env python3
"""Create temporary WAVE seek fixtures with a duration-corrected average byte rate.

For Mode 3/3+, the original nominal rate is also preserved in the private OVM3
extension so the decoder can select the exact RC3 setup profile after WAVE Parser
seeking metadata has been normalized. The checked-in corpus is never modified.
"""
from __future__ import annotations

import argparse
import json
import struct
import wave
from pathlib import Path

TAGS = ("674f", "6750", "6751", "676f", "6770", "6771")
MODE3_TAGS = {"6751", "6771"}


def read_chunks(data: bytearray) -> tuple[int, int, int, int, int, int, int, int]:
    if len(data) < 12 or data[:4] != b"RIFF" or data[8:12] != b"WAVE":
        raise ValueError("not a RIFF/WAVE file")
    offset = 12
    fmt_avg_offset = data_size = sample_rate = block_align = None
    fmt_payload = fmt_size_offset = fmt_size = cb_size = None
    while offset + 8 <= len(data):
        chunk_id = bytes(data[offset : offset + 4])
        chunk_size_offset = offset + 4
        chunk_size = struct.unpack_from("<I", data, chunk_size_offset)[0]
        payload = offset + 8
        if payload + chunk_size > len(data):
            raise ValueError(f"truncated {chunk_id!r} chunk")
        if chunk_id == b"fmt ":
            if chunk_size < 18:
                raise ValueError("fmt chunk is shorter than WAVEFORMATEX")
            sample_rate = struct.unpack_from("<I", data, payload + 4)[0]
            fmt_avg_offset = payload + 8
            block_align = struct.unpack_from("<H", data, payload + 12)[0]
            cb_size = struct.unpack_from("<H", data, payload + 16)[0]
            if 18 + cb_size > chunk_size:
                raise ValueError("WAVEFORMATEX cbSize exceeds fmt chunk")
            fmt_payload = payload
            fmt_size_offset = chunk_size_offset
            fmt_size = chunk_size
        elif chunk_id == b"data":
            data_size = chunk_size
        offset = payload + chunk_size + (chunk_size & 1)
    if None in (fmt_avg_offset, data_size, sample_rate, block_align,
                fmt_payload, fmt_size_offset, fmt_size, cb_size):
        raise ValueError("missing fmt or data chunk")
    return (fmt_avg_offset, data_size, sample_rate, block_align,
            fmt_payload, fmt_size_offset, fmt_size, cb_size)


def append_ovm3_profile(data: bytearray, fmt_payload: int,
                        fmt_size_offset: int, fmt_size: int,
                        cb_size: int, original_average: int) -> bool:
    if cb_size < 8:
        raise ValueError("Mode 3 WAVEFORMATEX must contain the two version DWORDs")
    extra_start = fmt_payload + 18
    extra = bytes(data[extra_start : extra_start + cb_size])
    if len(extra) >= 16 and extra[8:12] == b"OVM3":
        struct.pack_into("<I", data, extra_start + 12, original_average)
        return False
    record = b"OVM3" + struct.pack("<I", original_average)
    insert_at = extra_start + cb_size
    data[insert_at:insert_at] = record
    struct.pack_into("<H", data, fmt_payload + 16, cb_size + len(record))
    struct.pack_into("<I", data, fmt_size_offset, fmt_size + len(record))
    riff_size = struct.unpack_from("<I", data, 4)[0]
    struct.pack_into("<I", data, 4, riff_size + len(record))
    return True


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
        (avg_offset, data_size, sample_rate, block_align, fmt_payload,
         fmt_size_offset, fmt_size, cb_size) = read_chunks(data)
        if sample_rate != reference_rate:
            raise ValueError(f"{source}: sample rate {sample_rate} != reference {reference_rate}")
        original_avg = struct.unpack_from("<I", data, avg_offset)[0]
        normalized_avg = max(1, (data_size * reference_rate + frames - 1) // frames)
        ovm3_added = False
        if tag in MODE3_TAGS:
            ovm3_added = append_ovm3_profile(
                data, fmt_payload, fmt_size_offset, fmt_size, cb_size, original_avg)
        struct.pack_into("<I", data, avg_offset, normalized_avg)
        output.write_bytes(data)
        block_align_probe = None
        if args.block_align_probe_dir:
            probe = bytearray(source.read_bytes())
            probe_avg_offset, *_ = read_chunks(probe)
            # Keep the original nominal average; only probe whether WAVE Parser
            # uses nBlockAlign to choose duration.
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
            "ovm3_profile_extension_added": ovm3_added,
            "block_align": block_align,
            "output": str(output),
            "block_align_zero_probe": str(block_align_probe) if block_align_probe else None,
        })
    print(json.dumps(report, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
