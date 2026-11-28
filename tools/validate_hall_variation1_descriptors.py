#!/usr/bin/env python3
"""Validate the sanitized HALL Variation 1 descriptor inventory against local sources."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import sys


ARTIFACT = Path(__file__).resolve().parents[1] / "docs/hall_interaction_recovery/HALL_VARIATION1_DESCRIPTOR_INVENTORY_V1.json"
TYPE_NAMES = {
    0x00: "ParmNumeric127",
    0x02: "ParmNumeric99",
    0x03: "ParmNumeric99s",
    0x17: "ParmNumericW16",
}
HANDLERS = {
    "0x03": "0xFFF9792C",
    "0x05": "0xFFF97922",
    "0x06": "0xFFF97982",
    "0x0A": "0xFFF97A2C",
    "0x0B": "0xFFF97A4E",
    "0x0C": "0xFFF97A66",
    "0x07": "0xFFF979CC",
}


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda: f.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()


def fail(message: str) -> None:
    raise ValueError(message)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--ram", type=Path, help="override private RAM snapshot path")
    parser.add_argument("--catalog", type=Path, help="override local manual-derived catalog path")
    args = parser.parse_args()

    d = json.loads(ARTIFACT.read_text())
    prov = d["provenance"]
    ram_meta = prov["ram_snapshot"]
    ram_path = args.ram or Path(ram_meta["path"])
    catalog_meta = prov["manual_derived_catalog"]
    catalog_path = args.catalog or Path(catalog_meta["path"])
    if sha256(ram_path) != ram_meta["sha256"]:
        fail(f"RAM snapshot SHA-256 mismatch: {ram_path}")
    if sha256(catalog_path) != catalog_meta["sha256"]:
        fail(f"catalog SHA-256 mismatch: {catalog_path}")
    ram = ram_path.read_bytes()
    if len(ram) != 1 << 24:
        fail(f"expected direct 24-bit 16 MiB RAM image; got {len(ram)} bytes")

    a1 = int(d["scope"]["a1"], 16)
    fxsize = int.from_bytes(ram[a1 + 34 : a1 + 38], "big")
    if fxsize != 0x67A:
        fail(f"unexpected FxSize at A1+34: {fxsize:#x}")
    fxucode = int.from_bytes(ram[a1 + 38 : a1 + 40], "big")
    if fxucode != 0x322:
        fail(f"unexpected FxUcode at A1+38: {fxucode:#x}")
    var1_offset = int.from_bytes(ram[a1 + 46 : a1 + 48], "big")
    var1 = a1 + var1_offset
    if var1 != int(d["scope"]["var1_base"], 16):
        fail(f"FxVar1 base mismatch: {var1:#x}")

    catalog = json.loads(catalog_path.read_text())
    hall = next(x for x in catalog["rom_effects"] if x["slot"] == 1)
    manual = {p["name"]: p for p in hall["parameters"]}
    if len(d["parameters"]) != 8:
        fail("expected exactly eight original HALL editing parameters")

    seen = set()
    for p in d["parameters"]:
        name = p["manual_name"]
        if name in seen or name not in manual:
            fail(f"duplicate or absent manual parameter: {name}")
        seen.add(name)
        m = manual[name]
        if p["manual_range"] != m["manual_range"] or p["manual_pdf_page"] != m["pdf_page"]:
            fail(f"manual catalog mismatch for {name}")
        a3 = int(p["a3"], 16)
        raw_desc = ram[a3 : a3 + 12]
        if raw_desc.hex() != p["descriptor_hex"]:
            fail(f"descriptor bytes mismatch for {name} at {a3:#x}")
        if raw_desc[1] != int(p["fx_parm_type"], 16):
            fail(f"FxParmType mismatch for {name}")
        if TYPE_NAMES.get(raw_desc[1]) != p["type_name"]:
            fail(f"unknown or mismatched type name for {name}")
        limits = [f"0x{raw_desc[2]:02X}", f"0x{raw_desc[3]:02X}"]
        if limits != p["descriptor_limits"]:
            fail(f"descriptor limits mismatch for {name}")
        var_offset = int.from_bytes(raw_desc[4:6], "big")
        if var_offset != int(p["var_offset"], 16):
            fail(f"FxParamVar offset mismatch for {name}")
        raw_addr = var1 + var_offset
        if raw_addr != int(p["raw_address"], 16):
            fail(f"raw storage address mismatch for {name}")
        width = p["raw_storage_width_bytes"]
        if width not in (1, 2):
            fail(f"unsupported raw storage width for {name}: {width}")
        raw_value = int.from_bytes(ram[raw_addr : raw_addr + width], "big")
        if raw_value != int(p["raw_value"], 16):
            fail(f"raw stored value mismatch for {name}: {raw_value:#x}")
        display_ptr = int.from_bytes(raw_desc[6:8], "big")
        if display_ptr != int(p["display_pointer"], 16):
            fail(f"FxDisplayText pointer mismatch for {name}")
        label = ram[a1 + display_ptr :].split(b"\0", 1)[0].decode("ascii")
        if label != p["descriptor_label"]:
            fail(f"descriptor label mismatch for {name}: {label!r}")
        fxesp = raw_desc[8:12]
        if fxesp.hex() != p["fx_esp"]:
            fail(f"FxESP bytes mismatch for {name}")
        selector = f"0x{fxesp[0]:02X}"
        if selector != p["selector"] or HANDLERS.get(selector) != p["handler"]:
            fail(f"selector/handler cross-reference mismatch for {name}")
        if not p["observed_write_group_order"]:
            fail(f"missing observed write group for {name}")

    print(f"PASS: {len(seen)} HALL Variation 1 descriptors match the hash-bound RAM image and manual catalog")
    print(f"PASS: header FxSize={fxsize:#06x}, FxUcode offset={fxucode:#06x}, FxVar1={var1:#08x}")
    print("NOTE: selector handlers and observed write groups are evidence cross-references, not coefficient formulas.")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, KeyError, ValueError, json.JSONDecodeError) as exc:
        print(f"FAIL: {exc}", file=sys.stderr)
        raise SystemExit(1)
