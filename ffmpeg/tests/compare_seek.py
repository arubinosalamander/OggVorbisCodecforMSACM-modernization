#!/usr/bin/env python3
"""Compare a seek decode with the corresponding region of a full decode."""

import array
import sys
import wave


def read_samples(path, start_frame, frame_count):
    with wave.open(path, "rb") as source:
        if source.getsampwidth() != 2:
            raise ValueError(f"{path}: expected 16-bit PCM")
        source.setpos(start_frame)
        raw = source.readframes(frame_count)
        samples = array.array("h")
        samples.frombytes(raw)
        if sys.byteorder != "little":
            samples.byteswap()
        return samples


def main():
    if len(sys.argv) not in (4, 5):
        raise SystemExit(
            "usage: compare_seek.py FULL.wav SEEK.wav SEEK_SECONDS [MAX_SHIFT_SECONDS]")

    full_path, seek_path = sys.argv[1:3]
    seek_seconds = float(sys.argv[3])
    max_shift_seconds = float(sys.argv[4]) if len(sys.argv) == 5 else 0.001
    guard_seconds = 0.10
    compare_seconds = 0.50
    with wave.open(full_path, "rb") as full, wave.open(seek_path, "rb") as seek:
        params = (full.getframerate(), full.getnchannels(), full.getsampwidth())
        seek_params = (seek.getframerate(), seek.getnchannels(), seek.getsampwidth())
        if params != seek_params:
            raise ValueError(f"WAV format mismatch: {params} != {seek_params}")
        rate, channels, width = params
        max_shift = max(1, round(rate * max_shift_seconds))
        if width != 2:
            raise ValueError("expected 16-bit PCM output")

        guard = round(guard_seconds * rate)
        count = round(compare_seconds * rate)
        base = round(seek_seconds * rate) + guard
        if full.getnframes() < base + count + max_shift:
            raise ValueError(
                f"{full_path}: not enough reference audio "
                f"({full.getnframes() / rate:.3f}s)")
        if seek.getnframes() < guard + count + max_shift:
            raise ValueError(
                f"{seek_path}: not enough seek output "
                f"({seek.getnframes() / rate:.3f}s)")

    best_mean = None
    best_shift = None
    for shift in range(-max_shift, max_shift + 1):
        full_start = base + max(shift, 0)
        seek_start = guard + max(-shift, 0)
        reference = read_samples(full_path, full_start, count)
        actual = read_samples(seek_path, seek_start, count)
        if len(reference) != len(actual):
            raise ValueError("decoded sample count mismatch")
        error = sum(abs(a - b) for a, b in zip(reference, actual))
        mean_error = error / len(reference)
        if best_mean is None or mean_error < best_mean:
            best_mean = mean_error
            best_shift = shift

    print(f"{full_path} vs {seek_path}: mean_abs_error={best_mean:.2f}, shift={best_shift} frames")
    if best_mean > 100:
        raise SystemExit(f"{full_path} vs {seek_path}: seek content mismatch, mean absolute error {best_mean:.2f}")
    if max_shift_seconds > 0.001 and abs(best_shift) >= max_shift:
        raise SystemExit(
            f"{full_path} vs {seek_path}: required alignment reached the "
            f"{max_shift_seconds:.3f}s tolerance")


if __name__ == "__main__":
    main()
