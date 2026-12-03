#!/usr/bin/env python3
"""Add provenance and conservative address-identity annotations to a catalog."""
from __future__ import annotations

import argparse
import hashlib
import json
import subprocess
from collections import defaultdict
from pathlib import Path


def sha(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("catalog", type=Path)
    ap.add_argument("--emulator", type=Path, required=True, help="OpenASR checkout")
    ap.add_argument("--trace-patch", type=Path, required=True)
    args = ap.parse_args()
    path = args.catalog
    data = json.loads(path.read_text())
    emulator = args.emulator.resolve()
    source_paths = [emulator / "src/asr10.h", emulator / "src/asr10.cpp", emulator / "src/cli.cpp"]
    commit = subprocess.check_output(["git", "-C", str(emulator), "rev-parse", "HEAD"], text=True).strip()
    source_hashes = {p.name: sha(p) for p in source_paths}
    data["instrumentation_provenance"] = {
        "openasr_source_commit": commit,
        "openasr_worktree_source_sha256": source_hashes,
        "callback_trace_patch_sha256": sha(args.trace_patch.resolve()),
        "cli_binary_sha256": data.get("source_hashes", {}).get("cli_sha256"),
        "patch_scope": "Opt-in OS dispatcher/callback instrumentation and CPU write hook only; no firmware or DSP calculation changes.",
    }

    entry_slots: dict[str, set[int]] = defaultdict(set)
    entry_variants: dict[str, set[tuple[int, int]]] = defaultdict(set)
    associations = []
    for effect in data["effects"]:
        for cb in effect["callbacks"]:
            entry = cb.get("entry")
            if entry:
                entry_slots[entry].add(effect["slot"])
                entry_variants[entry].add((effect["slot"], cb["variation"]))
                associations.append((entry, effect["slot"], cb["variation"]))
                total = cb.get("execution_count", 0)
                confirmed = cb.get("effective_address_confirmed_count", 0) == total and cb.get("return_confirmed_count", 0) == total
                cb["classification_confidence"] = "high" if total and confirmed else "medium"
                cb["address_relationship"] = ("shared_absolute_entry" if len(entry_slots[entry]) > 1 else
                                               "same_entry_reused_across_variations" if len(entry_variants[entry]) > 1 else
                                               "effect_local_entry; relocation identity not established")
            else:
                cb["classification_confidence"] = "high" if cb.get("classification") == "no_work" and cb.get("observed_pc") == "007222" else "medium"
                cb["address_relationship"] = "no_callback_entry_observed"
    # Recompute relationships after the complete slot set is known.
    for effect in data["effects"]:
        for cb in effect["callbacks"]:
            entry = cb.get("entry")
            if entry:
                cb["address_relationship"] = ("shared_absolute_entry" if len(entry_slots[entry]) > 1 else
                                               "same_entry_reused_across_variations" if len(entry_variants[entry]) > 1 else
                                               "effect_local_entry; relocation identity not established")

    known = {"ROM07 feedback slew": 0x02A700, "ROM08 feedback slew": 0xF9E100,
             "ROM09 rotor": 0xF9F408, "ROM11 threshold slew": 0xF9D5BE,
             "ROM12 mix recurrence": 0xF9FC8E, "ROM13 direct mix assignment": 0xFA036A}
    candidates = []
    for name, address in known.items():
        slot = int(name[3:5])
        found = sorted({int(cb["entry"], 16) for e in data["effects"] if e["slot"] == slot
                        for cb in e["callbacks"] if cb.get("entry")})
        for observed in found:
            distance = min(abs(observed - address), abs(observed - (address & 0xFFFFFF)))
            if distance and distance <= 8:
                candidates.append({"slot": slot, "known_routine": name, "known_address": f"{address:06X}",
                                   "observed_callback_entry": f"{observed:06X}", "byte_distance": distance,
                                   "classification": "alternate_entry_point_candidate; verify instruction bodies"})
    data["entry_identity"] = {
        "unique_absolute_callback_entries": len(entry_slots),
        "shared_absolute_entries": {entry: sorted(slots) for entry, slots in sorted(entry_slots.items()) if len(slots) > 1},
        "same_address_across_variations": {entry: sorted([f"ROM-{slot:02d}/VAR-{var}" for slot, var in variants])
                                            for entry, variants in sorted(entry_variants.items()) if len(variants) > 1},
        "alternate_entry_point_candidates": candidates,
        "relocation_limit": "Distinct absolute entry addresses are retained as effect-local; relocated code identity is not claimed without instruction-body comparison. Shared absolute entries are confirmed directly by execution address.",
    }
    path.write_text(json.dumps(data, indent=2, sort_keys=True) + "\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
