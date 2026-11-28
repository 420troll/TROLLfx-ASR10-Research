import hashlib
import json
import unittest
from pathlib import Path

from tools.original_os_reference.selector16_byte_broadcast_reference import selector16_output

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/SELECTOR16_BYTE_BROADCAST_EXECUTABLE_REFERENCE_V1.json"


class Selector16ByteBroadcastTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_every_byte_value_repeats_across_low_24_bits(self):
        for raw in range(256):
            with self.subTest(raw=raw):
                self.assertEqual(selector16_output(raw, 0x88), (0x88, raw * 0x010101))
                self.assertEqual(selector16_output(raw, 0x88)[1], raw << 16 | raw << 8 | raw)

    def test_output_low_24_is_independent_of_initial_upper_d2(self):
        for raw in range(256):
            baseline = selector16_output(raw, 0x88, 0)[1]
            for initial in (0xFFFFFFFF, 0xA5C37E11, 0x12345678):
                self.assertEqual(selector16_output(raw, 0x88, initial)[1], baseline)

    def test_existing_slot_08_runtime_matches_exact_transform(self):
        sample = self.data["runtime_sample"]
        destination, output = selector16_output(int(sample["dispatch"]["input_raw_byte"], 16),
                                                int(sample["dispatch"]["destination_gpr"], 16))
        self.assertEqual(destination, 0x88)
        self.assertEqual(output, 0x7F7F7F)
        self.assertEqual(sample["host_request"], "7F7F7F")
        self.assertEqual(sample["register_commit"], sample["host_request"])
        self.assertEqual(sample["dsp_first_use"], sample["host_request"])
        self.assertTrue(sample["dsp_value_match"])
        self.assertEqual(sample["dispatch"]["runtime_reads"], [
            {"pc": "FFF9788A", "address": "02A7D1", "value": "7F"},
            {"pc": "FFF9788E", "address": "02A7D1", "value": "7F"},
            {"pc": "FFF97892", "address": "02A7D1", "value": "7F"},
        ])

    def test_rejects_inputs_outside_byte_width(self):
        for raw, dest in ((-1, 0x88), (0x100, 0x88), (0x7F, -1), (0x7F, 0x100)):
            with self.assertRaises(ValueError):
                selector16_output(raw, dest)

    def test_evidence_scope_and_implementation_hashes(self):
        self.assertEqual(self.data["limits"]["legal_raw_domain"], "not established")
        self.assertEqual(self.data["runtime_sample"]["panel_action"]["causality"],
                         "temporal transaction correlation only")
        refs = self.data["reference_implementation"]
        for relative, expected in ((refs["source"], refs["source_sha256"]),
                                   (refs["focused_test"], refs["focused_test_sha256"])):
            self.assertEqual(hashlib.sha256((ROOT / relative).read_bytes()).hexdigest(), expected)


if __name__ == "__main__":
    unittest.main()
