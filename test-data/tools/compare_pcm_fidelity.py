#!/usr/bin/env python3
"""Report non-gating PCM fidelity metrics against a mono or stereo PCM16 source WAV.

This compares complete sequential decodes, not seek output. Metrics are
diagnostic only: Vorbis is lossy, so decoded samples are not expected to match
the source exactly. No threshold is used as a release gate.
"""
from __future__ import annotations

import argparse
import array
import math
import sys
import wave
from pathlib import Path


def read_pcm(path: Path) -> tuple[int, int, list[array.array]]:
    with wave.open(str(path), "rb") as wav:
        channels, width, rate, frames = (
            wav.getnchannels(), wav.getsampwidth(), wav.getframerate(), wav.getnframes()
        )
        if width != 2 or channels not in (1, 2):
            raise ValueError(f"{path}: expected mono or stereo PCM16")
        raw = wav.readframes(frames)
    samples = array.array("h")
    samples.frombytes(raw)
    if sys.byteorder != "little":
        samples.byteswap()
    return rate, frames, [samples[channel::channels] for channel in range(channels)]


def metrics(reference: array.array, decoded: array.array) -> dict[str, float]:
    if len(reference) != len(decoded) or not reference:
        raise ValueError("PCM lengths differ or are empty")
    n = len(reference)
    mean_ref = sum(reference) / n
    mean_dec = sum(decoded) / n
    err2 = 0.0
    err1 = 0.0
    var_ref = 0.0
    var_dec = 0.0
    covariance = 0.0
    energy = 0.0
    for x, y in zip(reference, decoded):
        dx, dy = x - mean_ref, y - mean_dec
        error = y - x
        err1 += abs(error)
        err2 += error * error
        var_ref += dx * dx
        var_dec += dy * dy
        covariance += dx * dy
        energy += y * y
    denom = math.sqrt(var_ref * var_dec)
    correlation = covariance / denom if denom else 0.0
    return {
        "mae": err1 / n,
        "rmse": math.sqrt(err2 / n),
        "correlation": correlation,
        "reference_rms": math.sqrt(var_ref / n),
        "decoded_rms": math.sqrt(energy / n),
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--require-exact-frames", action="store_true",
                        help="fail if decoded and reference PCM frame counts differ")
    parser.add_argument("reference", type=Path)
    parser.add_argument("decoded", type=Path)
    args = parser.parse_args()
    ref_rate, ref_frames, ref_channels = read_pcm(args.reference)
    dec_rate, dec_frames, dec_channels = read_pcm(args.decoded)
    if ref_rate != dec_rate:
        raise ValueError(f"sample-rate mismatch: reference={ref_rate}, decoded={dec_rate}")
    if len(ref_channels) != len(dec_channels):
        raise ValueError(f"channel-count mismatch: reference={len(ref_channels)}, decoded={len(dec_channels)}")
    common_frames = min(ref_frames, dec_frames)
    print(
        f"{args.decoded}: reference={ref_frames / ref_rate:.3f}s "
        f"decoded={dec_frames / dec_rate:.3f}s "
        f"compared={common_frames / ref_rate:.3f}s"
    )
    if ref_frames != dec_frames:
        print(f"  FRAME COUNT DIFFERENCE: {dec_frames - ref_frames:+d}")
        if args.require_exact_frames:
            print("FAIL: exact PCM frame count required", file=sys.stderr)
            return 1
    labels = ("M",) if len(ref_channels) == 1 else ("L", "R")
    for index, label in enumerate(labels):
        result = metrics(
            ref_channels[index][:common_frames],
            dec_channels[index][:common_frames],
        )
        print(
            f"  {label}: MAE={result['mae']:.2f} RMSE={result['rmse']:.2f} "
            f"corr={result['correlation']:.8f} "
            f"ref_RMS={result['reference_rms']:.2f} "
            f"decoded_RMS={result['decoded_rms']:.2f}"
        )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
