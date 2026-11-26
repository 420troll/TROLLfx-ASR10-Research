"""Apply readable text and static readout profiles to SDK-generated TUI JSON."""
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
    """Compact labels and make the route-gated EDIT SLOT 4 widget read-only.

    The SDK generator gives knob value labels 30 px text in a 156 px column.
    Long verified labels and the unmapped message are then clipped by the stock
    label bounds. The profile widens those values and replaces the fixed
    EDIT SLOT 4 knob artwork/actions with a touch-inert Name/Value readout.
    The existing top-level Parameter 49 binding and Q4 map are unchanged.
    """
    path = Path(path)
    document = json.loads(path.read_text(encoding="utf-8"))
    page_data = document["pageData"]
    local = page_data["componentDefinitions"]["localComponentDefinitions"]
    definitions_by_key = {entry["key"]: entry["value"] for entry in local}
    if "parameterReadoutWide" not in definitions_by_key and "knobUni" in definitions_by_key:
        readout = copy.deepcopy(definitions_by_key["knobUni"])
        readout["actions"] = []
        readout["ignoreMousePresses"] = True
        readout["disableCoarseDataWheel"] = True
        readout["componentsData"] = [
            child for child in readout.get("componentsData", [])
            if child.get("componentData", {}).get("type") == "Label"
            and child.get("componentData", {}).get("data", {}).get("type") in ("Name", "Value")
        ]
        for child in readout["componentsData"]:
            label_type = child.get("componentData", {}).get("data", {}).get("type")
            child["bounds"]["bounds"] = (
                "104 12 470 36" if label_type == "Name" else "104 52 470 42"
            )
        local.append({"key": "parameterReadoutWide", "value": readout})
    if "faderBankWide" not in definitions_by_key and "faderUni" in definitions_by_key:
        wide_fader = copy.deepcopy(definitions_by_key["faderUni"])
        for child in wide_fader.get("componentsData", []):
            component = child.get("componentData", {})
            if component.get("type") == "Label" and component.get("data", {}).get("type") == "Value":
                child["bounds"]["bounds"] = "150 8 430 34"
        local.append({"key": "faderBankWide", "value": wide_fader})
    for tab in page_data.get("tabs", []):
        for component in tab.get("componentDefinition", {}).get("componentsData", []):
            data = component.get("componentData", {})
            name = data.get("name")
            if name not in ("EDIT SLOT 4", "FX Slot"):
                continue
            data["type"] = "parameterReadoutWide" if name == "EDIT SLOT 4" else "faderBankWide"
            x, y, _, height = _bounds(component["bounds"]["bounds"])
            component["bounds"]["bounds"] = f"{x} {y} 598 {height}"
    if not any(
        component.get("componentData", {}).get("type") == "knobBankWide"
        for tab in page_data.get("tabs", [])
        for component in tab.get("componentDefinition", {}).get("componentsData", [])
    ):
        local[:] = [entry for entry in local if entry.get("key") != "knobBankWide"]
    definitions = list(page_data["componentDefinitions"]["localComponentDefinitions"])
    definitions.extend({"key": tab["tabName"], "value": tab["componentDefinition"]}
                      for tab in page_data.get("tabs", []) if tab.get("componentDefinition"))
    counts = {"headings": 0, "names": 0, "values": 0, "value_widths": 0,
              "bank_readouts": 0, "fx_widgets": 0}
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
                if key in ("parameterReadoutWide", "faderBankWide"):
                    counts["value_widths"] += 1
                elif key in ("knobUni", "knobBi"):
                    x, y, width, height = _bounds(entry["bounds"]["bounds"])
                    if width < 166:
                        entry["bounds"]["bounds"] = f"{x} {y} 166 {height}"
                        counts["value_widths"] += 1
    counts["bank_readouts"] = sum(
        1
        for tab in page_data.get("tabs", [])
        for component in tab.get("componentDefinition", {}).get("componentsData", [])
        if component.get("componentData", {}).get("name") == "EDIT SLOT 4"
        and component.get("componentData", {}).get("type") == "parameterReadoutWide"
    )
    counts["fx_widgets"] = sum(
        1
        for tab in page_data.get("tabs", [])
        for component in tab.get("componentDefinition", {}).get("componentsData", [])
        if component.get("componentData", {}).get("name") == "FX Slot"
        and component.get("componentData", {}).get("type") == "faderBankWide"
    )
    path.write_text(json.dumps(document, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    return counts


if __name__ == "__main__":
    import argparse

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tui_json", type=Path)
    args = parser.parse_args()
    print(json.dumps(compact_skin(args.tui_json), sort_keys=True))
