"""Focused checks for the generated touchscreen-first SDK skin."""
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
from render import layout_report, shown
from skin_model import load_skin


@unittest.skipUnless(os.environ.get("TROLLFX_GENERATED_SKIN_DIR"),
                     "requires a generated touchscreen-first SDK skin")
class GeneratedSkinLayoutTests(unittest.TestCase):
    def setUp(self):
        self.generated = Path(os.environ["TROLLFX_GENERATED_SKIN_DIR"])

    def test_profile_is_idempotent_and_preserves_touch_only_qlink_map(self):
        with tempfile.TemporaryDirectory() as temp:
            target = Path(temp) / "skin"
            shutil.copytree(self.generated, target)
            tui = target / "TUI.json"
            qlinks_before = (target / "Q-Links.json").read_bytes()
            compact_skin(tui)
            first = tui.read_bytes()
            compact_skin(tui)
            self.assertEqual(tui.read_bytes(), first)
            self.assertEqual((target / "Q-Links.json").read_bytes(), qlinks_before)

        model = load_skin(self.generated)
        self.assertEqual([page["name"] for page in model["pages"]], ["MAIN", "EFFECT"])
        self.assertTrue(all(value == -1 for page in model["pages"]
                            for value in page["qlinks"].values()))

    def test_fx_slot_keeps_the_sdk_long_choice_menu_overlay(self):
        tui = json.loads((self.generated / "TUI.json").read_text())
        components = tui["pageData"]["tabs"][0]["componentDefinition"]["componentsData"]
        fx = next(item for item in components if item["componentData"].get("name") == "FX Slot")
        self.assertEqual(fx["componentData"]["type"], "sliderPanelWide")
        self.assertEqual(fx["handle remapping"]["map"], [{"key": "Data", "value": "Parameter 0"}])
        definitions = {item["key"]: item["value"]
                       for item in tui["pageData"]["componentDefinitions"]["localComponentDefinitions"]}
        menu = definitions["sliderPanelWide"]
        self.assertEqual(menu["actions"], definitions["sliderWithFocusMenu"]["actions"])
        self.assertTrue(any(action.get("handler") == "Show Overlay" and
                            action.get("additionalData") == "menu overlay"
                            for action in menu["actions"]))
        self.assertEqual([item["componentData"]["type"] for item in menu["componentsData"]],
                         ["Focus", "Slider"])
        self.assertEqual(menu["componentsData"][1]["bounds"]["bounds"], "15 15 568 130")

    def test_touch_widgets_bind_stable_parameters_and_gate_dynamic_controls(self):
        model = load_skin(self.generated)
        main, effect = model["pages"]
        self.assertEqual({zone["param"] for zone in main["hitzones"]}, {0, 1, 2, 3, 4})
        self.assertEqual({zone["param"] for zone in effect["hitzones"]}, set(range(46, 55)) | {29})
        self.assertTrue(all(zone.get("conditions") for zone in effect["hitzones"]
                            if zone["param"] in range(46,55)))

        hall_values={0:0.0,55:1,56:1,57:0,58:1,59:0,60:0,61:0,62:0,63:0}
        visible_hall={item.get("parent") for item in effect["items"]
                      if item.get("parent","").startswith("EDIT") and shown(item,hall_values)}
        self.assertEqual(visible_hall,{"EDIT SLOT 1","EDIT SLOT 2","EDIT SLOT 4"})
        room_values={0:2/49,55:1,56:1,57:1,58:0,59:0,60:0,61:0,62:0,63:0}
        visible_room={item.get("parent") for item in effect["items"]
                      if item.get("parent","").startswith("EDIT") and shown(item,room_values)}
        self.assertEqual(visible_room,{"EDIT SLOT 1","EDIT SLOT 2","EDIT SLOT 3"})
        self.assertNotIn("EDIT BANK",visible_hall|visible_room)
        hall_text=next(item for item in effect["items"] if item.get("name")=="text 2")
        self.assertTrue(shown(hall_text,hall_values))
        self.assertFalse(shown(hall_text,room_values))

        qlinks = json.loads((self.generated / "Q-Links.json").read_text())
        maps = qlinks["Screen Mode Q-Links"]["map"]
        self.assertEqual(len(maps), 2)
        self.assertTrue(all(value == -1 for entry in maps
                            for value in entry["Q-Links"].values()))
        self.assertTrue(all(value == -1
                            for value in qlinks["Program Mode Q-Links"].values()))

    def test_long_displays_fit_with_dynamic_slots_and_without_collisions(self):
        model = load_skin(self.generated)
        names = {i: f"EDIT SLOT {i - 45}" for i in range(46, 54)}
        display = {
            29: "HALL DECAY 0-99: 99",
            46: "REVERB MIX BUS1 25/26:26", 47: "REVERB MIX BUS2 25/26:26",
            48: "DECAY TIME 0-99: 41", 49: "HI FREQ DAMPING 31/32:32",
            50: "NO VERIFIED CONTROL", 51: "NO VERIFIED CONTROL",
            52: "NO VERIFIED CONTROL", 53: "NO VERIFIED CONTROL",
        }
        values={29:1.0,0:0.0,55:1,56:1,57:0,58:1,59:0,60:0,61:0,62:0,63:0}
        report = layout_report(model, values, lambda i: display.get(i, ""),
                               lambda i: names.get(i, ""))
        self.assertEqual(report["errors"], [])
        self.assertEqual(report["warnings"], [])

    def test_hall_control_keeps_wide_label_geometry_on_two_pages(self):
        model = load_skin(self.generated)
        report = layout_report(model, {29: 0.5,0:0.0,55:1,56:1,57:0,58:1,59:0,60:0,61:0,62:0,63:0},
                               lambda i: {29: "HALL DECAY 0-99: 50"}.get(i, ""),
                               lambda i: {29: "DECAY TIME @ 01"}.get(i, ""))

        self.assertEqual([page["name"] for page in report["pages"]], ["MAIN", "EFFECT"])
        self.assertEqual(report["errors"], [])
        self.assertEqual(report["warnings"], [])
        self.assertTrue(all(value == -1 for page in report["pages"]
                            for value in page["qlink_map"].values()))
        hall_names = [item for item in model["pages"][1]["items"]
                      if item.get("parent") == "DECAY TIME @ 01" and item.get("kind") == "name"]
        self.assertEqual(len(hall_names), 1)
        self.assertEqual(hall_names[0]["w"], 410)
        slot_names = {item.get("parent") for item in model["pages"][1]["items"]
                      if item.get("kind") == "name" and shown(item,{29:0.5,0:0.0,55:1,56:1,57:0,58:1,59:0,60:0,61:0,62:0,63:0})}
        self.assertEqual(slot_names & {f"EDIT SLOT {i}" for i in range(1,9)},
                         {"EDIT SLOT 1","EDIT SLOT 2","EDIT SLOT 4"})


if __name__ == "__main__":
    unittest.main(verbosity=2)
