#!/usr/bin/env python3
"""Calibrate the experimental tone check on real decoded fixtures and controls."""
from __future__ import annotations

import argparse
import array
import sys
import wave
from pathlib import Path

from check_tone_fidelity import tone_fraction

LEFT = (440.0, 997.0)
RIGHT = (523.25, 1201.0)
MIN_TONE_FRACTION = 0.75
MAX_CROSS_FRACTION = 0.15


def read_test_windows(path: Path) -> list[tuple[list[int], list[int], int]]:
    with wave.open(str(path), "rb") as wav:
        if (wav.getnchannels(), wav.getsampwidth(), wav.getframerate()) != (2, 2, 44100):
            raise ValueError(f"{path}: expected stereo PCM16 at 44100 Hz")
        rate = wav.getframerate()
        if wav.getnframes() < 10 * rate:
            raise ValueError(f"{path}: expected at least 10 seconds")
        windows = []
        for second in range(1, 9):
            wav.setpos(second * rate)
            pcm = array.array("h")
            pcm.frombytes(wav.readframes(rate))
            if sys.byteorder != "little":
                pcm.byteswap()
            if len(pcm) != 2 * rate:
                raise ValueError(f"{path}: truncated PCM at second {second}")
            windows.append((list(pcm[0::2]), list(pcm[1::2]), second))
        return windows


def check(path: Path) -> None:
    for left, right, second in read_test_windows(path):
        left_own = tone_fraction(left, 44100, LEFT)
        left_cross = tone_fraction(left, 44100, RIGHT)
        right_own = tone_fraction(right, 44100, RIGHT)
        right_cross = tone_fraction(right, 44100, LEFT)

        if left_own < MIN_TONE_FRACTION or left_cross > MAX_CROSS_FRACTION:
            raise ValueError(f"{path}: real left-channel spectral check failed at {second}s")
        if right_own < MIN_TONE_FRACTION or right_cross > MAX_CROSS_FRACTION:
            raise ValueError(f"{path}: real right-channel spectral check failed at {second}s")

        # A channel swap must fail the same ownership/crosstalk thresholds.
        swapped_left_own = tone_fraction(right, 44100, LEFT)
        swapped_left_cross = tone_fraction(right, 44100, RIGHT)
        swapped_right_own = tone_fraction(left, 44100, RIGHT)
        swapped_right_cross = tone_fraction(left, 44100, LEFT)
        if (swapped_left_own >= MIN_TONE_FRACTION or
                swapped_left_cross <= MAX_CROSS_FRACTION or
                swapped_right_own >= MIN_TONE_FRACTION or
                swapped_right_cross <= MAX_CROSS_FRACTION):
            raise ValueError(f"{path}: swapped-channel negative control was not rejected")

    silence = [0] * 44100
    if tone_fraction(silence, 44100, LEFT) >= MIN_TONE_FRACTION:
        raise ValueError("silence negative control was not rejected")

    print(f"REAL PCM CALIBRATION PASS: {path} (8 windows; channel-swap and silence controls rejected)")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("paths", nargs="+", type=Path)
    args = parser.parse_args()
    for path in args.paths:
        check(path)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
