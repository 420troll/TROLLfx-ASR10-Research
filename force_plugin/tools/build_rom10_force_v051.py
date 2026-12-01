#!/usr/bin/env python3
"""Build a private, install-ready ROM-10 Force VST2 candidate with local assets."""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

from build_release import ROOT, discover_sdk, discover_toolchain, git_value


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def run(args: list[object], *, cwd: Path, env=None) -> str:
    result = subprocess.run([str(arg) for arg in args], cwd=cwd, env=env,
                            text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    print(result.stdout, end="")
    if result.returncode:
        raise RuntimeError(f"command failed ({result.returncode}): {' '.join(map(str,args))}")
    return result.stdout


def verify_id(manifest_path: Path, registry_path: Path) -> dict:
    manifest = json.loads(manifest_path.read_text())
    registry = json.loads(registry_path.read_text())
    entries = registry.get("entries", [])
    ids = [entry.get("uid") for entry in entries]
    if len(ids) != len(set(ids)):
        raise RuntimeError("VST2 ID registry contains a duplicate ID")
    matches = [entry for entry in entries if entry.get("uid") == manifest.get("uid")]
    if len(matches) != 1:
        raise RuntimeError(f"VST2 ID {manifest.get('uid')} must have exactly one registry entry")
    expected = manifest["name"].removeprefix("TROLLfx ").split(" V0.")[0]
    if not matches[0].get("product", "").startswith(expected):
        raise RuntimeError("VST2 registry assignment does not match ROM-10 plugin product")
    return manifest


def copy_project_sources(stage: Path) -> None:
    src = stage / "src"
    src.mkdir(parents=True)
    sources = [
        "force_plugin/rom10/src/Rom10ForcePlugin.cpp",
        "force_plugin/src/FactoryPackageProvider.cpp",
        "src/factory_program_controller.cpp",
        "src/es5510_factory_runtime.cpp",
        "src/es5510.cpp",
    ]
    for relative in sources:
        shutil.copy2(ROOT / relative, src / Path(relative).name)
    for relative in ("force_plugin/src/FactoryPackageProvider.h", "src/es5510.h", "src/es5510_capture.h"):
        shutil.copy2(ROOT / relative, src / Path(relative).name)
    for header in (ROOT / "include/trollfx").rglob("*.hpp"):
        target = src / "trollfx" / header.relative_to(ROOT / "include/trollfx")
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(header, target)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--sdk", help="local Akai Force SDK checkout")
    ap.add_argument("--assets", type=Path, required=True,
                    help="private ROM-10 FactoryAssets tree (never copied into Git)")
    ap.add_argument("--output", type=Path, required=True,
                    help="new private output directory outside this repository")
    args = ap.parse_args()

    manifest_path = ROOT / "force_plugin/rom10/plugin.json"
    manifest = verify_id(manifest_path, ROOT / "force_plugin/VST_ID_REGISTRY.json")
    assets = args.assets.resolve(strict=True)
    if not (assets / "provider-index.tsv").is_file():
        raise RuntimeError("private assets lack provider-index.tsv")
    output = args.output.expanduser().resolve()
    if output == ROOT or ROOT in output.parents:
        raise RuntimeError("build output and proprietary assets must remain outside the repository")
    if output.exists():
        raise FileExistsError(f"refusing to overwrite existing output: {output}")

    sdk = discover_sdk(args.sdk)
    toolchain = discover_toolchain(sdk, "auto")
    print(f"SDK: {sdk} ({git_value(sdk, 'rev-parse', 'HEAD')})")
    print(f"Toolchain: {toolchain['command']} ({toolchain['version']})")
    folder_name = f"{manifest['manufacturer']} - VST - {manifest['name']}"
    output.mkdir(parents=True)
    stage_parent = sdk / "plugins"
    stage_parent.mkdir(exist_ok=True)
    stage = Path(tempfile.mkdtemp(prefix=".trollfx-rom10-v051-", dir=stage_parent))
    try:
        shutil.copy2(manifest_path, stage / "plugin.json")
        shutil.copy2(ROOT / "force_plugin/rom10/ui.json", stage / "ui.json")
        shutil.copytree(ROOT / "force_plugin/assets", stage / "assets")
        copy_project_sources(stage)
        build = run([sys.executable, sdk / "tools/build.py", stage, "--target", "all",
                     "--toolchain", "zig", "--zig", toolchain["arg"],
                     "--define", "TROLLFX_ENABLE_ES5510_DIAGNOSTICS=0",
                     "--define", "TROLLFX_ENABLE_HALL_DECAY_COMPAT=0"], cwd=sdk,
                    env=toolchain["env"])
        del build
        built = stage / "build" / folder_name
        parameters_path = stage / "build/params.json"
        if not built.is_dir() or not parameters_path.is_file():
            raise RuntimeError("Force SDK did not produce the package and host parameter report")
        params = json.loads(parameters_path.read_text())
        if len(params.get("params", [])) != 24:
            raise RuntimeError("SDK host simulator did not report the expected 24 parameters")
        validation = run([sys.executable, sdk / "tools/validate.py", built], cwd=sdk)
        del validation
        native_candidates = list((stage / "build/native").glob("*.so"))
        if len(native_candidates) != 1:
            raise RuntimeError("SDK did not produce exactly one native host-simulator plugin")
        host_sim = sdk / ".sdk-tools/host_sim"
        if not host_sim.is_file():
            raise RuntimeError("Force SDK host simulator was not built")
        test_env = os.environ.copy()
        test_env["TROLLFX_FACTORY_PACKAGES_DIR"] = str(assets)
        run([host_sim, native_candidates[0], "test"], cwd=sdk, env=test_env)

        package = output / folder_name
        shutil.copytree(built, package)
        shutil.copy2(ROOT / "LICENSE", package / "LICENSE")
        shutil.copytree(ROOT / "force_plugin/LICENSES", package / "LICENSES")
        shutil.copy2(ROOT / "force_plugin/README.md", package / "README.txt")
        (package / "factory-assets-path.txt").write_text("FactoryAssets\n")
        shutil.copytree(assets, package / "FactoryAssets")

        arm32 = package / manifest["file32"]
        arm64 = package / manifest["file64"]
        if not arm32.is_file() or not arm64.is_file():
            raise RuntimeError("Force SDK package is missing an ARM binary")
        report = {
            "schema": "trollfx-rom10-force-v051-candidate-v1",
            "product": manifest["name"],
            "version": manifest["version"],
            "vst2_id": manifest["uid"],
            "source_commit": git_value(ROOT, "rev-parse", "HEAD"),
            "sdk_commit": git_value(sdk, "rev-parse", "HEAD"),
            "arm32_sha256": sha256(arm32),
            "arm64_sha256": sha256(arm64),
            "factory_assets_index_sha256": sha256(package / "FactoryAssets/provider-index.tsv"),
            "parameters": 24,
            "factory_variations": 4,
            "hardware_validation": "NOT_RUN",
        }
        (package / "release-manifest.json").write_text(json.dumps(report, indent=2) + "\n")
        file_hashes = []
        for path in sorted(p for p in package.rglob("*") if p.is_file() and p.name != "SHA256SUMS"):
            file_hashes.append(f"{sha256(path)}  {path.relative_to(package).as_posix()}")
        (package / "SHA256SUMS").write_text("\n".join(file_hashes) + "\n")
        archive = output / (folder_name.replace("/", "-") + ".zip")
        with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as zf:
            for path in sorted(p for p in package.rglob("*") if p.is_file()):
                zf.write(path, Path(folder_name) / path.relative_to(package))
        print(json.dumps({"package": str(package), "archive": str(archive), **report}, indent=2))
    finally:
        shutil.rmtree(stage, ignore_errors=True)
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, ValueError, KeyError, RuntimeError, json.JSONDecodeError) as exc:
        print(f"build_rom10_force_v051: ERROR: {exc}", file=sys.stderr)
        raise SystemExit(2)
