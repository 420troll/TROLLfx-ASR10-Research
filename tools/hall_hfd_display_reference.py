#!/usr/bin/env python3
"""Evidence-bounded HALL HFD display lookup backed by the local OS ROM.

This checks the ROM table against the captured 100-display/128-state HFD
register-pair map. It does not claim that the HFD formatter caller was traced.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MAP = ROOT / "docs/hall_interaction_recovery/HALL_HFD_REGISTER_PAIR_MAP_V1.json"
DISPATCH = ROOT / "docs/hall_interaction_recovery/HFD_DISPATCH_TRACE_V1.json"
DESCRIPTORS = ROOT / "docs/hall_interaction_recovery/HALL_FXESP_DESCRIPTOR_CROSSWALK_V1.json"
REPORT = ROOT / "docs/hall_interaction_recovery/HALL_HFD_ROM_DISPLAY_LOOKUP_CANDIDATE_V1.json"
ROM_DIR = Path("/home/gamer/OpenASR-run/roms/asr10booth")
TABLE_OFFSET = 0x25A9
TABLE_LENGTH = 128
TABLE_SHA256 = "a17d37574b143a0bfd771798ff0d8ce41eaea93c6fa014933219329cf5533d99"
INPUT_HASHES = {
    MAP.name: "4a8dce17a7c584ecf67491cd36333dfc1d985f7d7cae315e2728d0c0cb1f4841",
    DISPATCH.name: "c098be50ef007c188bf8e201f04b2ebb3507b44ee049a655f4867fa38ae6a78c",
    DESCRIPTORS.name: "b137c08a09590328ad7c23a02ea55a0b671bfc18500afb83bca36c4330e96e32",
}
ROM_HASHES = {
    "asr-648c-lo-1.5b.bin": "94312f142db5b307bf31fbcc9b46e54197460f691596465d24870aa579a892fc",
    "asr-65e0-hi-1.5b.bin": "d3f4863d74b44e85de69432e1618dc9b1df7dcdefe7c79f81af2b7990e0e16eb",
}


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def load_table(rom_dir: Path = ROM_DIR) -> bytes:
    chips = {}
    for name, expected in ROM_HASHES.items():
        data = (rom_dir / name).read_bytes()
        if sha256(data) != expected:
            raise ValueError(f"OS ROM chip hash mismatch: {name}")
        chips[name] = data
    low = chips["asr-648c-lo-1.5b.bin"]
    high = chips["asr-65e0-hi-1.5b.bin"]
    if len(low) != len(high):
        raise ValueError("OS ROM chip lengths differ")
    image = bytes(value for pair in zip(high, low) for value in pair)
    table = image[TABLE_OFFSET:TABLE_OFFSET + TABLE_LENGTH]
    if len(table) != TABLE_LENGTH or sha256(table) != TABLE_SHA256:
        raise ValueError("HFD ROM table hash mismatch")
    return table


def display_for_raw(raw: int, table: bytes) -> int:
    """Return the ROM lookup byte for an unsigned 7-bit state code."""
    if not 0 <= raw <= 0x7F:
        raise ValueError("HFD state code must be in the captured 0..127 domain")
    if len(table) != TABLE_LENGTH:
        raise ValueError("expected the verified 128-byte HFD table")
    return table[raw]


def validate_evidence(table: bytes) -> dict:
    mapping = json.loads(MAP.read_text())
    dispatch = json.loads(DISPATCH.read_text())
    descriptors = json.loads(DESCRIPTORS.read_text())
    if mapping["scope"]["parameter"] != "HI FREQ DAMPING":
        raise ValueError("unexpected parameter in HFD mapping artifact")
    if mapping["scope"]["display_range"] != [0, 99] or mapping["scope"]["pair_state_domain"] != [0, 127]:
        raise ValueError("unexpected HFD captured domain")
    arrivals = 0
    states = set()
    for row in mapping["display_to_pair_states"]:
        for direction in ("up_pair_state_codes", "down_pair_state_codes"):
            for encoded in row[direction]:
                states.add(encoded)
                arrivals += 1
                actual = display_for_raw(encoded, table)
                if actual != row["display"]:
                    raise ValueError(f"state {encoded} maps to {actual}, expected {row['display']}")
    if arrivals != 198 or states != set(range(128)) or len(mapping["display_to_pair_states"]) != 100:
        raise ValueError("HFD directional map coverage does not match reviewed evidence")

    hfd = next(row for row in descriptors["hall_rom01_var1_descriptors"]
               if row["parameter_id"] == "hi_freq_damping")
    desc = hfd["descriptor"]
    if (desc["fx_param_type"]["code"] != "02" or
            desc["fx_param_type"]["name"] != "ParmNumeric99" or
            desc["fx_param_var_offset"] != "0006" or
            desc["a3_address"] != "02a4f6"):
        raise ValueError("HFD descriptor no longer matches the recorded numeric parameter")

    calls = [x for x in dispatch["operation_dispatches"] if x["selector_byte"] == "0x0A"
             and x["a3"] == "0x02A4F6"]
    if len(calls) != 1 or calls[0]["a6_state_address"] != "0x02A6F0":
        raise ValueError("expected one captured HFD selector-0A state address at 0x02A6F0")
    if calls[0]["a6_following_8_bytes"][0] != "28":
        raise ValueError("captured HFD state byte is no longer 0x28")
    writes = [x for x in dispatch["relevant_host_write_events_30_0_to_30_6s"]
              if x.get("gpr") in ("0x6C", "0x6D") and x.get("caller_pc") == "0xFFF97694"]
    values = [(x["gpr"], x["value"]) for x in writes]
    required = [("0x6D", "0x280000"), ("0x6C", "0x57FFFF"),
                ("0x6D", "0x290000"), ("0x6C", "0x56FFFF")]
    # Match the ordered edit writes, ignoring initial zero-valued setup events.
    edit_values = [pair for pair in values if pair[1] in {"0x280000", "0x57FFFF", "0x290000", "0x56FFFF"}]
    if edit_values != required:
        raise ValueError(f"HFD edit register sequence mismatch: {edit_values}")
    if display_for_raw(0x28, table) != 31 or display_for_raw(0x29, table) != 32:
        raise ValueError("the captured 31→32 raw-state anchor does not match the ROM table")
    return {"directional_arrivals": arrivals, "distinct_states": len(states),
            "display_values": len(mapping["display_to_pair_states"]),
            "anchor": {"raw_0x28_display": 31, "raw_0x29_display": 32}}


def validate_input_hashes() -> None:
    for path in (MAP, DISPATCH, DESCRIPTORS):
        expected = INPUT_HASHES[path.name]
        if expected.startswith("PLACEHOLDER"):
            raise ValueError(f"unbound evidence hash for {path.name}")
        if sha256(path.read_bytes()) != expected:
            raise ValueError(f"evidence artifact hash mismatch: {path.name}")
    report = json.loads(REPORT.read_text())
    expected_tool = report["provenance"]["reference_tool_sha256"]
    if sha256(Path(__file__).read_bytes()) != expected_tool:
        raise ValueError("reference tool hash does not match the candidate evidence report")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--rom-dir", type=Path, default=ROM_DIR)
    ap.add_argument("--raw", type=lambda value: int(value, 0))
    ap.add_argument("--validate", action="store_true")
    args = ap.parse_args()
    validate_input_hashes()
    table = load_table(args.rom_dir)
    if args.validate:
        print("PASS:", json.dumps(validate_evidence(table), sort_keys=True))
    if args.raw is not None:
        print(f"raw=0x{args.raw:02X} table_display={display_for_raw(args.raw, table)}")
    if args.raw is None and not args.validate:
        ap.error("specify --raw and/or --validate")


if __name__ == "__main__":
    main()
