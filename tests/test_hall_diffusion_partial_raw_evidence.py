#!/usr/bin/env python3
"""Validate only directly observed HALL DIFFUSION raw-state evidence."""

import hashlib
import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
TABLE_PATH = ROOT / "docs/hall_interaction_recovery/HALL_DIFFUSION_DISPLAY_RAW_PARTIAL_V1.json"
DISPATCH_PATH = ROOT / "docs/hall_interaction_recovery/HALL_DIFFUSION_DISPATCH_50_TO_51_V1.json"


class HallDiffusionPartialRawEvidenceTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.table = json.loads(TABLE_PATH.read_text(encoding="utf-8"))

    def test_table_is_explicitly_partial(self):
        coverage = self.table["coverage"]
        self.assertEqual(coverage["full_display_sweep_displays_observed"], 100)
        self.assertEqual(coverage["full_display_sweep_transition_count"], 198)
        self.assertEqual(coverage["full_sweep_direct_raw_state_events"], 0)
        self.assertFalse(coverage["direct_raw_display_table_complete"])
        self.assertEqual(coverage["unmapped_display_values"], list(range(50)) + list(range(52, 100)))

    def test_only_the_direct_50_to_51_raw_transition_is_published(self):
        rows = self.table["direct_observations"]
        self.assertEqual([(row["display"], row["raw_hex"]) for row in rows], [(50, "0x40"), (51, "0x41")])
        transition = self.table["transition_evidence"]
        self.assertLess(transition["panel_begin"]["cycles"], transition["ram_write"]["cycles"])
        self.assertLess(transition["ram_write"]["cycles"], transition["dispatch"]["cycles"])
        self.assertLess(transition["dispatch"]["cycles"], transition["panel_done"]["cycles"])
        self.assertEqual(transition["ram_write"]["address"], "0x02A6EF")
        self.assertEqual(transition["dispatch"]["selector"], "0x06")

    def test_selector_06_six_write_group_is_linked_without_formula_claim(self):
        expected = [
            ("0x07", "0x410000"),
            ("0x09", "0xBF0000"),
            ("0x0A", "0x5EFDFF"),
            ("0x0B", "0x33CC00"),
            ("0x0C", "0xCC3400"),
            ("0x14", "0x6B0A2A"),
        ]
        actual = [(item["gpr"], item["value"]) for item in self.table["transition_evidence"]["ordered_six_gpr_writes"]]
        self.assertEqual(actual, expected)
        self.assertIn("No full 0–99 raw-state mapping is available in the existing sweep.", self.table["non_claims"])
        dispatch_hash = hashlib.sha256(DISPATCH_PATH.read_bytes()).hexdigest()
        self.assertEqual(self.table["provenance"]["selector_06_dispatch_artifact_sha256"], dispatch_hash)


if __name__ == "__main__":
    unittest.main()
