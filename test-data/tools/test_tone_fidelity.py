import math
import unittest

from check_tone_fidelity import tone_fraction


class ToneFractionTests(unittest.TestCase):
    def test_expected_and_other_channel(self):
        rate = 44100
        samples = [int(9000 * math.sin(2 * math.pi * 440 * i / rate)
                       + 3500 * math.sin(2 * math.pi * 997 * i / rate))
                   for i in range(rate)]
        self.assertGreater(tone_fraction(samples, rate, (440.0, 997.0)), 0.99)
        self.assertLess(tone_fraction(samples, rate, (523.25, 1201.0)), 0.01)

    def test_swapped_channel_is_rejected_by_threshold(self):
        rate = 44100
        right = [int(7500 * math.sin(2 * math.pi * 523.25 * i / rate)
                     + 3000 * math.sin(2 * math.pi * 1201 * i / rate))
                 for i in range(rate)]
        self.assertGreater(tone_fraction(right, rate, (523.25, 1201.0)), 0.99)
        self.assertLess(tone_fraction(right, rate, (440.0, 997.0)), 0.15)

    def test_silence(self):
        self.assertEqual(tone_fraction([0] * 44100, 44100, (440.0,)), 0.0)


if __name__ == "__main__":
    unittest.main()
