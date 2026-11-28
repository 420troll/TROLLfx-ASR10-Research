import json
import unittest
from pathlib import Path

from tools.original_os_reference.hall_detune_reference import (
    amount_observed_gpr_states,
    detune_amount_handler_reference,
    detune_rate_capture_reference,
)

ROOT = Path(__file__).resolve().parents[2]
DATA = json.loads((ROOT / "docs/firmware_parameter_engine/HALL_DETUNE_REFERENCE_TABLES_V1.json").read_text())


class HallDetuneReferenceTest(unittest.TestCase):
    def test_rate_captured_index_domain_all_100_rows(self):
        rows = [int(value, 16) for value in DATA["selector_0b"]["captured_gpr6a_by_display_index"]]
        self.assertEqual(len(rows), 100)
        self.assertEqual([detune_rate_capture_reference(i) for i in range(100)], rows)
        self.assertEqual(detune_rate_capture_reference(26), 0x000873)
        self.assertEqual(detune_rate_capture_reference(27), 0x000937)

    def test_amount_handler_reference_matches_all_128_captured_states(self):
        observed = amount_observed_gpr_states()
        self.assertEqual(len(observed), 128)
        self.assertEqual(observed, tuple(range(0, 128 * 0x80, 0x80)))
        self.assertEqual(
            tuple(detune_amount_handler_reference(raw) for raw in range(128)),
            observed,
        )
        self.assertEqual(detune_amount_handler_reference(0x0C), 0x000600)
        self.assertEqual(detune_amount_handler_reference(0x0D), 0x000680)

    def test_inputs_outside_evidence_bounds_are_rejected(self):
        for value in (-1, 100):
            with self.assertRaises(ValueError):
                detune_rate_capture_reference(value)
        for value in (-1, 128):
            with self.assertRaises(ValueError):
                detune_amount_handler_reference(value)

    def test_provenance_keeps_capture_only_classification(self):
        self.assertEqual(DATA["classification"], "research_reference_not_production_mapping")
        self.assertEqual(DATA["provenance"]["firmware_or_rom_bytes_embedded"], False)
        self.assertTrue(any("raw-byte alignment" in x for x in DATA["limitations"]))
        self.assertTrue(any("No DSP first-use" in x for x in DATA["limitations"]))


if __name__ == "__main__":
    unittest.main()
