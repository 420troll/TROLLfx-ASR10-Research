import hashlib
import json
import unittest
from pathlib import Path

from tools.original_os_reference.selector17_verified_rom_oracle import (
    EXPECTED_ROM_SHA256, EXPECTED_TABLE_SHA256, TABLE_FILE_OFFSET, TABLE_BYTES,
    read_verified_table, selector17_offsets, selector17_pair,
)

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/SELECTOR17_VERIFIED_ROM_ORACLE_V1.json"
PRIVATE_ROM = Path("/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin")


class Selector17VerifiedRomOracleTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_all_in_table_raw_values_have_complementary_ordered_offsets(self):
        first, second = [], []
        for raw in range(128):
            a, b = selector17_offsets(raw)
            self.assertEqual(a, 2 * raw)
            self.assertEqual(b, 0xFE - 2 * raw)
            first.append(a)
            second.append(b)
        self.assertEqual(sorted(first), list(range(0, TABLE_BYTES, 2)))
        self.assertEqual(first, list(reversed(second)))

    def test_byte_index_outside_in_table_domain_is_rejected_without_claiming_legality(self):
        for raw in (-1, 0x80, 0xFF, 0x100):
            with self.subTest(raw=raw), self.assertRaises(ValueError):
                selector17_offsets(raw)

    def test_synthetic_table_preserves_big_endian_word_shift_and_destination_order(self):
        table = bytes(range(TABLE_BYTES))
        actual = selector17_pair(table, 0x43, (0x72, 0x71))
        self.assertEqual(actual, ((0x72, 0x868700), (0x71, 0x787900)))

    def test_verified_private_rom_matches_slot44_runtime_raw43_pair(self):
        if not PRIVATE_ROM.exists():
            self.skipTest("private verified OS image is unavailable in this environment")
        table, image_hash = read_verified_table(PRIVATE_ROM)
        self.assertEqual(image_hash, EXPECTED_ROM_SHA256)
        actual = selector17_pair(table, 0x43, (0x72, 0x71))
        self.assertEqual(actual, ((0x72, 0x5E5700), (0x71, 0x568100)))
        runtime = self.data["slot44_runtime_sample"]
        expected = tuple((int(x["destination_gpr"], 16), int(x["output"], 16))
                         for x in runtime["outputs"])
        self.assertEqual(actual, expected)
        self.assertTrue(all(x["runtime_host_request_commit_and_dsp_use_match"] == x["output"]
                            for x in runtime["outputs"]))

    def test_wrong_rom_hash_is_rejected(self):
        with self.assertRaisesRegex(ValueError, "unrecognized OS image SHA-256"):
            read_verified_table(ARTIFACT)

    def test_artifact_binds_reference_and_test_hashes(self):
        for item in self.data["implementation_hashes"]:
            self.assertEqual(hashlib.sha256((ROOT / item["path"]).read_bytes()).hexdigest(), item["sha256"])
        self.assertEqual(self.data["required_input_hashes"]["os_image_sha256"], EXPECTED_ROM_SHA256)
        self.assertEqual(self.data["required_input_hashes"]["table_sha256"], EXPECTED_TABLE_SHA256)


if __name__ == "__main__":
    unittest.main()
