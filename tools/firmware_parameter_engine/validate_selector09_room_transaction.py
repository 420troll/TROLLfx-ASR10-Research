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


def sha(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def require(ok: bool, message: str) -> None:
    if not ok:
        raise SystemExit(f"FAIL: {message}")


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--transactions", required=True, type=Path)
    ap.add_argument("--discovery", required=True, type=Path)
    args = ap.parse_args()
    a = json.loads(ARTIFACT.read_text())
    p = a["provenance"]
    require(sha(args.transactions) == p["transaction_file_sha256"], "transaction source hash mismatch")
    require(sha(args.discovery) == p["compact_discovery_sha256"], "discovery source hash mismatch")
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
    require(a["dispatch"]["operation_body_sha256"] is None, "do not claim unavailable body hash")
    print("PASS: ROOM selector09 dispatch, paired writes, first DSP use, reverse restore, and idle baseline match")
    print("LIMIT: full operation-body bytes/hash are unavailable from these retained files")


if __name__ == "__main__":
    main()
