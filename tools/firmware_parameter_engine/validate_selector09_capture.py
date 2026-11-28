#!/usr/bin/env python3
"""Verify the bounded private selector-09 trace/RAM evidence without exposing payloads."""
from __future__ import annotations

import argparse
import hashlib
from pathlib import Path


LOG_SHA = "e1ef6bfaec946a58f4e3b3d14edbe805c3941bd9ca969e361fb6b57ea0f36c03"
RAM_SHA = "5c5d99633d32f92d4655fcf16941550162b67c209310767a11923aa7537ef089"
TAIL_SHA = "73afdee83d93575b978c4e8429a05021baaef07204974625996ef0259509fb5f"
BODY_SHA = "d388aa32689e39252dd6b0b1a48554df643ed81026cbe25b8f920db458c9d01b"


def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--log", type=Path, required=True)
    ap.add_argument("--ram", type=Path, required=True)
    a = ap.parse_args()
    log, ram = a.log.read_bytes(), a.ram.read_bytes()
    assert sha(log) == LOG_SHA, "capture log hash mismatch"
    assert sha(ram) == RAM_SHA, "capture RAM hash mismatch"
    assert len(ram) == 16 * 1024 * 1024, "unexpected RAM dump size"
    tail = ram[0x2A586:0x2A58A]
    body = ram[0x2A6FE:0x2A75A]
    assert sha(tail) == TAIL_SHA, "selector tail bytes mismatch"
    assert sha(body) == BODY_SHA, "downstream operation bytes mismatch"
    text = log.decode("utf-8", errors="replace")
    required = (
        "ESP_PARAM_DISPATCH group=8 dispatch=111 cycles=684395594",
        "selector=09 table_target=fff97a0a",
        "ESP_PARAM_HANDLER group=8 dispatch=111 cycles=684395694 pc=fff97a0a",
        "ESP_PARAM_HOST_REQUEST group=8 dispatch=111 event=12020 cycles=684396548",
        "source=A0_GPR reg=06 before=400000 requested=fc0000",
        "ESP_PARAM_REGISTER_COMMIT group=8 dispatch=111 event=12020",
        "ESP_PARAM_DSP_USE group=8 dispatch=111 commit_event=12020",
        "cycles=684397016 frame=1393430 dsp_pc=06 reg=06",
        "commit_value=fc0000 used_value=fc0000 value_match=1",
    )
    for token in required:
        assert token in text, f"missing trace evidence: {token}"
    print("PASS selector09 bounded dispatch/body/output/DSP-use integrity")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
