import json
import hashlib
import unittest
from pathlib import Path

from tools.original_os_reference.selector08_reference import selector08_indices, selector08_reference

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/SELECTOR08_MASKED_COMPLEMENTARY_TABLE_REFERENCE_V1.json"


class Selector08ReferenceTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_all_byte_inputs_mask_to_even_complementary_offsets(self):
        offsets = [selector08_indices(raw) for raw in range(256)]
        self.assertEqual(len(set(x for pair in offsets for x in pair)), 128)
        for first, second in offsets:
            self.assertEqual(first & 1, 0)
            self.assertEqual(second & 1, 0)
            self.assertLessEqual(first, 0xFE)
            self.assertLessEqual(second, 0xFE)
            self.assertEqual(first + second, 0xFE)
        self.assertEqual(set(x for pair in offsets for x in pair), set(range(0, 0x100, 2)))

    def test_raw_zero_exact_runtime_pair_and_operation_order(self):
        reads = []
        words = {0x80: 0x5B11, 0x7E: 0x59F2}
        def read(offset):
            reads.append(offset)
            return words[offset]
        self.assertEqual(selector08_reference(0, read), (0x5B1100, 0x59F200))
        self.assertEqual(reads, [0x80, 0x7E])
        sample = self.data["runtime_sample"]
        self.assertEqual(sample["dispatch"]["raw_byte"], "00")
        self.assertEqual([x["value24"] for x in sample["outputs"]], ["5B1100", "59F200"])
        self.assertEqual([x["destination_gpr"] for x in sample["outputs"]], ["08", "00"])

    def test_rejects_non_byte_inputs(self):
        for raw in (-1, 0x100, 1.0):
            with self.assertRaises(ValueError):
                selector08_indices(raw)

    def test_runtime_scope_does_not_assign_field_semantics(self):
        self.assertIn("temporal overlap only", self.data["runtime_sample"]["transaction_context"])
        self.assertFalse(self.data["coverage_context"]["counts_prove_field_semantics"])
        self.assertEqual(self.data["runtime_sample"]["dispatch"]["raw_byte"], "00")

    def test_reference_source_and_test_hashes_are_bound(self):
        refs = self.data["reference_implementation"]
        for relative, expected in ((refs["source"], refs["source_sha256"]),
                                   (refs["focused_test"], refs["focused_test_sha256"])):
            digest = hashlib.sha256((ROOT / relative).read_bytes()).hexdigest()
            self.assertEqual(digest, expected)


if __name__ == "__main__":
    unittest.main()
