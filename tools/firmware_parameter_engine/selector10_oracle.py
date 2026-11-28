#!/usr/bin/env python3
"""Query the local OS 3.53 selector-10 ROM table without exporting it."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path


EXPECTED_ROM_SHA256 = "fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf"
EXPECTED_TABLE_SHA256 = "51b710b77d325ef283b7347367dfeef5187894e2406bd5e15883f48ac1696ce8"
IMAGE_BASE = 0xFFF80000
TABLE_ADDRESS = 0xFFFBA902
TABLE_OFFSET = TABLE_ADDRESS - IMAGE_BASE
TABLE_SIZE = 512
CAPTURED = {
    0x6E: {"table_word": 0x4E79, "gpr": 0x89, "output": 0x4E7900},
    0x60: {"table_word": 0x3472, "gpr": 0x8F, "output": 0x347200},
    0x2A: {"table_word": 0x05E2, "gpr": 0x99, "output": 0x05E200},
}


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def lookup(image: bytes, raw: int) -> tuple[int, int]:
    """Return (big-endian table word, 24-bit word shifted left by eight)."""
    if not 0 <= raw <= 0xFF:
        raise ValueError("raw input must be one unsigned byte (0..255)")
    offset = TABLE_OFFSET + 2 * raw
    word = int.from_bytes(image[offset:offset + 2], "big")
    return word, (word << 8) & 0xFFFFFF


def load_verified(path: Path, supplied_hash: str) -> bytes:
    expected = supplied_hash.lower().removeprefix("sha256:")
    if expected != EXPECTED_ROM_SHA256:
        raise ValueError(f"supplied expected hash must be the verified OS image hash {EXPECTED_ROM_SHA256}")
    image = path.read_bytes()
    actual = sha256(image)
    if actual != expected:
        raise ValueError(f"ROM SHA-256 mismatch: got {actual}, expected {expected}")
    table = image[TABLE_OFFSET:TABLE_OFFSET + TABLE_SIZE]
    if len(table) != TABLE_SIZE or sha256(table) != EXPECTED_TABLE_SHA256:
        raise ValueError("selector-10 table range/hash mismatch")
    return image


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--boot-rom", type=Path, required=True, help="local private interleaved OS 3.53 image")
    ap.add_argument("--sha256", required=True, help="expected OS image SHA-256; must match the pinned verified image")
    ap.add_argument("--raw", help="unsigned raw byte, e.g. 0x6e")
    ap.add_argument("--destination-gpr", help="optional streamed GPR byte, e.g. 0x89")
    ap.add_argument("--verify-captures", action="store_true", help="check captured raw 6E/60/2A examples against this image")
    a = ap.parse_args()
    if not a.raw and not a.verify_captures:
        ap.error("provide --raw or --verify-captures")
    try:
        image = load_verified(a.boot_rom, a.sha256)
        results = []
        raws = list(CAPTURED) if a.verify_captures else [int(a.raw, 0)]
        for raw in raws:
            word, output = lookup(image, raw)
            row = {"raw": f"0x{raw:02X}", "table_address": f"0x{TABLE_ADDRESS + raw * 2:08X}",
                   "table_word": f"0x{word:04X}", "operation_output": f"0x{output:06X}"}
            if raw in CAPTURED:
                row["captured_destination_gpr"] = f"0x{CAPTURED[raw]['gpr']:02X}"
                if word != CAPTURED[raw]["table_word"] or output != CAPTURED[raw]["output"]:
                    raise ValueError(f"captured example mismatch for raw 0x{raw:02X}")
                row["captured_runtime_match"] = True
            if a.destination_gpr and not a.verify_captures:
                row["destination_gpr"] = f"0x{int(a.destination_gpr, 0):02X}"
            results.append(row)
        print(json.dumps({"rom_sha256": EXPECTED_ROM_SHA256, "table_sha256": EXPECTED_TABLE_SHA256,
                          "formula": "uint16_be(table[2*raw]) << 8", "results": results}, indent=2))
    except (OSError, ValueError) as e:
        ap.error(str(e))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
