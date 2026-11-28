#!/usr/bin/env python3
"""Rank observed FxParmType selectors by factory-effect reach.

This is an evidence triage tool, not a causal or formula inference engine. The
input index groups bounded transaction-window observations; its limits are
carried through to the report so broad reach is not mistaken for proven reuse.
"""
from __future__ import annotations

import argparse
import json
from collections import defaultdict
from pathlib import Path


def rank(index: dict) -> dict:
    by_selector: dict[str, list[dict]] = defaultdict(list)
    for fp in index["exact_invocation_fingerprints"]:
        by_selector[fp["selector_fxparmtype"]].append(fp)

    rows = []
    for selector, fps in by_selector.items():
        effects = sorted({effect for fp in fps for effect in fp.get("effects", [])})
        fields = sorted({name for fp in fps for name in fp.get("field_names", [])})
        targets = sorted({target for fp in fps for target in fp.get("ordered_gpr_targets", [])})
        handler_targets = sorted({fp["handler_target"] for fp in fps})
        caller_pcs = sorted({pc for fp in fps for pc in fp.get("dispatch_caller_return_pcs", [])})
        occurrences = sum(fp.get("occurrences", 0) for fp in fps)
        write_occurrences = sum(fp.get("transactions_with_writes", 0) for fp in fps)
        no_write_occurrences = sum(fp.get("transactions_without_writes", 0) for fp in fps)
        rows.append({
            "selector_fxparmtype": selector,
            "observed_factory_effect_count": len(effects),
            "observed_factory_effects": effects,
            "observed_field_count": len(fields),
            "observed_field_names": fields,
            "distinct_exact_fingerprints": len(fps),
            "dispatch_occurrences": occurrences,
            "transactions_with_host_write": write_occurrences,
            "transactions_without_host_write": no_write_occurrences,
            "ordered_gpr_targets": targets,
            "handler_targets": handler_targets,
            "dispatch_caller_return_pcs": caller_pcs,
            "triage_rank": None,
            "interpretation": "Observed reach only; not proof of shared calculation or per-field causality.",
        })

    # Prioritize possible reusable coverage, then evidence volume. A selector
    # with no confirmed write still appears in the report but ranks last.
    rows.sort(key=lambda row: (
        row["observed_factory_effect_count"],
        row["observed_field_count"],
        row["transactions_with_host_write"],
        row["dispatch_occurrences"],
    ), reverse=True)
    for rank_number, row in enumerate(rows, 1):
        row["triage_rank"] = rank_number
    return {
        "schema": "openasr.selector_coverage_triage.v1",
        "source_index_schema": index.get("schema"),
        "source_index_sha256": None,
        "ranking_method": [
            "descending count of distinct factory effect labels in observed fingerprints",
            "then descending distinct field names",
            "then descending transactions with host writes",
            "then descending observed dispatch occurrences",
        ],
        "limitations": [
            "The source contains bounded edit-transaction fingerprints, not complete selector applicability for all 50 effects.",
            "A selector observed for an effect is not proof its handler caused every write in the transaction window.",
            "Coverage ranking identifies investigation opportunities, not reusable formulas.",
            "Slot 1 HALL is represented by pre-collated parameter evidence and is absent from this invocation index.",
        ],
        "summary": {
            "selectors_ranked": len(rows),
            "effects_with_any_selector_observation": len({effect for row in rows for effect in row["observed_factory_effects"]}),
            "top_selector": rows[0]["selector_fxparmtype"] if rows else None,
        },
        "selectors": rows,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("index", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    index = json.loads(args.index.read_text())
    result = rank(index)
    result["source_index_sha256"] = __import__("hashlib").sha256(args.index.read_bytes()).hexdigest()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, indent=2, sort_keys=True) + "\n")
    print(f"selectors={result['summary']['selectors_ranked']} effects_observed={result['summary']['effects_with_any_selector_observation']} top={result['summary']['top_selector']}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
