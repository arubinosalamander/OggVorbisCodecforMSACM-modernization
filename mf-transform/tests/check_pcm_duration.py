#!/usr/bin/env python3
"""Assert that a decoded PCM WAVE contains the expected complete sample duration."""
import sys
import wave

path = sys.argv[1]
expected_frames = int(sys.argv[2])
with wave.open(path, "rb") as source:
    actual = (source.getframerate(), source.getnchannels(),
              source.getsampwidth(), source.getnframes())
expected = (44100, 2, 2, expected_frames)
if actual != expected:
    raise SystemExit(f"{path}: PCM format/duration {actual}, expected {expected}")
