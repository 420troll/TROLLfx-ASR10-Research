import importlib.util
import unittest
from pathlib import Path


SCRIPT = Path(__file__).with_name("selector10_oracle.py")
SPEC = importlib.util.spec_from_file_location("selector10_oracle", SCRIPT)
oracle = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(oracle)


class Selector10OracleTests(unittest.TestCase):
    def test_index_is_raw_byte_times_two_and_shift_eight(self):
        image = bytearray(oracle.TABLE_OFFSET + oracle.TABLE_SIZE)
        image[oracle.TABLE_OFFSET + 2 * 0x6E:oracle.TABLE_OFFSET + 2 * 0x6E + 2] = bytes.fromhex("4e79")
        self.assertEqual(oracle.lookup(bytes(image), 0x6E), (0x4E79, 0x4E7900))

    def test_raw_domain_is_unsigned_byte(self):
        image = bytes(oracle.TABLE_OFFSET + oracle.TABLE_SIZE)
        for raw in (-1, 256):
            with self.assertRaises(ValueError):
                oracle.lookup(image, raw)


if __name__ == "__main__":
    unittest.main()
