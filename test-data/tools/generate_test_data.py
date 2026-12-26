#!/usr/bin/env python3
"""Generate deterministic PCM source audio for the shared OVCM test corpus."""
from __future__ import annotations
import argparse
import math
import struct
import wave
from pathlib import Path

def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", nargs="?", default="test-data/wav/input.wav")
    parser.add_argument("--seconds", type=int, default=12)
    parser.add_argument("--sample-rate", type=int, default=44100)
    args = parser.parse_args()
    if not 1 <= args.seconds <= 30 or args.sample_rate not in (22050, 44100, 48000):
        parser.error("seconds must be 1..30 and sample rate 22050, 44100, or 48000")
    path = Path(args.output)
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), "wb") as wav:
        wav.setnchannels(2)
        wav.setsampwidth(2)
        wav.setframerate(args.sample_rate)
        frames = bytearray()
        for i in range(args.seconds * args.sample_rate):
            left = int(9000 * math.sin(2 * math.pi * 440 * i / args.sample_rate)
                       + 3500 * math.sin(2 * math.pi * 997 * i / args.sample_rate))
            right = int(7500 * math.sin(2 * math.pi * 523.25 * i / args.sample_rate)
                        + 3000 * math.sin(2 * math.pi * 1201 * i / args.sample_rate))
            frames.extend(struct.pack("<hh", left, right))
        wav.writeframes(frames)
    print(f"Generated {path}: stereo PCM16, {args.sample_rate} Hz, {args.seconds}s")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
