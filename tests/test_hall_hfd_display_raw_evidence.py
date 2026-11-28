#!/usr/bin/env python3
"""Validate the evidence-bounded original OS HFD state table."""

import json
import unittest
from pathlib import Path


TABLE_PATH = (
    Path(__file__).resolve().parents[1]
    / "docs/hall_interaction_recovery/HALL_HFD_DISPLAY_RAW_OBSERVATION_TABLE_V1.json"
)


class HallHfdDisplayRawEvidenceTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.table = json.loads(TABLE_PATH.read_text(encoding="utf-8"))

    def test_all_display_values_and_directional_duplicates(self):
        rows = self.table["display_to_raw"]
        self.assertEqual([r["display"] for r in rows], list(range(100)))
        self.assertEqual(
            self.table["capture_coverage"]["display_values_with_multiple_raw_codes"],
            28,
        )
        by_display = {row["display"]: row for row in rows}
        self.assertEqual(by_display[33]["up_arrival_raw_codes"], [42])
        self.assertEqual(by_display[33]["down_arrival_raw_codes"], [43])
        self.assertEqual(by_display[31]["up_arrival_raw_codes"], [40])
        self.assertEqual(by_display[31]["down_arrival_raw_codes"], [40])

    def test_raw_code_table_and_empirical_register_identity(self):
        states = self.table["raw_to_register_pair"]
        self.assertEqual([state["raw_code"] for state in states], list(range(128)))
        for state in states:
            raw = state["raw_code"]
            self.assertEqual(int(state["gpr6d"], 16), raw << 16)
            self.assertEqual(int(state["gpr6c"], 16), ((0x7F - raw) << 16) | 0xFFFF)
        self.assertTrue(
            self.table["capture_coverage"][
                "candidate_pairs_all_observed_states_satisfy_empirical_identity"
            ]
        )

    def test_segment_start_and_runtime_scope_are_explicit(self):
        starts = {item["segment"]: item for item in self.table["path_start_states"]}
        self.assertIsNone(starts["to_max"]["raw_code"])
        self.assertEqual(starts["to_min"]["raw_code"], 40)
        self.assertEqual(starts["to_origin"]["raw_code"], 127)
        self.assertEqual(starts["restore"]["raw_code"], 0)
        dispatch = self.table["selector_0a_register_identity"]["dispatch_example"]
        self.assertEqual(dispatch["selector"], "0x0A")
        self.assertEqual(dispatch["handler_target"], "0xFFF97A2C")
        self.assertEqual(dispatch["pair_raw_code"], 40)
        self.assertEqual(
            self.table["capture_coverage"]["directional_mapping_complete_for_each_value"],
            False,
        )
        self.assertIn("not production VST runtime", self.table["runtime_replay_classification"])

    def test_replay_examples_match_the_observed_pair_rule(self):
        for sample in self.table["native_replay_example_states"]:
            raw = sample["raw_code"]
            self.assertEqual(int(sample["gpr6d"], 16), raw << 16)
            self.assertEqual(int(sample["gpr6c"], 16), ((0x7F - raw) << 16) | 0xFFFF)


if __name__ == "__main__":
    unittest.main()
