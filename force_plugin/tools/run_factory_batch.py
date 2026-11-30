#!/usr/bin/env python3
"""Plan or explicitly execute available standalone factory-effect builders.

Preparation is dry-run by default. Only definitions with a reviewed portable
controller and an in-repository batch_builder are executable. Other factory
slots are preserved as explicit skips in the report.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import subprocess
import sys
import time
from pathlib import Path


def read(path: Path):
    return json.loads(path.read_text(encoding="utf-8"))


def exact_slots(rows, label):
    slots = [int(row["slot"]) for row in rows]
    if len(slots) != 50 or sorted(slots) != list(range(1, 51)):
        raise SystemExit(f"{label} must contain every factory slot 1..50 exactly once")


def verify_candidate(root: Path, candidate_text: str, expected_slot: int) -> Path:
    candidate = Path(candidate_text).resolve()
    candidate.relative_to((root / "force_plugin/dist/candidates").resolve())
    if not candidate.is_dir():
        raise ValueError("builder-reported candidate directory does not exist")
    manifest_path = candidate / "release-manifest.json"
    checksums_path = candidate / "SHA256SUMS"
    plugin_path = candidate / "plugin.json"
    if not all(p.is_file() for p in (manifest_path, checksums_path, plugin_path)):
        raise ValueError("candidate is missing release-manifest.json, SHA256SUMS or plugin.json")
    manifest = read(manifest_path)
    plugin = read(plugin_path)
    if int(manifest.get("factory_effect", {}).get("slot", -1)) != expected_slot:
        raise ValueError("candidate manifest factory slot does not match build plan")
    if manifest.get("playable") is not False:
        raise ValueError("experimental candidate must retain playable:false")
    if manifest.get("product") is None or plugin.get("uid") is None:
        raise ValueError("candidate is missing product or plugin identity")
    for line in checksums_path.read_text(encoding="utf-8").splitlines():
        if not line.strip():
            continue
        digest, relative = line.split("  ", 1)
        artifact = (candidate / relative).resolve()
        artifact.relative_to(candidate)
        if not artifact.is_file():
            raise ValueError(f"checksummed candidate file is missing: {relative}")
        h = hashlib.sha256(artifact.read_bytes()).hexdigest()
        if h != digest:
            raise ValueError(f"candidate checksum mismatch: {relative}")
    return candidate


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--build-plan", type=Path, required=True)
    ap.add_argument("--readiness", type=Path, required=True)
    ap.add_argument("--repo-root", type=Path, required=True)
    ap.add_argument("--output", type=Path, required=True)
    ap.add_argument("--sdk", type=Path)
    ap.add_argument("--toolchain", choices=("auto", "zig", "gcc"), default="auto")
    ap.add_argument("--execute", action="store_true",
                    help="run available per-definition builders; otherwise only write plan")
    a = ap.parse_args()
    root = a.repo_root.resolve()
    build_plan = read(a.build_plan)
    readiness = read(a.readiness)
    if build_plan.get("schema") != "trollfx-effect-build-plan-v1":
        raise SystemExit("batch plan schema mismatch")
    if readiness.get("schema") != "trollfx-factory-batch-readiness-v1":
        raise SystemExit("readiness schema mismatch")
    exact_slots(readiness.get("effects", []), "readiness report")
    planned = {int(e["factory"]["slot"]): e for e in build_plan.get("effects", [])}
    planned_slots = [int(e["factory"]["slot"]) for e in build_plan.get("effects", [])]
    if len(planned_slots) != len(set(planned_slots)) or any(s not in range(1, 51) for s in planned_slots):
        raise SystemExit("build plan contains duplicate or invalid factory slots")
    log_dir = a.output.parent / (a.output.stem + "-logs")
    if a.execute:
        log_dir.mkdir(parents=True, exist_ok=True)
    rows = []
    for effect in readiness["effects"]:
        slot = int(effect["slot"])
        build = planned.get(slot)
        builder = (build or {}).get("batch_builder")
        if not effect.get("portable_definition") or not builder:
            rows.append({"slot": slot, "rom_id": effect["rom_id"], "status": "SKIPPED",
                         "reason": "no reviewed portable definition/controller and batch builder"})
            continue
        script = (root / builder["script"]).resolve()
        try:
            script.relative_to(root)
        except ValueError:
            raise SystemExit(f"builder for slot {slot} escapes repository root")
        if not script.is_file():
            rows.append({"slot": slot, "rom_id": effect["rom_id"], "status": "BLOCKED",
                         "reason": "declared builder script is missing"})
            continue
        command = [sys.executable, str(script)]
        if builder["target"] == "akai-force-sdk":
            if a.execute and not a.sdk:
                raise SystemExit("--execute requires --sdk for Akai Force SDK builders")
            if a.sdk:
                command += ["--sdk", str(a.sdk)]
            command += ["--toolchain", a.toolchain, "--no-zip"]
        row = {"slot": slot, "rom_id": effect["rom_id"], "status": "PLANNED",
               "builder": builder["script"], "target": builder["target"]}
        if a.execute:
            started = time.monotonic()
            result = subprocess.run(command, cwd=root, check=False,
                                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                    text=True, encoding="utf-8", errors="replace")
            log_path = log_dir / f"slot-{slot:02d}-{build['uid']}.log"
            log_path.write_text(result.stdout, encoding="utf-8")
            row["log"] = log_path.relative_to(a.output.parent).as_posix()
            row["return_code"] = result.returncode
            row["elapsed_seconds"] = round(time.monotonic() - started, 3)
            if result.returncode:
                row["status"] = "FAILED"
                row["reason"] = "builder returned a non-zero exit code; full output retained in log"
            else:
                candidates = [line.split("Candidate:", 1)[1].strip()
                              for line in result.stdout.splitlines() if "Candidate:" in line]
                if len(candidates) != 1:
                    row["status"] = "FAILED"
                    row["reason"] = "builder did not report exactly one candidate path"
                else:
                    try:
                        candidate = verify_candidate(root, candidates[0], slot)
                        row["candidate"] = candidate.relative_to(root).as_posix()
                        row["status"] = "BUILT"
                    except (OSError, ValueError, KeyError, json.JSONDecodeError) as exc:
                        row["status"] = "FAILED"
                        row["reason"] = f"candidate verification failed: {exc}"
        rows.append(row)

    summary = {
        "factory_slots": len(rows),
        "planned_or_built": sum(r["status"] in ("PLANNED", "BUILT") for r in rows),
        "built": sum(r["status"] == "BUILT" for r in rows),
        "skipped": sum(r["status"] == "SKIPPED" for r in rows),
        "blocked": sum(r["status"] == "BLOCKED" for r in rows),
        "failed": sum(r["status"] == "FAILED" for r in rows),
    }
    report = {"schema": "trollfx-factory-batch-run-v1",
              "mode": "execute" if a.execute else "plan-only",
              "summary": summary, "effects": rows,
              "installation_performed": False}
    a.output.parent.mkdir(parents=True, exist_ok=True)
    a.output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("FACTORY_BATCH_" + ("RUN" if a.execute else "PLAN") + "_PASS " +
          " ".join(f"{k}={v}" for k, v in summary.items()))
    return 1 if summary["failed"] or summary["blocked"] else 0


if __name__ == "__main__":
    raise SystemExit(main())
