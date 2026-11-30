#!/usr/bin/env python3
"""Private-input-independent tests for generic factory plugin generation."""
import hashlib
import json
import subprocess
import sys
import tempfile
from pathlib import Path
import importlib.util

ROOT = Path(__file__).resolve().parents[1]
GENERATOR = ROOT / "force_plugin/tools/generate_factory_program_batch.py"
BUILDER = ROOT / "force_plugin/tools/build_factory_program_batch.py"
SPEC = importlib.util.spec_from_file_location("factory_program_generator", GENERATOR)
GENERATOR_MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(GENERATOR_MODULE)


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def fixture(root: Path, slots=range(1, 51)) -> Path:
    package_root = root / "packages"
    rows = ["TROLLFX_FORCE_ASSETS\t1"]
    for slot in slots:
        folder = package_root / f"ROM-{slot:02d}"
        folder.mkdir(parents=True)
        checkpoint = folder / "run-checkpoint.esp"
        history = folder / "firmware-events.log"
        schedule = folder / "firmware-schedule.csv"
        checkpoint.write_bytes(f"checkpoint-{slot}".encode())
        history.write_text(f"event-{slot}\n", encoding="utf-8")
        schedule.write_text("relative_dsp_frame,event_id,cpu_cycles,gpr,value24\n0,1,10,01,000001\n", encoding="utf-8")
        program_sha = hashlib.sha256(f"program-{slot}".encode()).hexdigest()
        manifest = folder / "package.json"
        manifest.write_text(json.dumps({
            "effect_id": slot, "display_name": f"EFFECT {slot}",
            "active_program_words": 10, "active_program_sha256": program_sha,
            "sample_rate_hz": 29761.895, "status": "validated",
            "pipeline_reset_acknowledged": True,
            "host_commit_match": {"verified": True, "active_words": 10},
            "files": {"run-checkpoint.esp": digest(checkpoint),
                      "firmware-events.log": digest(history),
                      "firmware-schedule.csv": digest(schedule)},
            "firmware_schedule": {"count": 1, "sha256": digest(schedule)},
            "serial_route": {"host_serial": 72,
                             "configured_input_ports": [2],
                             "configured_output_ports": [1]},
        }), encoding="utf-8")
        row = [str(slot), f"EFFECT {slot}", "10", "9", program_sha,
               "29761.895", str(manifest.relative_to(root)), digest(manifest),
               str(checkpoint.relative_to(root)), digest(checkpoint),
               str(history.relative_to(root)), digest(history),
               str(schedule.relative_to(root)), digest(schedule), "1"]
        rows.append("\t".join(row))
    index = root / "provider-index.tsv"
    index.write_text("\n".join(rows) + "\n", encoding="utf-8")
    registry = {"schema": "trollfx-vst2-id-registry-v1", "entries": [
        {"uid": f"F{slot:03d}", "product": f"ASR-10 ROM-{slot:02d} EFFECT {slot} Program"}
        for slot in slots]}
    (root / "registry.json").write_text(json.dumps(registry), encoding="utf-8")
    return index


def invoke(index: Path, output: Path, succeeds: bool) -> str:
    p = subprocess.run([sys.executable, str(GENERATOR), "--provider-index", str(index),
                        "--output", str(output), "--registry", str(index.parent / "registry.json")], text=True,
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    assert (p.returncode == 0) == succeeds, p.stdout
    return p.stdout


def main() -> int:
    with tempfile.TemporaryDirectory(prefix="trollfx-program-batch-test-") as td:
        root = Path(td)
        index = fixture(root / "assets")
        out = root / "generated"
        assert "slots=50" in invoke(index, out, True)
        plan = json.loads((out / "batch-plan.json").read_text())
        assert plan["count"] == 50
        assert [x["slot"] for x in plan["targets"]] == list(range(1, 51))
        assert len({x["uid"] for x in plan["targets"]}) == 50
        assert all(x["dsp_parameters_exposed"] == 0 and len(x["controls"]) == 1
                   and x["controls"][0]["id"] == "mix" for x in plan["targets"])
        assert all(len(x["product"].encode("ascii")) <= 31 for x in plan["targets"])
        for slot in range(1, 51):
            target = out / f"slot-{slot:02d}"
            plugin = json.loads((target / "plugin.json").read_text())
            assert plugin["uid"] == f"F{slot:03d}"
            assert plugin["name"] == plan["targets"][slot - 1]["product"]
            cpp = (target / "FactoryProgramPlugin.cpp").read_text()
            assert "FactoryProgramController" in cpp and "setMix(get(0))" in cpp
            assert "addParam(mpc::floatParam(\"mix\"" in cpp
            assert "ready_=ready_ && controller_.reset();" in cpp
            assert "setParameter(" not in cpp
        # SDK VST names are limited to 31 bytes; never rely on silent SDK truncation.
        too_long = {"slot": 1, "name": "A FACTORY EFFECT NAME THAT IS MUCH TOO LONG"}
        try:
            GENERATOR_MODULE.make_target(too_long)
        except ValueError as exc:
            assert "VST name exceeds 31 bytes" in str(exc)
        else:
            raise AssertionError("overlength VST product name was accepted")
        selective_report = root / "selective-plan.json"
        p = subprocess.run([sys.executable, str(BUILDER), "--generated-root", str(out),
                            "--asset-root", str(index.parent), "--slots", "1,5-6",
                            "--output", str(selective_report)], text=True,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        assert p.returncode == 0, p.stdout
        selection = json.loads(selective_report.read_text())
        assert selection["selected_slots"] == [1, 5, 6]
        assert selection["summary"]["planned"] == 3
        assert selection["summary"]["not_selected"] == 47
        # The generator must reject any partial slot set.
        broken = root / "broken-assets"
        broken_index = fixture(broken, range(1, 50))
        invoke(broken_index, root / "broken-generated", False)
        symlink_root = root / "symlink-assets"
        symlink_index = fixture(symlink_root)
        checkpoint = symlink_root / "packages/ROM-01/run-checkpoint.esp"
        external_copy = root / "checkpoint-copy.esp"
        external_copy.write_bytes(checkpoint.read_bytes())
        checkpoint.unlink()
        checkpoint.symlink_to(external_copy)
        invoke(symlink_index, root / "symlink-generated", False)
        # And digest tampering must fail before producing plugin sources.
        changed = index.read_text().replace("EFFECT 1", "EDITED 1", 1)
        index.write_text(changed)
        invoke(index, root / "tampered-generated", False)
    print("FACTORY_PROGRAM_BATCH_TEST_PASS generated=50 unique_uids=50 mix_only=true")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
