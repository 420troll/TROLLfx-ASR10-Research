#!/usr/bin/env python3
"""Focused tests for exact, direction-preserving 24-bit transition grouping."""
import importlib.util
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
    print("MAPPING_FAMILY_ANALYZER_TEST_PASS signed24=wrap-safe order=preserved hypotheses_only=true")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
