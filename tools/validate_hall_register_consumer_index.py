#!/usr/bin/env python3
"""Validate the HALL register-consumer index and all commit/hash pointers."""
import hashlib
import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
INDEX_PATH = ROOT / "docs/hall_interaction_recovery/HALL_REGISTER_CONSUMER_INDEX_V1.json"
LISTING = Path("/home/gamer/research/private-results/asr10-hall-es5510-pipeline-map/hall-program-private.lst")
LISTING_SHA = "569ff6c8f77e9ec5695bf64d956c7d86a6bb67339b3dbeec79bea2c12f0ef374"


def fail(message):
    raise SystemExit(f"FAIL: {message}")


def sha(data):
    return hashlib.sha256(data).hexdigest()


def normalize(value):
    return " ".join(value.lower().split())


def committed_blob(commit, relpath):
    try:
        return subprocess.check_output(["git", "show", f"{commit}:{relpath}"], cwd=ROOT, stderr=subprocess.DEVNULL)
    except subprocess.CalledProcessError:
        fail(f"commit {commit} does not contain {relpath}")


index = json.loads(INDEX_PATH.read_text())
if index.get("schema") != "trollfx.asr10.hall_register_consumer_index.v1":
    fail("unexpected schema")
expected_families = {
    "DECAY_LOW_FREQ_DECAY": ["0x6E", "0x5B", "0x03", "0x04", "0x05"],
    "HI_FREQ_DAMPING": ["0x6C", "0x6D"],
    "DIFFUSION": ["0x07", "0x09", "0x0A", "0x0B", "0x0C", "0x14"],
    "HI_FREQ_BANDWIDTH": ["0x02", "0x00"],
    "DETUNE_RATE_AND_AMOUNT": ["0x6A", "0x68"],
    "PRE_DELAY_TIME": ["0x01", "0x08"],
    "OS_SELECTOR_02_WRITES_DSP_GPRS_7C_7D": ["0x7D", "0x7C"]
}
if set(index["families"]) != set(expected_families):
    fail("family keys differ from the required register index")
for family, regs in expected_families.items():
    if [row["gpr"] for row in index["families"][family]["registers"]] != regs:
        fail(f"register membership/order mismatch for {family}")

# Every artifact pointer must refer to a file whose committed bytes match its hash.
for label, ref in index["artifact_commits"].items():
    blob = committed_blob(ref["commit"], ref["path"])
    if sha(blob) != ref["sha256"]:
        fail(f"artifact pointer mismatch for {label}: committed blob SHA {sha(blob)}")
    current = ROOT / ref["path"]
    if not current.is_file() or sha(current.read_bytes()) != ref["sha256"]:
        fail(f"current artifact differs from pinned bytes for {label}")

if not LISTING.is_file() or sha(LISTING.read_bytes()) != LISTING_SHA:
    fail("private decoded listing missing or hash changed")
listing = {}
for line in LISTING.read_text(errors="replace").splitlines():
    if len(line) >= 3 and line[2] == ":":
        listing[line[:2].lower()] = line.lower()

# Verify each explicitly listed operation against the decoded instruction at its PC.
for family, group in index["families"].items():
    for reg in group["registers"]:
        gpr = int(reg["gpr"], 16)
        for consumer in reg.get("pc_consumers", []):
            pc = consumer["pc"].lower().removeprefix("0x")
            line = listing.get(pc)
            if line is None:
                fail(f"{family} GPR {reg['gpr']} consumer PC {pc} is not active")
            if normalize(consumer["op"]) not in normalize(line):
                fail(f"{family} operation at PC {pc} differs from listing: {consumer['op']}")
        implicit = reg.get("implicit_offset_pc")
        if implicit:
            pc = implicit.lower().removeprefix("0x")
            if gpr != int(pc, 16):
                fail(f"implicit offset mismatch for {family} GPR {reg['gpr']} at PC {pc}")
            line = listing.get(pc, "")
            mode = " ".join(reg.get("RAM_mode", "").lower().split())
            if not line or (mode and mode not in line):
                fail(f"implicit RAM offset slot/mode missing for {family} at PC {pc}")
            arrival = reg.get("DIL_arrival_consumer")
            if arrival:
                apc = arrival["pc"].lower().removeprefix("0x")
                if normalize(arrival["op"]) not in normalize(listing.get(apc, "")):
                    fail(f"DIL arrival consumer differs at PC {apc} for {family}")

# Confirm that parameter family groupings remain anchored to the exact source artifact schemas.
decay = json.loads((ROOT / "docs/hall_interaction_recovery/HALL_DECAY_LFD_GPR_CONSUMERS_V1.json").read_text())
if list(decay["consumers"].keys()) != ["0x6E", "0x5B", "0x03", "0x04", "0x05"]:
    fail("DECAY/LFD source register order changed")
diffusion = json.loads((ROOT / "docs/hall_interaction_recovery/HALL_DIFFUSION_DISPATCH_50_TO_51_V1.json").read_text())
if [r["gpr"] for r in diffusion["matched_run"]["edit"]["ordered_gpr_writes"]] != ["0x07", "0x09", "0x0A", "0x0B", "0x0C", "0x14"]:
    fail("selector-06 DIFFUSION write order changed")
bw = json.loads((ROOT / "docs/hall_interaction_recovery/HALL_BANDWIDTH_DISPATCH_50_TO_51_V1.json").read_text())
if [r["gpr"] for r in bw["matched_run"]["edit"]["ordered_gpr_writes"]] != ["0x02", "0x00"]:
    fail("selector-0A bandwidth write order changed")

print("PASS: all linked commit/hash pointers and indexed consumers match the decoded 89-slot listing")
print("LIMIT: the index reports evidence topology and correlation limits; it does not validate parameter formulas or acoustic semantics")
