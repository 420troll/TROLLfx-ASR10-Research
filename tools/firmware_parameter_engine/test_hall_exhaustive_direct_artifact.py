import json
import unittest
from pathlib import Path


ARTIFACT = (Path(__file__).resolve().parents[2] / "docs/firmware_parameter_engine/"
            "HALL_JOINT_EXHAUSTIVE_DIRECT_CALL_V1.json")


class HallExhaustiveDirectArtifactTests(unittest.TestCase):
    def test_exhaustive_summary_and_equal_entry_digest(self):
        report = json.loads(ARTIFACT.read_text())
        self.assertEqual(report["direct_instruction_pairs"], 32768)
        validation = report["validation"]
        self.assertTrue(validation["entry_path_digests_equal"])
        self.assertEqual(validation["direct_digest_sha256"], validation["wrapper_digest_sha256"])
        self.assertEqual(validation["coefficient_triple_lfd_invariance_failures"], 0)
        self.assertEqual(validation["formula_mismatches"], 0)
        self.assertEqual(validation["decay_raw_inputs_with_checked_coefficient_triple"], 128)
        self.assertEqual(sum(report["branch_counts"][k] for k in report["branch_counts"] if k.startswith("lfd_")), 32768)
        self.assertNotIn("rom_bytes", report)
        self.assertNotIn("table_bytes", report)


if __name__ == "__main__":
    unittest.main()
