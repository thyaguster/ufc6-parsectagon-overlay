import importlib.util
from pathlib import Path
from array import array
import unittest

spec = importlib.util.spec_from_file_location('hand_fist_binding', Path(__file__).resolve().parents[1] / 'scripts/research/prepare_hand_fist_binding.py')
binding = importlib.util.module_from_spec(spec)
spec.loader.exec_module(binding)


class HandFistBindingTests(unittest.TestCase):
    def test_existing_game_channel_hash(self):
        self.assertEqual(binding.fnv1(binding.ARM_NAMES[0]), 115653405)
        self.assertEqual(binding.fnv1(binding.ARM_NAMES[1]), 2208669942)

    def test_bloody_fist_reaches_only_matching_hand(self):
        positions = [(.40, 0, 0), (.49, 0, 0), (.4975, 0, 0), (.55, 0, 0), (-.55, 0, 0)]
        n = len(positions)
        original = array('f', [1, 1, 1, 1, 0] + [0, 0, 0, 0, 1] + [0] * (6 * n))
        candidate = binding.extend_weights(positions, original)
        # Injury inputs zero, left fist fully bloody, right fist clean.
        self.assertEqual(candidate[8 * n], 0)
        self.assertEqual(candidate[8 * n + 1], 0)
        self.assertAlmostEqual(candidate[8 * n + 2], .5, places=5)
        self.assertEqual(candidate[8 * n + 3], 1)
        self.assertEqual(candidate[8 * n + 4], 0)
        self.assertEqual(candidate[9 * n + 4], 1)
        for i in range(n):
            self.assertAlmostEqual(sum(candidate[c * n + i] for c in range(10)), 1)
        self.assertEqual(candidate[:2], original[:2])
        self.assertEqual(candidate[2 * n:8 * n], original[2 * n:8 * n])

    def test_rejects_mismatched_or_nonfinite_capture(self):
        with self.assertRaises(ValueError):
            binding.extend_weights([(0, 0, 0)], array('f', [0] * 7))
        with self.assertRaises(ValueError):
            binding.extend_weights([(float('nan'), 0, 0)], array('f', [0] * 8))


if __name__ == '__main__':
    unittest.main()
