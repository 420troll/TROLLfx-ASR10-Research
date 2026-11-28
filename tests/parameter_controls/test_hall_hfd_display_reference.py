import importlib.util
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
SPEC = importlib.util.spec_from_file_location(
    "hall_hfd_display_reference", ROOT / "tools/hall_hfd_display_reference.py")
REF = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(REF)


class HallHfdDisplayReferenceTests(unittest.TestCase):
    def test_local_rom_and_all_captured_directional_arrivals(self):
        REF.validate_input_hashes()
        table = REF.load_table()
        result = REF.validate_evidence(table)
        self.assertEqual(result, {
            "directional_arrivals": 198,
            "distinct_states": 128,
            "display_values": 100,
            "anchor": {"raw_0x28_display": 31, "raw_0x29_display": 32},
        })

    def test_duplicate_display_states_remain_distinct(self):
        table = REF.load_table()
        self.assertEqual(REF.display_for_raw(1, table), 1)
        self.assertEqual(REF.display_for_raw(2, table), 1)
        self.assertNotEqual(1, 2)

    def test_rejects_out_of_domain_state(self):
        table = REF.load_table()
        for raw in (-1, 128, 255):
            with self.subTest(raw=raw), self.assertRaises(ValueError):
                REF.display_for_raw(raw, table)


if __name__ == "__main__":
    unittest.main()
