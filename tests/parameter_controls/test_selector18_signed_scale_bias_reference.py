import hashlib
import json
import unittest
from pathlib import Path

from tools.original_os_reference.selector18_signed_scale_bias_reference import selector18_output

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/SELECTOR18_SIGNED_SCALE_BIAS_EXECUTABLE_REFERENCE_V1.json"


class Selector18SignedScaleBiasTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_captured_raw_scale_bias_and_destination_match_runtime(self):
        result = selector18_output(0x015E, 0x0B, 0x0000)
        self.assertEqual(result, {
            "destination": 0x0B,
            "d2_after_muls_w": 0x00003C28,
            "d2_after_add_w": 0x00003C28,
            "d2_after_addq_w": 0x00003C29,
            "d2_after_asl_l": 0x003C2900,
            "host_value24": 0x3C2900,
        })
        sample = self.data["runtime_sample"]
        self.assertEqual(sample["host_request"], "0x3C2900")
        self.assertEqual(sample["register_commit"], sample["host_request"])
        self.assertEqual(sample["dsp_first_use"], sample["host_request"])
        self.assertTrue(sample["dsp_value_match"])

    def test_rejects_unobserved_raw_destination_or_bias(self):
        for raw, dest, bias in ((0x015D, 0x0B, 0), (0x015E, 0x0A, 0),
                                (0x015E, 0x0B, 1), (0x1015E, 0x0B, 0)):
            with self.assertRaises(ValueError):
                selector18_output(raw, dest, bias)

    def test_scope_and_source_hashes_are_bound(self):
        self.assertEqual(self.data["limits"]["additional_supported_input_points"], 0)
        self.assertFalse(self.data["limits"]["signed_negative_raw_behavior_validated"])
        refs = self.data["reference_implementation"]
        for relative, expected in ((refs["source"], refs["source_sha256"]),
                                   (refs["focused_test"], refs["focused_test_sha256"])):
            self.assertEqual(hashlib.sha256((ROOT / relative).read_bytes()).hexdigest(), expected)


if __name__ == "__main__":
    unittest.main()
