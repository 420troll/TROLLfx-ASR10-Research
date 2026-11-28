import hashlib
import json
import unittest
from pathlib import Path

from tools.original_os_reference.selector02_complementary_pair_reference import (
    selector02_offsets, selector02_pair,
)

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/SELECTOR02_COMPLEMENTARY_PAIR_EXECUTABLE_REFERENCE_V1.json"


class Selector02ComplementaryPairReferenceTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_all_evidenced_raw_states_generate_ordered_complementary_word_offsets(self):
        first_offsets = []
        second_offsets = []
        for raw in range(128):
            with self.subTest(raw=raw):
                first, second = selector02_offsets(raw)
                self.assertEqual(first, raw * 2)
                self.assertEqual(second, 0xFE - raw * 2)
                first_offsets.append(first)
                second_offsets.append(second)
        self.assertEqual(sorted(first_offsets), list(range(0, 0x100, 2))[:128])
        self.assertEqual(sorted(second_offsets), list(range(0, 0x100, 2))[:128])
        self.assertEqual(first_offsets, list(reversed(second_offsets)))

    def test_captured_runtime_examples_match_table_reads_and_destination_order(self):
        for row in self.data["runtime_samples"]:
            words = {int(row["table_byte_offsets"][0], 16): int(row["table_words"][0], 16),
                     int(row["table_byte_offsets"][1], 16): int(row["table_words"][1], 16)}
            actual = selector02_pair(int(row["raw"], 16),
                                     tuple(int(x, 16) for x in row["destinations"]),
                                     lambda offset: words[offset])
            expected = tuple((int(x["gpr"], 16), int(x["value24"], 16))
                             for x in row["writes"])
            self.assertEqual(actual, expected)

    def test_request_commit_and_dsp_use_are_claimed_only_for_confirmed_sample(self):
        confirmed = [r for r in self.data["runtime_samples"] if r["application_confirmed"]]
        self.assertEqual(len(confirmed), 1)
        self.assertTrue(all(x["request_commit_and_dsp_use_match"] for x in confirmed[0]["application"]))
        unconfirmed = [r for r in self.data["runtime_samples"] if not r["application_confirmed"]]
        self.assertEqual(len(unconfirmed), 1)
        self.assertIsNone(unconfirmed[0]["application"])

    def test_domain_and_arguments_are_checked(self):
        for value in (-1, 0x80, 0x100):
            with self.assertRaises(ValueError):
                selector02_offsets(value)
        for dests in ((0x7C,), (0x7C, 0x100)):
            with self.assertRaises(ValueError):
                selector02_pair(0x24, dests, lambda _: 0x1234)
        with self.assertRaises(ValueError):
            selector02_pair(0x24, (0x7C, 0x7D), lambda _: 0x10000)

    def test_artifact_hashes_match_inputs_and_implementation(self):
        for item in self.data["provenance"]["repository_artifacts"]:
            self.assertEqual(hashlib.sha256((ROOT / item["path"]).read_bytes()).hexdigest(), item["sha256"])
        for item in self.data["implementation_hashes"]:
            self.assertEqual(hashlib.sha256((ROOT / item["path"]).read_bytes()).hexdigest(), item["sha256"])


if __name__ == "__main__":
    unittest.main()
