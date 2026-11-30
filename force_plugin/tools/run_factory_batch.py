#!/usr/bin/env python3
"""Plan or explicitly execute available standalone factory-effect builders.

Preparation is dry-run by default. Only definitions with a reviewed portable
controller and an in-repository batch_builder are executable. Other factory
slots are preserved as explicit skips in the report.
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
import time
from pathlib import Path


def read(path: Path):
    return json.loads(path.read_text(encoding="utf-8"))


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
    if len(readiness.get("effects", [])) != 50:
        raise SystemExit("readiness report must contain all 50 factory slots")
    planned = {int(e["factory"]["slot"]): e for e in build_plan.get("effects", [])}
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
                                    stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            row["status"] = "BUILT" if result.returncode == 0 else "FAILED"
            row["return_code"] = result.returncode
            row["elapsed_seconds"] = round(time.monotonic() - started, 3)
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
