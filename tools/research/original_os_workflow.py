#!/usr/bin/env python3
"""Original OS research planning and evidence manifest validation; stdlib only."""
import argparse
import hashlib
import json
import os
import re
import subprocess
import sys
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

def sha256(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()

def capture(root, runner, output, runner_args, env_items):
    """Run one existing instrumented OpenASR command into a private log."""
    runner = runner.expanduser().resolve()
    output = output.expanduser().resolve()
    if not runner.is_file():
        raise ValueError(f"runner does not exist: {runner}")
    if output == root or root in output.parents:
        raise ValueError("raw capture output must stay outside the evidence repository")
    env = os.environ.copy()
    env_names = []
    for item in env_items:
        if "=" not in item:
            raise ValueError(f"environment setting must be KEY=VALUE: {item}")
        key, value = item.split("=", 1)
        if not re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", key):
            raise ValueError(f"invalid environment variable name: {key}")
        env[key] = value
        env_names.append(key)
    command = ([sys.executable, str(runner)] if runner.suffix == ".py" else [str(runner)]) + runner_args
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("wb") as log:
        result = subprocess.run(command, stdout=log, stderr=subprocess.STDOUT, env=env, check=False)
    try:
        runner_commit = subprocess.run(
            ["git", "-C", str(runner.parent), "rev-parse", "HEAD"],
            check=True, capture_output=True, text=True).stdout.strip()
    except (OSError, subprocess.CalledProcessError):
        runner_commit = None
    summary = {
        "capture_status": "completed" if result.returncode == 0 else "runner_failed",
        "return_code": result.returncode,
        "runner_path": str(runner),
        "runner_sha256": sha256(runner),
        "runner_commit": runner_commit,
        "source_workflow_commit": subprocess.run(
            ["git", "-C", str(root), "rev-parse", "HEAD"],
            check=True, capture_output=True, text=True).stdout.strip(),
        "argv": command,
        "environment_keys_set": sorted(set(env_names)),
        "private_log_path": str(output),
        "private_log_sha256": sha256(output)
    }
    print(json.dumps(summary, indent=2))
    return int(result.returncode != 0)

def main():
    p = argparse.ArgumentParser(description=__doc__)
    sub = p.add_subparsers(dest="command", required=True)
    q = sub.add_parser("plan")
    q.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[2])
    q.add_argument("--rom", nargs="+", type=int, choices=range(1, 51), default=list(range(1, 51)))
    q.add_argument("--question", required=True)
    v = sub.add_parser("validate")
    v.add_argument("manifest", type=Path)
    c = sub.add_parser("capture", help="run an existing instrumented OpenASR runner; raw output stays outside this repository")
    c.add_argument("--runner", type=Path, required=True, help="existing OpenASR CLI or runner script")
    c.add_argument("--output", type=Path, required=True, help="private raw log path outside the evidence repository")
    c.add_argument("--env", action="append", default=[], metavar="KEY=VALUE", help="environment variable for the runner; may be repeated")
    c.add_argument("runner_args", nargs=argparse.REMAINDER, help="arguments passed verbatim to the runner after --")
    a = p.parse_args()
    if a.command == "plan":
        print(json.dumps(plan(a.root, a.rom, a.question), indent=2))
        return 0
    if a.command == "capture":
        root = Path(__file__).resolve().parents[2]
        runner_args = a.runner_args[1:] if a.runner_args[:1] == ["--"] else a.runner_args
        try:
            return capture(root, a.runner, a.output, runner_args, a.env)
        except (OSError, ValueError, subprocess.CalledProcessError) as exc:
            print(json.dumps({"capture_status": "not_started", "error": str(exc)}, indent=2))
            return 2
    try:
        errors = validate(json.loads(a.manifest.read_text(encoding="utf-8")))
    except (OSError, ValueError) as exc:
        errors = [str(exc)]
    print(json.dumps({"metadata_valid": not errors, "errors": errors}, indent=2))
    return int(bool(errors))

if __name__ == "__main__":
    raise SystemExit(main())
