#!/usr/bin/env python3
"""Capture OS effect-task callback dispatches without repeating control sweeps.

Private ROMs, OS images, machine logs, and raw emulator records must stay in a
private output directory outside this repository. The published catalog keeps
only addresses, counts, timing, and hashes.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import subprocess
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DISPATCH = re.compile(r"ARCB_DISPATCH (.*?) display=(.*)$")
ENTRY = re.compile(r"ARCB_ENTRY id=(\d+) entry=([0-9a-f]+) ret=([0-9a-f]+).*? display=(.*?) cycles=(\d+) frame=(\d+)")
RETURN = re.compile(r"ARCB_RETURN entry=([0-9a-f]+) ret_pc=([0-9a-f]+) duration=(\d+) writes=(\d+) write_addrs=(.*?) regs=(.*?) cycles=(\d+) frame=(\d+)")
HOST = re.compile(r"ESPHOST event=\d+ cycles=(\d+) frame=(\d+) pc=([0-9a-fA-F]+) (gpr|instr|both|ram) ([0-9a-fA-F]+)")
VAR = re.compile(r"VAR\s*=\s*(\d+)")
EMPTY = re.compile(r"ARCB_EMPTY pc=([0-9a-f]+) cycles=(\d+) frame=(\d+) display=(.*)$")
OLD_ROUTINES = {
    "ROM07 feedback slew": "02A700",
    "ROM08 feedback slew": "FFF9E100",
    "ROM09 rotor": "FFF9F408",
    "ROM11 threshold slew": "FFF9D5BE",
    "ROM12 mix recurrence": "FFF9FC8E",
    "ROM13 direct mix assignment": "FA036A",
}


def sha(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for b in iter(lambda: f.read(1024 * 1024), b""):
            h.update(b)
    return h.hexdigest()


def outside_repo(path: Path) -> Path:
    p = path.expanduser().resolve()
    if p == ROOT or ROOT in p.parents:
        raise ValueError("raw output must stay outside the Git repository")
    p.mkdir(parents=True, exist_ok=True)
    return p


def button(args: list[str], t: float, code: int, hold: float = 0.18) -> None:
    args.extend(["--button", f"{t:.3f}:{code}:1", "--button", f"{t + hold:.3f}:{code}:0"])


def fields(line: str) -> dict[str, str]:
    return dict(re.findall(r"([a-z_]+)=([0-9a-fA-F]+)", line))


def variation_labels(effect: dict) -> list[str]:
    labels = []
    for field in effect.get("os_observed_fields", []):
        if field.get("label") == "VAR":
            for obs in field.get("observations", []):
                label = obs.get("lcd", "").strip()
                if label and label not in labels:
                    labels.append(label)
    return labels


def callback_rows(log: str) -> tuple[list[dict], list[dict], int, int]:
    ds, es, rs, host, empty = [], [], [], [], []
    mismatches = 0
    for line in log.splitlines():
        em = EMPTY.search(line)
        if em:
            empty.append({"pc": em.group(1).upper(), "cycle": int(em.group(2)),
                          "frame": int(em.group(3)), "display": em.group(4).strip()})
            continue
        m = DISPATCH.search(line)
        if m:
            d = fields(m.group(1))
            d["display"] = m.group(2).strip()
            ds.append(d)
            continue
        m = ENTRY.search(line)
        if m:
            es.append({"id": int(m.group(1)), "entry": m.group(2).upper(), "return_address": m.group(3).upper(),
                       "display": m.group(4).strip(), "entry_cycle": int(m.group(5)), "entry_frame": int(m.group(6))})
            continue
        m = RETURN.search(line)
        if m:
            rs.append({"entry": m.group(1).upper(), "return_pc": m.group(2).upper(), "duration_cycles": int(m.group(3)),
                       "cpu_write_count": int(m.group(4)), "cpu_write_addresses": sorted(set(x for x in m.group(5).split(",") if x)),
                       "register_changes": [x for x in m.group(6).split(",") if x], "return_cycle": int(m.group(7)),
                       "return_frame": int(m.group(8))})
            continue
        if "ARCB_MISMATCH" in line:
            mismatches += 1
        hm = HOST.search(line)
        if hm:
            host.append({"cycle": int(hm.group(1)), "frame": int(hm.group(2)), "kind": hm.group(4), "destination": hm.group(5).upper()})
    rows = []
    for d, e, r in zip(ds, es, rs):
        h = [x for x in host if d.get("cycles") and int(d["cycles"]) <= x["cycle"] <= r["return_cycle"]]
        rows.append({"dispatch": d, **e, **r, "effective_address_confirmed": d.get("effective", "").upper() == e["entry"],
                     "return_confirmed": r["return_pc"] == e["return_address"],
                     "dsp_register_destinations": sorted({f"{x['kind']}:{x['destination']}" for x in h})})
    return rows, empty, mismatches, max(0, len(ds) - len(rows))


def summarize(slot: int, name: str, expected_variants: list[str], rows: list[dict], empty: list[dict], log: str) -> dict:
    groups: dict[tuple[str, int | None], list[dict]] = defaultdict(list)
    for row in rows:
        # Only include dispatches made while the effect's VAR page is visible.
        # Boot, ROM-selection and page-entry callbacks are not variation work.
        if not row["dispatch"].get("display", "").startswith("VAR="):
            continue
        # The effect descriptor's selector is the zero-based variation index;
        # use it as the stable identity when the LCD is in mid-refresh.
        selector = int(row["dispatch"].get("variation_selector", "0"), 16)
        variation = selector + 1
        groups[(row["entry"], variation)].append(row)
    output = []
    for (entry, variation), records in sorted(groups.items(), key=lambda kv: (kv[0][1] or 0, kv[0][0])):
        display = Counter(x["display"] for x in records).most_common(1)[0][0]
        cycles = [x["entry_cycle"] for x in records]
        frame_intervals = [b - a for a, b in zip([x["entry_frame"] for x in records], [x["entry_frame"] for x in records][1:])]
        counts = Counter(a for r in records for a in r["cpu_write_addresses"])
        output.append({"entry": entry, "return_address": records[0]["return_address"], "variation": variation,
                       "display": display, "classification": "continuous_processing" if len(records) >= 3 else
                       "single_or_temporary_callback" if records else "no_work",
                       "execution_count": len(records),
                       "median_interval_cycles": sorted(b-a for a,b in zip(cycles,cycles[1:]))[len(cycles[1:])//2] if len(cycles)>1 else None,
                       "median_interval_dsp_frames": sorted(frame_intervals)[len(frame_intervals)//2] if frame_intervals else None,
                       "median_duration_cycles": sorted(x["duration_cycles"] for x in records)[len(records)//2],
                       "a1": records[0]["dispatch"].get("a1", "").upper(),
                       "d0": records[0]["dispatch"].get("d0", "").upper(),
                       "d1": records[0]["dispatch"].get("d1", "").upper(),
                       "descriptor_offset": records[0]["dispatch"].get("table_offset", "").upper(),
                       "variation_selector": records[0]["dispatch"].get("variation_selector", "").upper(),
                       "variation_offset": records[0]["dispatch"].get("variation_offset", "").upper(),
                       "a4": records[0]["dispatch"].get("a4", "").upper(), "a5": records[0]["dispatch"].get("a5", "").upper(),
                       "cpu_memory_write_addresses": sorted(counts), "cpu_memory_write_events": sum(counts.values()),
                       "register_changes": sorted({x for r in records for x in r["register_changes"]}),
                       "dsp_register_destinations": sorted({x for r in records for x in r["dsp_register_destinations"]}),
                       "first_cycle": cycles[0], "last_cycle": cycles[-1],
                       "effective_address_confirmed_count": sum(x["effective_address_confirmed"] for x in records),
                       "return_confirmed_count": sum(x["return_confirmed"] for x in records)})
    empty_groups: dict[int, list[dict]] = defaultdict(list)
    for observation in empty:
        if observation["display"].startswith("VAR="):
            vm = VAR.search(observation["display"])
            if vm:
                empty_groups[int(vm.group(1))].append(observation)
    callback_variations = {variation for _, variation in groups}
    for variation, records in sorted(empty_groups.items()):
        if variation in callback_variations:
            continue
        output.append({"entry": None, "return_address": None, "variation": variation,
                       "display": Counter(x["display"] for x in records).most_common(1)[0][0],
                       "classification": "no_work", "execution_count": 0,
                       "empty_dispatch_observations": len(records),
                       "first_cycle": records[0]["cycle"], "last_cycle": records[-1]["cycle"],
                       "observed_pc": records[0]["pc"],
                       "median_interval_cycles": sorted(b["cycle"]-a["cycle"] for a,b in zip(records,records[1:]))[len(records[1:])//2] if len(records)>1 else None,
                       "median_interval_dsp_frames": sorted(b["frame"]-a["frame"] for a,b in zip(records,records[1:]))[len(records[1:])//2] if len(records)>1 else None})
    seen_variants = sorted({x["variation"] for x in output if x["variation"] is not None})
    expected_numbers = [int(m.group(1)) for s in expected_variants if (m := VAR.search(s))]
    if not expected_numbers and seen_variants:
        # ROM02 is absent from the field inventory. In that case the captured
        # live selectors define the observed set; do not silently invent labels.
        expected_numbers = seen_variants
    label_checks = []
    for n in expected_numbers:
        # Require both a stable dispatch selector and the corresponding VAR
        # number on the live panel. The 20-character callback display prefix
        # contains this identifier even when the remainder is still refreshing.
        label_checks.append(any(int(r["dispatch"].get("variation_selector", "0"), 16) + 1 == n
                               and VAR.search(r["dispatch"].get("display", ""))
                               and int(VAR.search(r["dispatch"].get("display", "")).group(1)) == n
                               for r in rows)
                             or any(VAR.search(x["display"]) and int(VAR.search(x["display"]).group(1)) == n for x in empty))
    selected_rom_seen = bool(re.search(rf"\|FX=ROM-{slot:02d}\b", log))
    return {"slot": slot, "effect": name, "expected_variation_labels": expected_variants,
            "expected_variation_numbers": expected_numbers, "observed_variation_numbers": seen_variants,
            "rom_id_confirmed": selected_rom_seen,
            "variation_label_selector_checks": {str(n): label_checks[i] for i,n in enumerate(expected_numbers)},
            "callbacks": output,
            "unobserved_variations": sorted(set(expected_numbers) - set(seen_variants))}


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--cli", type=Path, required=True)
    p.add_argument("--rom-dir", type=Path, required=True)
    p.add_argument("--os-image", type=Path, required=True)
    p.add_argument("--selector-inventory", type=Path, required=True)
    p.add_argument("--editor-inventory", type=Path, default=ROOT/"tools/force_simulator/data/ASR10_FACTORY_EFFECT_EDITOR_INVENTORY_V04.json")
    p.add_argument("--output", type=Path, required=True, help="private directory outside Git")
    p.add_argument("--catalog", type=Path, required=True, help="sanitized JSON path inside Git")
    p.add_argument("--slots", default="all", help="all or comma-separated slot numbers, for resumable capture")
    p.add_argument("--reuse-captures", action="store_true", help="aggregate private logs already present under --output")
    args = p.parse_args()
    cli, rom_dir, os_image = args.cli.resolve(), args.rom_dir.resolve(), args.os_image.resolve()
    raw_out = outside_repo(args.output)
    catalog_path = args.catalog.resolve()
    if ROOT not in catalog_path.parents:
        raise ValueError("catalog path must be inside the Git repository")
    if not cli.is_file() or not os.access(cli, os.X_OK):
        raise ValueError("CLI is missing or not executable")
    selector = json.loads(args.selector_inventory.read_text())
    editor = json.loads(args.editor_inventory.read_text())
    selector_by_slot = {int(x["id"]): x for x in selector["entries"]}
    editor_by_slot = {int(x["slot"]): x for x in editor["entries"]}
    slots = list(range(1, 51)) if args.slots == "all" else [int(x) for x in args.slots.split(",")]
    catalog = {"schema": "ar-os-effect-callback-catalog-v1", "status": "in_progress",
               "dispatch": {"task": "007818", "helper": "0071E6", "indirect_jump": "00721E",
                            "effective_address": "A1 + sign_extend_16(D0.w), masked to 24 bits; confirmed by next executed PC",
                            "return": "callback tail-jumps to caller return at 00781C"},
               "source_hashes": {"os_image_sha256": sha(os_image),
                                 "boot_rom_sha256": {x.name: sha(x) for x in sorted(rom_dir.glob("asr-*-1.5b.bin"))},
                                 "cli_sha256": sha(cli), "selector_inventory_sha256": sha(args.selector_inventory.resolve()),
                                 "editor_inventory_sha256": sha(args.editor_inventory.resolve())},
               "previously_recovered_routines": OLD_ROUTINES,
               "capture_method": "Fresh emulator process per ROM slot; existing selector inventory raw values swept ascending from 8 to the observed slot range; Edit/Effects page entered; existing VAR metadata stepped via Data Entry up; no parameter transaction survey rerun.",
               "limitations": ["ROM02 has no VAR field in the existing editor inventory; its four live selector positions were probed dynamically, but variation labels remain absent from that inventory.",
                              "Callback classification establishes repeat scheduling, not callback arithmetic or semantic purpose.",
                              "MIN/MAX control pages are not exercised by this variation pass; their shared callback mapping remains a follow-up."],
               "effects": []}
    for slot in slots:
        item = selector_by_slot[slot]
        ed = editor_by_slot[slot]
        labels = variation_labels(ed)
        # ROM02's editor-field inventory has no VAR observations, although its
        # live OS page exposes VAR=1. Probe the factory's four observed VAR
        # selector positions and report only positions confirmed in execution.
        variation_count = 4 if slot == 2 and not labels else (len(labels) if labels else 1)
        raw_target = int(item["select_raw"])
        command = [str(cli), "--roms", str(rom_dir), "--disk", str(os_image), "--panel-log"]
        button(command, 15.0, 7)
        t = 16.0
        for raw in range(8, raw_target+1):
            command.extend(["--analog-at", f"{t:.3f}:5:{raw}"])
            t += 0.15
        button(command, t+1.50, 5)
        button(command, t+2.20, 9)
        t += 2.90
        for _ in range(1, variation_count):
            button(command, t+0.10, 10)
            t += 0.70
        seconds = t + 1.50
        command[command.index("--panel-log"):command.index("--panel-log")] = ["--seconds", f"{seconds:.3f}"]
        env = os.environ.copy()
        env.update(ASR_CALLBACK_TRACE="1", ESP_HOSTLOG="1", ASR_ROUTE="-1,-1,1,-1,0", ASR_TEST_SINE="440:0.25")
        local_dir = raw_out/f"ROM-{slot:02d}"
        local_dir.mkdir(parents=True, exist_ok=True)
        log_path = local_dir/"callback.log"
        if not (args.reuse_captures and log_path.is_file()):
            with log_path.open("w", encoding="utf-8", errors="replace") as f:
                subprocess.run(command, stdout=f, stderr=subprocess.STDOUT, env=env, check=True)
        log = log_path.read_text(errors="replace")
        rows, empty, mismatches, unpaired = callback_rows(log)
        result = summarize(slot, item["name"], labels, rows, empty, log)
        result.update({"selection_raw": raw_target, "selected_display_matches": result["rom_id_confirmed"],
                       "address_mismatch_count": mismatches, "unpaired_dispatch_count": unpaired,
                       "private_log_sha256": sha(log_path), "status": "captured"})
        if not result["selected_display_matches"] or mismatches or unpaired or result["unobserved_variations"]:
            result["status"] = "needs_review"
        catalog["effects"] = [x for x in catalog["effects"] if x["slot"] != slot] + [result]
        catalog["effects"].sort(key=lambda x: x["slot"])
        catalog["status"] = "in_progress"
        catalog_path.parent.mkdir(parents=True, exist_ok=True)
        catalog_path.write_text(json.dumps(catalog, indent=2, sort_keys=True)+"\n")
        print(json.dumps({"slot": slot, "status": result["status"], "observed_variations": result["observed_variation_numbers"],
                          "callback_entries": sum(x["execution_count"] for x in result["callbacks"]),
                          "unique_callbacks": len({x["entry"] for x in result["callbacks"]}),
                          "log_sha256": result["private_log_sha256"]}), flush=True)
    catalog["status"] = "complete" if len(catalog["effects"]) == 50 and all(x["status"] == "captured" for x in catalog["effects"]) else "partial"
    catalog["callback_deduplication"] = sorted({cb["entry"] for e in catalog["effects"] for cb in e["callbacks"] if cb.get("entry")})
    catalog["shared_entries"] = {entry: [f"ROM-{e['slot']:02d}" for e in catalog["effects"] if any(cb["entry"] == entry for cb in e["callbacks"])]
                                 for entry in catalog["callback_deduplication"]
                                 if sum(any(cb["entry"] == entry for cb in e["callbacks"]) for e in catalog["effects"]) > 1}
    catalog_path.write_text(json.dumps(catalog, indent=2, sort_keys=True)+"\n")
    return 0 if catalog["status"] == "complete" else 1


if __name__ == "__main__":
    raise SystemExit(main())
