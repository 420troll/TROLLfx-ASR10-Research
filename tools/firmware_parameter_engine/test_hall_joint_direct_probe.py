import importlib.util
import unittest
from pathlib import Path


SCRIPT = Path(__file__).with_name("hall_joint_direct_probe.py")
SPEC = importlib.util.spec_from_file_location("hall_joint_direct_probe", SCRIPT)
probe = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(probe)


class HallJointDirectProbeTests(unittest.TestCase):
    def test_coefficient_clamp_and_helper_at_low_mid_high_decay(self):
        self.assertEqual(probe.coefficient_group(0),
                         {0x03: 0x0C0000, 0x04: 0xF40000, 0x05: 0x7EDFFF})
        self.assertEqual(probe.coefficient_group(0x34),
                         {0x03: 0x340000, 0x04: 0xCC0000, 0x05: 0x6ADFFF})
        self.assertEqual(probe.coefficient_group(0x7F),
                         {0x03: 0x4C0000, 0x04: 0xB40000, 0x05: 0x52DFFF})

    def test_signed_lfd_boundaries_and_packed_low_byte(self):
        self.assertEqual(probe.packed_lfd_group(0x34, 0xCB)[0x5B], 0xCC0000)
        self.assertEqual(probe.packed_lfd_group(0x34, 0xCC)[0x5B], 0xCC0034)
        self.assertEqual(probe.packed_lfd_group(0x34, 0x4C)[0x5B], 0x4B0034)
        self.assertEqual(probe.packed_lfd_group(0x7F, 0x08)[0x5B], 0x00007F)

    def test_independently_captured_joint_groups(self):
        for pair, group in probe.CAPTURED_GROUPS.items():
            self.assertEqual({**probe.packed_lfd_group(*pair), **probe.coefficient_group(pair[0])}, group)


if __name__ == "__main__":
    unittest.main()
