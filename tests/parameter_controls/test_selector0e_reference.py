import json
import unittest
from pathlib import Path

from tools.original_os_reference.selector0e_reference import selector0e_reference

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/SELECTOR0E_CONDITIONAL_BRANCH_DIRECT_CALL_V1.json"


class Selector0eReferenceTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_nonzero_branch_uses_complementary_indexes_in_order(self):
        reads = []
        words = {0x64: 0x5A00, 0x9A: 0x7FFF}

        def read_word(index):
            reads.append(index)
            return words[index]

        self.assertEqual(selector0e_reference(0xFF, 0x32, read_word), (0x5A0000, 0x7FFF00))
        self.assertEqual(reads, [0x64, 0x9A])
        active = self.data["direct_calls"]["active"]
        self.assertTrue(active["sentinel_reached"])
        self.assertTrue(active["matches_runtime_sample"])
        direct_values = [x["value24"] for x in active["ordered_writes"]]
        runtime_values = [x["value24"].removeprefix("0x") for x in self.data["runtime_sample"]["observed_runtime_writes_and_use"]]
        self.assertEqual(direct_values, runtime_values)

    def test_zero_branch_emits_zeros_without_table_access(self):
        def unexpected_read(_index):
            self.fail("zero-flag branch must not read the ROM table")

        self.assertEqual(selector0e_reference(0x00, 0x32, unexpected_read), (0, 0))
        zero = self.data["direct_calls"]["zero"]
        self.assertEqual([x["value24"] for x in zero["ordered_writes"]], ["000000", "000000"])
        self.assertTrue(zero["sentinel_reached"])
        self.assertIn("No normal-OS zero-flag sample", zero["interpretation"])

    def test_only_evidence_supported_input_is_accepted(self):
        with self.assertRaises(ValueError):
            selector0e_reference(0xFF, 0x31, lambda _index: 0)
        with self.assertRaises(ValueError):
            selector0e_reference(0x100, 0x32, lambda _index: 0)

    def test_runtime_sample_does_not_claim_field_causality(self):
        self.assertIn("Not established", self.data["runtime_sample"]["field_causality"])
        self.assertEqual(self.data["runtime_sample"]["handler_entry_register_snapshot"]["raw_a6"], "0x32")
        self.assertEqual(self.data["runtime_sample"]["handler_entry_register_snapshot"]["flag_byte_at_000008"], "0xFF")
        self.assertTrue(any("No complete raw domain" in x for x in self.data["limitations"]))


if __name__ == "__main__":
    unittest.main()
