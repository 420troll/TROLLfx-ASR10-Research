import hashlib
import json
import unittest
from pathlib import Path

from tools.original_os_reference.selector15_unsigned_scale_bias_reference import selector15_output

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/SELECTOR15_UNSIGNED_SCALE_BIAS_EXECUTABLE_REFERENCE_V1.json"


class Selector15UnsignedScaleBiasTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_captured_runtime_tuple_and_each_word_stage(self):
        result = selector15_output(0x19, 0x68, 0x01FC, 0x0000)
        self.assertEqual(result, {
            "destination": 0x68,
            "d2_after_mulu_w": 0x0000319C,
            "d2_after_lsr_l": 0x00000063,
            "d2_after_add_w": 0x00000063,
            "d2_after_addq_w": 0x00000064,
            "d2_after_asl_l": 0x00006400,
            "host_value24": 0x006400,
        })
        sample = self.data["runtime_sample"]
        self.assertEqual(sample["host_request"], "006400")
        self.assertEqual(sample["register_commit"], sample["host_request"])
        self.assertEqual(sample["dsp_first_use"], sample["host_request"])
        self.assertTrue(sample["dsp_value_match"])

    def test_rejects_uncaptured_inputs(self):
        for raw, dest, scale, bias in ((0x18, 0x68, 0x01FC, 0),
                                       (0x19, 0x69, 0x01FC, 0),
                                       (0x19, 0x68, 0x01FD, 0),
                                       (0x19, 0x68, 0x01FC, 1)):
            with self.assertRaises(ValueError):
                selector15_output(raw, dest, scale, bias)

    def test_scope_and_hash_binding(self):
        self.assertEqual(self.data["limits"]["additional_supported_input_points"], 0)
        self.assertFalse(self.data["limits"]["bias_semantics_established"])
        refs = self.data["reference_implementation"]
        for relative, expected in ((refs["source"], refs["source_sha256"]),
                                   (refs["focused_test"], refs["focused_test_sha256"])):
            self.assertEqual(hashlib.sha256((ROOT / relative).read_bytes()).hexdigest(), expected)


if __name__ == "__main__":
    unittest.main()
