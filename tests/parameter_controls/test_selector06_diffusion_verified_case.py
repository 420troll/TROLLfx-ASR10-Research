import hashlib
import json
import unittest
from pathlib import Path

from tools.original_os_reference.selector06_diffusion_verified_case import selector06_verified_case

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/SELECTOR06_DIFFUSION_VERIFIED_CASE_V1.json"


class Selector06DiffusionVerifiedCaseTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_direct_raw41_matches_all_six_writes_in_order(self):
        actual = selector06_verified_case(0x41)
        row = self.data["direct_call"]
        expected = tuple((int(x["gpr"], 16), int(x["value24"], 16))
                         for x in row["ordered_host_writes"])
        self.assertEqual(actual, expected)
        self.assertTrue(row["terminal_sentinel_reached"])

    def test_normal_os_display_transition_matches_tuple_without_claiming_raw_capture(self):
        actual = selector06_verified_case(0x41)
        row = self.data["normal_os_comparison"]
        expected = tuple((int(x["gpr"], 16), int(x["value24"], 16))
                         for x in row["ordered_host_writes"])
        self.assertEqual(actual, expected)
        self.assertFalse(row["raw_byte_directly_captured"])

    def test_unsupported_raws_and_target_orders_are_rejected(self):
        for raw in (0x00, 0x40, 0x42, 0xFF):
            with self.subTest(raw=raw), self.assertRaises(ValueError):
                selector06_verified_case(raw)
        with self.assertRaises(ValueError):
            selector06_verified_case(0x41, tuple(reversed((7, 9, 10, 11, 12, 20))))

    def test_reference_artifact_and_implementation_hashes(self):
        for item in self.data["implementation_hashes"]:
            self.assertEqual(hashlib.sha256((ROOT / item["path"]).read_bytes()).hexdigest(), item["sha256"])
        for item in self.data["provenance"]["repository_artifacts"]:
            self.assertEqual(hashlib.sha256((ROOT / item["path"]).read_bytes()).hexdigest(), item["sha256"])


if __name__ == "__main__":
    unittest.main()
