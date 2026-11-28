import json
import unittest
from pathlib import Path

from tools.original_os_reference.selector0f_reference import selector0f_reference

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/SELECTOR0F_CONDITIONAL_BRANCH_DIRECT_CALL_V1.json"


class Selector0fReferenceTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_active_complementary_table_outputs_match_runtime_sample(self):
        reads = []
        words = {0x00: 0x0000, 0xFE: 0x7FFF}
        def read(index):
            reads.append(index)
            return words[index]
        self.assertEqual(selector0f_reference(0xFF, 0x00, read), (0x000000, 0x7FFF00))
        self.assertEqual(reads, [0x00, 0xFE])
        active = self.data["direct_calls"]["active"]
        runtime = self.data["runtime_sample"]["ordered_outputs"]
        self.assertTrue(active["sentinel_reached"])
        self.assertEqual([x["value24"] for x in active["ordered_writes"]],
                         [x["value24"].removeprefix("0x") for x in runtime])
        self.assertTrue(active["matches_runtime_sample"])

    def test_zero_branch_emits_two_zeros_without_table_reads(self):
        def unexpected(_index):
            self.fail("zero-flag branch must bypass the table")
        self.assertEqual(selector0f_reference(0x00, 0x00, unexpected), (0, 0))
        zero = self.data["direct_calls"]["zero"]
        self.assertEqual([x["value24"] for x in zero["ordered_writes"]], ["000000", "000000"])
        self.assertTrue(zero["sentinel_reached"])

    def test_rejects_unobserved_raw_or_invalid_flag(self):
        with self.assertRaises(ValueError):
            selector0f_reference(0xFF, 0x01, lambda _index: 0)
        with self.assertRaises(ValueError):
            selector0f_reference(0x100, 0x00, lambda _index: 0)

    def test_corrected_common_branch_target_and_limited_claims(self):
        self.assertEqual(self.data["branch_decode"]["active_branch"]["active_branch_target"], "FFF97900")
        self.assertIn("Not established", self.data["runtime_sample"]["field_causality"])
        self.assertIn("No normal-OS zero-flag sample",
                      self.data["direct_calls"]["zero"]["interpretation"])


if __name__ == "__main__":
    unittest.main()
