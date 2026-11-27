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
from render import layout_report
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

    def test_touch_widgets_include_hall_and_all_dynamic_bank_slots(self):
        model = load_skin(self.generated)
        main, effect = model["pages"]
        self.assertEqual({zone["param"] for zone in main["hitzones"]}, {0, 1, 2, 3, 4})
        self.assertEqual({zone["param"] for zone in effect["hitzones"]}, set(range(46, 55)) | {29})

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
        report = layout_report(model, {29: 1.0}, lambda i: display.get(i, ""),
                               lambda i: names.get(i, ""))
        self.assertEqual(report["errors"], [])
        self.assertEqual(report["warnings"], [])

    def test_hall_control_keeps_wide_label_geometry_on_two_pages(self):
        model = load_skin(self.generated)
        report = layout_report(model, {29: 0.5},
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
        slot_names = {item.get("parent") for item in model["pages"][1]["items"] if item.get("kind") == "name"}
        self.assertTrue({f"EDIT SLOT {i}" for i in range(1, 9)}.issubset(slot_names))


if __name__ == "__main__":
    unittest.main(verbosity=2)
