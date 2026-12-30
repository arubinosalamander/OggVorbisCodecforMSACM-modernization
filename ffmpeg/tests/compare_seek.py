#!/usr/bin/env python3
"""Compare a seek decode with the corresponding region of a full decode."""

import array
import math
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
    if len(sys.argv) not in (4, 5, 6):
        raise SystemExit(
            "usage: compare_seek.py FULL.wav SEEK.wav SEEK_SECONDS [MAX_SHIFT_SECONDS [MAX_MEAN_ERROR]]")

    full_path, seek_path = sys.argv[1:3]
    seek_seconds = float(sys.argv[3])
    max_shift_seconds = float(sys.argv[4]) if len(sys.argv) >= 5 else 0.001
    max_mean_error = float(sys.argv[5]) if len(sys.argv) == 6 else 200.0
    if not math.isfinite(seek_seconds) or seek_seconds < 0:
        raise ValueError("SEEK_SECONDS must be finite and non-negative")
    if not math.isfinite(max_shift_seconds) or max_shift_seconds < 0:
        raise ValueError("MAX_SHIFT_SECONDS must be finite and non-negative")
    if not math.isfinite(max_mean_error) or max_mean_error < 0:
        raise ValueError("MAX_MEAN_ERROR must be finite and non-negative")
    guard_seconds = 0.10
    compare_seconds = 0.50
    with wave.open(full_path, "rb") as full, wave.open(seek_path, "rb") as seek:
        params = (full.getframerate(), full.getnchannels(), full.getsampwidth())
        seek_params = (seek.getframerate(), seek.getnchannels(), seek.getsampwidth())
        if params != seek_params:
            raise ValueError(f"WAV format mismatch: {params} != {seek_params}")
        rate, channels, width = params
        max_shift = round(rate * max_shift_seconds)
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

    with wave.open(full_path, "rb") as full, wave.open(seek_path, "rb") as seek:
        full_samples = read_samples(full_path, 0, full.getnframes())
        seek_samples = read_samples(seek_path, 0, seek.getnframes())

    def mean_error_for(shift, decimate=1):
        full_start = base + max(shift, 0)
        seek_start = guard + max(-shift, 0)
        full_begin = full_start * channels
        seek_begin = seek_start * channels
        reference = full_samples[full_begin:full_begin + count * channels]
        actual = seek_samples[seek_begin:seek_begin + count * channels]
        if len(reference) != len(actual):
            raise ValueError("decoded sample count mismatch")
        stride = channels * decimate
        error = sum(
            abs(reference[index + channel] - actual[index + channel])
            for index in range(0, len(reference), stride)
            for channel in range(channels))
        compared_samples = ((count + decimate - 1) // decimate) * channels
        return error / compared_samples

    # Decimated coarse scan avoids aliasing a narrow PCM correlation peak;
    # refine the best candidate sample-by-sample for an exact alignment.
    # Check every candidate shift in the bounded window. A 10-sample stride
    # can alias periodic fixtures (for example, a 440 Hz tone at 22.05 kHz).
    coarse_step = 1
    coarse_shifts = list(range(-max_shift, max_shift + 1, coarse_step))
    if coarse_shifts[-1] != max_shift:
        coarse_shifts.append(max_shift)
    best_shift = min(coarse_shifts, key=lambda shift: mean_error_for(shift, 10))
    refine_start = max(-max_shift, best_shift - coarse_step)
    refine_end = min(max_shift, best_shift + coarse_step)
    best_shift = min(range(refine_start, refine_end + 1), key=mean_error_for)
    best_mean = mean_error_for(best_shift)

    print(f"{full_path} vs {seek_path}: mean_abs_error={best_mean:.2f}, shift={best_shift} frames")
    # Allow small lossy Vorbis synthesis differences at random-access boundaries.
    if best_mean > max_mean_error:
        # Diagnostic only: distinguish a large timestamp offset from corruption.
        # Do not change the pass/fail tolerance above.
        # The seek buffer must also have enough samples for each candidate.
        diagnostic_limit = min(round(rate * 0.25), base,
                               max(0, full.getnframes() - base - count),
                               max(0, len(seek_samples) // channels - guard - count))
        diagnostic_shifts = range(-diagnostic_limit, diagnostic_limit + 1)
        diagnostic_best = min(diagnostic_shifts, key=lambda shift: mean_error_for(shift, 64))
        diagnostic_best = min(range(max(-diagnostic_limit, diagnostic_best - 8),
                                    min(diagnostic_limit, diagnostic_best + 8) + 1),
                              key=lambda shift: mean_error_for(shift, 1))
        print(f"diagnostic alignment: shift={diagnostic_best} frames, "
              f"mean_abs_error={mean_error_for(diagnostic_best):.2f}")
        raise SystemExit(f"{full_path} vs {seek_path}: seek content mismatch, mean absolute error {best_mean:.2f} (limit {max_mean_error:.2f})")
    if max_shift_seconds > 0 and abs(best_shift) >= max_shift:
        raise SystemExit(
            f"{full_path} vs {seek_path}: best alignment is at the search boundary "
            f"({best_shift} frames; tolerance {max_shift_seconds:.3f}s); "
            "the actual offset may be larger")


if __name__ == "__main__":
    main()
