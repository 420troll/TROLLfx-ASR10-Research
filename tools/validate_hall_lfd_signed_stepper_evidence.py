#!/usr/bin/env python3
"""Validate the sanitized HALL LFD signed-stepper evidence against local captures."""
import hashlib
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
ARTIFACT = ROOT / "docs/hall_interaction_recovery/HALL_LFD_SIGNED_STEPPER_FORMATTER_GAP_V1.json"


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> None:
    item = json.loads(ARTIFACT.read_text())
    assert item["finding"]["raw_domain_representation"] == "signed 8-bit byte"
    assert item["finding"]["display_conversion"] == "unresolved"
    assert item["finding"]["formula_or_lookup_delivered"] is False
    assert item["parameter"]["raw_address"] == "0x02A6EE"

    evidence = item["direct_evidence"]
    snap = Path(evidence["private_ram_snapshot"]["path"])
    trace = Path(evidence["private_instruction_trace"]["path"])
    table = ROOT / "docs/hall_interaction_recovery/HALL_LFD_DISPLAY_RAW_OBSERVATION_TABLE_V1.json"
    for path, key in ((snap, "private_ram_snapshot"), (trace, "private_instruction_trace")):
        if not path.is_file():
            raise SystemExit(f"missing local private evidence: {path}")
        assert sha256(path) == evidence[key]["sha256"], f"hash mismatch: {path}"
    assert sha256(table) == evidence["directional_mapping_table"]["sha256"]

    image = snap.read_bytes()
    pc = 0x0050D8
    assert image[pc:pc + 4] == bytes.fromhex("52166006")
    log = trace.read_text(errors="replace")
    assert "pc=0050d8" in log and "d=0000a4d2:ffffff80:0000007f" in log
    assert "pc=0050d8 address=02a6ee size=1 before=00000007 after=00000008" in log

    mapping = json.loads(table.read_text())
    assert mapping["parameter"]["storage_width_bits"] == 8
    assert mapping["coverage"]["display_values_observed"] == 199
    assert mapping["coverage"]["display_values_with_multiple_raw_codes_across_directions"] == 53
    minus97 = next(row for row in mapping["display_to_raw"] if row["display"] == -97)
    assert "0x83" in minus97["up_arrival_raw_hex"]
    assert "0x84" in minus97["down_arrival_raw_hex"]
    print("PASS: hashes, signed-bound snapshot, captured raw increment, and directional duplicate evidence")
    print("LIMIT: display conversion routine/table remains unlocated; no formula is validated")


if __name__ == "__main__":
    main()
