#!/usr/bin/env python3
"""Unit tests for the random-access PCM alignment oracle."""
import math
import struct
import subprocess
import sys
import tempfile
import unittest
import wave
from pathlib import Path

SCRIPT = Path(__file__).with_name("compare_seek.py")
RATE = 22050


def write_pcm(path, frames):
    with wave.open(str(path), "wb") as output:
        output.setnchannels(1)
        output.setsampwidth(2)
        output.setframerate(RATE)
        output.writeframes(b"".join(struct.pack("<h", value) for value in frames))


class SeekOracleTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.full = [
            max(-30000, min(30000, int(
                9000 * math.sin(2 * math.pi * 440 * i / RATE)
                + 5000 * math.sin(2 * math.pi * 997 * i / RATE)
                + (((i * 1103515245 + 12345) >> 16) & 0x7fff) - 16384
            )))
            for i in range(RATE * 3)
        ]
        self.full_path = self.root / "full.wav"
        write_pcm(self.full_path, self.full)

    def tearDown(self):
        self.temp.cleanup()

    def run_compare(self, shift, tolerance=0.001):
        guard = round(0.10 * RATE)
        count = round(0.50 * RATE)
        seek_path = self.root / f"seek-{shift}.wav"
        start = RATE + shift
        write_pcm(seek_path, self.full[start:start + guard + count + round(tolerance * RATE) + 8])
        return subprocess.run(
            [sys.executable, str(SCRIPT), str(self.full_path), str(seek_path),
             "1.0", str(tolerance), "0.0"],
            text=True, capture_output=True, check=False,
        )

    def test_exact_alignment_passes(self):
        result = self.run_compare(0)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

    def test_interior_shift_passes(self):
        result = self.run_compare(7)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("shift=7 frames", result.stdout)

    def test_search_boundary_is_rejected(self):
        result = self.run_compare(22)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("search boundary", result.stderr)

    def test_subsample_tolerance_allows_exact_alignment(self):
        result = self.run_compare(0, tolerance=0.000001)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)


if __name__ == "__main__":
    unittest.main()
