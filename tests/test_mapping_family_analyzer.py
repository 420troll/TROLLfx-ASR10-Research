#!/usr/bin/env python3
"""Focused tests for exact, direction-preserving 24-bit transition grouping."""
import importlib.util
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MODULE_PATH = ROOT / "tools/force_simulator/analyze_mapping_families.py"
SPEC = importlib.util.spec_from_file_location("mapping_families", MODULE_PATH)
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


def main() -> int:
    assert MODULE.signed_delta24("0xFFFFFF", "0x000000") == 1
    assert MODULE.signed_delta24("0x000000", "0xFFFFFF") == -1
    doc = {"schema": "fixture", "controls": [
        {"slot": 1, "parameter_id": "rate_a", "display_name": "RATE",
         "verified_points": [
             {"value": 20, "text": "20", "ordered_writes": [{"gpr": "0x10", "value24": "0x0003D7"}]},
             {"value": 21, "text": "21", "ordered_writes": [{"gpr": "0x10", "value24": "0x00049C"}]}]},
        {"slot": 2, "parameter_id": "rate_b", "display_name": "RATE",
         "verified_points": [
             {"value": 20, "text": "20", "ordered_writes": [{"gpr": "0x14", "value24": "0x0003D7"}]},
             {"value": 21, "text": "21", "ordered_writes": [{"gpr": "0x14", "value24": "0x00049C"}]}]},
    ]}
    rows = MODULE.transition_rows(doc)
    assert len(rows) == 2 and rows[0]["signed_delta24"] == [197]
    assert not MODULE.groups(rows, "ordered_destination_and_delta")
    candidate = MODULE.groups(rows, "delta_vector")
    assert len(candidate) == 1
    assert candidate[0]["ordered_gprs"] == []
    assert candidate[0]["evidence_class"].startswith("one-step")
    v2 = {"schema": "trollfx-asr10-verified-parameter-mappings-v2", "effects": [
        {"slot": 42, "factory_name": "EQ+COMPRESSOR", "parameters": [
            {"id": "ratio", "ui_label": "COMP RATIO", "points": [
                {"value": 4, "text": "4:1", "writes": [[139, "0x1FFFFF"]]},
                {"value": 5, "text": "5:1", "writes": [[139, "0x199999"]]}]}]},
        {"slot": 46, "factory_name": "DE-ESSER", "parameters": [
            {"id": "ratio", "ui_label": "COMP RATIO", "points": [
                {"value": 4, "text": "4:1", "writes": [[139, "0x1FFFFF"]]},
                {"value": 5, "text": "5:1", "writes": [[139, "0x199999"]]}]}]},
        {"slot": 49, "factory_name": "PARAM EQ", "parameters": [
            {"id": "bass_fc", "ui_label": "BASS FC", "points": [
                {"value": 100, "text": "100", "writes": [[87, "0x7D5E06"], [88, "0x82A1FA"]]},
                {"value": 101, "text": "101", "writes": [[87, "0x7D574A"], [88, "0x82A8B6"]]}]}]},
    ]}
    v2_rows = MODULE.transition_rows(v2)
    assert len(v2_rows) == 3
    assert v2_rows[0]["ordered_gprs"] == ["0x8b"]
    assert v2_rows[0]["signed_delta24"] == [-419430]
    assert v2_rows[0]["mapping_status"] == "OS_REVERSIBLE_DISCRETE_POINT"
    assert len(MODULE.groups(v2_rows, "ordered_destination_and_delta")) == 1
    invariants = MODULE.pair_relations([(Path("fixture-v2.json"), v2)])
    assert len(invariants) == 1
    assert invariants[0]["ordered_gprs"] == ["0x57", "0x58"]
    assert invariants[0]["relation"] == "signed_24bit_negatives"
    assert invariants[0]["observed_point_count"] == 2
    ratio_capture = json.loads((ROOT / "docs/ASR10_ROM42_COMP_RATIO_OS_CAPTURE_V1.json").read_text())
    ratio_rows = MODULE.transition_rows(ratio_capture)
    assert len(ratio_capture["effects"][0]["parameters"][0]["points"]) == 35
    assert len(ratio_rows) == 34
    assert ratio_rows[0]["mapping_status"] == "OS_CAPTURED_POINT"
    assert ratio_rows[0]["ordered_gprs"] == ["0x8b"]
    assert ratio_rows[-1]["to_text"] == "INF/1"
    lfd_capture = json.loads((ROOT / "docs/ASR10_HALL_ROOM_LFD_INTERACTION_CAPTURE_V1.json").read_text())
    lfd_rows = MODULE.transition_rows(lfd_capture)
    assert len(lfd_rows) == 4
    assert lfd_rows[0]["ordered_gprs"] == ["0x6e", "0x5b", "0x03", "0x04", "0x05"]
    assert lfd_rows[0]["source_schema"] == "trollfx-asr10-parameter-register-capture-v1"
    assert any(x["parameter_id"] == "low_freq_decay" and
               x["display_name"] == "LOW FREQ DECAY"
               for x in MODULE.pair_relations([(Path("lfd.json"), lfd_capture)]))
    print("MAPPING_FAMILY_ANALYZER_TEST_PASS signed24=wrap-safe order=preserved hypotheses_only=true")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
