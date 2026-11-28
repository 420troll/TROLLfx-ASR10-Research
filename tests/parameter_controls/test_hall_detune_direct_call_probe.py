import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/HALL_DETUNE_DIRECT_CALL_V1.json"


class HallDetuneDirectCallProbeTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_only_the_four_captured_raw_points_are_claimed(self):
        results = self.data["results"]
        self.assertEqual(
            [(row["selector"], row["raw"]) for row in results],
            [("0B", "1A"), ("0B", "1B"), ("0C", "0C"), ("0C", "0D")],
        )
        self.assertTrue(all(row["sentinel_reached"] for row in results))
        self.assertTrue(all(row["normal_os_match"] for row in results))

    def test_ordered_host_write_values_match_bounded_results(self):
        for row in self.data["results"]:
            gpr, value = next(iter(row["expected_gpr"].items()))
            self.assertEqual(
                row["direct_ordered_host_writes"],
                [{"gpr": gpr, "value": value, "frame": 833514}],
            )

    def test_dsp_use_is_not_claimed(self):
        self.assertIn("Not measured", self.data["dsp_use"])
        self.assertIn("no DSP first-use claim", self.data["dsp_use"])


if __name__ == "__main__":
    unittest.main()
