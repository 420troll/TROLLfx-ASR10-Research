#!/usr/bin/env python3
"""Validate the sanitized ROOM selector-09 transaction against local evidence."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/SELECTOR09_ROOM_FAMILY_TRANSACTION_V1.json"
BODY_SHA = "bdcbf57bbeccfec396605d1eff6e9a5fce4944609d9d8dc3dc9cbd27209b8c4f"
RECORD_SHA = "80ecd5913c7f3b00b7e51e7fb1b964012eb5030f9b4fe50f9b6e460e8f17bae7"


def sha(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def sha_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def require(ok: bool, message: str) -> None:
    if not ok:
        raise SystemExit(f"FAIL: {message}")


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--transactions", required=True, type=Path)
    ap.add_argument("--discovery", required=True, type=Path)
    ap.add_argument("--capture-log", required=True, type=Path)
    args = ap.parse_args()
    a = json.loads(ARTIFACT.read_text())
    p = a["provenance"]
    require(sha(args.transactions) == p["transaction_file_sha256"], "transaction source hash mismatch")
    require(sha(args.discovery) == p["compact_discovery_sha256"], "discovery source hash mismatch")
    require(sha(args.capture_log) == p["target_capture_log_sha256"], "target capture log hash mismatch")
    log = args.capture_log.read_text(errors="replace")
    captures = re.findall(
        r"ROOM09_CPU_STREAM_CAPTURE cycles=(\d+) pc=0071c2 a3=02b754 entry=02b75e len=12 bytes=([0-9a-f]{24})",
        log,
    )
    require(len(captures) >= 2, "missing same-run CPU-visible operation capture pair")
    captured = {cycle: bytes.fromhex(payload) for cycle, payload in captures}
    require({"794332908", "798688436"}.issubset(captured), "missing up/down edit capture cycles")
    require(captured["794332908"] == captured["798688436"], "up/down operation record differs")
    require(sha_bytes(captured["794332908"]) == BODY_SHA, "operation record hash mismatch")
    records = re.findall(
        r"ROOM09_CPU_RECORD_CAPTURE cycles=(\d+) address=02b754 len=22 bytes=([0-9a-f]{44})", log
    )
    record_map = {cycle: bytes.fromhex(payload) for cycle, payload in records}
    require({"794332908", "798688436"}.issubset(record_map), "missing containing descriptor captures")
    require(record_map["794332908"] == record_map["798688436"], "up/down descriptor differs")
    require(sha_bytes(record_map["794332908"]) == RECORD_SHA, "descriptor record hash mismatch")
    require("ESP_PARAM_DISPATCH group=12 dispatch=202 cycles=794332908" in log, "up edit dispatch missing")
    require("ESP_PARAM_DISPATCH group=13 dispatch=203 cycles=798688436" in log, "reverse edit dispatch missing")
    for token in (
        "pc=02bb38 kind=read region=ram addr=02ba1a",
        "pc=02bb42 kind=read region=ram addr=02b768 size=1 before=00000071 value=00000071",
        "pc=02bb4a kind=read region=ram addr=02b769 size=1 before=00000072 value=00000072",
        "ESP_PARAM_REGISTER_COMMIT group=12 dispatch=202 event=14729 cycles=794333634 dsp_frame=1598280 pc=fff97792 reg=71 old=220000 new=230000 changed=1",
        "ESP_PARAM_REGISTER_COMMIT group=12 dispatch=202 event=14730 cycles=794334984 dsp_frame=1598283 pc=fff97792 reg=72 old=de0000 new=dd0000 changed=1",
        "ESP_PARAM_DSP_USE group=12 dispatch=202 commit_event=14729 generation=33 cycles=794333766 frame=1598281 dsp_pc=06 reg=71 role=mac_right commit_value=230000 used_value=230000 value_match=1",
        "ESP_PARAM_DSP_USE group=12 dispatch=202 commit_event=14730 generation=33 cycles=794335378 frame=1598284 dsp_pc=07 reg=72 role=mac_right commit_value=dd0000 used_value=dd0000 value_match=1",
        "ESP_PARAM_REGISTER_COMMIT group=13 dispatch=203 event=14731 cycles=798689162 dsp_frame=1606382 pc=fff97792 reg=71 old=230000 new=220000 changed=1",
        "ESP_PARAM_REGISTER_COMMIT group=13 dispatch=203 event=14732 cycles=798690512 dsp_frame=1606385 pc=fff97792 reg=72 old=dd0000 new=de0000 changed=1",
        "ESP_PARAM_DSP_USE group=13 dispatch=203 commit_event=14731 generation=34 cycles=798689402 frame=1606383 dsp_pc=06 reg=71 role=mac_right commit_value=220000 used_value=220000 value_match=1",
        "ESP_PARAM_DSP_USE group=13 dispatch=203 commit_event=14732 generation=34 cycles=798691030 frame=1606386 dsp_pc=07 reg=72 role=mac_right commit_value=de0000 used_value=de0000 value_match=1",
        "PANEL_PROBE_RESTORE id=v05_probe iteration=1 display=\"DECAY DEFINITION=26   \" baseline=\"DECAY DEFINITION=26   \"",
    ):
        require(token in log, f"missing targeted runtime evidence: {token}")
    txs = json.loads(args.transactions.read_text())["transactions"]
    up = next(t for t in txs if t.get("transaction_id") == 17)
    down = next(t for t in txs if t.get("transaction_id") == 18)
    require(up.get("direction") == "up" and down.get("direction") == "down", "wrong transition pair")

    def event(t, kind):
        return [e for e in t["events"] if e.get("event") == kind]

    def attrs(e):
        return dict(re.findall(r"([A-Za-z0-9_]+)=([^ ]+)", e.get("record", "")))

    for t, expected_id, expected_header, expected_a6 in (
        (up, 48, "090045fa", "02ba1a"), (down, 49, "090045fa", "02ba1a")
    ):
        d = event(t, "ESP_PARAM_DISPATCH")
        require(len(d) == 1, "expected one selector dispatch per transition")
        d = attrs(d[0])
        require(d.get("dispatch") == str(expected_id), "dispatch id mismatch")
        require(d.get("a3") == "02b754" and d.get("a3p8") == expected_header, "descriptor mismatch")
        require(d.get("selector") == "09" and d.get("table_target") == "fff97a0a", "selector target mismatch")
        require(d.get("a6") == expected_a6, "context mismatch")

    def regs(t):
        out = []
        for e in t["events"]:
            if e.get("event") == "ESP_PARAM_REGISTER_COMMIT":
                x = attrs(e)
                out.append((x["reg"], x["old"], x["new"]))
        return out

    require(regs(up) == [("71", "220000", "230000"), ("72", "de0000", "dd0000")], "up write sequence mismatch")
    require(regs(down) == [("71", "230000", "220000"), ("72", "dd0000", "de0000")], "down restore mismatch")
    for t, expected in ((up, {"71": ("06", "230000"), "72": ("07", "dd0000")}),
                        (down, {"71": ("06", "220000"), "72": ("07", "de0000")})):
        uses = {attrs(e)["reg"]: attrs(e) for e in event(t, "ESP_PARAM_DSP_USE")}
        require(set(uses) == set(expected), "DSP-use register set mismatch")
        for reg, (pc, value) in expected.items():
            e = uses[reg]
            require(e.get("dsp_pc") == pc and e.get("used_value") == value and e.get("value_match") == "1",
                    f"DSP-use mismatch for GPR {reg}")

    discovery = json.loads(args.discovery.read_text())
    slot = next(s for s in discovery["slots"] if s.get("slot") == 14)
    field = next(f for f in slot["fields"] if f.get("label") == "DECAY DEFINITION")
    idle = field["matched_idle_trace_activity"]
    require(idle["ESP_PARAM_HOST_REQUEST"] == 0 and idle["ESP_PARAM_REGISTER_COMMIT"] == 0
            and idle["ESP_PARAM_DSP_USE"] == 0, "idle baseline is not zero")
    require(a["dispatch"]["operation_body_sha256"] == BODY_SHA, "artifact body hash mismatch")
    require(a["dispatch"]["target_capture"]["descriptor_record_sha256"] == RECORD_SHA,
            "artifact descriptor hash mismatch")
    print("PASS: ROOM selector09 CPU-visible body hash, dispatch, writes, DSP use, reverse restore, idle baseline")
    print("LIMIT: one ROM-14 Variation-1 operation record; no formula or cross-effect generalization")


if __name__ == "__main__":
    main()
