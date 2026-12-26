#!/usr/bin/env python3
"""Wrap raw interleaved PCM16 bytes in a canonical RIFF/WAVE header."""
from __future__ import annotations

import argparse
import wave
from pathlib import Path


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--rate", type=int, default=44100)
    parser.add_argument("--channels", type=int, default=2)
    args = parser.parse_args()
    if args.rate <= 0 or args.channels not in (1, 2, 4, 6, 8):
        parser.error("invalid sample rate or channel count")
    raw = args.input.read_bytes()
    frame_bytes = args.channels * 2
    if not raw or len(raw) % frame_bytes:
        raise ValueError("raw PCM is empty or does not contain complete PCM16 frames")
    with wave.open(str(args.output), "wb") as wav:
        wav.setnchannels(args.channels)
        wav.setsampwidth(2)
        wav.setframerate(args.rate)
        wav.writeframes(raw)
    print(f"{args.output}: {len(raw) // frame_bytes} frames, {args.rate} Hz, {args.channels} channels")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
