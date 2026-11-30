#!/usr/bin/env python3
"""Build and package all generated factory-program-only targets, without install.

The local generated target tree contains package hashes and must remain outside
Git. One pinned Force SDK overlay is reused for the full 50-slot run.
"""
from __future__ import annotations

import argparse
import datetime
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

from build_release import (ROOT, build_sdk_targets, create_checksums, discover_sdk,
    discover_toolchain, digest, git_value, immutable_candidate_path,
    make_patched_sdk_overlay, readelf_info, run)
from generate_factory_program_batch import parse_index, attach_inventory

COPY_SOURCES = [
    "force_plugin/src/FactoryPackageProvider.cpp",
    "force_plugin/src/FactoryPackageProvider.h",
    "src/es5510.cpp", "src/es5510_factory_runtime.cpp", "src/factory_program_controller.cpp",
    "src/es5510.h", "src/es5510_capture.h",
    "include/trollfx/es5510_factory_runtime.hpp",
    "include/trollfx/es5510_factory_registry.hpp",
    "include/trollfx/effect_controller.hpp",
    "include/trollfx/factory_program_controller.hpp",
    "include/trollfx/stereo_insert_adapter.hpp",
    "include/trollfx/es5510_hall_decay_control.hpp",
    "include/trollfx/rom10_factory_mapped_handlers.hpp",
    "include/trollfx/rom10_mix_coefficients.hpp",
    "include/trollfx/rom10_delay_time.hpp",
    "include/trollfx/es5510_hall_v02_maps.hpp",
]


def hash_inputs(target_dir: Path) -> tuple[str, dict[str, str]]:
    files = [target_dir / "definition.json", target_dir / "plugin.json", target_dir / "ui.json",
             target_dir / "FactoryProgramPlugin.cpp", target_dir / "FactoryProgramIdentity.cpp",
             target_dir / "FactoryMappedParameters.hpp",
             target_dir.parent / "batch-plan.json",
             ROOT / "force_plugin/tools/generate_factory_program_batch.py",
             ROOT / "force_plugin/tools/build_factory_program_batch.py",
             ROOT / "force_plugin/tools/build_release.py",
             ROOT / "force_plugin/VST_ID_REGISTRY.json",
             ROOT / "tests/factory_mapped_candidate_audio.cpp",
             ROOT / "tests/factory_mapped_controller_test.cpp"]
    files += [ROOT / rel for rel in COPY_SOURCES]
    files.append(ROOT / "force_plugin/effect-definitions/mapped-factory-controls-v1.json")
    files.append(ROOT / "docs/ASR10_FACTORY_PARAMETER_CATALOG_V1.json")
    target_definition = json.loads((target_dir / "definition.json").read_text(encoding="utf-8"))
    for control in target_definition.get("controls", []):
        artifact = control.get("mapping", {}).get("source_artifact")
        if artifact:
            source = (ROOT / artifact).resolve(strict=True)
            source.relative_to(ROOT.resolve())
            files.append(source)
    files += [p for p in (ROOT / "force_plugin/assets").rglob("*") if p.is_file()]
    records = {}
    h = hashlib.sha256()
    for path in sorted(set(files)):
        label = path.relative_to(ROOT).as_posix() if path.is_relative_to(ROOT) else path.name
        records[label] = digest(path)
        h.update(label.encode() + b"\0" + path.read_bytes())
    return h.hexdigest(), records


def copy_into(src: Path, dst: Path) -> None:
    dst.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(src, dst)


def sdk_catalog_slug(name: str) -> str:
    slug = "".join(ch.lower() if ch.isalnum() else "-" for ch in name).strip("-")
    while "--" in slug:
        slug = slug.replace("--", "-")
    return slug


def build_one(effect: dict, generated: Path, sdk: Path, sdk_commit: str,
              toolchain: dict, asset_root: Path, source_commit: str) -> dict:
    started = time.monotonic()
    target_dir = generated / f"slot-{int(effect['slot']):02d}"
    definition = json.loads((target_dir / "definition.json").read_text(encoding="utf-8"))
    plugin = json.loads((target_dir / "plugin.json").read_text(encoding="utf-8"))
    source_hash, source_inputs = hash_inputs(target_dir)
    stage_parent = sdk / "plugins"
    stage_parent.mkdir(parents=True, exist_ok=True)
    stage = Path(tempfile.mkdtemp(prefix=f".trollfx-factory-{effect['slot']:02d}-", dir=stage_parent))
    try:
        (stage / "src").mkdir()
        shutil.copy2(target_dir / "plugin.json", stage / "plugin.json")
        shutil.copy2(target_dir / "ui.json", stage / "ui.json")
        shutil.copytree(ROOT / "force_plugin/assets", stage / "assets")
        for name in ("FactoryProgramPlugin.cpp", "FactoryProgramIdentity.cpp"):
            copy_into(target_dir / name, stage / "src" / name)
        copy_into(target_dir / "FactoryMappedParameters.hpp", stage / "src" / "FactoryMappedParameters.hpp")
        for rel in COPY_SOURCES:
            src = ROOT / rel
            if rel.startswith("force_plugin/src/"):
                dst = stage / "src" / Path(rel).name
            elif rel.startswith("src/"):
                dst = stage / "src" / Path(rel).name
            else:
                dst = stage / "src/trollfx" / Path(rel).name
            copy_into(src, dst)
        (stage / "factory-assets-path.txt").write_text(
            "/media/SSD250g/TROLLfx/ASR10/factory-effects\n", encoding="utf-8")
        built_result = build_sdk_targets(sdk, stage, toolchain)
        built = stage / "build" / definition["folder"]
        if not built.is_dir():
            raise RuntimeError(f"SDK did not produce package directory {built}")
        tui = built / "Plugin Skins/TUI.json"
        qlinks = built / "Plugin Skins/Q-Links.json"
        if not tui.is_file() or not qlinks.is_file():
            raise RuntimeError("SDK did not generate required TUI and Q-Link resources")
        bin32, bin64 = built / plugin["file32"], built / plugin["file64"]
        native = stage / "build/native" / (sdk_catalog_slug(plugin["name"]) + ".so")
        if not bin32.is_file() or not bin64.is_file() or not native.is_file():
            raise RuntimeError("SDK did not produce native, ARM32 and ARM64 binaries")
        readelf = shutil.which("readelf") or shutil.which("arm-linux-gnueabihf-readelf")
        if not readelf:
            raise RuntimeError("readelf unavailable for target ABI validation")
        abi32 = readelf_info(readelf, bin32, "arm32")
        abi64 = readelf_info(readelf, bin64, "arm64")
        validation = run([sys.executable, sdk / "tools/validate.py", built], cwd=sdk, check=False)
        if validation.returncode:
            raise RuntimeError("SDK package validation failed:\n" + validation.stdout)

        mapped_controls = definition.get("mapping_provenance", {}).get("controls", [])
        candidate_audio = {"status":"NOT_APPLICABLE"}
        if mapped_controls:
            compiler = shutil.which("g++") or shutil.which("c++")
            if not compiler:
                raise RuntimeError("C++ compiler is required for mapped-candidate native audio test")
            control_args = []
            for control in mapped_controls:
                mapping = control["mapping"]
                if mapping.get("type") == "exact-lookup":
                    points = mapping["points"]
                    labels = (str(points[0]["label"]),
                        str(points[control["default"]-control["minimum"]]["label"]),
                        str(points[-1]["label"]))
                else:
                    unit = control.get("units", "")
                    labels = tuple(str(value) + (" " + unit if unit else "")
                        for value in (control["minimum"], control["default"], control["maximum"]))
                control_args.extend([control["id"], *labels])
            audio_env=os.environ.copy(); audio_env["TROLLFX_FACTORY_PACKAGES_DIR"]=str(asset_root)
            controller_test=stage/"mapped-controller-test"
            controller_sources=[stage/"src/FactoryPackageProvider.cpp",
                stage/"src/FactoryProgramIdentity.cpp",stage/"src/factory_program_controller.cpp",
                stage/"src/es5510_factory_runtime.cpp",stage/"src/es5510.cpp"]
            run([compiler,"-std=c++17","-O2","-Wall","-Wextra","-Wpedantic",
                 "-I",stage/"src","-I",stage/"src/trollfx","-I",ROOT/"include",
                 "-I",ROOT/"src",ROOT/"tests/factory_mapped_controller_test.cpp",
                 *controller_sources,"-ldl","-pthread","-o",controller_test])
            controller_result=run([controller_test],env=audio_env,check=False)
            if controller_result.returncode:
                raise RuntimeError("mapped controller applied-write/reset gate failed:\n"+controller_result.stdout)
            harness = stage / "mapped-candidate-audio-test"
            run([compiler,"-std=c++17","-O2","-Wall","-Wextra","-Wpedantic",
                 "-I",sdk/"framework",ROOT/"tests/factory_mapped_candidate_audio.cpp",
                 "-ldl","-pthread","-o",harness])
            audio=run([harness,native,plugin["uid"],*control_args],env=audio_env,check=False)
            if audio.returncode:
                raise RuntimeError("mapped candidate native VST audio/parameter gate failed:\n"+audio.stdout)
            parameter_audio_measured = "parameter_audio_response=MEASURED" in audio.stdout
            candidate_audio={"status":"PASS_SIGNAL_AND_MIX",
                "mapped_parameter_audio_response":"MEASURED" if parameter_audio_measured else "NOT_DETECTED_IN_OFFLINE_STIMULUS",
                "hardware_listening_required":True,
                "test":"tests/factory_mapped_candidate_audio.cpp",
                "test_sha256":digest(ROOT/"tests/factory_mapped_candidate_audio.cpp"),
                "native_binary_sha256":digest(native),"stdout":audio.stdout.strip(),
                "controller_test":"tests/factory_mapped_controller_test.cpp",
                "controller_test_sha256":digest(ROOT/"tests/factory_mapped_controller_test.cpp"),
                "controller_stdout":controller_result.stdout.strip()}

        candidate_tmp = Path(tempfile.mkdtemp(prefix=".factory-program-candidate-", dir=ROOT / "force_plugin"))
        try:
            pkg = candidate_tmp / definition["folder"]
            shutil.copytree(built, pkg)
            shutil.copy2(ROOT / "LICENSE", pkg / "LICENSE")
            shutil.copytree(ROOT / "force_plugin/LICENSES", pkg / "LICENSES")
            shutil.copy2(ROOT / "force_plugin/README.md", pkg / "README.txt")
            shutil.copy2(target_dir / "definition.json", pkg / "effect-definition.json")
            (pkg / "factory-assets-path.txt").write_text(
                "/media/SSD250g/TROLLfx/ASR10/factory-effects\n", encoding="utf-8")
            files = {p.relative_to(pkg).as_posix(): digest(p) for p in sorted(pkg.rglob("*"))
                     if p.is_file() and p.name not in ("SHA256SUMS", "release-manifest.json")}
            manifest = {
                "schema": "trollfx-program-only-experimental-v1", "product": definition["product"],
                "version": definition.get("version", "0.1.0"), "release_channel": "experimental", "playable": False,
                "source_commit": source_commit, "source_inputs_sha256": source_hash,
                "source_inputs": source_inputs, "sdk_commit": sdk_commit,
                "factory_effect": {"slot": definition["slot"], "name": definition["name"],
                    "variation": definition["variation"], "program_sha256": definition["program_sha256"],
                    "active_program_words": definition["active_words"],
                    "reference_rate_hz": definition["rate_hz"],
                    "routing": {"host_serial": definition["host_serial"],
                                "input_port": definition["input_port"],
                                "output_port": definition["output_port"]}},
                "controls": {c["label"]: {"id":c["id"],"range":[c["minimum"],c["maximum"]],
                    "default":c["default"],"units":c.get("units",""),
                    "evidence":c.get("evidence","host-mix"),
                    "mapping_type":c.get("mapping",{}).get("type","host-mix"),
                    "source_artifact":c.get("mapping",{}).get("source_artifact"),
                    "source_sha256":c.get("mapping",{}).get("source_sha256")}
                    for c in definition["controls"]},
                "parameter_coverage": definition["parameter_coverage"],
                "parameter_inventory": definition["parameter_inventory"],
                "omitted_controls": [p for p in definition["parameter_inventory"] if p["mapping_status"] == "unmapped"],
                "shared_control_applicability": definition["shared_control_applicability"],
                "binaries": {"arm32_sha256": digest(bin32), "arm64_sha256": digest(bin64),
                             "native_sha256": digest(native)},
                "abi": {"arm32": abi32, "arm64": abi64},
                "package_files_sha256": files,
                # These records bind completed validation to this package's
                # concrete artifacts. Shared-runtime smokes are documented
                # separately; they are not promoted to candidate-binary tests.
                "validation": {
                    "sdk_package": {"status": "PASS",
                        "arm32_sha256": digest(pkg / plugin["file32"]),
                        "arm64_sha256": digest(pkg / plugin["file64"]),
                        "package_files_sha256": files},
                    "factory_identity": {"status": "PASS", "slot": definition["slot"],
                        "program_sha256": definition["program_sha256"],
                        "definition_sha256": digest(pkg / "effect-definition.json")},
                    "candidate_binary_audio": candidate_audio,
                    "physical_force": {"status": "NOT_RUN"}},
                "assets": "External validated factory package assets; proprietary payloads are not included."}
            (pkg / "release-manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
            create_checksums(pkg)
            candidate_path = immutable_candidate_path(ROOT / "force_plugin/dist", definition.get("version", "0.1.0") + "-experimental", source_hash)
            candidate_path.parent.mkdir(parents=True, exist_ok=True)
            pkg.rename(candidate_path)
            return {"slot": definition["slot"], "status": "BUILT", "candidate": candidate_path.relative_to(ROOT).as_posix(),
                    "arm32_sha256": digest(candidate_path / plugin["file32"]),
                    "elapsed_seconds": round(time.monotonic() - started, 2), "sdk_log": built_result.stdout[-3000:]}
        finally:
            shutil.rmtree(candidate_tmp, ignore_errors=True)
    finally:
        shutil.rmtree(stage, ignore_errors=True)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--generated-root", type=Path, required=True)
    ap.add_argument("--asset-root", type=Path, required=True)
    ap.add_argument("--sdk", type=Path)
    ap.add_argument("--toolchain", choices=("auto", "zig", "gcc"), default="auto")
    ap.add_argument("--output", type=Path, required=True)
    ap.add_argument("--slots", default="all",
                    help="Slots to build, e.g. 1,3,8-12; default: all")
    ap.add_argument("--resume", action="store_true",
                    help="Resume from the existing --output report; verified packages are skipped")
    ap.add_argument("--execute", action="store_true")
    ap.add_argument("--require-catalog-coverage", action="store_true",
                    help="Reject selected slots with missing or unreconciled catalog entries; not a hardware approval gate")
    args = ap.parse_args()
    generated = args.generated_root.resolve(strict=True)
    plan_path = generated / "batch-plan.json"
    plan = json.loads(plan_path.read_text(encoding="utf-8"))
    if plan.get("schema") != "trollfx-program-only-batch-v1" or plan.get("count") != 50:
        raise SystemExit("generated batch plan schema/count mismatch")
    targets = plan.get("targets", [])
    if sorted(int(x["slot"]) for x in targets) != list(range(1, 51)):
        raise SystemExit("generated plan must contain factory slots 1..50 exactly once")
    index = args.asset_root.resolve(strict=True) / "provider-index.tsv"
    if digest(index) != plan.get("provider_index_sha256"):
        raise SystemExit("asset provider index changed after generation")
    validated_inputs = {int(row["slot"]): row for row in parse_index(index)}
    for target in targets:
        identity = validated_inputs[int(target["slot"])]
        identity_fields = ("name", "active_words", "end_word", "program_sha256", "rate_hz",
                           "variation", "host_serial", "input_port", "output_port",
                           "package_manifest_sha256")
        if any(target.get(field) != identity.get(field) for field in identity_fields):
            raise SystemExit(f"generated slot {target['slot']} identity differs from validated package input")
    selected: set[int] = set()
    if args.slots.strip().lower() == "all":
        selected = set(range(1, 51))
    else:
        for item in args.slots.split(","):
            item = item.strip()
            if not item:
                raise SystemExit("--slots contains an empty item")
            bounds = item.split("-", 1)
            try:
                lo = int(bounds[0]); hi = int(bounds[-1])
            except ValueError as exc:
                raise SystemExit(f"invalid --slots item: {item}") from exc
            if lo < 1 or hi > 50 or lo > hi:
                raise SystemExit(f"slot range outside 1..50: {item}")
            selected.update(range(lo, hi + 1))
    if not selected:
        raise SystemExit("--slots selected no factory slots")
    catalog = json.loads((ROOT / "docs/ASR10_FACTORY_PARAMETER_CATALOG_V1.json").read_text(encoding="utf-8"))
    by_slot = {int(e["slot"]): e for e in catalog["effects"]}
    for target in targets:
        if int(target["slot"]) not in selected:
            continue
        expected = dict(target)
        attach_inventory(expected, by_slot[int(target["slot"])], catalog["shared_documented_controls"])
        local_definition = json.loads((generated / f"slot-{target['slot']:02d}" / "definition.json").read_text(encoding="utf-8"))
        if local_definition != target or any(target.get(k) != expected[k] for k in (
                "parameter_inventory", "parameter_coverage", "shared_documented_controls",
                "manual_cross_references", "shared_control_applicability")):
            raise SystemExit(f"slot {target['slot']} inventory/definition changed; regenerate from current sources")
        coverage = target["parameter_coverage"]
        print(f"slot {target['slot']:02d}: {coverage['implemented']}/{coverage['documented']} documented entries implemented")
        if args.require_catalog_coverage and not coverage["catalog_entries_implemented"]:
            raise SystemExit(f"slot {target['slot']} incomplete catalog coverage: {coverage['unmapped_ids']}")
    resume_data = None
    if args.resume:
        if not args.output.is_file():
            raise SystemExit("--resume requires an existing build report at --output")
        resume_data = json.loads(args.output.read_text(encoding="utf-8"))
        if resume_data.get("schema") != "trollfx-program-only-build-v1":
            raise SystemExit("resume report has an unsupported schema")
    previous = {int(x["slot"]): x for x in (resume_data or {}).get("effects", [])}
    rows = [previous.get(int(t["slot"]), {"slot": int(t["slot"]),
                "status": "PLANNED" if int(t["slot"]) in selected else "NOT_SELECTED"})
            for t in targets]
    sdk_commit = None
    if args.execute:
        source_commit = git_value(ROOT, "rev-parse", "HEAD")
        base = discover_sdk(str(args.sdk) if args.sdk else None)
        toolchain = discover_toolchain(base, args.toolchain)
        if toolchain is None:
            raise SystemExit("no ARM32+ARM64 toolchain available; install Zig or both GNU cross compilers")
        overlay, sdk_commit = make_patched_sdk_overlay(base)
        started_all = time.monotonic()
        try:
            if resume_data and resume_data.get("sdk_commit") != sdk_commit:
                raise SystemExit("resume report SDK commit differs from the selected SDK")
            by_slot = {int(t["slot"]): t for t in targets}
            if resume_data:
                # Revalidate every completed result against the exact current
                # generated inputs and candidate files before retaining it.
                for prior_slot, prior in previous.items():
                    if prior.get("status") != "BUILT":
                        continue
                    source_hash, _ = hash_inputs(generated / f"slot-{prior_slot:02d}")
                    candidate = (ROOT / prior.get("candidate", "")).resolve()
                    try:
                        candidate.relative_to((ROOT / "force_plugin/dist/candidates").resolve())
                        manifest = json.loads((candidate / "release-manifest.json").read_text(encoding="utf-8"))
                        expected = {}
                        for line in (candidate / "SHA256SUMS").read_text(encoding="utf-8").splitlines():
                            sha_value, name = line.split(None, 1)
                            expected[name.strip().lstrip("*")] = sha_value
                        actual = {p.relative_to(candidate).as_posix(): digest(p)
                                  for p in candidate.rglob("*") if p.is_file() and p.name != "SHA256SUMS"}
                        plugin = json.loads((generated / f"slot-{prior_slot:02d}" / "plugin.json").read_text(encoding="utf-8"))
                        arm_rel = plugin["file32"]
                        valid = (expected == actual and manifest.get("playable") is False
                            and manifest.get("factory_effect", {}).get("slot") == prior_slot
                            and manifest.get("source_commit") == source_commit
                            and manifest.get("source_inputs_sha256") == source_hash
                            and manifest.get("sdk_commit") == sdk_commit
                            and manifest.get("binaries", {}).get("arm32_sha256") == actual.get(arm_rel)
                            and prior.get("arm32_sha256") == actual.get(arm_rel))
                    except (OSError, ValueError, KeyError, TypeError):
                        valid = False
                    if not valid:
                        rows[prior_slot - 1] = {**prior, "status": "STALE",
                            "reason": "candidate checksums, source commit, SDK or generated source identity no longer match"}
            todo = []
            for slot in sorted(selected):
                if rows[slot - 1].get("status") == "BUILT":
                    print(f"[resume] slot {slot:02d}: verified existing candidate; skip", flush=True)
                    continue
                todo.append(slot)
            if not resume_data:
                todo = sorted(selected)
            def save_checkpoint():
                report_now = {"schema": "trollfx-program-only-build-v1",
                    "mode": "execute", "sdk_commit": sdk_commit,
                    "summary": {"total": 50,
                        "built": sum(r["status"] == "BUILT" for r in rows),
                        "planned": sum(r["status"] == "PLANNED" for r in rows),
                        "failed": sum(r["status"] == "FAILED" for r in rows),
                        "stale": sum(r["status"] == "STALE" for r in rows),
                        "not_selected": sum(r["status"] == "NOT_SELECTED" for r in rows)},
                    "elapsed_seconds": round(time.monotonic() - started_all, 2),
                    "installation_performed": False, "selected_slots": sorted(selected), "effects": rows}
                args.output.parent.mkdir(parents=True, exist_ok=True)
                temp_report = args.output.with_name(args.output.name + ".tmp")
                temp_report.write_text(json.dumps(report_now, indent=2) + "\n", encoding="utf-8")
                os.replace(temp_report, args.output)
            save_checkpoint()
            for position, slot in enumerate(todo, 1):
                target = by_slot[slot]
                started = time.monotonic()
                print(f"[{position}/{len(todo)}] slot {slot:02d} {target['name']}: START", flush=True)
                try:
                    row = build_one(target, generated, overlay, sdk_commit, toolchain,
                                    args.asset_root.resolve(strict=True),
                                    git_value(ROOT, "rev-parse", "HEAD"))
                except Exception as exc:
                    reason = str(exc)
                    log_dir = args.output.parent / (args.output.stem + "-logs")
                    log_dir.mkdir(parents=True, exist_ok=True)
                    log_path = log_dir / f"slot-{int(target['slot']):02d}.log"
                    log_path.write_text(reason + "\n", encoding="utf-8")
                    row = {"slot": target["slot"], "status": "FAILED", "reason": reason,
                           "log": log_path.as_posix(),
                           "elapsed_seconds": round(time.monotonic() - started, 2)}
                rows[target["slot"] - 1] = row
                print(f"[{position}/{len(todo)}] slot {slot:02d}: {row['status']} "
                      f"elapsed={row.get('elapsed_seconds', 0):.2f}s", flush=True)
                save_checkpoint()
        finally:
            shutil.rmtree(overlay, ignore_errors=True)
    report = {"schema": "trollfx-program-only-build-v1", "mode": "execute" if args.execute else "plan-only",
              "sdk_commit": sdk_commit, "summary": {"total": 50,
                 "built": sum(r["status"] == "BUILT" for r in rows),
                 "planned": sum(r["status"] == "PLANNED" for r in rows),
                 "failed": sum(r["status"] == "FAILED" for r in rows),
                 "stale": sum(r["status"] == "STALE" for r in rows),
                 "not_selected": sum(r["status"] == "NOT_SELECTED" for r in rows)},
              "elapsed_seconds": round(time.monotonic() - started_all, 2) if args.execute else 0,
              "installation_performed": False, "selected_slots": sorted(selected), "effects": rows}
    args.output.parent.mkdir(parents=True, exist_ok=True)
    if not args.execute or not args.output.exists():
        args.output.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("PROGRAM_ONLY_BATCH_BUILD_" + ("PASS" if not report["summary"]["failed"] else "FAIL") +
          " " + " ".join(f"{k}={v}" for k, v in report["summary"].items()))
    return 1 if report["summary"]["failed"] else 0


if __name__ == "__main__":
    try:
        started = time.monotonic()
        raise SystemExit(main())
    except (OSError, ValueError, KeyError, TypeError, json.JSONDecodeError, RuntimeError) as exc:
        raise SystemExit(f"PROGRAM_ONLY_BATCH_BUILD_ERROR: {exc}")
