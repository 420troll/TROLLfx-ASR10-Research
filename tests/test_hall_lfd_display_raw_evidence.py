#!/usr/bin/env python3
"""Sanity checks for the evidence-bounded HALL LFD OS raw-state table."""

import json
import re
import unittest
from pathlib import Path


TABLE_PATH = (
    Path(__file__).resolve().parents[1]
    / "docs/hall_interaction_recovery/HALL_LFD_DISPLAY_RAW_OBSERVATION_TABLE_V1.json"
)


class HallLfdDisplayRawEvidenceTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.table = json.loads(TABLE_PATH.read_text(encoding="utf-8"))

    def test_schema_and_full_display_domain(self):
        self.assertEqual(
            self.table["schema"], "asr10-original-os-display-to-raw-observation-table-v1"
        )
        self.assertEqual(self.table["mapping_kind"], "evidence_table_not_formula")
        self.assertEqual(
            [row["display"] for row in self.table["display_to_raw"]],
            list(range(-99, 100)),
        )
        self.assertTrue(self.table["coverage"]["display_domain_complete"])
        self.assertFalse(
            self.table["coverage"]["complete_bidirectional_transition_mapping"]
        )

    def test_directional_duplicates_and_segment_starts_are_separate(self):
        rows = {row["display"]: row for row in self.table["display_to_raw"]}
        self.assertEqual(rows[-97]["up_arrival_raw_hex"], ["0x83"])
        self.assertEqual(rows[-97]["down_arrival_raw_hex"], ["0x84"])
        self.assertEqual(rows[8]["up_arrival_raw_hex"], ["0x0A"])
        self.assertEqual(rows[8]["down_arrival_raw_hex"], ["0x0B"])
        self.assertEqual(rows[-99]["up_arrival_raw_hex"], [])
        self.assertEqual(rows[-99]["down_arrival_raw_hex"], ["0x81"])
        self.assertEqual(rows[-99]["segment_start_states"][0]["raw_hex"], "0x80")
        self.assertEqual(
            self.table["coverage"][
                "display_values_with_multiple_raw_codes_across_directions"
            ],
            53,
        )

    def test_boundaries_and_unknown_directions(self):
        rows = {row["display"]: row for row in self.table["display_to_raw"]}
        expected = {-1: "0xFF", 0: "0x00", 1: "0x02", 5: "0x07", 6: "0x08", 7: "0x09", 99: "0x7F"}
        for display, raw in expected.items():
            row = rows[display]
            observed = set(row["up_arrival_raw_hex"] + row["down_arrival_raw_hex"])
            observed.update(x["raw_hex"] for x in row["segment_start_states"])
            self.assertIn(raw, observed, f"display {display}")
        self.assertTrue(self.table["coverage"]["unobserved_direction_means_unknown_not_unsupported"])
        self.assertIn("No signed linear conversion formula is asserted.", self.table["non_claims"])

    def test_raw_codes_are_bytes(self):
        byte_pattern = re.compile(r"^0x[0-9A-F]{2}$")
        for row in self.table["display_to_raw"]:
            for raw in row["up_arrival_raw_hex"] + row["down_arrival_raw_hex"]:
                self.assertRegex(raw, byte_pattern)
            for start in row["segment_start_states"]:
                self.assertRegex(start["raw_hex"], byte_pattern)


if __name__ == "__main__":
    unittest.main()
