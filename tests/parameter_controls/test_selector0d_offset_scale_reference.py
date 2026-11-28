import hashlib
import json
import unittest
from pathlib import Path

from tools.original_os_reference.selector0d_offset_scale_reference import selector0d_output

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/SELECTOR0D_OFFSET_SCALE_EXECUTABLE_REFERENCE_V1.json"


class Selector0dOffsetScaleTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_captured_raw_multiplier_stream_and_output(self):
        result = selector0d_output(0x18, 0x90, 0x07F7)
        self.assertEqual(result, {
            "destination": 0x90,
            "d2_after_addq_w": 0x20,
            "signed_multiplier": 0x07F7,
            "product32": 0x0000FEE0,
            "after_asr_l": 0x000007F7,
            "host_value24": 0x0007F7,
        })
        sample = self.data["runtime_sample"]
        self.assertEqual(sample["host_request"], "0x0007F7")
        self.assertEqual(sample["register_commit"], sample["host_request"])
        self.assertEqual(sample["dsp_first_use"], sample["host_request"])
        self.assertTrue(sample["dsp_value_match"])

    def test_rejects_uncaptured_inputs(self):
        for raw, dest, multiplier in ((0x17, 0x90, 0x07F7),
                                      (0x18, 0x91, 0x07F7),
                                      (0x18, 0x90, 0x07F6)):
            with self.assertRaises(ValueError):
                selector0d_output(raw, dest, multiplier)

    def test_scope_and_hash_binding(self):
        self.assertEqual(self.data["limits"]["additional_supported_input_points"], 0)
        self.assertFalse(self.data["limits"]["negative_multiplier_behavior_validated"])
        refs = self.data["reference_implementation"]
        for relative, expected in ((refs["source"], refs["source_sha256"]),
                                   (refs["focused_test"], refs["focused_test_sha256"])):
            self.assertEqual(hashlib.sha256((ROOT / relative).read_bytes()).hexdigest(), expected)


if __name__ == "__main__":
    unittest.main()
