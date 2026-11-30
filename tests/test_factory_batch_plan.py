#!/usr/bin/env python3
"""Offline regression for 50-slot batch planning; does not compile plugins."""
import json
import subprocess
import sys
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def main() -> int:
    with tempfile.TemporaryDirectory(prefix="trollfx-batch-test-") as tmp:
        out = Path(tmp) / "prepared"
        subprocess.run([
            sys.executable, str(ROOT / "force_plugin/tools/generate_effect_definition_batch.py"),
            "--definitions", str(ROOT / "force_plugin/effect-definitions"),
            "--plugin-root", str(ROOT / "force_plugin"),
            "--registry", str(ROOT / "force_plugin/VST_ID_REGISTRY.json"),
            "--catalog", str(ROOT / "docs/ASR10_FACTORY_PARAMETER_CATALOG_V1.json"),
            "--editor-registry", str(ROOT / "docs/ASR10_FACTORY_EDITOR_REGISTRY_V04.json"),
            "--output", str(out),
        ], check=True, cwd=ROOT)
        report = json.loads((out / "factory-readiness.json").read_text())
        assert report["summary"]["factory_slots"] == 50
        assert report["summary"]["portable_effect_definitions"] == 2
        plan_out = Path(tmp) / "execution-plan.json"
        subprocess.run([
            sys.executable, str(ROOT / "force_plugin/tools/run_factory_batch.py"),
            "--build-plan", str(out / "build-plan.json"),
            "--readiness", str(out / "factory-readiness.json"),
            "--repo-root", str(ROOT), "--output", str(plan_out),
        ], check=True, cwd=ROOT)
        plan = json.loads(plan_out.read_text())
        assert plan["summary"] == {
            "factory_slots": 50, "planned_or_built": 2, "built": 0,
            "skipped": 48, "blocked": 0, "failed": 0,
        }, plan["summary"]
        assert {e["slot"] for e in plan["effects"] if e["status"] == "PLANNED"} == {3, 17}
    print("FACTORY_BATCH_PLAN_TEST_PASS slots=50 configured=2 skipped=48")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
