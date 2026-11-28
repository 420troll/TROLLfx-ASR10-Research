#!/usr/bin/env python3
"""Compare retained selector-0B OS transactions with the private ROM table.

Only direct A6 byte reads at the selector-0B handler are considered raw-state
snapshots. LCD labels are deliberately not converted into raw indices. The
default output includes per-transaction observations and should remain local;
``--compact`` writes only aggregate counts and hashes suitable for the shared
research handoff.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
from collections import defaultdict
from pathlib import Path

try:  # usable both as a script and as an imported test module
    from .hall_detune_rate_rom import load_rom_table
except ImportError:
    from hall_detune_rate_rom import load_rom_table

DEFAULT_CAPTURE_ROOT = Path("/home/gamer/research/private-results/asr10-resumable-discovery-20261127")
DEFAULT_ROM_DIR = Path("/home/gamer/OpenASR-run/roms/asr10booth")
SUMMARY_NAME = "factory-parameter-discovery-v1.json"
REPORT_SCHEMA = "asr10-selector0b-retained-capture-rom-audit-v1"
FIELD_RE = re.compile(r"(?:^| )([a-zA-Z0-9_]+)=([^ ]+)")
SLOT_RE = re.compile(r"slot-(\d+)")


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def fields(record: str) -> dict[str, str]:
    return dict(FIELD_RE.findall(record))


def collect(capture_root: Path = DEFAULT_CAPTURE_ROOT,
            rom_dir: Path = DEFAULT_ROM_DIR) -> dict:
    table = load_rom_table(rom_dir)
    summary_path = capture_root / SUMMARY_NAME
    summary_bytes = summary_path.read_bytes()
    summary = json.loads(summary_bytes)
    names = {int(row["slot"]): row["name"] for row in summary["factory_effect_catalog"]}

    paths = sorted(capture_root.rglob("*variation-1-transactions.json"))
    manifest = [{"path": path.relative_to(capture_root).as_posix(),
                 "sha256": sha256(path.read_bytes())} for path in paths]
    # Exact byte-identical files can be different retained copies of one capture.
    unique: dict[str, Path] = {}
    aliases: dict[str, list[str]] = defaultdict(list)
    parsed: dict[str, dict] = {}
    for path in paths:
        blob = path.read_bytes()
        digest = sha256(blob)
        if digest not in unique:
            unique[digest] = path
            parsed[digest] = json.loads(blob)
        else:
            aliases[digest].append(path.relative_to(capture_root).as_posix())

    rows = []
    dispatch_count = 0
    for digest, path in sorted(unique.items(), key=lambda item: item[1].as_posix()):
        match = SLOT_RE.search(path.as_posix())
        if not match:
            continue
        slot = int(match.group(1))
        effect = names.get(slot, f"UNKNOWN SLOT {slot}")
        doc = parsed[digest]
        for tx in doc.get("transactions", []):
            events = tx.get("events", [])
            for dispatch_event in events:
                record = dispatch_event.get("record", "")
                if dispatch_event.get("event") != "ESP_PARAM_DISPATCH":
                    continue
                disp = fields(record)
                if disp.get("selector", "").lower() != "0b":
                    continue
                dispatch_count += 1
                dispatch_id = disp.get("dispatch")
                group_id = dispatch_event.get("group_id")
                a6 = disp.get("a6")
                operation = disp.get("a3p8", "")
                target = operation[2:4].lower() if len(operation) == 8 else None
                raw_reads = []
                outputs = []
                target_outputs = []
                for event in events:
                    event_record = event.get("record", "")
                    event_fields = fields(event_record)
                    if event.get("group_id") != group_id or event_fields.get("dispatch") != dispatch_id:
                        continue
                    if (event.get("event") == "ESP_PARAM_MEM" and
                            event_fields.get("pc", "").lower() == "f97a50" and
                            event_fields.get("kind") == "read" and
                            event_fields.get("region") == "ram" and
                            event_fields.get("addr", "").lower() == (a6 or "").lower() and
                            event_fields.get("size") == "1" and
                            "value" in event_fields):
                        raw_reads.append(int(event_fields["value"], 16))
                    if event.get("event") == "ESP_PARAM_HOST_REQUEST" and event_fields.get("reg", "").lower() == "6a":
                        if "requested" in event_fields:
                            outputs.append(int(event_fields["requested"], 16))
                    if (event.get("event") == "ESP_PARAM_HOST_REQUEST" and target and
                            event_fields.get("reg", "").lower() == target and "requested" in event_fields):
                        target_outputs.append(int(event_fields["requested"], 16))

                raw = raw_reads[0] if len(set(raw_reads)) == 1 else None
                output = outputs[0] if len(set(outputs)) == 1 else None
                if raw is not None and output is not None:
                    expected = table[raw] if raw < len(table) else None
                    status = ("match" if output == expected else "mismatch") if expected is not None else "raw_outside_100_word_slice"
                elif raw is None and output is None:
                    expected, status = None, "missing_direct_raw_read_and_gpr6a_output"
                elif raw is None:
                    expected, status = None, "missing_or_ambiguous_direct_raw_read"
                else:
                    expected, status = None, "missing_or_ambiguous_gpr6a_output"

                # Other selector-0B destinations are kept visible but are outside
                # this GPR6A-specific audit and are never mistaken for DETUNE RATE.
                is_gpr6a_operation = target == "6a"
                rows.append({
                    "slot": slot,
                    "effect": effect,
                    "variation": 1,
                    "source_file": path.relative_to(capture_root).as_posix(),
                    "source_file_sha256": digest,
                    "identical_copy_paths": sorted(aliases.get(digest, [])),
                    "action_id": tx.get("action_id"),
                    "direction": tx.get("direction"),
                    "dispatch_id": dispatch_id,
                    "a3": disp.get("a3"),
                    "a6": a6,
                    "operation_stream": operation,
                    "target_gpr": target,
                    "selector0b_targets_gpr6a": is_gpr6a_operation,
                    "direct_raw_read_values": [f"0x{x:02X}" for x in raw_reads],
                    "gpr6a_output_values": [f"0x{x:06X}" for x in outputs],
                    "operation_target_output_values": [f"0x{x:06X}" for x in target_outputs],
                    "raw_index": raw,
                    "rom_expected_gpr6a": None if expected is None else f"0x{expected:04X}",
                    "classification": status if is_gpr6a_operation else "selector0b_other_destination_not_counted_as_gpr6a"
                })

    by_effect = defaultdict(list)
    for row in rows:
        if row["selector0b_targets_gpr6a"]:
            by_effect[(row["slot"], row["variation"], row["effect"])].append(row)
    effect_summaries = []
    for (slot, variation, effect), group in sorted(by_effect.items()):
        comparable = [r for r in group if r["raw_index"] is not None and r["gpr6a_output_values"]]
        raw_states = sorted({r["raw_index"] for r in comparable})
        effect_summaries.append({
            "slot": slot, "effect": effect, "variation": variation,
            "selector0b_gpr6a_transactions": len(group),
            "raw_and_output_comparable": len(comparable),
            "matches": sum(r["classification"] == "match" for r in comparable),
            "mismatches": sum(r["classification"] == "mismatch" for r in comparable),
            "missing_raw_or_output": sum(r["classification"].startswith("missing") for r in group),
            "observed_raw_indices": raw_states,
            "missing_indices_from_0_to_99": sorted(set(range(100)) - set(raw_states)),
            "non_6a_selector0b_transactions_for_same_effect": sum(
                r["slot"] == slot and not r["selector0b_targets_gpr6a"] for r in rows)
        })

    total_gpr6a = [r for r in rows if r["selector0b_targets_gpr6a"]]
    comparable = [r for r in total_gpr6a if r["raw_index"] is not None and r["gpr6a_output_values"]]
    non6a = [r for r in rows if not r["selector0b_targets_gpr6a"]]
    return {
        "schema": REPORT_SCHEMA,
        "status": "audited-retained-captures-no-new-sweeps",
        "scope": {
            "capture_root_relative": ".",
            "variation": 1,
            "selector": "0x0B",
            "primary_destination_gpr": "0x6A",
            "raw_snapshot_rule": "requires executed ESP_PARAM_MEM read at PC FFF97A50, address equal to dispatch A6, size 1",
            "display_labels_used_as_raw": False,
            "raw_alignment_claim": "No LCD/display string was used as a raw index; only handler memory reads were compared."
        },
        "source_manifest": {
            "summary_catalog_sha256": sha256(summary_bytes),
            "transaction_files_scanned": len(manifest),
            "unique_transaction_file_contents": len(unique),
            "identical_copy_file_count": len(manifest) - len(unique),
            "manifest_sha256": sha256(json.dumps(manifest, sort_keys=True, separators=(",", ":")).encode()),
            "files": manifest
        },
        "rom_table": {
            "cpu_address": "0xFFF856D6",
            "entry_count": 100,
            "slice_sha256": "d0e783c5da7e386371220942f237b36235825783fb10dae456bdb114554f5d90",
            "rom_tool": "tools/original_os_reference/hall_detune_rate_rom.py"
        },
        "totals": {
            "selector0b_dispatches": dispatch_count,
            "records_with_gpr6a_destination": len(total_gpr6a),
            "records_with_other_destination": len(non6a),
            "gpr6a_records_with_direct_raw_and_output": len(comparable),
            "gpr6a_exact_rom_matches": sum(r["classification"] == "match" for r in comparable),
            "gpr6a_rom_mismatches": sum(r["classification"] == "mismatch" for r in comparable),
            "gpr6a_missing_raw_or_output": sum(r["classification"].startswith("missing") for r in total_gpr6a),
            "gpr6a_raw_indices_outside_0_to_99": sum(r["classification"] == "raw_outside_100_word_slice" for r in comparable),
            "other_destination_records_with_direct_raw_and_output": sum(
                bool(r["direct_raw_read_values"]) and bool(r["operation_target_output_values"]) for r in non6a)
        },
        "effect_summaries": effect_summaries,
        "transactions": rows,
        "limitations": [
            "Captured file copies with byte-identical contents are reported as aliases and counted once in transaction results.",
            "Only selector-0B operations targeting GPR 0x6A count as DETUNE RATE candidates. Other selector-0B destination registers are listed separately and not assigned DETUNE RATE semantics.",
            "A match verifies the selector output against the local ROM table at the directly read raw byte. It does not prove display/raw identity, parameter name, DSP first-use, audio response, or Ensoniq fidelity.",
            "The table comparison domain is its verified 100-word slice. Raw values outside 0..99 are reported without extrapolating adjacent ROM words."
        ]
    }


def compact_report(report: dict) -> dict:
    """Drop transaction rows, local paths, and broad missing-index arrays."""
    summaries = []
    for item in report["effect_summaries"]:
        indices = item["observed_raw_indices"]
        summaries.append({
            "slot": item["slot"],
            "effect": item["effect"],
            "variation": item["variation"],
            "selector0b_gpr6a_transactions": item["selector0b_gpr6a_transactions"],
            "direct_raw_output_comparisons": item["raw_and_output_comparable"],
            "rom_matches": item["matches"],
            "rom_mismatches": item["mismatches"],
            "missing_raw_or_output": item["missing_raw_or_output"],
            "observed_raw_index_count": len(indices),
            "observed_raw_indices": indices,
            "non_6a_selector0b_transactions": item["non_6a_selector0b_transactions_for_same_effect"],
        })
    manifest = report["source_manifest"]
    return {
        "schema": "asr10.selector0b.retained_capture_rom_summary.v1",
        "status": report["status"],
        "scope": report["scope"],
        "source_manifest": {
            "summary_catalog_sha256": manifest["summary_catalog_sha256"],
            "transaction_files_scanned": manifest["transaction_files_scanned"],
            "unique_transaction_file_contents": manifest["unique_transaction_file_contents"],
            "identical_copy_file_count": manifest["identical_copy_file_count"],
            "manifest_sha256": manifest["manifest_sha256"],
        },
        "rom_table": report["rom_table"],
        "totals": report["totals"],
        "effect_summaries": summaries,
        "limitations": report["limitations"],
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--capture-root", type=Path, default=DEFAULT_CAPTURE_ROOT)
    parser.add_argument("--rom-dir", type=Path, default=DEFAULT_ROM_DIR)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--compact", action="store_true",
                        help="omit per-transaction rows and local capture file paths")
    args = parser.parse_args()
    report = collect(args.capture_root, args.rom_dir)
    if args.compact:
        report = compact_report(report)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report["totals"], sort_keys=True))
    print(f"wrote {args.output}")


if __name__ == "__main__":
    main()
