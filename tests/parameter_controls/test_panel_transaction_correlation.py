import importlib.util
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[2]
SPEC = importlib.util.spec_from_file_location(
    "panel_transaction_correlation", ROOT / "tools/parameter_controls/correlate_panel_transactions.py")
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class PanelTransactionCorrelationTests(unittest.TestCase):
    def test_correlates_pre_dispatch_raw_write_commit_and_first_dsp_use(self):
        log = """PANEL_PROBE_IDLE_BEGIN id=decay display=DECAY cycles=50 frame=10
ESPHOST event=1 cycles=70 frame=4 pc=fff900 caller=fff800 gpr 7c <- 000001 t=1.0
PANEL_PROBE_IDLE_END id=decay display=DECAY cycles=90 frame=11
PANEL_PROBE_UP_BEGIN id=decay iteration=1 button=10 cycles=100 frame=12
ESP_PARAM_MEM group=0 dispatch=0 event=1 cycles=105 pc=007000 kind=write region=ram addr=001234 size=1 before=00000001 value=00000002
ESP_PARAM_DISPATCH_GROUP group=1 cycles=110 gap_seconds=0.2 boundary=dispatch_inactivity_heuristic
ESP_PARAM_DISPATCH group=1 dispatch=1 cycles=115 frame=13 pc=0071c2
ESP_PARAM_REGISTER_COMMIT group=1 dispatch=1 event=2 cycles=120 dsp_frame=13 pc=007200 reg=6e old=000000 new=3f0000 changed=1
ESP_PARAM_DSP_USE group=1 dispatch=1 commit_event=2 generation=1 cycles=121 frame=14 dsp_pc=12 reg=6e role=alu_left commit_value=3f0000 used_value=3f0000 value_match=1
PANEL_PROBE_UP_DISPLAY id=decay iteration=1 after=DECAY cycles=130 frame=13
"""
        result = MODULE.correlate(log, tail_frames=0)
        self.assertEqual(len(result["transactions"]), 3)
        action = next(row for row in result["transactions"] if row["window_type"] == "action")
        baseline = next(row for row in result["transactions"] if row["window_type"] == "baseline_full")
        events = action["events"]
        self.assertEqual([row["event"] for row in events], [
            "ESP_PARAM_MEM", "ESP_PARAM_DISPATCH_GROUP", "ESP_PARAM_DISPATCH",
            "ESP_PARAM_REGISTER_COMMIT", "ESP_PARAM_DSP_USE"])
        self.assertEqual(events[0]["group_id"], 0)
        self.assertEqual(events[-1]["group_id"], 1)
        self.assertEqual(baseline["matched_duration_cycles"], 40)
        self.assertEqual(baseline["summary"]["register_write_activity"]["7c"]["count"], 1)
        self.assertEqual(action["baseline_comparison"]["register_activity_comparison"]["6e"]["matched_idle_count_delta"], 1)

    def test_unmatched_markers_are_reported_not_promoted(self):
        result = MODULE.correlate("PANEL_PROBE_UP_BEGIN id=decay iteration=1 cycles=10 frame=1\n")
        self.assertEqual(result["transactions"], [])
        self.assertEqual(len(result["unclosed_panel_actions"]), 1)

    def test_compact_projection_keeps_lcd_values_ordered_writes_and_limits(self):
        log = """PANEL_FIELD_SELECTED id=hall_pilot_1 target=DECAY TIME variation=1 display="DECAY TIME=40" cycles=10 frame=1
PANEL_PROBE_IDLE_BEGIN id=hall_pilot_1 target=DECAY TIME display="DECAY TIME=40" time=0.0 cycles=10 frame=1
PANEL_PROBE_IDLE_END id=hall_pilot_1 target=DECAY TIME display="DECAY TIME=40" time=0.5 cycles=50 frame=2
PANEL_PROBE_UP_BEGIN id=hall_pilot_1 target=DECAY TIME iteration=1 display="DECAY TIME=40" time=0.5 cycles=50 frame=2
ESP_PARAM_DISPATCH group=1 dispatch=1 cycles=55 frame=3 pc=0071c2 selector=03 table_target=fff9792c
ESP_PARAM_HANDLER group=1 dispatch=1 cycles=56 pc=fff9792c target=fff9792c
ESP_PARAM_HOST_REQUEST group=1 dispatch=1 event=9 cycles=57 frame=3 pc=fff900 caller=fff800 source=A0_GPR reg=6e before=340000 requested=350000
ESP_PARAM_REGISTER_COMMIT group=1 dispatch=1 event=9 cycles=58 dsp_frame=3 pc=fff900 reg=6e old=340000 new=350000 changed=1
ESP_PARAM_DSP_USE group=1 dispatch=1 commit_event=9 generation=1 cycles=59 frame=4 dsp_pc=1f reg=6e role=alu_left commit_value=350000 used_value=350000 value_match=1
PANEL_PROBE_UP_DISPLAY id=hall_pilot_1 target=DECAY TIME iteration=1 before="DECAY TIME=40" after="DECAY TIME=41" time=0.6 cycles=60 frame=4
PANEL_PROBE_DOWN_BEGIN id=hall_pilot_1 target=DECAY TIME iteration=1 display="DECAY TIME=41" time=0.8 cycles=70 frame=5
PANEL_PROBE_DOWN_DISPLAY id=hall_pilot_1 target=DECAY TIME iteration=1 before="DECAY TIME=41" after="DECAY TIME=40" time=0.9 cycles=80 frame=6
PANEL_PROBE_RESTORE id=hall_pilot_1 target=DECAY TIME iteration=1 display="DECAY TIME=40" baseline="DECAY TIME=40" exact=1 time=1.0 cycles=90 frame=7
"""
        correlated = MODULE.correlate(log, tail_frames=0)
        report = {"controls": [{"action_id": "hall_pilot_1", "parameter": "DECAY TIME",
                                "simulated_elapsed_seconds": 0.4}],
                  "factory_name": "ROM-01 HALL REVERB", "expected_slot": 1,
                  "variation": 1, "pilot_complete": True, "all_controls_restored": True}
        projected = MODULE.project_compact(log, correlated, report, Path("pilot.log"), "toolhash")
        self.assertEqual(len(projected["controls"]), 8)
        decay = projected["controls"][0]
        self.assertEqual(decay["manual_name"], "DECAY TIME")
        self.assertEqual(decay["values"], {"before": "40", "up": "41", "down": "40"})
        self.assertEqual(decay["restored_lcd"], "DECAY TIME=40")
        dispatch = decay["up_dispatch_handler_registers"][0]
        self.assertEqual(dispatch["selector"], "03")
        self.assertEqual(dispatch["ordered_gpr_requests"][0]["requested"], "350000")
        self.assertTrue(dispatch["first_dsp_use_value_match"])
        self.assertEqual(decay["matched_idle"]["dispatch_count_delta"], 1)
        self.assertIn("6e", decay["matched_idle"]["register_activity_deltas"])
        self.assertIn("audio", decay["limitations"]["audio_evidence"])


if __name__ == "__main__":
    unittest.main()
