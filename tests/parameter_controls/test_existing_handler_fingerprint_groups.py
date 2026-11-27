import json
from pathlib import Path
import unittest


ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/EXISTING_HANDLER_FINGERPRINT_GROUPS_V1.json"


class ExistingHandlerFingerprintGroupTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_shared_calculation_groups_are_evidence_bounded(self):
        groups = {g["group_id"]: g for g in self.data["cross_effect_handler_groups"]}
        triple = groups["shared_nonlinear_three_register_emitter"]
        self.assertEqual(triple["exact_shared_subroutine"], "fff97998")
        self.assertEqual({c["handler"] for c in triple["callers"]}, {"fff9792c", "fff97982"})
        selector0a = groups["selector_0a_shared_entry_operand_specific_groups"]
        self.assertEqual(selector0a["handler"], "fff97a2c")
        self.assertIn("not proof of a shared coefficient transform", selector0a["interpretation_limit"])

    def test_room_refresh_batch_retains_order_and_attribution_limits(self):
        room = self.data["room_decay_update_pass"]
        self.assertEqual(len(room["dispatches"]), 14)
        self.assertTrue(room["edit_transaction_dispatches_are_refresh_pass"].startswith("The selected decay edit"))
        by_addr = {d["a3"]: d for d in room["dispatches"]}
        self.assertEqual(by_addr["02a4be"]["handler_target"], "fff9792c")
        self.assertEqual(by_addr["02a4d2"]["selector"], "01")
        self.assertEqual(by_addr["02a4d2"]["ordered_gpr_commits"][0]["gpr"], "5b")
        self.assertIsNone(by_addr["02a520"]["lcd_parameter_association"])
        self.assertIn("no LCD label assigned", room["unlabelled_entries_note"])

    def test_hall_and_room_share_known_targets_but_room_lfd_differs(self):
        hall = self.data["hall_descriptor_target_index"]
        targets = {(x["parameter"], x["selector"], x["handler_target"]) for x in hall}
        self.assertIn(("DIFFUSION", "06", "fff97982"), targets)
        self.assertIn(("HI FREQ BANDWIDTH", "0a", "fff97a2c"), targets)
        room = self.data["room_decay_update_pass"]["dispatches"]
        room_lfd = next(x for x in room if x["a3"] == "02a4d2")
        self.assertEqual((room_lfd["selector"], room_lfd["handler_target"]), ("01", "fff9787c"))
        self.assertEqual(self.data["coverage_gap"]["factory_slots_with_parameter_dispatch_cpu_traces_in_index"], ["ROM-01 HALL", "ROM-03 ROOM"])


if __name__ == "__main__":
    unittest.main()
