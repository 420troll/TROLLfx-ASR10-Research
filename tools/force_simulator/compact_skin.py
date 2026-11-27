"""Apply the readable two-page layout to SDK-generated TUI JSON."""
from __future__ import annotations

import json
import copy
from pathlib import Path


def _bounds(raw: str) -> tuple[int, int, int, int]:
    values = tuple(int(float(value)) for value in str(raw).split())
    if len(values) != 4:
        raise ValueError(f"invalid SDK bounds {raw!r}")
    return values


def compact_skin(path: Path) -> dict[str, int]:
    """Resize generated component definitions and arrange controls on two rows.

    The custom definitions are copies of SDK knob, fader, and toggle widgets,
    preserving their actions and parameter handles. The touchscreen layout
    binds stable host parameters directly, including the existing dynamic
    edit-bank selector and its eight touch controls.
    """
    path = Path(path)
    document = json.loads(path.read_text(encoding="utf-8"))
    page_data = document["pageData"]
    local = page_data["componentDefinitions"]["localComponentDefinitions"]
    definitions_by_key = {entry["key"]: entry["value"] for entry in local}
    if "faderPanelWide" not in definitions_by_key and "faderUni" in definitions_by_key:
        wide_fader = copy.deepcopy(definitions_by_key["faderUni"])
        for child in wide_fader.get("componentsData", []):
            component = child.get("componentData", {})
            kind = component.get("data", {}).get("type")
            if component.get("type") == "Focus":
                child["bounds"]["bounds"] = "0 0 598 160"
            elif component.get("type") == "Label" and kind == "Name":
                child["bounds"]["bounds"] = "18 8 260 38"
            elif component.get("type") == "Label" and kind == "Value":
                child["bounds"]["bounds"] = "300 8 280 38"
            elif component.get("type") == "Knob":
                child["bounds"]["bounds"] = "18 58 562 84"
        local.append({"key": "faderPanelWide", "value": wide_fader})
    if "sliderPanelWide" not in definitions_by_key and "sliderWithFocusMenu" in definitions_by_key:
        # Keep the SDK's generic choice-menu actions intact. In particular,
        # do not substitute a fader/knob definition here: its overlay action
        # opens a continuous knob editor rather than the FX Slot choice menu.
        wide_slider = copy.deepcopy(definitions_by_key["sliderWithFocusMenu"])
        for child in wide_slider.get("componentsData", []):
            component = child.get("componentData", {})
            if component.get("type") == "Focus":
                child["bounds"]["bounds"] = "0 0 598 160"
            elif component.get("type") == "Slider":
                child["bounds"]["bounds"] = "15 15 568 130"
        local.append({"key": "sliderPanelWide", "value": wide_slider})
    if "knobParameterWide" not in definitions_by_key and "knobUni" in definitions_by_key:
        wide_knob = copy.deepcopy(definitions_by_key["knobUni"])
        for child in wide_knob.get("componentsData", []):
            component = child.get("componentData", {})
            kind = component.get("data", {}).get("type")
            if component.get("type") == "Focus":
                child["bounds"]["bounds"] = "0 0 598 160"
            elif component.get("type") == "Knob":
                child["bounds"]["bounds"] = "12 12 136 136"
            elif component.get("type") == "Label" and kind == "Name":
                child["bounds"]["bounds"] = "168 24 410 38"
            elif component.get("type") == "Label" and kind == "Value":
                child["bounds"]["bounds"] = "168 72 410 48"
        local.append({"key": "knobParameterWide", "value": wide_knob})
    if "knobControlLarge" not in definitions_by_key and "knobUni" in definitions_by_key:
        large_knob = copy.deepcopy(definitions_by_key["knobUni"])
        for child in large_knob.get("componentsData", []):
            component = child.get("componentData", {})
            kind = component.get("data", {}).get("type")
            if component.get("type") == "Focus":
                child["bounds"]["bounds"] = "0 0 278 220"
            elif component.get("type") == "Knob":
                child["bounds"]["bounds"] = "54 4 170 170"
            elif component.get("type") == "Label" and kind == "Name":
                child["bounds"]["bounds"] = "12 174 254 24"
            elif component.get("type") == "Label" and kind == "Value":
                child["bounds"]["bounds"] = "12 202 254 18"
                component["data"]["textStyle"]["font"]["height"] = 17.0
        local.append({"key": "knobControlLarge", "value": large_knob})
    if "knobControlCompact" not in definitions_by_key and "knobUni" in definitions_by_key:
        compact_knob = copy.deepcopy(definitions_by_key["knobUni"])
        for child in compact_knob.get("componentsData", []):
            component = child.get("componentData", {})
            kind = component.get("data", {}).get("type")
            if component.get("type") == "Focus":
                child["bounds"]["bounds"] = "0 0 278 154"
            elif component.get("type") == "Knob":
                child["bounds"]["bounds"] = "87 2 104 104"
            elif component.get("type") == "Label" and kind == "Name":
                child["bounds"]["bounds"] = "8 108 262 23"
                component["data"]["textStyle"]["font"]["height"] = 16.0
            elif component.get("type") == "Label" and kind == "Value":
                child["bounds"]["bounds"] = "8 132 262 19"
                component["data"]["textStyle"]["font"]["height"] = 14.0
        local.append({"key": "knobControlCompact", "value": compact_knob})
    if "toggleControlLarge" not in definitions_by_key and "toggle" in definitions_by_key:
        large_toggle = copy.deepcopy(definitions_by_key["toggle"])
        for child in large_toggle.get("componentsData", []):
            component = child.get("componentData", {})
            kind = component.get("data", {}).get("type")
            if component.get("type") == "Focus":
                child["bounds"]["bounds"] = "0 0 278 220"
            elif component.get("type") == "Label" and kind == "Name":
                child["bounds"]["bounds"] = "15 18 248 34"
            elif component.get("type") == "Label" and kind == "Value":
                child["bounds"]["bounds"] = "15 58 248 38"
            elif component.get("type") == "Button":
                child["bounds"]["bounds"] = "95 112 88 72"
        local.append({"key": "toggleControlLarge", "value": large_toggle})
    for tab in page_data.get("tabs", []):
        for component in tab.get("componentDefinition", {}).get("componentsData", []):
            data = component.get("componentData", {})
            name = data.get("name")
            if name == "FX Slot":
                data["type"] = "sliderPanelWide"
                component["bounds"]["bounds"] = "23 92 598 160"
            elif name == "Wet / Dry":
                data["type"] = "faderPanelWide"
                component["bounds"]["bounds"] = "663 92 598 160"
            elif name in ("Input Gain", "Output Gain"):
                data["type"] = "knobControlLarge"
                x = 23 if name == "Input Gain" else 983
                component["bounds"]["bounds"] = f"{x} 310 278 220"
            elif name == "Host Bypass":
                data["type"] = "toggleControlLarge"
                component["bounds"]["bounds"] = "503 310 278 220"
            elif name == "DECAY TIME @ 01":
                data["type"] = "knobParameterWide"
                component["bounds"]["bounds"] = "23 88 598 160"
            elif name == "text 2":
                component["bounds"]["bounds"] = "663 128 278 64"
                data["data"]["textStyle"]["font"]["height"] = 22.0
            elif name == "EDIT BANK" or (name and name.startswith("EDIT SLOT ")):
                data["type"] = "knobControlCompact"
                if name == "EDIT BANK":
                    component["bounds"]["bounds"] = "983 88 278 154"
                else:
                    slot = int(name.rsplit(" ", 1)[1])
                    column = (slot - 1) % 4
                    row = (slot - 1) // 4
                    component["bounds"]["bounds"] = f"{23 + column * 320} {272 + row * 174} 278 154"
            elif name == "text 0":
                component["bounds"]["bounds"] = "23 24 598 48"
    definitions = list(page_data["componentDefinitions"]["localComponentDefinitions"])
    definitions.extend({"key": tab["tabName"], "value": tab["componentDefinition"]}
                      for tab in page_data.get("tabs", []) if tab.get("componentDefinition"))
    counts = {"headings": 0, "names": 0, "values": 0, "value_widths": 0,
              "fx_menu_widgets": 0}
    for definition in definitions:
        key = definition.get("key", "")
        for entry in definition.get("value", {}).get("componentsData", []):
            component = entry.get("componentData", {})
            if component.get("type") != "Label":
                continue
            data = component.get("data", {})
            style = data.get("textStyle", {})
            font = style.get("font", {})
            label_type = data.get("type")
            if label_type == "Text":
                font["height"] = 20.0
                if data.get("text") == "TROLLfx / ASR-10 FACTORY FX":
                    data["text"] = "ASR-10 FACTORY FX"
                elif data.get("text") == "ACTIVE FACTORY PARAMETERS":
                    data["text"] = "FACTORY EDIT"
                counts["headings"] += 1
            elif label_type == "Name":
                font["height"] = 18.0
                counts["names"] += 1
            elif label_type == "Value":
                font["height"] = 15.0
                counts["values"] += 1
                if key in ("faderPanelWide", "knobParameterWide"):
                    counts["value_widths"] += 1
                elif key in ("knobUni", "knobBi"):
                    x, y, width, height = _bounds(entry["bounds"]["bounds"])
                    if width < 166:
                        entry["bounds"]["bounds"] = f"{x} {y} 166 {height}"
                        counts["value_widths"] += 1
    counts["fx_menu_widgets"] = sum(
        1
        for tab in page_data.get("tabs", [])
        for component in tab.get("componentDefinition", {}).get("componentsData", [])
        if component.get("componentData", {}).get("name") == "FX Slot"
        and component.get("componentData", {}).get("type") == "sliderPanelWide"
    )
    path.write_text(json.dumps(document, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    return counts


if __name__ == "__main__":
    import argparse

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tui_json", type=Path)
    args = parser.parse_args()
    print(json.dumps(compact_skin(args.tui_json), sort_keys=True))
