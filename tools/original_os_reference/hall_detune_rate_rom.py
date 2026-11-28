#!/usr/bin/env python3
"""Local-ROM oracle for the HALL Variation 1 selector-0B rate lookup.

The query key is the captured 0..99 display index. Direct raw-byte alignment
is evidenced only for raw 0x1A/0x1B at indices 26/27.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OBSERVATIONS = ROOT / "docs/firmware_parameter_engine/HALL_DETUNE_REFERENCE_TABLES_V1.json"
DEFAULT_ROM_DIR = Path("/home/gamer/OpenASR-run/roms/asr10booth")
TABLE_CPU_ADDRESS = 0xFFF856D6
TABLE_IMAGE_BASE = 0xFFF80000
TABLE_IMAGE_OFFSET = TABLE_CPU_ADDRESS - TABLE_IMAGE_BASE
TABLE_ENTRY_COUNT = 100
TABLE_LENGTH = TABLE_ENTRY_COUNT * 2
EXPECTED_OBSERVATION_SHA256 = "0467832be6f0ea5250b1d6158b0a62e0268131bd8fdc9b95750f2704a79762a3"
EXPECTED_TABLE_SHA256 = "d0e783c5da7e386371220942f237b36235825783fb10dae456bdb114554f5d90"
EXPECTED_ROM_CHIPS = {
    "asr-648c-lo-1.5b.bin": "94312f142db5b307bf31fbcc9b46e54197460f691596465d24870aa579a892fc",
    "asr-65e0-hi-1.5b.bin": "d3f4863d74b44e85de69432e1618dc9b1df7dcdefe7c79f81af2b7990e0e16eb",
}


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def load_rom_table(rom_dir: Path = DEFAULT_ROM_DIR) -> tuple[int, ...]:
    """Verify local OS ROM chips and extract 100 big-endian words, no payload."""
    chips = {}
    for filename, expected in EXPECTED_ROM_CHIPS.items():
        payload = (rom_dir / filename).read_bytes()
        if sha256(payload) != expected:
            raise ValueError(f"original OS ROM chip hash mismatch: {filename}")
        chips[filename] = payload
    low = chips["asr-648c-lo-1.5b.bin"]
    high = chips["asr-65e0-hi-1.5b.bin"]
    if len(low) != len(high):
        raise ValueError("original OS ROM chip lengths differ")
    image = bytes(value for pair in zip(high, low) for value in pair)
    table_bytes = image[TABLE_IMAGE_OFFSET:TABLE_IMAGE_OFFSET + TABLE_LENGTH]
    if len(table_bytes) != TABLE_LENGTH or sha256(table_bytes) != EXPECTED_TABLE_SHA256:
        raise ValueError("selector-0B ROM table slice hash mismatch")
    return tuple(int.from_bytes(table_bytes[i:i + 2], "big")
                 for i in range(0, TABLE_LENGTH, 2))


def validate_capture(table: tuple[int, ...]) -> dict:
    if sha256(OBSERVATIONS.read_bytes()) != EXPECTED_OBSERVATION_SHA256:
        raise ValueError("captured DETUNE observation artifact hash mismatch")
    doc = json.loads(OBSERVATIONS.read_text())
    observed = tuple(int(value, 16)
                     for value in doc["selector_0b"]["captured_gpr6a_by_display_index"])
    if len(observed) != TABLE_ENTRY_COUNT or len(table) != TABLE_ENTRY_COUNT:
        raise ValueError("expected 100 OS rate table entries and 100 captured outputs")
    mismatches = [(index, rom_value, observed[index])
                  for index, rom_value in enumerate(table)
                  if rom_value != observed[index]]
    if mismatches:
        raise ValueError(f"ROM table differs from captured GPR6A map: {mismatches[:5]}")
    anchors = {int(raw, 16): int(value, 16)
               for raw, value in doc["selector_0b"]["direct_raw_checks"].items()}
    for raw, value in anchors.items():
        if raw not in (0x1A, 0x1B):
            raise ValueError("unexpected direct raw alignment claim in source artifact")
        if table[raw] != value:
            raise ValueError(f"direct selector-0B raw anchor 0x{raw:02X} disagrees with ROM table")
    return {"table_entries": len(table), "captured_outputs_matched": len(observed),
            "direct_raw_anchors": {f"0x{raw:02X}": f"0x{value:04X}"
                                   for raw, value in sorted(anchors.items())}}


def rate_value_for_display_index(index: int, table: tuple[int, ...]) -> int:
    """Return the ROM word for an observed displayed sweep index, not a raw byte."""
    if not isinstance(index, int) or not 0 <= index < TABLE_ENTRY_COUNT:
        raise ValueError("display index must be an integer in 0..99")
    if len(table) != TABLE_ENTRY_COUNT:
        raise ValueError("expected the verified 100-word selector-0B table")
    return table[index]


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom-dir", type=Path, default=DEFAULT_ROM_DIR)
    parser.add_argument("--index", type=int, help="captured display index 0..99")
    parser.add_argument("--validate", action="store_true",
                        help="compare all 100 ROM outputs to the captured map")
    args = parser.parse_args()
    table = load_rom_table(args.rom_dir)
    if args.validate:
        print("PASS:", json.dumps(validate_capture(table), sort_keys=True))
    if args.index is not None:
        value = rate_value_for_display_index(args.index, table)
        print(json.dumps({"selector": "0B", "display_index": args.index,
                          "gpr": "6A", "value16": f"0x{value:04X}",
                          "classification": "original OS ROM table result; raw alignment directly checked only at 26 and 27"}))
    if args.index is None and not args.validate:
        parser.error("specify --index and/or --validate")


if __name__ == "__main__":
    main()
