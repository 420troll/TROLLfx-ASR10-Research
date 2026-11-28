import importlib.util
import sys
import unittest
from pathlib import Path


SCRIPT = Path(__file__).with_name("hall_joint_reference.py")
SPEC = importlib.util.spec_from_file_location("hall_joint_reference_tested", SCRIPT)
reference = importlib.util.module_from_spec(SPEC)
sys.modules[SPEC.name] = reference
SPEC.loader.exec_module(reference)


def pairs(writes):
    return [(w.gpr, w.value) for w in writes]


class HallJointReferenceTests(unittest.TestCase):
    def test_midpoint_joint_write_order_and_values(self):
        self.assertEqual(pairs(reference.reference_writes(0x34, 0x08)), [
            (0x6E, 0x340000), (0x5B, 0x080034), (0x03, 0x340000),
            (0x04, 0xCC0000), (0x05, 0x6ADFFF)])

    def test_low_and_high_decay_operation_stream_clamps(self):
        low = pairs(reference.reference_writes(0x00, 0x80))
        self.assertEqual(low, [(0x6E, 0), (0x5B, 0), (0x03, 0x0C0000),
                               (0x04, 0xF40000), (0x05, 0x7EDFFF)])
        high = pairs(reference.reference_writes(0x7F, 0x08))
        self.assertEqual(high, [(0x6E, 0x7F0000), (0x5B, 0x00007F), (0x03, 0x4C0000),
                                (0x04, 0xB40000), (0x05, 0x52DFFF)])

    def test_signed_lfd_boundaries_and_lower_branch_packing(self):
        self.assertEqual(reference.reference_writes(0x34, 0xCB)[1].value, 0xCC0000)
        self.assertEqual(reference.reference_writes(0x34, 0xCC)[1].value, 0xCC0034)
        self.assertEqual(reference.reference_writes(0x34, 0x4C)[1].value, 0x4B0034)
        self.assertEqual(reference.reference_writes(0x34, 0x7F)[1].value, 0x4B0034)

    def test_coefficient_gate_and_both_valid_entry_routes(self):
        disabled = reference.reference_writes(0x34, 0x08, coefficient_enabled=False)
        self.assertEqual(pairs(disabled), [(0x6E, 0x340000), (0x5B, 0x080034)])
        self.assertEqual(reference.reference_writes(0x34, 0x08, entry="selector03"),
                         reference.reference_writes(0x34, 0x08, entry="selector05"))

    def test_rejects_unvalidated_ranges_layouts_variations_and_entries(self):
        with self.assertRaises(ValueError): reference.reference_writes(0x34, 8, variation=2)
        with self.assertRaises(ValueError): reference.reference_writes(0x34, 8, operation_stream="other")
        with self.assertRaises(ValueError): reference.reference_writes(0x34, 8, entry="selector06")
        with self.assertRaises(ValueError): reference.reference_writes(0x80, 8)
        with self.assertRaises(ValueError): reference.reference_writes(0x34, 0x100)
        with self.assertRaises(ValueError): reference.reference_writes(0x34, 8, coefficient_enabled=1)


if __name__ == "__main__":
    unittest.main()
