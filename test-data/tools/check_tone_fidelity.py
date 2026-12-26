#!/usr/bin/env python3
"""Experimental spectral sanity check for decoded canonical test audio.

This is not a perceptual quality test or a release gate. Calibrate thresholds
against independently decoded fixtures before making it mandatory.
"""
from __future__ import annotations

import argparse
import array
import math
import sys
import wave
from pathlib import Path


def tone_fraction(samples: list[int], rate: int, frequencies: tuple[float, ...]) -> float:
    """Estimate the fraction of energy in the specified tones (phase independent)."""
    energy = sum(x * x for x in samples)
    if not energy:
        return 0.0
    n = len(samples)
    power = 0.0
    for frequency in frequencies:
        coefficient = 2 * math.cos(2 * math.pi * frequency / rate)
        prev = prev2 = 0.0
        for x in samples:
            current = x + coefficient * prev - prev2
            prev2, prev = prev, current
        power += prev * prev + prev2 * prev2 - coefficient * prev * prev2
    return max(0.0, 2 * power / (n * energy))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("path", type=Path)
    parser.add_argument("--min-tone-fraction", type=float, default=0.75)
    parser.add_argument("--max-cross-fraction", type=float, default=0.15)
    args = parser.parse_args()
    if not (0 < args.min_tone_fraction <= 1 and 0 <= args.max_cross_fraction < 1):
        parser.error("invalid spectral thresholds")
    with wave.open(str(args.path), "rb") as wav:
        if (wav.getnchannels(), wav.getsampwidth(), wav.getframerate()) != (2, 2, 44100):
            raise ValueError("expected stereo PCM16 at 44100 Hz")
        rate = wav.getframerate()
        if wav.getnframes() < 10 * rate:
            raise ValueError("expected at least 10 seconds of decoded audio")
        # Ignore the first and last second to avoid codec boundary transients.
        wav.setpos(rate)
        for second in range(1, 9):
            pcm = array.array("h")
            pcm.frombytes(wav.readframes(rate))
            if sys.byteorder != "little":
                pcm.byteswap()
            if len(pcm) != 2 * rate:
                raise ValueError("truncated PCM")
            left, right = list(pcm[0::2]), list(pcm[1::2])
            for name, channel, expected, other in (
                ("L", left, (440.0, 997.0), (523.25, 1201.0)),
                ("R", right, (523.25, 1201.0), (440.0, 997.0)),
            ):
                own = tone_fraction(channel, rate, expected)
                cross = tone_fraction(channel, rate, other)
                print(f"{second}s {name}: expected={own:.3f} cross={cross:.3f}")
                if own < args.min_tone_fraction or cross > args.max_cross_fraction:
                    raise ValueError(f"spectral mismatch at {second}s {name}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
