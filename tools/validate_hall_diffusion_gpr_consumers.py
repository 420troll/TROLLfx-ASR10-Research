#!/usr/bin/env python3
"""Validate HALL DIFFUSION GPR consumer references against pinned artifacts."""
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DOC = ROOT / "docs/hall_interaction_recovery"
REPORT = DOC / "HALL_DIFFUSION_GPR_CONSUMERS_V1.json"


def fail(message):
    raise SystemExit(f"FAIL: {message}")


def bind(path, expected):
    path = Path(path)
    if not path.is_file():
        fail(f"evidence file missing: {path}")
    actual = hashlib.sha256(path.read_bytes()).hexdigest()
    if actual != expected:
        fail(f"evidence hash mismatch for {path}: {actual}")
    return path


report = json.loads(REPORT.read_text())
prov = report["provenance"]
listing_path = bind(prov["listing_path"], prov["listing_sha256"])
audit_path = bind(prov["schedule_audit_path"], prov["schedule_audit_sha256"])
bind(ROOT / prov["es5510_model_path"], prov["es5510_model_sha256"])
dispatch_path = bind(DOC / prov["selector06_dispatch_artifact"], prov["selector06_dispatch_artifact_sha256"])

listing = {}
for line in listing_path.read_text(errors="replace").splitlines():
    if len(line) >= 3 and line[2] == ":":
        pc = line[:2].lower()
        try:
            int(pc, 16)
        except ValueError:
            continue
        listing[pc] = line.lower()

expected = {
    "07": [("21", "mac+ dil*g07 -> zero+dol"), ("4e", "mac+ dil*g07 -> zero+dol")],
    "09": [("23", "mac+ g5d*g09 -> g5d"), ("50", "mac+ g5d*g09 -> g5d")],
    "0a": [("22", "mac dil*g0a -> zero"), ("4f", "mac dil*g0a -> zero")],
    "0b": [("26", "mac+ g5e*g0b -> +dol"), ("53", "mac+ g5e*g0b -> +dol")],
    "0c": [("25", "mac+ g5d*g0c -> +dol"), ("52", "mac+ g5d*g0c -> +dol")],
    "14": [("24", "mac dil*g14 -> zero"), ("51", "mac dil*g14 -> zero")]
}
for gpr, uses in expected.items():
    for pc, token in uses:
        if token not in listing.get(pc, ""):
            fail(f"GPR {gpr} explicit consumer mismatch at PC {pc}: `{token}`")
for pc, mode in {"07": "rdd", "09": "dumpd", "0a": "rdd", "0b": "rdd", "0c": "dumpd", "14": "rdd"}.items():
    if mode not in listing.get(pc, ""):
        fail(f"same-PC RAM operation missing for implicit offset GPR {pc}")
for pc in ("24", "51"):
    if "mov g5e,dil -> g5e" not in listing.get(pc, ""):
        fail(f"g5e DIL producer missing at PC {pc}")

audit = json.loads(audit_path.read_text())
dil_edges = {row["consumer_pc"].lower(): row["request_pc_two_slots_prior"].lower()
             for row in audit["whole_schedule_dil_consumers"]}
for consumer, request in {
    "21": "1f", "22": "20", "24": "22", "4e": "4c", "4f": "4d", "51": "4f"
}.items():
    if dil_edges.get("0x" + consumer) != "0x" + request:
        fail(f"DIL edge missing: request PC {request} -> consumer PC {consumer}")

dispatch = json.loads(dispatch_path.read_text())
if dispatch["scope"]["parameter"] != "DIFFUSION" or dispatch["scope"]["transition"] != "50→51":
    fail("selector-06 artifact does not match the stated DIFFUSION transition")
if dispatch["matched_run"]["edit"]["dispatcher_snapshot"]["selector_byte"] != "0x06":
    fail("selector-06 dispatch not established in the linked evidence")
if dispatch["matched_run"]["edit"]["dispatcher_snapshot"]["handler_table_target"] != "0xFFF97982":
    fail("unexpected selector-06 target")
observed = dispatch["matched_run"]["edit"]["ordered_gpr_writes"]
expected_regs = ["0x07", "0x09", "0x0A", "0x0B", "0x0C", "0x14"]
if [row["gpr"] for row in observed] != expected_regs:
    fail("selector-06 ordered write group differs from cross-reference")
if [row["value"] for row in observed] != ["0x410000", "0xBF0000", "0x5EFDFF", "0x33CC00", "0xCC3400", "0x6B0A2A"]:
    fail("selector-06 write values differ from cross-reference")

print("PASS: hash-bound listing/model/audit, explicit GPR consumers, implicit RAM offsets, DIL edges, and selector-06 write group")
print("LIMIT: validation confirms evidence references only; it does not assign acoustic diffusion semantics")
