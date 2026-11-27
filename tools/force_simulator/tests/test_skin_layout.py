"""Pure-Python checks for the generated SDK skin readability profile."""
from __future__ import annotations

import json
import os
import shutil
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parents[1]
ROOT = HERE.parents[1]
import sys
sys.path.insert(0, str(HERE))
from compact_skin import compact_skin
from render import layout_report
from skin_model import load_skin

SKIN = ROOT / "force_plugin/dist/TROLLfx - VST - ASR10 FX Collection/Plugin Skins"


class GeneratedSkinLayoutTests(unittest.TestCase):
    def test_profile_is_idempotent_and_preserves_page_and_qlink_maps(self):
        with tempfile.TemporaryDirectory() as temp:
            target = Path(temp) / "skin"
            shutil.copytree(SKIN, target)
            tui = target / "TUI.json"
            qlinks_before = (target / "Q-Links.json").read_bytes()
            compact_skin(tui)
            first = tui.read_bytes()
            compact_skin(tui)
            self.assertEqual(tui.read_bytes(), first)
            self.assertEqual((target / "Q-Links.json").read_bytes(), qlinks_before)

            document = json.loads(first)
            tabs = document["pageData"]["tabs"]
            self.assertEqual([tab["tabName"] for tab in tabs], ["BROWSE", "EDIT", "MIX"])
            model = load_skin(target)
            self.assertEqual(model["pages"][1]["qlinks"]["1"], 46)
            self.assertEqual(model["pages"][1]["qlinks"]["8"], 53)

    def test_long_hall_room_and_unmapped_strings_fit_without_widget_overlap(self):
        model = load_skin(SKIN)
        names = {i: f"EDIT SLOT {i - 45}" for i in range(46, 54)}
        display = {
            46: "REVERB MIX BUS1: 28", 47: "REVERB MIX BUS2: 28",
            48: "DECAY TIME: 41", 49: "HI FREQ DAMPING: 31",
            50: "NO VERIFIED CONTROL", 51: "NO VERIFIED CONTROL",
            52: "NO VERIFIED CONTROL", 53: "NO VERIFIED CONTROL",
        }
        report = layout_report(model, {}, lambda i: display.get(i, ""), lambda i: names.get(i, ""))
        self.assertEqual(report["errors"], [])
        self.assertEqual(report["warnings"], [])

    @unittest.skipUnless(os.environ.get("TROLLFX_GENERATED_SKIN_DIR"),
                         "requires a generated MAIN/EFFECT SDK skin")
    def test_edit_slot4_generated_value_is_read_only_and_not_a_touch_hit_zone(self):
        generated=Path(os.environ["TROLLFX_GENERATED_SKIN_DIR"])
        with tempfile.TemporaryDirectory() as temp:
            target=Path(temp)/"skin"
            shutil.copytree(generated,target)
            compact_skin(target/"TUI.json")
            model=load_skin(target)

        self.assertEqual([page["name"] for page in model["pages"]],["MAIN","EFFECT"])
        effect=model["pages"][1]
        self.assertEqual(effect["qlinks"]["1"],29)
        self.assertEqual(effect["qlinks"]["4"],49)
        self.assertFalse(any(zone["param"]==49 for zone in effect["hitzones"]))
        readout=[item for item in effect["items"] if item.get("parent")=="EDIT SLOT 4"]
        self.assertEqual([item["type"] for item in readout],["label","label"])
        self.assertEqual([item["kind"] for item in readout],["name","value"])
        report=layout_report(model,{49:0.0},lambda index:"NO VERIFIED CONTROL" if index==49 else "",
                             lambda index:"EDIT SLOT 4" if index==49 else "")
        self.assertEqual(report["errors"],[])
        self.assertFalse(any(warning["page"]=="EFFECT"
                             and warning["issue"]=="text clipped by widget bounds"
                             for warning in report["warnings"]))

    @unittest.skipUnless(os.environ.get("TROLLFX_GENERATED_SKIN_DIR"),
                         "requires the pinned SDK generated MAIN/EFFECT skin")
    def test_wide_hall_and_two_row_controls_fit_without_label_collisions(self):
        generated=Path(os.environ["TROLLFX_GENERATED_SKIN_DIR"])
        model=load_skin(generated)
        display=lambda index: {29:"HALL DECAY 0-99",49:"NO VERIFIED CONTROL"}.get(index,"")
        name=lambda index: {29:"DECAY TIME @ 01",49:"EDIT SLOT 4"}.get(index,"")
        report=layout_report(model,{29:0.5,49:0.0},display,name)

        self.assertEqual([page["name"] for page in report["pages"]],["MAIN","EFFECT"])
        self.assertEqual(report["errors"],[])
        self.assertEqual(report["warnings"],[])
        self.assertEqual(report["pages"][0]["qlink_map"],
                         {str(i):([0,1,2,3]+[-1]*12)[i-1] for i in range(1,17)})
        self.assertEqual(report["pages"][1]["qlink_map"],
                         {str(i):([29,-1,-1,49]+[-1]*12)[i-1] for i in range(1,17)})
        hall_names=[item for item in model["pages"][1]["items"]
                    if item.get("parent")=="DECAY TIME @ 01" and item.get("kind")=="name"]
        self.assertEqual(len(hall_names),1)
        self.assertEqual(hall_names[0]["w"],410)


if __name__ == "__main__":
    unittest.main(verbosity=2)
