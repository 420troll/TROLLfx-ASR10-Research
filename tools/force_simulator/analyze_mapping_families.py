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


def normalize_writes(raw: list) -> list[dict] | None:
    writes = []
    for item in raw:
        if isinstance(item, dict) and "gpr" in item and "value24" in item:
            writes.append({"gpr": str(item["gpr"]).lower(), "value24": item["value24"]})
        elif isinstance(item, (list, tuple)) and len(item) == 2:
            gpr, value = item
            try:
                gpr = f"0x{int(gpr):02x}"
            except (TypeError, ValueError):
                return None
            writes.append({"gpr": gpr, "value24": value})
        else:
            return None
    return writes


def transition_rows(document: dict) -> list[dict]:
    rows = []
    if document.get("schema") in (
        "trollfx-asr10-verified-parameter-mappings-v2",
        "trollfx-asr10-parameter-register-capture-v1"):
        controls = []
        for effect in document.get("effects", []):
            for parameter in effect.get("parameters", []):
                controls.append({**parameter, "slot": effect.get("slot"),
                    "factory_name": effect.get("factory_name", ""),
                    "verified_points": parameter.get("points", []),
                    "display_name": parameter.get("display_name",
                        parameter.get("ui_label", parameter.get("id", ""))),
                    "record_key": "writes"})
    else:
        controls = [{**control, "record_key": "ordered_writes"}
                    for control in document.get("controls", [])]
    for control in controls:
        points = control.get("verified_points", [])
        for from_point, to_point in zip(points, points[1:]):
            before = normalize_writes(from_point.get(control["record_key"], []))
            after = normalize_writes(to_point.get(control["record_key"], []))
            if before is None or after is None:
                continue
            if len(before) != len(after):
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
                "parameter_id": control.get("parameter_id", control.get("id", "")),
                "display_name": control.get("display_name", ""),
                "from_value": from_point.get("value"),
                "to_value": to_point.get("value"),
                "from_text": from_point.get("text"),
                "to_text": to_point.get("text"),
                "ordered_gprs": destinations,
                "signed_delta24": deltas,
                "mapping_status": control.get("mapping_status") or (
                    "OS_CAPTURED_POINT" if document.get("schema") ==
                    "trollfx-asr10-parameter-register-capture-v1" else
                    "OS_REVERSIBLE_DISCRETE_POINT" if document.get("schema") ==
                    "trollfx-asr10-verified-parameter-mappings-v2" else "unknown"),
                "probe_evidence_id": control.get("probe_evidence_id"),
                "source_schema": document.get("schema", "unknown"),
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


def pair_relations(documents: list[tuple[Path, dict]]) -> list[dict]:
    """Report exact multi-point register-pair invariants, never inferred curves."""
    results = []
    for source, document in documents:
        if document.get("schema") in (
            "trollfx-asr10-verified-parameter-mappings-v2",
            "trollfx-asr10-parameter-register-capture-v1"):
            controls = []
            for effect in document.get("effects", []):
                for parameter in effect.get("parameters", []):
                    controls.append((effect.get("slot"), effect.get("factory_name", ""),
                        parameter.get("id", ""), parameter.get("display_name",
                            parameter.get("ui_label", parameter.get("id", ""))),
                        parameter.get("points", []), "writes"))
        else:
            controls = [(c.get("slot"), c.get("factory_name", ""), c.get("parameter_id", ""),
                c.get("display_name", ""), c.get("verified_points", []), "ordered_writes")
                for c in document.get("controls", [])]
        for slot, factory, parameter_id, label, points, write_key in controls:
            candidates: dict[tuple[str, str, str], list[dict]] = {}
            for point in points:
                writes = normalize_writes(point.get(write_key, []))
                if writes is None or len(writes) < 2:
                    continue
                values = []
                try:
                    values = [(w["gpr"], int(str(w["value24"]), 16) & 0xFFFFFF) for w in writes]
                except (TypeError, ValueError):
                    continue
                for i, (gpr_a, value_a) in enumerate(values):
                    for gpr_b, value_b in values[i + 1:]:
                        total = (value_a + value_b) & 0xFFFFFF
                        relation = ("signed_24bit_negatives" if total == 0 else
                                    "q23_complement_sum_0x7fffff" if total == 0x7FFFFF else
                                    "equal" if value_a == value_b else None)
                        if relation:
                            key = (gpr_a, gpr_b, relation)
                            candidates.setdefault(key, []).append({
                                "value": point.get("value"), "text": point.get("text"),
                                "value24": [f"0x{value_a:06x}", f"0x{value_b:06x}"]})
            for (gpr_a, gpr_b, relation), observations in candidates.items():
                if len(observations) >= 2:
                    results.append({"slot": slot, "factory_name": factory,
                        "parameter_id": parameter_id, "display_name": label,
                        "ordered_gprs": [gpr_a, gpr_b], "relation": relation,
                        "observed_point_count": len(observations), "points": observations,
                        "source_schema": document.get("schema"),
                        "source_path": source.as_posix(),
                        "evidence_class": "observed invariant at listed points only"})
    return results


def analyze(sources: list[Path]) -> dict:
    documents = [(source, json.loads(source.read_text(encoding="utf-8"))) for source in sources]
    rows = [row for _, document in documents for row in transition_rows(document)]
    return {
        "schema": "trollfx-mapping-family-scan-v2",
        "sources": [{"path": source.as_posix(), "schema": document.get("schema"),
                     "sha256": hashlib.sha256(source.read_bytes()).hexdigest()}
                    for source, document in documents],
        "transition_count": len(rows),
        "cross_control_same_ordered_destination_and_delta": groups(rows, "ordered_destination_and_delta"),
        "same_delta_vector_across_destinations": groups(rows, "delta_vector"),
        "register_pair_invariants": pair_relations(documents),
        "limitations": [
            "Identical adjacent deltas do not prove a shared handler or full-domain formula.",
            "Does not infer DSP use, direction symmetry, parameter dependencies or interpolation.",
            "Capture provenance and raw-state semantics remain attached to each observation.",
        ],
    }


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--input", type=Path, action="append", required=True,
                    help="Mapping evidence file (repeat to combine compatible point catalogs)")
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
