#!/usr/bin/env python3
"""Build a sanitized, slot-by-slot readiness report for the ROM factory set.

The optional validated package manifest is read locally and reduced to slot
status only. No private asset paths, payload hashes, checkpoints, or captures
are copied to the generated report.
"""
from __future__ import annotations

import argparse
import json
from collections import Counter
from pathlib import Path


def read(path: Path):
    return json.loads(path.read_text(encoding="utf-8"))


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--catalog", type=Path, required=True)
    ap.add_argument("--editor-registry", type=Path, required=True)
    ap.add_argument("--definitions", type=Path, required=True)
    ap.add_argument("--package-manifest", type=Path)
    ap.add_argument("--output", type=Path, required=True)
    args = ap.parse_args()

    catalog = read(args.catalog)
    registry = read(args.editor_registry)
    definitions = [read(p) for p in sorted(args.definitions.glob("*.json"))
                   if p.name != "schema-v1.json"]
    definition_by_slot = {int(d["factory"]["slot"]): d for d in definitions}
    registry_by_slot = {int(e["slot"]): e for e in registry["effects"]}
    catalog_by_slot = {int(e["slot"]): e for e in catalog["effects"]}
    packages_by_slot = {}
    generic_controller_available = (
        Path(__file__).resolve().parents[2] / "include/trollfx/factory_program_controller.hpp"
    ).is_file()
    if args.package_manifest:
        manifest = read(args.package_manifest)
        packages_by_slot = {int(p["id"]): p for p in manifest.get("slots", [])}

    slots = sorted(catalog_by_slot)
    if slots != list(range(1, 51)):
        raise SystemExit(f"expected catalog slots 1..50, got {slots}")
    rows = []
    totals = Counter()
    for slot in slots:
        cat = catalog_by_slot[slot]
        reg = registry_by_slot.get(slot, {})
        definition = definition_by_slot.get(slot)
        package = packages_by_slot.get(slot)
        captured = reg.get("runtime_ready_parameters", [])
        control_count = len(cat.get("parameters", []))
        mapped_definition_count = sum(1 for c in (definition or {}).get("controls", [])
                                      if c.get("mapping"))
        if args.package_manifest and (not package or package.get("status") != "validated"):
            status = "missing"
        elif definition and mapped_definition_count:
            status = "partial"
        elif captured:
            status = "partial"
        else:
            status = "unverified"
        totals[status] += 1
        totals["documented_parameters"] += control_count
        totals["captured_point_mappings"] += len(captured)
        totals["definition_mapped_controls"] += mapped_definition_count
        rows.append({
            "slot": slot,
            "rom_id": cat["id"],
            "factory_name": cat["factory_name"],
            "documented_parameter_count": control_count,
            "captured_os_register_mapping_count": len(captured),
            "captured_mapping_ids": [p["id"] for p in captured],
            "portable_definition": definition is not None,
            "factory_program_only_fallback_available": generic_controller_available,
            "definition_mapped_control_count": mapped_definition_count,
            "factory_package_status": (package.get("status") if package else "not-checked"),
            "mapping_readiness": status,
            "limitation": (
                "definition supplies a portable controller mapping; not all mappings are original-OS full-domain verified"
                if definition and mapped_definition_count else
                "OS/register point mappings exist; production controller and full-range status require per-control review"
                if captured else
                "documented inventory exists; no runtime mapping is recorded in the current editor registry"
            ),
        })

    report = {
        "schema": "trollfx-factory-batch-readiness-v1",
        "scope": "50 original factory ROM effects; package payloads remain local",
        "source_catalog": args.catalog.as_posix(),
        "source_editor_registry": args.editor_registry.as_posix(),
        "validated_package_manifest_checked": bool(args.package_manifest),
        "summary": {
            "factory_slots": len(rows),
            "documented_parameter_entries": totals["documented_parameters"],
            "validated_factory_packages": sum(r["factory_package_status"] == "validated" for r in rows),
            "portable_effect_definitions": sum(r["portable_definition"] for r in rows),
            "generic_factory_program_controller_available": generic_controller_available,
            "definition_mapped_controls": totals["definition_mapped_controls"],
            "captured_os_register_point_mappings": totals["captured_point_mappings"],
            "mapping_readiness_counts": {k: totals[k] for k in ("complete", "partial", "missing", "unverified")},
        },
        "readiness_semantics": {
            "complete": "end-to-end full-domain production controller evidence; none is claimed by this report",
            "partial": "at least one portable definition mapping or captured OS/register mapping exists",
            "missing": "a requested validated package is absent or not validated",
            "unverified": "catalog entry exists, but no current production mapping or captured OS/register mapping is listed",
        },
        "effects": rows,
        "privacy": "No package payload, checkpoint, private path, firmware capture, or asset hash is emitted.",
    }
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("FACTORY_BATCH_READINESS_PASS " + " ".join(
        f"{k}={v}" for k, v in report["summary"].items()
        if not isinstance(v, dict)))
    print("mapping_readiness=" + json.dumps(report["summary"]["mapping_readiness_counts"], sort_keys=True))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
