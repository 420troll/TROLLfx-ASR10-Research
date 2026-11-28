import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/HALL_DIFFUSION_SELECTOR06_DIRECT_CALL_V1.json"
EXPECTED = [
    ("07", "410000"), ("09", "BF0000"), ("0A", "5EFDFF"),
    ("0B", "33CC00"), ("0C", "CC3400"), ("14", "6B0A2A"),
]


class HallDiffusionSelector06DirectCallTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_direct_tuple_matches_os_sweep_order(self):
        direct = [(x["gpr"], x["value24"]) for x in self.data["direct_ordered_host_writes"]]
        reference = [(x["gpr"], x["value24"]) for x in self.data["reference_os_ordered_host_writes_for_display_50_to_51"]]
        self.assertEqual(direct, EXPECTED)
        self.assertEqual(reference, EXPECTED)

    def test_raw_to_display_link_and_tail_snapshot_are_not_overclaimed(self):
        text = self.data["comparison"]
        self.assertIn("full sweep did not directly capture", text)
        self.assertIn("not separately recorded as a bytewise RAM snapshot", self.data["captured_call_context"]["remaining_target_bytes"]["status"])

    def test_private_sentinel_completed_and_display_is_not_misrepresented(self):
        run = self.data["direct_run"]
        self.assertTrue(run["terminal_sentinel_reached"])
        self.assertEqual(run["raw_byte"], "0x41")
        self.assertEqual(run["display_during_direct_call"], "NO INST OR BANK FILES ")

    def test_no_dsp_first_use_claim_for_direct_call(self):
        self.assertIn("Not measured", self.data["dsp_use"])


if __name__ == "__main__":
    unittest.main()
