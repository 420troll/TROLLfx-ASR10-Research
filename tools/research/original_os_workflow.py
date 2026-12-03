#!/usr/bin/env python3
"""Original OS research planning and evidence manifest validation; stdlib only."""
import argparse
import json
import re
from pathlib import Path

FIELDS = ("initialization", "raw_operands", "arithmetic", "retained_state",
          "timing", "ordered_dsp_writes", "dsp_consumption")
STATUSES = {"observed", "derived", "provisional", "unavailable"}
SHA = re.compile(r"[0-9a-f]{40}")
HASH = re.compile(r"[0-9a-f]{64}")

def plan(root, roms, question):
    tasks = []
    for rom in sorted(set(roms)):
        base = root / "research" / "evidence" / f"rom{rom:02d}"
        existing = sorted(str(p.relative_to(root)) for p in base.glob("*.json"))
        for variation in range(1, 5):
            tasks.append({"rom": rom, "variation": variation, "question": question,
                          "existing_evidence_review_first": existing,
                          "required_observations": list(FIELDS),
                          "status": "review_existing_before_capture"})
    return {"method": "original_os_execution", "tasks": tasks}

def validate(report):
    errors = []
    if not isinstance(report, dict):
        return ["manifest must be an object"]
    for key in ("source_commit", "runner_commit"):
        if not SHA.fullmatch(str(report.get(key, ""))):
            errors.append(f"{key}: expected full git commit SHA")
    hashes = report.get("firmware_sha256")
    if not isinstance(hashes, dict) or not hashes or any(not HASH.fullmatch(str(v)) for v in hashes.values()):
        errors.append("firmware_sha256: expected nonempty filename/hash mapping")
    rom, variation = report.get("rom"), report.get("variation")
    if type(rom) is not int or not 1 <= rom <= 50:
        errors.append("rom: expected 1..50")
    if type(variation) is not int or not 1 <= variation <= 4:
        errors.append("variation: expected 1..4")
    for key in ("question", "limitations", "reproduction"):
        if not isinstance(report.get(key), str) or not report[key].strip():
            errors.append(f"{key}: required nonempty text")
    observations = report.get("observations")
    if not isinstance(observations, dict):
        return errors + ["observations: expected object"]
    for key in FIELDS:
        item = observations.get(key)
        if not isinstance(item, dict) or item.get("status") not in STATUSES:
            errors.append(f"{key}: missing observation or invalid status")
        elif not isinstance(item.get("detail"), str) or not item["detail"].strip():
            errors.append(f"{key}: detail or explicit reason unavailable required")
        elif item["status"] in {"observed", "derived"} and not item.get("evidence_ref"):
            errors.append(f"{key}: evidence_ref required")
    return errors

def main():
    p = argparse.ArgumentParser(description=__doc__)
    sub = p.add_subparsers(dest="command", required=True)
    q = sub.add_parser("plan")
    q.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[2])
    q.add_argument("--rom", nargs="+", type=int, choices=range(1, 51), default=list(range(1, 51)))
    q.add_argument("--question", required=True)
    v = sub.add_parser("validate")
    v.add_argument("manifest", type=Path)
    a = p.parse_args()
    if a.command == "plan":
        print(json.dumps(plan(a.root, a.rom, a.question), indent=2))
        return 0
    try:
        errors = validate(json.loads(a.manifest.read_text(encoding="utf-8")))
    except (OSError, ValueError) as exc:
        errors = [str(exc)]
    print(json.dumps({"metadata_valid": not errors, "errors": errors}, indent=2))
    return int(bool(errors))

if __name__ == "__main__":
    raise SystemExit(main())
