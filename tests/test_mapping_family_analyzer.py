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
    rate = json.loads((ROOT / "docs/ASR10_ROM07_08_RATE_TABLE_V1.json").read_text())
    assert len(rate["entries"]) == 100
    words = [int(entry["table_word"], 16) for entry in rate["entries"]]
    assert words == sorted(set(words))
    for index, entry in enumerate(rate["entries"]):
        assert entry["raw_index"] == entry["display_value"] == index
        word = int(entry["table_word"], 16)
        assert int(entry["emitted_value24"], 16) == word
    assert all(rate["validation"]["full_domain_matches_normal_os_transactions"].values())
    ratio = json.loads((ROOT / "docs/ASR10_ROM42_COMP_RATIO_OS_CAPTURE_V1.json").read_text())
    ratio_points = ratio["effects"][0]["parameters"][0]["points"]
    assert len(ratio_points) == 35
    assert [x["raw_index"] for x in ratio_points] == list(range(35))
    assert len(ratio["cross_effect_runtime_evidence"]) == 2
    hall_lfd = json.loads((ROOT / "docs/ASR10_HALL_LFD_DIRECTION_MAP_V1.json").read_text())
    assert len(hall_lfd["points"]) == 199
    assert hall_lfd["summary"]["distinct_raw_register_bytes"] == 128
    assert len(hall_lfd["summary"]["direction_dependent_display_values"]) == 29
    handlers = json.loads((ROOT / "docs/ASR10_HANDLER_CALCULATION_EVIDENCE_V1.json").read_text())
    bass = next(x for x in handlers["shared_handler_families"]
                if x["family_id"] == "selector-09-eq-bass-frequency-pair")
    assert {x["slot"] for x in bass["observations"]} == {33, 34, 35, 36, 42, 49}
    assert all(x.get("register_commit_and_dsp_use_match") for x in bass["observations"] if x["slot"] in {33, 34, 35, 36})
    delay_use = handlers["dsp_first_use_followups"][0]
    assert [x["address_delta_words"] for x in delay_use["effects"]] == [30, 44]
    assert [x["pc_0b_operation"] for x in delay_use["effects"]] == ["READ,A_DELAY", "READ,A_DELAY"]
    delay_calcs = [x for x in handlers["calculations"]
                   if (x["slot"], x.get("control")) in {
                       (4, "BS1 TIME L"), (5, "BS1 TIME L"), (25, "DLY1 TIME"),
                       (33, "DLY TIME L")}]
    assert [(x["slot"], x["selector"], x["handler_pc"]) for x in delay_calcs] == [
        (4, "0x07", "0xfff979cc"), (5, "0x06", "0xfff979e0"),
        (25, "0x07", "0xfff979cc"), (33, "0x07", "0xfff979cc")]
    multitap_delay = next(x for x in delay_calcs if x["slot"] == 25)
    smooth_delay = next(x for x in delay_calcs if x["slot"] == 33)
    assert multitap_delay["operation_arguments"] == {"destination_gpr": "0x1f", "addend": 8}
    assert smooth_delay["operation_arguments"] == {"destination_gpr": "0x3f", "addend": 8}
    assert [x["value24"] for x in smooth_delay["samples"]] == ["0x2bfb00", "0x2c1900", "0x2bfb00"]
    feedback = next(x for x in handlers["calculations"]
                    if x["slot"] == 4 and x["control"] == "BUS1 FEEDBACK")
    assert feedback["selector"] == "0x19" and feedback["handler_pc"] == "0xfff9789c"
    assert feedback["full_domain_evidence"]["up_down_equal_values"] == "70/98; direction/history-dependent states exist"
    scalar = next(x for x in handlers["shared_handler_families"]
                  if x["family_id"] == "selector-10-scalar-gpr-write")
    assert scalar["handler_pc"] == "0xfff97a86"
    assert {x["slot"] for x in scalar["observations"]} == {11, 12, 27}
    assert all(x["commit_and_first_dsp_use"]["value_matches_commit"]
               for x in scalar["observations"])
    print("MAPPING_FAMILY_ANALYZER_TEST_PASS signed24=wrap-safe order=preserved lookup_entries=100+35 groups_hypotheses_only=true")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
