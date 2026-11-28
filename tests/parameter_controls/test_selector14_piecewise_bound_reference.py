import hashlib
import json
import unittest
from pathlib import Path

from tools.original_os_reference.selector14_piecewise_bound_reference import selector14_output

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/SELECTOR14_PIECEWISE_BOUND_EXECUTABLE_REFERENCE_V1.json"


def signed16(value):
    value &= 0xFFFF
    return value - 0x10000 if value & 0x8000 else value


class Selector14PiecewiseBoundReferenceTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_all_byte_input_pairs_match_piecewise_branch_model(self):
        for bound_input in range(256):
            distance = 64 - bound_input if bound_input < 64 else bound_input - 63
            expected_bound = (128 - 2 * distance) & 0xFFFF
            expected_signed_bound = signed16(expected_bound)
            for candidate in range(256):
                result = selector14_output(candidate, bound_input, 0x8D)
                selected = candidate if candidate <= expected_signed_bound else expected_bound
                expected_product = (selected * 0x0202) & 0xFFFFFFFF
                with self.subTest(candidate=candidate, bound_input=bound_input):
                    self.assertEqual(result["bound_word"], expected_bound)
                    self.assertEqual(result["selected_word"], selected)
                    self.assertEqual(result["product32"], expected_product)
                    self.assertEqual(result["host_value24"], expected_product & 0xFFFFFF)

    def test_slot8_runtime_candidate_bound_and_output_match(self):
        result = selector14_output(0x19, 0x19, 0x8D)
        self.assertEqual(result, {
            "destination": 0x8D,
            "bound_word": 50,
            "bound_signed": 50,
            "selected_word": 25,
            "selected_signed": 25,
            "product32": 0x3232,
            "host_value24": 0x3232,
        })
        sample = self.data["runtime_sample"]
        self.assertEqual(sample["calculation"]["output24"], "003232")
        self.assertTrue(sample["request_commit_and_dsp_use_match"])

    def test_signed_bound_behavior_and_16_bit_wrap_cases(self):
        for value in (0, 63, 64, 127, 128, 255):
            result = selector14_output(0xFF, value, 0x8D)
            self.assertEqual(result["bound_signed"], signed16(result["bound_word"]))
            self.assertEqual(result["host_value24"], result["product32"] & 0xFFFFFF)
        # At v=128 the bound is -2 (word FFFE); BLE's signed compare clamps
        # candidate 0 to the negative word, then MULU.W treats FFFE unsigned.
        result = selector14_output(0, 128, 0x8D)
        self.assertEqual(result["bound_word"], 0xFFFE)
        self.assertEqual(result["selected_word"], 0xFFFE)
        self.assertEqual(result["product32"], 0xFFFE * 0x0202)

    def test_rejects_inputs_outside_byte_width(self):
        for candidate, bound, dest in ((-1, 0, 1), (256, 0, 1), (0, 256, 1), (0, 0, 256)):
            with self.assertRaises(ValueError):
                selector14_output(candidate, bound, dest)

    def test_scope_and_reference_hashes(self):
        self.assertEqual(self.data["limits"]["feasible_handler_inputs"], "all byte pairs (256 x 256)")
        self.assertEqual(self.data["limits"]["legal_parameter_states"], "not established")
        refs = self.data["reference_implementation"]
        for relative, expected in ((refs["source"], refs["source_sha256"]),
                                   (refs["focused_test"], refs["focused_test_sha256"])):
            self.assertEqual(hashlib.sha256((ROOT / relative).read_bytes()).hexdigest(), expected)


if __name__ == "__main__":
    unittest.main()
