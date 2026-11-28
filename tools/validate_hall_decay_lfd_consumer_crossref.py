#!/usr/bin/env python3
"""Validate the sanitized DECAY/LFD microprogram cross-reference against evidence."""
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DOC = ROOT / "docs/hall_interaction_recovery"
REPORT = DOC / "HALL_DECAY_LFD_GPR_CONSUMERS_V1.json"


def fail(message):
    raise SystemExit(f"FAIL: {message}")


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def bound_file(path_text, expected):
    path = Path(path_text)
    if not path.is_file():
        fail(f"missing evidence file: {path}")
    actual = sha(path)
    if actual != expected:
        fail(f"hash mismatch for {path}: {actual}")
    return path


report = json.loads(REPORT.read_text())
prov = report["provenance"]
listing_path = bound_file(prov["listing_path"], prov["listing_sha256"])
audit_path = bound_file(prov["schedule_audit_path"], prov["schedule_audit_sha256"])
model_path = ROOT / prov["local_es5510_model"]
bound_file(str(model_path), prov["local_es5510_model_sha256"])
joint_path = bound_file(str(DOC / prov["joint_os_evidence"]), prov["joint_os_evidence_sha256"])
grid_path = bound_file(str(DOC / prov["additional_six_run_grid"]), prov["additional_six_run_grid_sha256"])

listing = {}
for line in listing_path.read_text(errors="replace").splitlines():
    if len(line) >= 3 and line[:2].lower() in {f"{i:02x}" for i in range(0x59)} and line[2] == ":":
        listing[line[:2].lower()] = line.lower()

expected = {
    "1f": "mac+ g6e*g64 -> +dol", "4c": "mac+ g6e*g61 -> +dol",
    "20": "mac+ g5b*g65 -> +dol", "4d": "mac+ g5b*g62 -> +dol",
    "11": "mac+ g5d*g03 -> g5d", "1b": "mac+ g5d*g03 -> g5d",
    "2e": "mac+ g5d*g03 -> g5d", "48": "mac+ g5d*g03 -> g5d",
    "10": "mac+ dil*g04 -> zero+dol", "1a": "mac+ dil*g04 -> zero+dol",
    "2d": "mac+ dil*g04 -> zero+dol", "47": "mac+ dil*g04 -> zero+dol",
    "0f": "mac dil*g05 -> zero", "19": "mac dil*g05 -> zero",
    "2c": "mac dil*g05 -> zero", "46": "mac dil*g05 -> zero",
    "2b": "mac+ g65*g36 -> g65", "58": "mac+ g62*g36 -> g62"
}
for pc, token in expected.items():
    if pc not in listing or token not in listing[pc]:
        fail(f"listing instruction mismatch at PC {pc}: expected `{token}`")
for pc in ("03", "04", "05"):
    if "dumpd" not in listing.get(pc, ""):
        fail(f"implicit offset RAM operation missing at PC {pc}")

audit = json.loads(audit_path.read_text())
dil_requests = {row["consumer_pc"].lower(): row["request_pc_two_slots_prior"].lower()
                for row in audit["whole_schedule_dil_consumers"]}
for consumer, request in {
    "0f": "0d", "10": "0e", "19": "17", "1a": "18",
    "2c": "2a", "2d": "2b", "46": "44", "47": "45",
    "28": "26", "55": "53"
}.items():
    if dil_requests.get("0x" + consumer) != "0x" + request:
        fail(f"DIL pipeline edge missing: request PC {request} -> consumer PC {consumer}")

joint = json.loads(joint_path.read_text())
joint_grid = joint["joint_decay_lfd_grid"]
if joint_grid["register_order"] != ["0x6E", "0x5B", "0x03", "0x04", "0x05"]:
    fail("joint OS write group order differs from report")
grid_v2 = json.loads(grid_path.read_text())
cases = grid_v2.get("captures", grid_v2.get("runs", grid_v2.get("cases", [])))
if len(cases) != 6:
    fail(f"expected six documented DECAY/LFD follow-up probes, found {len(cases)}")

print("PASS: bound listing, schedule audit, model, OS evidence, consumer instructions, DIL edges, and five-register transaction order")
print("LIMIT: provenance/dataflow references only; no coefficient formula or musical parameter interpretation")
