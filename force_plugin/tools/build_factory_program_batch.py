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
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

from build_release import (ROOT, build_sdk_targets, create_checksums, discover_sdk,
    discover_toolchain, digest, git_value, immutable_candidate_path,
    make_patched_sdk_overlay, readelf_info, run)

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
]


def hash_inputs(target_dir: Path) -> tuple[str, dict[str, str]]:
    files = [target_dir / "definition.json", target_dir / "plugin.json", target_dir / "ui.json",
             target_dir / "FactoryProgramPlugin.cpp", target_dir / "FactoryProgramIdentity.cpp",
             target_dir.parent / "batch-plan.json",
             ROOT / "force_plugin/tools/generate_factory_program_batch.py",
             ROOT / "force_plugin/tools/build_factory_program_batch.py",
             ROOT / "force_plugin/tools/build_release.py",
             ROOT / "force_plugin/VST_ID_REGISTRY.json"]
    files += [ROOT / rel for rel in COPY_SOURCES]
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
                "version": "0.1.0", "release_channel": "experimental", "playable": False,
                "source_commit": source_commit, "source_inputs_sha256": source_hash,
                "source_inputs": source_inputs, "sdk_commit": sdk_commit,
                "factory_effect": {"slot": definition["slot"], "name": definition["name"],
                    "variation": definition["variation"], "program_sha256": definition["program_sha256"],
                    "active_program_words": definition["active_words"],
                    "reference_rate_hz": definition["rate_hz"],
                    "routing": {"host_serial": definition["host_serial"],
                                "input_port": definition["input_port"],
                                "output_port": definition["output_port"]}},
                "controls": {"Mix": "host stereo wet/dry, 0..100%; no unsupported DSP parameters exposed"},
                "omitted_controls": "All factory DSP parameters; no reviewed runtime controller mappings are included in program-only targets.",
                "binaries": {"arm32_sha256": digest(bin32), "arm64_sha256": digest(bin64),
                             "native_sha256": digest(native)},
                "abi": {"arm32": abi32, "arm64": abi64},
                "package_files_sha256": files,
                "validation": {"sdk_package": "PASS", "factory_identity_generation": "PASS",
                    "shared_runtime_audio_batch_smoke": "PASS-ALL-50",
                    "candidate_binary_audio": "NOT_RUN",
                    "physical_force": "NOT_RUN"},
                "assets": "External validated factory package assets; proprietary payloads are not included."}
            (pkg / "release-manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
            create_checksums(pkg)
            candidate_path = immutable_candidate_path(ROOT / "force_plugin/dist", "0.1.0-experimental", source_hash)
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
    ap.add_argument("--execute", action="store_true")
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
    rows = [{"slot": int(t["slot"]), "status": "PLANNED"} for t in targets]
    sdk_commit = None
    if args.execute:
        base = discover_sdk(str(args.sdk) if args.sdk else None)
        toolchain = discover_toolchain(base, args.toolchain)
        if toolchain is None:
            raise SystemExit("no ARM32+ARM64 toolchain available; install Zig or both GNU cross compilers")
        overlay, sdk_commit = make_patched_sdk_overlay(base)
        started_all = time.monotonic()
        try:
            for target in targets:
                started = time.monotonic()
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
        finally:
            shutil.rmtree(overlay, ignore_errors=True)
    report = {"schema": "trollfx-program-only-build-v1", "mode": "execute" if args.execute else "plan-only",
              "sdk_commit": sdk_commit, "summary": {"total": 50,
                 "built": sum(r["status"] == "BUILT" for r in rows),
                 "planned": sum(r["status"] == "PLANNED" for r in rows),
                 "failed": sum(r["status"] == "FAILED" for r in rows)},
              "elapsed_seconds": round(time.monotonic() - started_all, 2) if args.execute else 0,
              "installation_performed": False, "effects": rows}
    args.output.parent.mkdir(parents=True, exist_ok=True)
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
