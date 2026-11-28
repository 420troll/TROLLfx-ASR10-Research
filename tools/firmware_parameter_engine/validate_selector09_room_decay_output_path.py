#!/usr/bin/env python3
"""Validate the bounded ROM-14 selector09 context-byte/output correlation."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/SELECTOR09_ROOM_DECAY_OUTPUT_PATH_V1.json"


def sha(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def need(test: bool, message: str) -> None:
    if not test:
        raise SystemExit(f"FAIL: {message}")


def outputs(x: int) -> tuple[int, int]:
    first = (x << 16) & 0xFFFFFF
    second = (-(x << 16)) & 0xFFFFFF
    return first, second


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--context22-log", required=True, type=Path)
    ap.add_argument("--context23-log", required=True, type=Path)
    args = ap.parse_args()
    a = json.loads(ARTIFACT.read_text())
    p = a["provenance"]
    body_artifact = json.loads((ROOT / "docs/firmware_parameter_engine/SELECTOR09_ROOM_FAMILY_TRANSACTION_V1.json").read_text())
    need(body_artifact["dispatch"]["operation_body_sha256"] == p["body_sha256"],
         "operation body hash differs from same-execution selector09 capture artifact")
    need(sha(args.context22_log) == p["context_22_trace_sha256"], "context-22 trace hash mismatch")
    need(sha(args.context23_log) == p["context_23_trace_sha256"], "context-23 trace hash mismatch")
    x22 = args.context22_log.read_text(errors="replace")
    x23 = args.context23_log.read_text(errors="replace")
    for token in (
        "T 02bb38: move.b  (A6), D2",
        "T 02bb40: swap    D2",
        "T 02bb48: neg.l   D2",
        "D2=00220000",
        "D2=ffde0000",
        "T 02bb4a: move.b  (A2), D1",
        "ESP_PARAM_REGISTER_COMMIT group=12 dispatch=181 event=14712 cycles=794285648 dsp_frame=1598191 pc=fff97792 reg=71 old=400000 new=220000 changed=1",
        "ESP_PARAM_REGISTER_COMMIT group=12 dispatch=181 event=14713 cycles=794286998 dsp_frame=1598194 pc=fff97792 reg=72 old=c00000 new=de0000 changed=1",
    ):
        need(token in x22, f"context-22 trace missing: {token}")
    for token in (
        "ESP_PARAM_DISPATCH group=12 dispatch=202 cycles=794332908 frame=1598279 pc=0071c2 a3=02b754 a3p8=090045fa selector=09 table_target=fff97a0a a6=02ba1a",
        "state=23:10:00:7f:00:08:00:00",
        "T 02bb38: move.b  (A6), D2",
        "D2=00000023",
        "T 02bb40: swap    D2",
        "D2=00230000",
        "ESP_PARAM_REGISTER_COMMIT group=12 dispatch=202 event=14729 cycles=794333634 dsp_frame=1598280 pc=fff97792 reg=71 old=220000 new=230000 changed=1",
        "ESP_PARAM_REGISTER_COMMIT group=12 dispatch=202 event=14730 cycles=794334984 dsp_frame=1598283 pc=fff97792 reg=72 old=de0000 new=dd0000 changed=1",
        "ESP_PARAM_DSP_USE group=12 dispatch=202 commit_event=14729 generation=33 cycles=794333766 frame=1598281 dsp_pc=06 reg=71 role=mac_right commit_value=230000 used_value=230000 value_match=1",
        "ESP_PARAM_DSP_USE group=12 dispatch=202 commit_event=14730 generation=33 cycles=794335378 frame=1598284 dsp_pc=07 reg=72 role=mac_right commit_value=dd0000 used_value=dd0000 value_match=1",
    ):
        need(token in x23, f"context-23 trace missing: {token}")

    observed = {0x22: (0x220000, 0xDE0000), 0x23: (0x230000, 0xDD0000)}
    for raw, pair in observed.items():
        need(outputs(raw) == pair, f"bounded arithmetic mismatch at {raw:#x}")
    need(a["bounded_observations"][0]["context_byte"] == "0x22", "artifact context-22 mismatch")
    need(a["bounded_observations"][1]["context_byte"] == "0x23", "artifact context-23 mismatch")
    print("PASS: two ROOM context samples, NEG.L execution, ordered GPR values and DSP application match")
    print("LIMIT: adjacent ROM-14 Variation-1 states only; no cross-effect/general parameter mapping")


if __name__ == "__main__":
    main()
