import hashlib
import json
import unittest
from pathlib import Path

from tools.original_os_reference.selector01_raw_q23_reference import selector01_output

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/SELECTOR01_RAW_Q23_EXECUTABLE_REFERENCE_V1.json"


class Selector01RawQ23Test(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_all_byte_values_are_unsigned_byte_shifted_into_bits_16_to_23(self):
        for raw in range(256):
            with self.subTest(raw=raw):
                self.assertEqual(selector01_output(raw, 0x89), (0x89, raw << 16))
                self.assertLessEqual(selector01_output(raw, 0x89)[1], 0xFFFFFF)

    def test_three_runtime_values_match_ordered_slot_40_evidence(self):
        runtime = self.data["runtime_sample"]["observed_raw_and_output_pairs"]
        for row in runtime:
            destination, value = selector01_output(int(row["raw_byte"], 16),
                                                   int(row["host_request_gpr"], 16))
            self.assertEqual(f"0x{destination:02X}", row["host_request_gpr"])
            self.assertEqual(f"0x{value:06X}", row["host_request_value"])
            self.assertTrue(row["register_commit_match"])
            self.assertTrue(row["dsp_use_match"])
        self.assertEqual([x["raw_byte"] for x in runtime], ["0x9D", "0x9E", "0x9D"])

    def test_rejects_values_outside_byte_width(self):
        for raw, destination in ((-1, 0x89), (0x100, 0x89), (0x9D, -1), (0x9D, 0x100)):
            with self.assertRaises(ValueError):
                selector01_output(raw, destination)

    def test_scope_does_not_claim_parameter_range_or_semantics(self):
        self.assertEqual(self.data["static_operation"]["all_byte_inputs"]["legal_parameter_domain"], "not established")
        self.assertIn("not established", self.data["runtime_sample"]["effect_scope"])
        self.assertTrue(any("legal raw-state range" in item for item in self.data["limits"]))

    def test_reference_and_test_hashes_match_artifact(self):
        refs = self.data["reference_implementation"]
        for relative, expected in ((refs["source"], refs["source_sha256"]),
                                   (refs["focused_test"], refs["focused_test_sha256"])):
            self.assertEqual(hashlib.sha256((ROOT / relative).read_bytes()).hexdigest(), expected)


if __name__ == "__main__":
    unittest.main()
