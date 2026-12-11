import importlib.util
from pathlib import Path
import random
import struct
import unittest

spec = importlib.util.spec_from_file_location('hand_blood_mask_density', Path(__file__).resolve().parents[1] / 'scripts/research/hand_blood_mask_density.py')
mask = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mask)


class HandMaskDensityTests(unittest.TestCase):
    def test_indices_and_transparency_mode_survive_quantization(self):
        rng = random.Random(603)
        pairs = [(0, 0), (1, 0), (0, 1), (32, 31), (65535, 65534)]
        pairs += [(rng.randrange(65536), rng.randrange(65536)) for _ in range(1000)]
        for c0, c1 in pairs:
            old = struct.pack('<HHI', c0, c1, 0xe4e4e4e4)
            a, b, indices = struct.unpack('<HHI', mask.scale_mask_block(old))
            self.assertEqual(indices, 0xe4e4e4e4)
            self.assertEqual(a > b, c0 > c1)
            for before, after in ((c0, a), (c1, b)):
                self.assertEqual(before == 0, after == 0)

    def test_identity_scale_is_exact(self):
        for c0, c1 in ((65535, 0), (0, 65535), (32, 31), (1, 1)):
            old = struct.pack('<HHI', c0, c1, 0xe4e4e4e4)
            self.assertEqual(mask.scale_mask_block(old, 1, 1), old)

    def test_invalid_inputs(self):
        for block, numerator, denominator in ((b'', 65, 100), (bytes(8), 0, 100), (bytes(8), 101, 100)):
            with self.assertRaises(ValueError):
                mask.scale_mask_block(block, numerator, denominator)


if __name__ == '__main__':
    unittest.main()
