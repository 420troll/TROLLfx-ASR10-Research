#!/usr/bin/env python3
"""Group exact observed adjacent register transitions as mapping-family leads.

Equal one-step signatures are evidence for follow-up, not proof of a reusable
formula or full-range mapping. Register order and 24-bit signed deltas are kept.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from collections import defaultdict
from pathlib import Path


def signed_delta24(old: str, new: str) -> int:
    delta = (int(new, 16) - int(old, 16)) & 0xFFFFFF
    return delta - 0x1000000 if delta & 0x800000 else delta


def transition_rows(document: dict) -> list[dict]:
    rows = []
    for control in document.get("controls", []):
        points = control.get("verified_points", [])
        for from_point, to_point in zip(points, points[1:]):
            before = from_point.get("ordered_writes", [])
            after = to_point.get("ordered_writes", [])
            if len(before) != len(after):
                continue
            if any(not isinstance(x, dict) or not isinstance(y, dict)
                   or "gpr" not in x or "gpr" not in y
                   or "value24" not in x or "value24" not in y
                   for x, y in zip(before, after)):
                continue
            destinations = [str(x["gpr"]).lower() for x in before]
            if destinations != [str(y["gpr"]).lower() for y in after]:
                continue
            try:
                deltas = [signed_delta24(x["value24"], y["value24"])
                          for x, y in zip(before, after)]
            except (TypeError, ValueError):
                continue
            rows.append({
                "slot": int(control["slot"]),
                "factory_name": control.get("factory_name", ""),
                "variation": int(control.get("variation", 1)),
                "parameter_id": control.get("parameter_id", ""),
                "display_name": control.get("display_name", ""),
                "from_value": from_point.get("value"),
                "to_value": to_point.get("value"),
                "from_text": from_point.get("text"),
                "to_text": to_point.get("text"),
                "ordered_gprs": destinations,
                "signed_delta24": deltas,
                "mapping_status": control.get("mapping_status", "unknown"),
                "probe_evidence_id": control.get("probe_evidence_id"),
            })
    return rows


def groups(rows: list[dict], key_name: str) -> list[dict]:
    grouped = defaultdict(list)
    for row in rows:
        key = (tuple(row["ordered_gprs"]), tuple(row["signed_delta24"])) if key_name == "ordered_destination_and_delta" else tuple(row["signed_delta24"])
        grouped[key].append(row)
    out = []
    for key, items in grouped.items():
        distinct = {(x["slot"], x["parameter_id"]) for x in items}
        if len(distinct) < 2:
            continue
        if key_name == "ordered_destination_and_delta":
            gprs, deltas = key
        else:
            gprs, deltas = [], key
        out.append({"ordered_gprs": list(gprs), "signed_delta24": list(deltas),
                    "observations": items,
                    "distinct_control_count": len(distinct),
                    "evidence_class": "one-step signature match; family hypothesis only"})
    return sorted(out, key=lambda item: (-item["distinct_control_count"],
                                          item["ordered_gprs"], item["signed_delta24"]))


def analyze(source: Path) -> dict:
    document = json.loads(source.read_text(encoding="utf-8"))
    rows = transition_rows(document)
    return {
        "schema": "trollfx-mapping-family-scan-v1",
        "source_schema": document.get("schema"),
        "source_sha256": hashlib.sha256(source.read_bytes()).hexdigest(),
        "transition_count": len(rows),
        "cross_control_same_ordered_destination_and_delta": groups(rows, "ordered_destination_and_delta"),
        "same_delta_vector_across_destinations": groups(rows, "delta_vector"),
        "limitations": [
            "Identical adjacent deltas do not prove a shared handler or full-domain formula.",
            "Does not infer DSP use, direction symmetry, parameter dependencies or interpolation.",
            "Capture provenance and raw-state semantics remain attached to each observation.",
        ],
    }


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--input", type=Path, required=True)
    ap.add_argument("--output", type=Path, required=True)
    args = ap.parse_args()
    report = analyze(args.input)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("MAPPING_FAMILY_SCAN_PASS "
          f"transitions={report['transition_count']} "
          f"ordered_families={len(report['cross_control_same_ordered_destination_and_delta'])} "
          f"delta_candidates={len(report['same_delta_vector_across_destinations'])}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
