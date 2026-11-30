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
    special_names = {7: "PHASER+REVRB", 8: "FLANGER+REV", 42: "EQ+CMPRESSOR"}
    for slot in slots:
        folder = package_root / f"ROM-{slot:02d}"
        folder.mkdir(parents=True)
        checkpoint = folder / "run-checkpoint.esp"
        history = folder / "firmware-events.log"
        schedule = folder / "firmware-schedule.csv"
        checkpoint.write_bytes(f"checkpoint-{slot}".encode())
        history.write_text(f"event-{slot}\n", encoding="utf-8")
        default_writes = {7: [("8e", "0003d7")], 8: [("85", "0003d7"), ("84", "0003d7"), ("88", "7f7f7f")],
                          42: [("8b", "1fffff")]}.get(slot, [("01", "000001")])
        schedule.write_text("relative_dsp_frame,event_id,cpu_cycles,gpr,value24\n" +
            "".join(f"{i},1,10,{gpr},{value}\n" for i,(gpr,value) in enumerate(default_writes)), encoding="utf-8")
        name = special_names.get(slot, f"EFFECT {slot}")
        program_sha = hashlib.sha256(f"program-{slot}".encode()).hexdigest()
        manifest = folder / "package.json"
        manifest.write_text(json.dumps({
            "effect_id": slot, "display_name": name,
            "active_program_words": 10, "active_program_sha256": program_sha,
            "sample_rate_hz": 29761.895, "status": "validated",
            "pipeline_reset_acknowledged": True,
            "host_commit_match": {"verified": True, "active_words": 10},
            "files": {"run-checkpoint.esp": digest(checkpoint),
                      "firmware-events.log": digest(history),
                      "firmware-schedule.csv": digest(schedule)},
            "firmware_schedule": {"count": len(default_writes), "sha256": digest(schedule)},
            "serial_route": {"host_serial": 72,
                             "configured_input_ports": [2],
                             "configured_output_ports": [1]},
        }), encoding="utf-8")
        row = [str(slot), name, "10", "9", program_sha,
               "29761.895", str(manifest.relative_to(root)), digest(manifest),
               str(checkpoint.relative_to(root)), digest(checkpoint),
               str(history.relative_to(root)), digest(history),
               str(schedule.relative_to(root)), digest(schedule), str(len(default_writes))]
        rows.append("\t".join(row))
    index = root / "provider-index.tsv"
    index.write_text("\n".join(rows) + "\n", encoding="utf-8")
    registry = {"schema": "trollfx-vst2-id-registry-v1", "entries": [
        {"uid": f"F{slot:03d}", "product": f"ASR-10 ROM-{slot:02d} EFFECT {slot} Program"}
        for slot in slots] + [
        {"uid":"PHR1","product":"ASR-10 PHASER+REVERB V0.1"},
        {"uid":"FLG2","product":"ASR-10 FLANGER+REVERB V0.2"},
        {"uid":"ECR1","product":"ASR-10 EQ+COMP V0.1"}]}
    (root / "registry.json").write_text(json.dumps(registry), encoding="utf-8")
    return index


def invoke(index: Path, output: Path, succeeds: bool, mapped_controls: Path) -> str:
    p = subprocess.run([sys.executable, str(GENERATOR), "--provider-index", str(index),
                        "--output", str(output), "--registry", str(index.parent / "registry.json"),
                        "--mapped-controls", str(mapped_controls)], text=True,
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    assert (p.returncode == 0) == succeeds, p.stdout
    return p.stdout


def main() -> int:
    mapped_artifact = json.loads((ROOT / "force_plugin/effect-definitions/mapped-factory-controls-v1.json").read_text())
    # These fixtures test generic generation and older mapped examples. ROM-10
    # is validated against its private real package in the focused production
    # integration check, not synthetic schedule rows.
    mapped_artifact["effects"] = [row for row in mapped_artifact["effects"] if row["slot"] != 10]
    by_slot = {int(row["slot"]): row for row in mapped_artifact["effects"]}
    for slot, artifact_key in ((7, "docs/ASR10_ROM07_08_RATE_TABLE_V1.json"),
                               (8, "docs/ASR10_ROM07_08_RATE_TABLE_V1.json"),
                               (42, "docs/ASR10_ROM42_COMP_RATIO_OS_CAPTURE_V1.json")):
        control = by_slot[slot]["controls"][0]
        artifact = ROOT / artifact_key
        assert control["mapping"]["source_artifact"] == artifact_key
        assert control["mapping"]["source_sha256"] == digest(artifact)
        evidence = json.loads(artifact.read_text())
        if slot in (7, 8):
            for point, captured in zip(control["mapping"]["points"], evidence["entries"], strict=True):
                assert point["value"] == captured["display_value"] == captured["raw_index"]
                assert point["writes"][0]["value24"] == int(captured["emitted_value24"], 16)
                expected_gprs = [0x8E] if slot == 7 else [0x85, 0x84]
                assert [write["gpr"] for write in point["writes"]] == expected_gprs
                assert all(write["value24"] == int(captured["emitted_value24"], 16)
                           for write in point["writes"])
        else:
            captured = next(e for e in evidence["effects"] if e["slot"] == 42)
            source_points = captured["parameters"][0]["points"]
            for point, source in zip(control["mapping"]["points"], source_points, strict=True):
                assert point["value"] == source["raw_index"]
                assert point["label"] == source["text"]
                assert [(w["gpr"], w["value24"]) for w in point["writes"]] == [
                    (int(gpr, 16) if isinstance(gpr, str) else gpr, int(value, 16))
                    for gpr, value in source["writes"]]
    with tempfile.TemporaryDirectory(prefix="trollfx-program-batch-test-") as td:
        root = Path(td)
        mapped_controls = root / "mapped-controls.json"
        mapped_controls.write_text(json.dumps(mapped_artifact), encoding="utf-8")
        index = fixture(root / "assets")
        out = root / "generated"
        assert "slots=50" in invoke(index, out, True, mapped_controls)
        plan = json.loads((out / "batch-plan.json").read_text())
        assert plan["count"] == 50
        assert [x["slot"] for x in plan["targets"]] == list(range(1, 51))
        assert len({x["uid"] for x in plan["targets"]}) == 50
        catalog = json.loads((ROOT / "docs/ASR10_FACTORY_PARAMETER_CATALOG_V1.json").read_text())
        expected = {e["slot"]: e for e in catalog["effects"]}
        assert sum(len(t["parameter_inventory"]) for t in plan["targets"]) == sum(
            len(e["parameters"]) for e in catalog["effects"])
        for target in plan["targets"]:
            slot = target["slot"]
            declared = expected[slot]["parameters"]
            inventory = target["parameter_inventory"]
            coverage = target["parameter_coverage"]
            assert [p["id"] for p in inventory] == [p["id"] for p in declared]
            assert [p["documented_range"] for p in inventory] == [p["documented_range"] for p in declared]
            assert len(target["controls"]) == len(by_slot.get(slot, {}).get("controls", [])) + 1
            assert coverage["implemented"] + len(coverage["unmapped_ids"]) == len(declared)
            assert coverage["implemented"] + len(coverage["unreconciled_mapping_ids"]) == target["dsp_parameters_exposed"]
            assert not coverage["complete_effect_claim"]
            assert [c["id"] for c in target["controls"]].count("mix") == 1
        flanger = plan["targets"][7]
        assert "flange_feedback_1" in flanger["parameter_coverage"]["unmapped_ids"]
        assert "bus1_reverb_mix_1" in flanger["parameter_coverage"]["unmapped_ids"]
        assert [plan["targets"][x-1]["uid"] for x in (7,8,42)] == ["PHR1","FLG2","ECR1"]
        assert plan["targets"][6]["controls"][0]["default"] == 20
        assert plan["targets"][7]["controls"][0]["default"] == 20
        assert plan["targets"][41]["controls"][0]["mapping"]["points"][21]["label"] == "4/1"
        assert plan["targets"][41]["controls"][0]["mapping"]["points"][34]["label"] == "INF/1"
        assert all(len(x["product"].encode("ascii")) <= 31 for x in plan["targets"])
        for slot in range(1, 51):
            target = out / f"slot-{slot:02d}"
            plugin = json.loads((target / "plugin.json").read_text())
            assert plugin["uid"] == plan["targets"][slot - 1]["uid"]
            assert plugin["name"] == plan["targets"][slot - 1]["product"]
            cpp = (target / "FactoryProgramPlugin.cpp").read_text()
            assert "FactoryProgramController" in cpp and "setMix(get(kMixIndex))" in cpp
            assert "addParam(mpc::floatParam(\"mix\"" in cpp
            assert "ready_=ready_ && controller_.reset();" in cpp
            assert ("setParameter(" in cpp) == bool(by_slot.get(slot, {}).get("controls"))
            generated = (target / "FactoryMappedParameters.hpp").read_text()
            assert ("0x0003d7u" in generated) == (slot in (7,8))
            if slot == 8:
                assert generated.index("{133, 0x0003d7u}") < generated.index("{132, 0x0003d7u}")
            if slot == 42:
                assert "0x1fffffu" in generated and "0x000000u" in generated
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
        invoke(broken_index, root / "broken-generated", False, mapped_controls)
        symlink_root = root / "symlink-assets"
        symlink_index = fixture(symlink_root)
        checkpoint = symlink_root / "packages/ROM-01/run-checkpoint.esp"
        external_copy = root / "checkpoint-copy.esp"
        external_copy.write_bytes(checkpoint.read_bytes())
        checkpoint.unlink()
        checkpoint.symlink_to(external_copy)
        invoke(symlink_index, root / "symlink-generated", False, mapped_controls)
        # And digest tampering must fail before producing plugin sources.
        changed = index.read_text().replace("EFFECT 1", "EDITED 1", 1)
        index.write_text(changed)
        invoke(index, root / "tampered-generated", False, mapped_controls)
    print("FACTORY_PROGRAM_BATCH_TEST_PASS generated=50 inventory_coverage_checked=true")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
