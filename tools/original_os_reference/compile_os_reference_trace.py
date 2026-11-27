#!/usr/bin/env python3
"""Compile display-driven OS probe reports into ordered transition evidence.

This is a lossless evidence compiler, not a coefficient mapper: it preserves
every captured host write and its order/timing/PC, groups reversible display
transitions, and labels repeated clean sequences. It never removes periodic,
initialization, or unexplained writes and never promotes a mapping to verified.
Keep outputs private when they contain raw 24-bit register values.
"""
import argparse
import hashlib
import json
from collections import defaultdict
from pathlib import Path


def sha256(path):
    digest = hashlib.sha256()
    with Path(path).open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def _normalize_writes(window):
    if not isinstance(window, dict):
        raise ValueError("transition write window must be an object")
    rows = window.get("writes")
    if not isinstance(rows, list):
        raise ValueError("transition write window is missing ordered writes")
    normalized = []
    previous_cycle = -1
    for index, row in enumerate(rows):
        required = ("cycles", "frame", "pc", "gpr", "value24")
        missing = [key for key in required if key not in row]
        if missing:
            raise ValueError(f"write {index} missing {', '.join(missing)}")
        cycles = int(row["cycles"])
        if cycles < previous_cycle:
            raise ValueError("write cycles are not monotonic; refusing to reorder evidence")
        previous_cycle = cycles
        register = int(row["gpr"], 16)
        value = int(row["value24"], 16)
        if not 0 <= register <= 0xFF or not 0 <= value <= 0xFFFFFF:
            raise ValueError(f"write {index} outside 8-bit register / 24-bit value domain")
        normalized.append({
            "sequence_index": index,
            "cycles": cycles,
            "frame": int(row["frame"]),
            "pc": f"0x{int(row['pc'], 16):08x}",
            "register": f"0x{register:02x}",
            "register_class": "GPR" if register < 0xC0 else "special_register",
            "value24": f"0x{value:06x}",
        })
    claimed = window.get("host_write_count")
    if claimed is not None and int(claimed) != len(normalized):
        raise ValueError(f"host_write_count={claimed} but writes contains {len(normalized)} rows")
    return normalized


def _signature(writes):
    """Compare exact instruction-originated ordered writes, excluding time."""
    return tuple((w["pc"], w["register"], w["value24"]) for w in writes)


def _final_state(writes):
    state = {}
    for write in writes:
        state[write["register"]] = write["value24"]
    return [{"register": register, "value24": state[register]} for register in sorted(state)]


def _common_subsequence(left, right, max_cells=250_000):
    """Return an exact ordered common subsequence candidate without mutating either trace."""
    if len(left) * len(right) > max_cells:
        return {"status": "skipped; pair exceeds bounded comparison budget", "matches": []}
    # The bounded dynamic program is deliberately used only to propose overlap;
    # source observations remain intact and the result is never promoted.
    table = [[0] * (len(right) + 1) for _ in range(len(left) + 1)]
    for i, lwrite in enumerate(left, 1):
        lkey = (lwrite["pc"], lwrite["register"], lwrite["value24"])
        for j, rwrite in enumerate(right, 1):
            rkey = (rwrite["pc"], rwrite["register"], rwrite["value24"])
            if lkey == rkey:
                table[i][j] = table[i - 1][j - 1] + 1
            else:
                table[i][j] = max(table[i - 1][j], table[i][j - 1])
    matches = []
    i, j = len(left), len(right)
    while i and j:
        lwrite, rwrite = left[i - 1], right[j - 1]
        if (lwrite["pc"], lwrite["register"], lwrite["value24"]) == (
                rwrite["pc"], rwrite["register"], rwrite["value24"]):
            matches.append({"left_index": i - 1, "right_index": j - 1, "write": lwrite})
            i -= 1
            j -= 1
        elif table[i - 1][j] >= table[i][j - 1]:
            i -= 1
        else:
            j -= 1
    matches.reverse()
    return {"status": "candidate only; inspect full traces and repeated controls",
            "length": len(matches), "matches": matches}


def compile_report(report, source_path, broad_write_threshold=64):
    if not report.get("selection_verified"):
        raise ValueError("source report does not verify the requested factory slot")
    if not isinstance(broad_write_threshold, int) or broad_write_threshold < 1:
        raise ValueError("broad write threshold must be a positive integer")

    groups = defaultdict(list)
    baselines = []
    for probe in report.get("probes", []):
        if probe.get("baseline_window"):
            baseline_writes = _normalize_writes(probe["baseline_window"])
            baselines.append({
                "probe_id": probe.get("id"),
                "candidate_display": probe.get("candidate_display_before"),
                "host_write_count": len(baseline_writes),
                "ordered_writes": baseline_writes,
                "classification": "idle_baseline; do not attribute to parameter",
            })
        for trial in probe.get("trials", []):
            iteration = trial.get("iteration")
            transition_specs = (
                ("up", trial.get("up_before"), trial.get("up_after"), "up_host_writes"),
                ("down", trial.get("up_after"), trial.get("down_after"), "down_host_writes"),
            )
            for direction, source_display, target_display, field in transition_specs:
                window = trial.get(field)
                sample = {
                    "probe_id": probe.get("id"),
                    "iteration": iteration,
                    "direction": direction,
                    "from_display": source_display,
                    "to_display": target_display,
                    "restored_exactly_after_cycle": trial.get("restored_exactly"),
                    "raw_state": None,
                    "ordered_writes": [],
                    "classification": "missing transition write window",
                }
                if source_display is not None and target_display is not None and window is not None:
                    writes = _normalize_writes(window)
                    sample["ordered_writes"] = writes
                    sample["host_write_count"] = len(writes)
                    sample["final_register_state"] = _final_state(writes)
                    sample["classification"] = (
                        "broad edit window; retained but not assigned"
                        if len(writes) > broad_write_threshold else
                        "clean-sized observation; parameter attribution still requires repeat/baseline analysis"
                    )
                    key = (direction, source_display, target_display)
                    groups[key].append(sample)
                else:
                    key = (direction, source_display, target_display)
                    groups[key].append(sample)

    transitions = []
    for (direction, source_display, target_display), samples in sorted(
            groups.items(), key=lambda row: (row[0][1] or "", row[0][0], row[0][2] or "")):
        clean = [s for s in samples if s["ordered_writes"] and
                 len(s["ordered_writes"]) <= broad_write_threshold]
        signatures = [_signature(s["ordered_writes"]) for s in clean]
        identical = bool(clean) and all(sig == signatures[0] for sig in signatures)
        overlap = []
        for left_index, left in enumerate(samples):
            for right in samples[left_index + 1:]:
                if not left["ordered_writes"] or not right["ordered_writes"]:
                    continue
                if _signature(left["ordered_writes"]) == _signature(right["ordered_writes"]):
                    continue
                candidate = _common_subsequence(left["ordered_writes"], right["ordered_writes"])
                overlap.append({"sample_iterations": [left.get("iteration"), right.get("iteration")],
                                "direction": direction, **candidate})
        if len(clean) >= 2 and identical:
            status = "repeatable exact ordered sequence candidate"
        elif len(clean) >= 2:
            status = "conflicting repeats; retain all sequences for instruction-level review"
        elif len(clean) == 1:
            status = "single clean-sized observation; unverified candidate"
        elif samples and all(not s["ordered_writes"] for s in samples):
            status = "no captured writes"
        else:
            status = "only broad or missing observations; unassigned"
        transitions.append({
            "direction": direction,
            "from_display": source_display,
            "to_display": target_display,
            "sample_count": len(samples),
            "clean_sample_count": len(clean),
            "clean_sequences_identical": identical if len(clean) >= 2 else None,
            "candidate_status": status,
            "candidate_ordered_writes": clean[0]["ordered_writes"] if len(clean) >= 2 and identical else None,
            "cross_sample_common_subsequences": overlap,
            "observations": samples,
        })

    return {
        "schema": "asr10-original-os-parameter-transition-evidence-v1",
        "evidence_only": True,
        "mapping_verified": False,
        "source_report": {
            "path": str(Path(source_path).resolve()),
            "sha256": sha256(source_path),
            "effect_slot": report.get("expected_slot"),
            "selection_verified": report.get("selection_verified"),
            "parameter_candidate": report.get("candidate"),
            "variation_display": report.get("variation"),
        },
        "capture_policy": {
            "broad_write_threshold": broad_write_threshold,
            "writes_preserved_in_order": True,
            "writes_excluded_as_noise": False,
            "raw_state": "null unless directly captured by source report; display text is not raw-state evidence",
            "classification_limit": "sequence repetition is evidence only; it does not prove a write belongs to a control or that audio responds",
        },
        "idle_baselines": baselines,
        "transitions": transitions,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", type=Path, required=True, help="private run_display_driven_probe report JSON")
    parser.add_argument("--output", type=Path, required=True, help="write evidence artifact, preferably outside Git")
    parser.add_argument("--broad-write-threshold", type=int, default=64,
                        help="larger action windows stay preserved but are not auto-attributed (default: 64)")
    args = parser.parse_args()
    report = json.loads(args.report.read_text())
    compiled = compile_report(report, args.report, args.broad_write_threshold)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(compiled, indent=2, ensure_ascii=False) + "\n")
    print(f"OS transition evidence compiled: transitions={len(compiled['transitions'])}; "
          f"artifact={args.output}; hash={sha256(args.output)}")


if __name__ == "__main__":
    main()
