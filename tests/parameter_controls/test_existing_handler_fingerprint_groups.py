import json
from pathlib import Path
import unittest

from tools.original_os_reference.recovered_calculations import fff97998, fff97998_ordered_writes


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

    def test_fff97998_argument_paths_and_existing_output_values_match(self):
        group = next(g for g in self.data["cross_effect_handler_groups"]
                     if g["group_id"] == "shared_nonlinear_three_register_emitter")
        contract = group["routine_call_contract"]
        callers = {x.get("selector"): x for x in contract["caller_patterns"] if "selector" in x}
        self.assertEqual(callers["03"]["call_pc"], "fff9797c")
        self.assertEqual(callers["03"]["return_pc"], "fff97980")
        self.assertEqual(callers["06"]["first_call"]["return_pc"], "fff97988")
        self.assertEqual(callers["06"]["second_call"]["return_pc"], "fff97996")
        self.assertIn("does not explicitly clear D3 upper word", contract["outputs_24bit_when_observed_D3_upper_word_is_zero"]["condition"])

        checks = contract["capture_formula_checks"]
        outputs = lambda x: [f"{value:06x}" for value in fff97998(x)]
        self.assertEqual(outputs(0x4100) + outputs(0x33cc), checks[0]["observed_gprs"])
        self.assertEqual(outputs(0x4000) + outputs(0x3300), checks[1]["observed_gprs"])
        self.assertEqual(outputs(0x3500), checks[2]["observed_gprs"])
        self.assertEqual(outputs(0x4c00), checks[3]["observed_gprs"])
        self.assertEqual([{"register": 0x03, "value_24": int(checks[2]["observed_gprs"][0], 16)},
                          {"register": 0x04, "value_24": int(checks[2]["observed_gprs"][1], 16)},
                          {"register": 0x05, "value_24": int(checks[2]["observed_gprs"][2], 16)}],
                         fff97998_ordered_writes(0x3500, (0x03, 0x04, 0x05)))
        self.assertEqual(0x410000, fff97998(0x4100, d3_upper_word=0x1234)[0])
        self.assertEqual(fff97998(0x4100)[1], fff97998(0x4100, d3_upper_word=0x1234)[1])  # high word is shifted outside 24-bit payload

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
