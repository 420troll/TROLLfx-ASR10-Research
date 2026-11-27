import json
from pathlib import Path
import unittest


ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/hall_interaction_recovery/HALL_FXESP_DESCRIPTOR_CROSSWALK_V1.json"


class HallFxespDescriptorCrosswalkTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_eight_hall_records_have_matching_fxesp_selector_and_handler(self):
        records = self.data["hall_rom01_var1_descriptors"]
        self.assertEqual(len(records), 8)
        self.assertEqual(
            [record["manual_name"] for record in records],
            ["DECAY TIME", "LOW FREQ DECAY", "DIFFUSION", "HI FREQ DAMPING",
             "HI FREQ BANDWIDTH", "DETUNE RATE", "DETUNE AMT", "PRE-DELAY TIME"],
        )
        for record in records:
            descriptor = record["descriptor"]
            dispatch = record["dispatch_fingerprint"]
            fxesp = descriptor["fxesp_field"]
            self.assertEqual(fxesp["offset_from_a3"], 8)
            self.assertEqual(fxesp["byte_length"], 4)
            self.assertEqual(fxesp["bytes_hex"][:2], fxesp["first_byte_selector"])
            self.assertEqual(fxesp["first_byte_selector"], dispatch["selector"])
            self.assertEqual(dispatch["selector"], dispatch["a3_plus_8_read"])
            self.assertEqual(len(fxesp["bytes_hex"]), 8)
            self.assertTrue(dispatch["observed_ordered_gpr_requests"])
            self.assertTrue(dispatch["observed_ordered_register_commits"])

    def test_room_decay_is_separate_and_limits_missing_ram_dump_claim(self):
        room = self.data["room_rom03_var1_decay_comparison"]
        hall_decay = self.data["hall_rom01_var1_descriptors"][0]
        self.assertEqual(room["descriptor_evidence"]["logged_a3p8_word"], "036e007f")
        self.assertEqual(hall_decay["descriptor"]["fxesp_field"]["bytes_hex"], "036e5b7f")
        self.assertEqual(room["dispatch_fingerprint"]["handler_address"], "fff9792c")
        self.assertFalse(room["descriptor_evidence"]["full_descriptor_ram_dump_available_for_this_room_run"])
        self.assertEqual(room["dispatch_fingerprint"]["decisive_coefficient_gpr_changed"], ["6e"])

    def test_selector_03_optional_joint_write_and_shared_decay_lfd_calculation(self):
        analysis = self.data["selector_03_handler_analysis"]
        self.assertEqual(analysis["handler_address"], "fff9792c")
        self.assertIn("fff9792c", analysis["entry_path"]["decay_selector_03"].lower())
        self.assertIn("fff97922", analysis["entry_path"]["lfd_selector_05"].lower())
        self.assertEqual(
            [entry["gpr_5b"] for entry in analysis["packed_joint_value"]["examples_at_decay_raw_0x35"]],
            ["080035", "070035", "060035"],
        )
        self.assertIn("clamp(decay_raw_unsigned + lfd_raw_signed, 0, 127)", analysis["packed_joint_value"]["formula"])
        self.assertEqual(
            analysis["observed_effect_groups"]["hall_rom01_variation1"]["ordered_gprs"],
            ["6e", "5b", "03", "04", "05"],
        )
        self.assertEqual(
            analysis["observed_effect_groups"]["room_rom03_variation1"]["ordered_gprs"],
            ["6e", "03", "04", "05"],
        )
        self.assertIn("not directly verified", analysis["room_coefficient_clamp"]["limit"])

    def test_handler_analysis_provenance_hashes_match_local_evidence(self):
        analysis = self.data["selector_03_handler_analysis"]
        for artifact in analysis["source_evidence"].values():
            self.assertRegex(artifact["sha256"], r"^[0-9a-f]{64}$")
        self.assertEqual(analysis["source_evidence"]["hall_run03"]["sha256"],
                         self.data["provenance"]["artifacts"][2]["sha256"])

    def test_evidence_limits_and_extraction_cautions_are_present(self):
        self.assertEqual(self.data["schema"], "openasr-fxesp-descriptor-crosswalk-v1")
        self.assertEqual(len(self.data["extraction_recipe"]), 6)
        self.assertIn("Do not assume every structure is exactly 12 bytes", self.data["extraction_recipe"][4])
        limits = self.data["confidence_and_limits"]["not_established"]
        self.assertTrue(any("coefficient" in limit.lower() for limit in limits))
        self.assertTrue(self.data["provenance"]["captures_preserved_unchanged"])


if __name__ == "__main__":
    unittest.main()
