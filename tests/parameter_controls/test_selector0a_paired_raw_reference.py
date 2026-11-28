import hashlib
import json
import unittest
from pathlib import Path

from tools.original_os_reference.selector0a_paired_raw_reference import selector0a_pair

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/SELECTOR0A_PAIRED_RAW_EXECUTABLE_REFERENCE_V1.json"


class Selector0APairedRawReferenceTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_all_byte_inputs_follow_longword_then_24bit_host_semantics(self):
        for raw in range(256):
            with self.subTest(raw=raw):
                first, second = selector0a_pair(raw, 0x6D, 0x6C)
                self.assertEqual(first, (0x6D, raw << 16))
                intermediate = ((-(raw << 16)) + 0x7FFFFF) & 0xFFFFFFFF
                self.assertEqual(second, (0x6C, intermediate & 0xFFFFFF))

    def test_descriptor_domain_outputs_are_complementary_in_low_24_bits(self):
        for raw in range(0x80):
            first, second = selector0a_pair(raw, 0x02, 0x00)
            self.assertEqual(first[1], raw << 16)
            self.assertEqual(second[1], 0x7FFFFF - (raw << 16))

    def test_direct_hfd_samples_match_original_host_writes_in_order(self):
        for row in self.data["direct_hfd_samples"]:
            actual = selector0a_pair(int(row["raw"], 16), 0x6D, 0x6C)
            expected = tuple((int(x["register"], 16), int(x["value"], 16))
                             for x in row["writes"])
            self.assertEqual(actual, expected)
            self.assertTrue(row["sentinel_reached"])

    def test_runtime_hfd_and_bandwidth_examples_match_pair_order(self):
        for row in self.data["runtime_samples"]:
            actual = selector0a_pair(int(row["raw"], 16),
                                     int(row["destinations"][0], 16),
                                     int(row["destinations"][1], 16))
            expected = tuple((int(x["gpr"], 16), int(x["value24"], 16))
                             for x in row["writes"])
            self.assertEqual(actual, expected)
            self.assertEqual(row["evidence_class"], "normal OS runtime trace")

    def test_rejects_inputs_outside_byte_width(self):
        for raw, first, second in ((-1, 1, 2), (256, 1, 2), (0, -1, 2), (0, 1, 256)):
            with self.assertRaises(ValueError):
                selector0a_pair(raw, first, second)

    def test_source_evidence_and_local_hashes_are_bound(self):
        for item in self.data["provenance"]["repository_artifacts"]:
            path = ROOT / item["path"]
            self.assertEqual(hashlib.sha256(path.read_bytes()).hexdigest(), item["sha256"])
        for item in self.data["implementation_hashes"]:
            self.assertEqual(hashlib.sha256((ROOT / item["path"]).read_bytes()).hexdigest(), item["sha256"])


if __name__ == "__main__":
    unittest.main()
