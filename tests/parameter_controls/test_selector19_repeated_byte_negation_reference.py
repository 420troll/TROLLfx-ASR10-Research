import hashlib
import json
import unittest
from pathlib import Path

from tools.original_os_reference.selector19_repeated_byte_negation_reference import selector19_output

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/SELECTOR19_REPEATED_BYTE_NEGATION_EXECUTABLE_REFERENCE_V1.json"


class Selector19RepeatedByteNegationTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_all_byte_values_match_exact_24_bit_negation(self):
        for raw in range(256):
            with self.subTest(raw=raw):
                expected = (-(raw * 0x010101)) & 0xFFFFFF
                self.assertEqual(selector19_output(raw, 0x8A), (0x8A, expected))

    def test_low24_result_is_independent_of_initial_upper_d2(self):
        for raw in range(256):
            expected = selector19_output(raw, 0x8A, 0)[1]
            for initial in (0xFFFFFFFF, 0xA5C37E11, 0x12345678):
                self.assertEqual(selector19_output(raw, 0x8A, initial)[1], expected)

    def test_existing_slot38_runtime_sample_matches_commit_and_dsp_use(self):
        sample = self.data["runtime_sample"]
        dest, value = selector19_output(int(sample["raw_byte_at_a6"], 16),
                                        int(sample["streamed_destination_gpr"], 16))
        self.assertEqual(dest, 0x8A)
        self.assertEqual(value, int(sample["expected_low24_output"], 16))
        self.assertEqual(sample["host_request_value"], "0xEEEEEF")
        self.assertEqual(sample["dsp_first_use_value"], sample["host_request_value"])
        self.assertTrue(sample["register_commit_match"])
        self.assertTrue(sample["dsp_first_use_match"])

    def test_rejects_values_outside_byte_width(self):
        for raw, dest in ((-1, 0x8A), (0x100, 0x8A), (0x11, -1), (0x11, 0x100)):
            with self.assertRaises(ValueError):
                selector19_output(raw, dest)

    def test_evidence_scope_and_hashes_are_explicit(self):
        self.assertEqual(self.data["limits"]["legal_raw_domain"], "not established")
        self.assertFalse(self.data["limits"]["field_semantics_established"])
        refs = self.data["reference_implementation"]
        for relative, expected in ((refs["source"], refs["source_sha256"]),
                                   (refs["focused_test"], refs["focused_test_sha256"])):
            self.assertEqual(hashlib.sha256((ROOT / relative).read_bytes()).hexdigest(), expected)


if __name__ == "__main__":
    unittest.main()
