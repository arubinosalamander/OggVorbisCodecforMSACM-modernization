#!/usr/bin/env python3
"""Generate a deterministic 16-second stereo PCM WAVE for duration regressions."""
import math
import struct
import sys
import wave

path = sys.argv[1]
rate = 44100
channels = 2
frames = 16 * rate
with wave.open(path, "wb") as output:
    output.setnchannels(channels)
    output.setsampwidth(2)
    output.setframerate(rate)
    for start in range(0, frames, 4096):
        count = min(4096, frames - start)
        payload = bytearray(count * channels * 2)
        for offset in range(count):
            n = start + offset
            sample = int(12000 * math.sin(2.0 * math.pi * 997.0 * n / rate))
            struct.pack_into("<hh", payload, offset * 4, sample, sample)
        output.writeframesraw(payload)
