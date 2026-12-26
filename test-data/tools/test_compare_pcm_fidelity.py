#!/usr/bin/env python3
"""Synthetic self-tests for compare_pcm_fidelity.py."""
import array
import math
import unittest

from compare_pcm_fidelity import metrics


class PcmFidelityTests(unittest.TestCase):
    def test_identical_pcm(self):
        samples = array.array("h", [0, 1000, -1000, 500, -500])
        result = metrics(samples, samples)
        self.assertEqual(result["mae"], 0.0)
        self.assertEqual(result["rmse"], 0.0)
        self.assertAlmostEqual(result["correlation"], 1.0)

    def test_gain_change_is_detected(self):
        reference = array.array("h", [100, 200, -100, -200, 300, -300])
        decoded = array.array("h", [x // 2 for x in reference])
        result = metrics(reference, decoded)
        self.assertGreater(result["mae"], 0.0)
        self.assertAlmostEqual(result["correlation"], 1.0)
        self.assertLess(result["decoded_rms"], result["reference_rms"])

    def test_inverted_audio_is_detected(self):
        reference = array.array("h", [100, 200, -100, -200, 300, -300])
        decoded = array.array("h", [-x for x in reference])
        result = metrics(reference, decoded)
        self.assertGreater(result["mae"], 0.0)
        self.assertAlmostEqual(result["correlation"], -1.0)

    def test_mismatched_lengths_rejected(self):
        with self.assertRaises(ValueError):
            metrics(array.array("h", [1, 2]), array.array("h", [1]))


if __name__ == "__main__":
    unittest.main()
