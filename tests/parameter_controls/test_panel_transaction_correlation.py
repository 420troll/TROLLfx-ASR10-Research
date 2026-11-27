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
        log = """PANEL_PROBE_UP_BEGIN id=decay iteration=1 button=10 cycles=100
ESP_PARAM_MEM group=0 dispatch=0 event=1 cycles=105 pc=007000 kind=write region=ram addr=001234 size=1 before=00000001 value=00000002
ESP_PARAM_DISPATCH_GROUP group=1 cycles=110 gap_seconds=0.2 boundary=dispatch_inactivity_heuristic
ESP_PARAM_DISPATCH group=1 dispatch=1 cycles=115 frame=4 pc=0071c2
ESP_PARAM_REGISTER_COMMIT group=1 dispatch=1 event=2 cycles=120 dsp_frame=4 pc=007200 reg=6e old=000000 new=3f0000 changed=1
ESP_PARAM_DSP_USE group=1 dispatch=1 commit_event=2 generation=1 cycles=121 frame=5 dsp_pc=12 reg=6e role=alu_left commit_value=3f0000 used_value=3f0000 value_match=1
PANEL_PROBE_UP_DISPLAY id=decay iteration=1 after=DECAY cycles=130
"""
        result = MODULE.correlate(log, tail_cycles=0)
        self.assertEqual(len(result["transactions"]), 1)
        events = result["transactions"][0]["events"]
        self.assertEqual([row["event"] for row in events], [
            "ESP_PARAM_MEM", "ESP_PARAM_DISPATCH_GROUP", "ESP_PARAM_DISPATCH",
            "ESP_PARAM_REGISTER_COMMIT", "ESP_PARAM_DSP_USE"])
        self.assertEqual(events[0]["group_id"], 0)
        self.assertEqual(events[-1]["group_id"], 1)

    def test_unmatched_markers_are_reported_not_promoted(self):
        result = MODULE.correlate("PANEL_PROBE_UP_BEGIN id=decay iteration=1 cycles=10\n")
        self.assertEqual(result["transactions"], [])
        self.assertEqual(len(result["unclosed_panel_actions"]), 1)


if __name__ == "__main__":
    unittest.main()
