#!/usr/bin/env python3
"""Generate a deterministic one-second PCM16 fixture for a legacy ACM profile index."""
from __future__ import annotations

import argparse
import math
import struct
import wave
from pathlib import Path

RATES = (48_000, 44_100, 22_050, 11_025)


def profile(index: int) -> tuple[int, int, float]:
    if not 0 <= index < 88:
        raise ValueError("profile index must be in the range 0..87")
    group = index // 11
    return RATES[group // 2], (2, 1)[group % 2], (index % 11) / 10.0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile_index", type=int)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    rate, channels, quality = profile(args.profile_index)
    frames = rate
    payload = bytearray()
    for frame in range(frames):
        t = frame / rate
        for channel in range(channels):
            frequency = 173.0 + args.profile_index * 2.7 + channel * 83.0
            value = (
                10_500.0 * math.sin(2.0 * math.pi * frequency * t)
                + 2_100.0 * math.sin(2.0 * math.pi * frequency * 2.03 * t)
            )
            sample = max(-32768, min(32767, int(round(value))))
            payload.extend(struct.pack("<h", sample))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(args.output), "wb") as output:
        output.setnchannels(channels)
        output.setsampwidth(2)
        output.setframerate(rate)
        output.writeframes(payload)
    print(
        f"profile_index={args.profile_index} rate={rate} channels={channels} "
        f"quality={quality:.1f} frames={frames} output={args.output}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
