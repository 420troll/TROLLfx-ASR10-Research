import hashlib
import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/HALL_JOINT_PORTABLE_REFERENCE_DIFFERENTIAL_V1.json"


class HallJointReferenceDifferentialTests(unittest.TestCase):
    def test_artifact_records_complete_zero_mismatch_differential(self):
        report = json.loads(ARTIFACT.read_text())
        self.assertEqual(report["operation_stream"], "ROM01_HALL_VARIATION_1_DECAY_LFD_STREAM_V1")
        self.assertEqual(report["variation"], 1)
        self.assertEqual(report["direct_pairs"], 32768)
        self.assertEqual(report["zero_enable_cases"], 9)
        self.assertEqual(report["differential"]["mismatches"], 0)
        self.assertTrue(report["differential"]["all_three_equal"])
        digests = report["differential"]
        self.assertEqual(digests["direct_sha256"], digests["wrapper_sha256"])
        self.assertEqual(digests["direct_sha256"], digests["portable_oracle_sha256"])
        self.assertNotIn("register_rows", report)
        self.assertNotIn("rom_bytes", report)

    def test_artifact_source_hashes_match_committed_sources(self):
        report = json.loads(ARTIFACT.read_text())
        source_hashes = report["source_sha256"]
        sources = {
            "portable_oracle": ROOT / "tools/firmware_parameter_engine/hall_joint_reference.py",
            "musashi_probe_cpp": ROOT / "tools/firmware_parameter_engine/hall_joint_direct_probe.cpp",
            "differential_validator": ROOT / "tools/firmware_parameter_engine/validate_hall_joint_reference.py",
        }
        for name, path in sources.items():
            self.assertEqual(hashlib.sha256(path.read_bytes()).hexdigest(), source_hashes[name])


if __name__ == "__main__":
    unittest.main()
