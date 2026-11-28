#!/usr/bin/env python3
"""Extract and cross-check the loaded OS selector handler table.

Inputs are private OpenASR 16 MiB CPU RAM dumps. Output contains only the
derived selector-to-handler address map, hashes, and comparisons to the
redacted all-50 handler fingerprint index; it never copies RAM bytes.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import struct
from pathlib import Path

RAM_SIZE = 16 * 1024 * 1024
TABLE_ADDRESS = 0xFF8048  # 24-bit CPU address from the traced dispatcher
SELECTOR_COUNT = 0x1E     # dispatcher returns for selector >= 0x1e
ROOT = Path(__file__).resolve().parents[2]


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def read_table(path: Path) -> tuple[list[int], str]:
    if path.stat().st_size != RAM_SIZE:
        raise ValueError(f"{path}: expected {RAM_SIZE} byte CPU RAM image")
    with path.open("rb") as f:
        f.seek(TABLE_ADDRESS)
        raw = f.read(SELECTOR_COUNT * 4)
    if len(raw) != SELECTOR_COUNT * 4:
        raise ValueError(f"{path}: incomplete selector table")
    return [struct.unpack_from(">I", raw, i * 4)[0] for i in range(SELECTOR_COUNT)], sha256(path)


def build(ram_paths: list[Path], fingerprint_path: Path) -> dict:
    if not ram_paths:
        raise ValueError("at least one private RAM dump is required")
    fingerprints = json.loads(fingerprint_path.read_text())
    observed = {
        int(row["selector_fxparmtype"], 16): {
            target.lower().removeprefix("0x")
            for target in row.get("observed_targets", [])
        }
        for row in fingerprints["selector_groups"]
    }
    occurrences = {
        int(row["selector_fxparmtype"], 16): int(row.get("dispatch_occurrences", 0))
        for row in fingerprints["selector_groups"]
    }

    captures = []
    tables = []
    for path in ram_paths:
        values, digest = read_table(path)
        captures.append({"sha256": digest})
        tables.append(values)
    stable = all(row == tables[0] for row in tables[1:])
    if not stable:
        raise ValueError("loaded selector table differs between supplied RAM checkpoints")

    entries = []
    for selector, target in enumerate(tables[0]):
        target_text = f"{target:08x}"
        runtime = observed.get(selector)
        if runtime is None:
            status = "no_runtime_fingerprint"
        elif runtime == {target_text}:
            status = "matched_runtime_target"
        else:
            status = "runtime_target_mismatch"
        entries.append({
            "selector": f"{selector:02x}",
            "handler_address": target_text,
            "runtime_target_status": status,
            "runtime_targets": sorted(runtime) if runtime is not None else [],
            "dispatch_occurrences": occurrences.get(selector, 0),
        })
    counts = {
        "table_entries": len(entries),
        "checkpoint_count": len(captures),
        "stable_across_checkpoints": stable,
        "selectors_with_runtime_fingerprints": len(observed),
        "runtime_target_matches": sum(x["runtime_target_status"] == "matched_runtime_target" for x in entries),
        "runtime_target_mismatches": sum(x["runtime_target_status"] == "runtime_target_mismatch" for x in entries),
        "selectors_without_runtime_fingerprints": sum(x["runtime_target_status"] == "no_runtime_fingerprint" for x in entries),
    }
    return {
        "schema": "openasr.loaded_dispatch_table.v1",
        "firmware_context": "ASR-10 OS 3.53 runtime RAM; captured after OS effect editing",
        "provenance": {
            "private_cpu_ram_images": captures,
            "ram_image_bytes": RAM_SIZE,
            "ram_address_mapping": "OpenASR --dump-ram image; file offset equals 24-bit CPU address",
            "dispatcher_address": "000071c2",
            "handler_table_address": f"{TABLE_ADDRESS:08x}",
            "entry_stride_bytes": 4,
            "selector_limit_exclusive": f"0x{SELECTOR_COUNT:02x}",
            "runtime_fingerprint_artifact": "docs/firmware_parameter_engine/PASS_A_ALL50_HANDLER_FINGERPRINT_INDEX_V1.json",
        },
        "summary": counts,
        "entries": entries,
        "limitations": [
            "Table addresses are static destinations only; selector meaning and calculation semantics come from separate evidence.",
            "Runtime fingerprint matches validate target-address agreement for observed selectors, not causality of every nearby write.",
            "Four table selectors without a fingerprint remain unobserved by the current all-50 parameter transaction dataset.",
            "No firmware bytes, raw RAM ranges, trace lines, parameter payloads, or effect assets are emitted.",
        ],
    }


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--ram", action="append", type=Path, required=True,
                    help="private 16 MiB OpenASR --dump-ram snapshot; repeat to require cross-snapshot stability")
    ap.add_argument("--fingerprints", type=Path,
                    default=ROOT / "docs/firmware_parameter_engine/PASS_A_ALL50_HANDLER_FINGERPRINT_INDEX_V1.json")
    ap.add_argument("--output", type=Path, required=True,
                    help="redacted derived JSON; may be committed, raw RAM is never copied")
    args = ap.parse_args()
    result = build([p.resolve(strict=True) for p in args.ram], args.fingerprints.resolve(strict=True))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, indent=2) + "\n")
    print(json.dumps(result["summary"], sort_keys=True))
    return 0 if result["summary"]["runtime_target_mismatches"] == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
