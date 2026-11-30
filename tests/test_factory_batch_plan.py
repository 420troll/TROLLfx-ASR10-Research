#!/usr/bin/env python3
"""Offline regression for 50-slot batch planning; does not compile plugins."""
import json
import hashlib
import subprocess
import sys
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def test_execute_checks_real_candidate_and_keeps_logs(tmp: Path) -> None:
    fake_root = tmp / "fake-root"
    builder = fake_root / "force_plugin/tools/fake_builder.py"
    builder.parent.mkdir(parents=True)
    builder.write_text('''import hashlib,json,sys\nfrom pathlib import Path\nroot=Path.cwd()\np=root/"force_plugin/dist/candidates/fake-slot-01"\np.mkdir(parents=True)\nasset=p/"asset.bin";asset.write_bytes(b"candidate bytes")\n(p/"plugin.json").write_text(json.dumps({"name":"Fake ROM 01","uid":"TF01"}))\n(p/"release-manifest.json").write_text(json.dumps({"product":"Fake ROM 01","playable":False,"factory_effect":{"slot":1}}))\nh=hashlib.sha256(asset.read_bytes()).hexdigest()\n(p/"SHA256SUMS").write_text(h+"  asset.bin\\n")\nprint("Candidate:",p)\n''', encoding="utf-8")
    readiness = {"schema": "trollfx-factory-batch-readiness-v1", "effects": [
        {"slot": slot, "rom_id": f"ROM-{slot:02d}", "portable_definition": slot == 1}
        for slot in range(1, 51)]}
    build_plan = {"schema": "trollfx-effect-build-plan-v1", "effects": [{
        "factory": {"slot": 1}, "uid": "TF01", "batch_builder": {
            "script": "force_plugin/tools/fake_builder.py", "target": "test"}}]}
    readiness_path, plan_path = tmp / "ready.json", tmp / "build.json"
    readiness_path.write_text(json.dumps(readiness), encoding="utf-8")
    plan_path.write_text(json.dumps(build_plan), encoding="utf-8")
    output = tmp / "execute.json"
    result = subprocess.run([
        sys.executable, str(ROOT / "force_plugin/tools/run_factory_batch.py"),
        "--build-plan", str(plan_path), "--readiness", str(readiness_path),
        "--repo-root", str(fake_root), "--output", str(output), "--execute",
    ], cwd=ROOT, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    assert result.returncode == 0, result.stdout
    report = json.loads(output.read_text())
    assert report["summary"]["built"] == 1 and report["summary"]["skipped"] == 49
    row = report["effects"][0]
    assert row["status"] == "BUILT" and row["candidate"].endswith("fake-slot-01")
    assert (output.parent / row["log"]).is_file()

    builder.write_text('print("simulated builder failure", flush=True)\nraise SystemExit(7)\n', encoding="utf-8")
    failed_output = tmp / "failed-execute.json"
    failed = subprocess.run([
        sys.executable, str(ROOT / "force_plugin/tools/run_factory_batch.py"),
        "--build-plan", str(plan_path), "--readiness", str(readiness_path),
        "--repo-root", str(fake_root), "--output", str(failed_output), "--execute",
    ], cwd=ROOT, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    assert failed.returncode == 1, failed.stdout
    failed_report = json.loads(failed_output.read_text())
    failed_row = failed_report["effects"][0]
    assert failed_row["status"] == "FAILED"
    assert "simulated builder failure" in (failed_output.parent / failed_row["log"]).read_text()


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
        test_execute_checks_real_candidate_and_keeps_logs(Path(tmp))
    print("FACTORY_BATCH_PLAN_TEST_PASS slots=50 configured=2 skipped=48")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
