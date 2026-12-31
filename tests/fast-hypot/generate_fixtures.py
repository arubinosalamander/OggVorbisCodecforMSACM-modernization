#!/usr/bin/env python3
"""Create deterministic stereo PCM stress fixtures for the MSVC encoder matrix."""
from pathlib import Path
import math
import random
import struct
import sys
import wave

RATE = 44100
FRAMES = RATE * 4

def clamp16(x):
    return max(-32768, min(32767, int(round(x))))

def write_wave(path, samples):
    path.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(path), "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(RATE)
        buf = bytearray()
        for left, right in samples:
            buf.extend(struct.pack("<hh", clamp16(left), clamp16(right)))
        w.writeframes(bytes(buf))

def transient():
    out = []
    centers = (int(.35*RATE), int(1.1*RATE), int(2.37*RATE), int(3.25*RATE))
    clicks = {int(.7*RATE), int(1.8*RATE), int(3.6*RATE)}
    for n in range(FRAMES):
        t = n / RATE
        base_l = 1800 * math.sin(2 * math.pi * 173 * t)
        base_r = 1500 * math.sin(2 * math.pi * 311 * t + 0.2)
        burst = 0.0
        for center in centers:
            d = n - center
            if 0 <= d < 1800:
                env = math.exp(-d / 260.0)
                burst += 26000 * env * math.sin(2 * math.pi * (1800 + 7*d) * d / RATE)
        click = 32760 if n in clicks else 0
        out.append((base_l + burst + click, base_r - .83*burst - click))
    return out

def high_level():
    rng = random.Random(0x6F56434D)
    out = []
    for n in range(FRAMES):
        t = n / RATE
        noise = rng.uniform(-1.0, 1.0)
        left = 30000 * math.sin(2*math.pi*997*t) + 2200*noise
        right = 29200 * math.sin(2*math.pi*2003*t + .37) - 1800*noise
        if n % 11025 == 0:
            left, right = 32760, -32760
        out.append((left, right))
    return out

def low_level():
    out = []
    for n in range(FRAMES):
        t = n / RATE
        env = 0.08 if (n // (RATE // 2)) % 2 else 0.004
        left = 32767 * env * (0.7*math.sin(2*math.pi*431*t) + 0.3*math.sin(2*math.pi*719*t))
        right = 32767 * env * (0.6*math.sin(2*math.pi*887*t + .4) - 0.4*math.sin(2*math.pi*1301*t))
        out.append((left, right))
    return out

def main():
    root = Path(sys.argv[1])
    write_wave(root / "transient.wav", transient())
    write_wave(root / "highlevel.wav", high_level())
    write_wave(root / "lowlevel.wav", low_level())
    print(f"Generated deterministic stereo stress fixtures in {root}")

if __name__ == "__main__":
    main()
