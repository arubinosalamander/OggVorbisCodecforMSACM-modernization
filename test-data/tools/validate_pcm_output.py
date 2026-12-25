#!/usr/bin/env python3
"""Validate a decoded canonical PCM WAVE output (not the source corpus)."""
from __future__ import annotations
import argparse
import array
import wave
from pathlib import Path

def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("path", type=Path)
    parser.add_argument("--min-seconds", type=float, default=10.0)
    parser.add_argument("--max-seconds", type=float, default=13.0)
    args = parser.parse_args()
    with wave.open(str(args.path), "rb") as wav:
        channels, width, rate, frames = (wav.getnchannels(), wav.getsampwidth(),
                                         wav.getframerate(), wav.getnframes())
        if (channels, width, rate) != (2, 2, 44100):
            raise ValueError(f"unexpected decoded PCM format: channels={channels}, width={width}, rate={rate}")
        duration = frames / rate
        if not args.min_seconds <= duration <= args.max_seconds:
            raise ValueError(f"decoded duration outside bounds: {duration:.3f}s")
        pcm = wav.readframes(frames)
    samples = array.array("h")
    samples.frombytes(pcm)
    if not samples or max(samples) - min(samples) < 1000:
        raise ValueError("decoded PCM is empty or effectively silent")
    peak = max(abs(x) for x in samples)
    if peak > 32768:
        raise ValueError(f"invalid PCM peak: {peak}")
    print(f"{args.path}: PCM16 stereo {rate} Hz, {duration:.3f}s, peak={peak}")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
