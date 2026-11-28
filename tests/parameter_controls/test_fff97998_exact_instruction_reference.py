import hashlib
import json
import unittest
from pathlib import Path

from tools.original_os_reference.recovered_calculations import (
    fff97998,
    fff97998_instruction_trace,
    fff97998_ordered_writes,
)

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/FFF97998_EXACT_WIDTH_EXECUTABLE_REFERENCE_V1.json"


def signed16(value):
    value &= 0xFFFF
    return value - 0x10000 if value & 0x8000 else value


def instruction_oracle(x_word, d2_upper=0, d3_upper=0):
    """Independent step model of observed widths, signed operations, and wraps."""
    x = x_word & 0xFFFF
    d2 = ((d2_upper & 0xFFFF) << 16) | x
    d3 = ((d3_upper & 0xFFFF) << 16) | (d2 & 0xFFFF)  # MOVE.W D2,D3
    d3 = (d3 & 0xFFFF0000) | ((-(d3 & 0xFFFF)) & 0xFFFF)  # NEG.W
    d5_low = d3 & 0xFFFF  # MOVE.W D3,D5
    product = (signed16(d5_low) * signed16(d2 & 0xFFFF)) & 0xFFFFFFFF  # MULS.W
    biased = (product + 0x3FFFFFFF) & 0xFFFFFFFF  # ADD.L
    signed_biased = biased - 0x100000000 if biased & 0x80000000 else biased
    d5 = (signed_biased >> 7) & 0xFFFFFFFF  # ASR.L
    d3 = (d3 << 8) & 0xFFFFFFFF  # ASL.L
    d2 = (d2 << 8) & 0xFFFFFFFF  # ASL.L
    return d2 & 0xFFFFFF, d3 & 0xFFFFFF, d5 & 0xFFFFFF


class FFF97998ExactInstructionReferenceTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_entire_16_bit_word_arithmetic_matches_independent_instruction_steps(self):
        for x in range(0x10000):
            with self.subTest(x=x):
                self.assertEqual(fff97998(x), instruction_oracle(x))

    def test_signed_word_boundary_and_rounding_points(self):
        expected = {
            0x0000: (0x000000, 0x000000, 0x7FFFFF),
            0x0001: (0x000100, 0xFFFF00, 0x7FFFFF),
            0x7FFF: (0x7FFF00, 0x800100, 0x0001FF),
            0x8000: (0x800000, 0x800000, 0xFFFFFF),
            0x8001: (0x800100, 0x7FFF00, 0x0001FF),
            0xFFFF: (0xFFFF00, 0x000100, 0x7FFFFF),
        }
        for x, outputs in expected.items():
            with self.subTest(x=f"{x:04X}"):
                self.assertEqual(fff97998(x), outputs)
        # At 0x8000, NEG.W wraps to 0x8000, so the signed MULS.W operands
        # are both -32768 and the product is +0x40000000 (not -x*x).
        trace = fff97998_instruction_trace(0x8000)
        self.assertEqual(trace["d3_neg_low_word"], 0x8000)
        self.assertEqual(trace["muls_signed_left"], -32768)
        self.assertEqual(trace["muls_signed_right"], -32768)
        self.assertEqual(trace["d5_after_muls_w"], 0x40000000)
        self.assertEqual(trace["d5_after_add_l"], 0x7FFFFFFF)
        self.assertEqual(trace["d5_after_asr_l"], 0x00FFFFFF)

    def test_two_currently_captured_hall_inputs_keep_ordered_register_outputs(self):
        cases = [self.data["normal_os_capture"],
                 self.data["direct_probe_capture"]["captures"][1]]
        self.assertEqual(cases[0]["d2"], "3400")
        self.assertTrue(cases[0]["normal_os_trace"])
        self.assertEqual(cases[1]["d2"], "4000")
        self.assertFalse(cases[1]["normal_os_trace"])
        for case in cases:
            values = tuple(int(x, 16) for x in case["ordered_values24"])
            self.assertEqual(fff97998(int(case["d2"], 16)), values)
            writes = fff97998_ordered_writes(int(case["d2"], 16), (0x03, 0x04, 0x05))
            self.assertEqual([x["register"] for x in writes], [0x03, 0x04, 0x05])
            self.assertEqual([x["value_24"] for x in writes], list(values))

    def test_preserved_upper_word_context_is_shifted_out_of_low24_payload(self):
        for x in (0x0000, 0x3400, 0x4000, 0x7FFF, 0x8000, 0xFFFF):
            baseline = fff97998(x)
            self.assertEqual(fff97998(x, d3_upper_word=0x1234), baseline)
            trace = fff97998_instruction_trace(x, d2_upper_word=0xABCD, d3_upper_word=0x1234)
            self.assertEqual(trace["outputs24"], baseline)

    def test_instruction_order_and_hash_bound_provenance(self):
        self.assertEqual(self.data["instruction_sequence"], [
            "MOVEM.L D3/D5,-(A7)", "MOVE.W D2,D3", "NEG.W D3", "MOVE.W D3,D5",
            "MULS.W D2,D5", "ADD.L #0x3FFFFFFF,D5", "ASR.L #7,D5",
            "ASL.L #8,D3", "ASL.L #8,D2", "three streamed host writes in order",
        ])
        refs = self.data["reference_implementation"]
        for relative, expected in ((refs["source"], refs["source_sha256"]),
                                   (refs["focused_test"], refs["focused_test_sha256"])):
            self.assertEqual(hashlib.sha256((ROOT / relative).read_bytes()).hexdigest(), expected)


if __name__ == "__main__":
    unittest.main()
