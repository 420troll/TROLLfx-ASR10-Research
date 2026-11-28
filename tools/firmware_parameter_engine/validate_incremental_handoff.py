#!/usr/bin/env python3
"""Validate immutable artifact hashes referenced by the ASRemu handoff."""

from __future__ import annotations

import argparse
import hashlib
import json
import subprocess
import sys
from pathlib import Path
from typing import Any


DEFAULT_HANDOFF = Path("docs/firmware_parameter_engine/INCREMENTAL_ASREMU_HANDOFF_V1.json")


def artifact_references(data: dict[str, Any]):
    """Yield unique (commit, path, sha256) tuples from handoff sections."""
    found: set[tuple[str, str, str]] = set()

    def visit(value: Any):
        if isinstance(value, dict):
            if all(isinstance(value.get(k), str) for k in ("commit", "artifact", "sha256")):
                found.add((value["commit"], value["artifact"], value["sha256"].lower()))
            for child in value.values():
                visit(child)
        elif isinstance(value, list):
            for child in value:
                visit(child)

    for section in ("calculations", "raw_state_evidence", "direct_handler_execution"):
        visit(data.get(section, {}))
    yield from sorted(found)


def validate(handoff_path: Path, repo_root: Path) -> list[str]:
    data = json.loads(handoff_path.read_text())
    failures: list[str] = []
    refs = list(artifact_references(data))
    for commit, artifact, expected in refs:
        result = subprocess.run(
            ["git", "show", f"{commit}:{artifact}"],
            cwd=repo_root,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            check=False,
        )
        if result.returncode:
            failures.append(f"missing {commit}:{artifact}: {result.stderr.decode().strip()}")
            continue
        actual = hashlib.sha256(result.stdout).hexdigest()
        if actual != expected:
            failures.append(f"hash mismatch {commit}:{artifact}: expected {expected}, got {actual}")
    if failures:
        return failures
    print(f"PASS: {len(refs)} unique commit-bound artifact hashes verified")
    return []


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--handoff", type=Path, default=DEFAULT_HANDOFF)
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args()
    try:
        failures = validate(args.handoff, args.repo_root)
    except (OSError, json.JSONDecodeError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 2
    for failure in failures:
        print(f"FAIL: {failure}", file=sys.stderr)
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
