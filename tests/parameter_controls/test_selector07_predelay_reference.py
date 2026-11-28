import hashlib
import json
import unittest
from pathlib import Path

from tools.original_os_reference.selector07_predelay_reference import (
    captured_transition_sequence,
    run_selector07_predelay,
)

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/SELECTOR07_HALL_PREDELAY_EXECUTABLE_REFERENCE_V1.json"


class Selector07PredelayReferenceTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_three_captured_transitions_match_both_ordered_destinations(self):
        expected = self.data["runtime_os_evidence"]["runtime_transition_sequence"]
        actual = captured_transition_sequence()
        self.assertEqual(actual, expected)
        self.assertEqual([x["transition"] for x in actual], ["initial", "up", "down"])
        self.assertEqual(actual[0]["ordered_writes"], actual[2]["ordered_writes"])
        self.assertNotEqual(actual[0]["ordered_writes"], actual[1]["ordered_writes"])

    def test_word_and_long_arithmetic_stages_match_instruction_semantics(self):
        # Captured raw 30 / GPR01 stream: signed product 900, word-add 0x4A67,
        # word increment, then full long shift by 8.
        result = run_selector07_predelay(0x001E, 0x01, 0x4A67)
        self.assertEqual(result, {
            "destination": 0x01,
            "product_d2": 0x00000384,
            "after_addw_d2": 0x00004DEB,
            "after_addqw_d2": 0x00004DEC,
            "after_asl_l_d2": 0x004DEC00,
            "host_value24": 0x4DEC00,
        })

    def test_rejects_other_raw_or_operation_streams(self):
        with self.assertRaises(ValueError):
            run_selector07_predelay(0x0020, 0x01, 0x4A67)
        with self.assertRaises(ValueError):
            run_selector07_predelay(0x001E, 0x02, 0x4A67)
        with self.assertRaises(ValueError):
            run_selector07_predelay(0x001E, 0x08, 0x8500)

    def test_provenance_and_claim_scope_are_explicit(self):
        self.assertEqual(self.data["source_evidence"]["runtime_log_sha256"],
                         "93303ab7b36a23945c4cadb148a33d404d1e08e0e53c73344b03aab6056fd0c7")
        self.assertFalse(self.data["limits"]["full_0_to_500_domain_validated"])
        self.assertFalse(self.data["limits"]["other_variations_or_effects_established"])
        self.assertFalse(self.data["limits"]["direct_dsp_first_use_claim"])

    def test_tool_and_test_hashes_match_artifact(self):
        refs = self.data["reference_implementation"]
        for relative, expected in ((refs["source"], refs["source_sha256"]),
                                   (refs["focused_test"], refs["focused_test_sha256"])):
            self.assertEqual(hashlib.sha256((ROOT / relative).read_bytes()).hexdigest(), expected)


if __name__ == "__main__":
    unittest.main()
