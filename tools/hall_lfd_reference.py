#!/usr/bin/env python3
"""Local original-OS HALL LFD display reference; ROM data stays outside Git."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
ARTIFACT = ROOT / "docs/hall_interaction_recovery/HALL_LFD_SIGNED_DISPLAY_CONVERTER_V1.json"
TABLE_OBSERVATIONS = ROOT / "docs/hall_interaction_recovery/HALL_LFD_DISPLAY_RAW_OBSERVATION_TABLE_V1.json"
DEFAULT_ROM_DIR = Path("/home/gamer/OpenASR-run/roms/asr10booth")
TABLE_OFFSET = 0x25A9
TABLE_LENGTH = 129
EXPECTED_TABLE_SHA256 = "6f882f04dc5d38461e83c854aaf392b6d8805d7b6780061c96c8ae20fe0ed250"


def sha256(blob: bytes) -> str:
    return hashlib.sha256(blob).hexdigest()


def load_table(directory: Path) -> bytes:
    low_path = directory / "asr-648c-lo-1.5b.bin"
    high_path = directory / "asr-65e0-hi-1.5b.bin"
    low, high = low_path.read_bytes(), high_path.read_bytes()
    expected = {
        "asr-648c-lo-1.5b.bin": "94312f142db5b307bf31fbcc9b46e54197460f691596465d24870aa579a892fc",
        "asr-65e0-hi-1.5b.bin": "d3f4863d74b44e85de69432e1618dc9b1df7dcdefe7c79f81af2b7990e0e16eb",
    }
    if sha256(low) != expected[low_path.name] or sha256(high) != expected[high_path.name]:
        raise ValueError("local OS ROM chip hash does not match the evidence artifact")
    if len(low) != len(high):
        raise ValueError("OS ROM chips have different lengths")
    interleaved = bytes(value for pair in zip(high, low) for value in pair)
    table = interleaved[TABLE_OFFSET:TABLE_OFFSET + TABLE_LENGTH]
    if len(table) != TABLE_LENGTH or sha256(table) != EXPECTED_TABLE_SHA256:
        raise ValueError("OS lookup table bytes do not match the captured evidence hash")
    return table


def signed_byte(raw: int) -> int:
    if not 0 <= raw <= 0xFF:
        raise ValueError("raw state must be a byte from 0x00 through 0xFF")
    return raw if raw < 0x80 else raw - 0x100


def display_for_raw(raw: int, table: bytes) -> int:
    signed = signed_byte(raw)
    magnitude = abs(signed)
    if magnitude >= len(table):
        raise ValueError(f"magnitude {magnitude} outside recovered ROM table")
    value = table[magnitude]
    return -value if signed < 0 else value


def validate_observations(table: bytes) -> tuple[int, int]:
    doc = json.loads(TABLE_OBSERVATIONS.read_text())
    checked = 0
    distinct_raw: set[int] = set()
    for row in doc["display_to_raw"]:
        for direction in ("up_arrival_raw_hex", "down_arrival_raw_hex"):
            for encoded in row[direction]:
                raw = int(encoded, 16)
                distinct_raw.add(raw)
                actual = display_for_raw(raw, table)
                if actual != row["display"]:
                    raise ValueError(
                        f"raw {encoded} displays {actual}, expected {row['display']} "
                        f"from {direction}"
                    )
                checked += 1
    for start in doc["path_start_states"]:
        raw = int(start["raw_hex"], 16)
        actual = display_for_raw(raw, table)
        if actual != start["display"]:
            raise ValueError(f"path start {start} contradicts table result {actual}")
    return checked, len(distinct_raw)


def validate_captures() -> None:
    evidence = json.loads(ARTIFACT.read_text())
    capture_dir = Path(evidence["provenance"]["private_run_directory"])
    rows = {row["id"]: row for row in evidence["provenance"]["private_runs"]}
    required = {
        "seven_to_eight_up": (
            "TRACEWRITE pc=0050d8 address=02a6ee size=1 before=09 after=0a",
            "TRACEMEM pc=004a50 address=f825b3 size=1 value=08",
            "TRACEWRITE pc=fff8a7aa address=000c84 size=1 before=37 after=38",
        ),
        "nine_to_eight_down": (
            "TRACEWRITE pc=005080 address=02a6ee size=1 before=0c after=0b",
            "TRACEMEM pc=004a50 address=f825b4 size=1 value=08",
            "TRACEWRITE pc=fff8a7aa address=000c84 size=1 before=39 after=38",
        ),
        "minus4_down": (
            "TRACEWRITE pc=005080 address=02a6ee size=1 before=fc after=fb",
            "T 004a34: neg.b",
            "TRACEMEM pc=004a50 address=f825ae size=1 value=04",
            "TRACEWRITE pc=fff8a7aa address=000c84 size=1 before=33 after=34",
        ),
    }
    for run_id, fragments in required.items():
        row = rows[run_id]
        log_path, ram_path = capture_dir / row["log"], capture_dir / row["ram"]
        log_bytes, ram = log_path.read_bytes(), ram_path.read_bytes()
        if sha256(log_bytes) != row["log_sha256"] or sha256(ram) != row["ram_sha256"]:
            raise ValueError(f"private capture hash mismatch for {run_id}")
        log = log_bytes.decode(errors="replace")
        if any(fragment not in log for fragment in fragments):
            raise ValueError(f"missing required OS runtime correlation in {run_id}")
        sign_code = bytes.fromhex(evidence["conversion"]["sign_and_magnitude_routine"]["captured_bytes_hex"])
        lookup_code = bytes.fromhex(evidence["conversion"]["lookup_routine"]["captured_bytes_hex"])
        if ram[0x4A2C:0x4A2C + len(sign_code)] != sign_code:
            raise ValueError(f"captured sign conversion code mismatch in {run_id}")
        if ram[0x4A4A:0x4A4A + len(lookup_code)] != lookup_code:
            raise ValueError(f"captured lookup call code mismatch in {run_id}")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom-dir", type=Path, default=DEFAULT_ROM_DIR)
    parser.add_argument("--raw", type=lambda x: int(x, 0), help="raw LFD byte, e.g. 0xFB")
    parser.add_argument("--validate-observations", action="store_true",
                        help="check all recorded directional arrivals and path starts")
    parser.add_argument("--validate-captures", action="store_true",
                        help="hash-check the private CPU/RAM captures and required runtime correlations")
    args = parser.parse_args()
    table = load_table(args.rom_dir)
    if args.validate_observations:
        checked, distinct = validate_observations(table)
        print(f"PASS: {checked} directional arrivals, {distinct} distinct raw bytes, all path starts match")
    if args.validate_captures:
        validate_captures()
        print("PASS: private capture hashes, executed sign/lookup routines, raw/table/digit correlations")
    if args.raw is not None:
        value = display_for_raw(args.raw, table)
        print(f"raw=0x{args.raw:02X} signed={signed_byte(args.raw):d} display={value:+d}")
    if args.raw is None and not (args.validate_observations or args.validate_captures):
        parser.error("specify --raw and/or a validation option")


if __name__ == "__main__":
    main()
