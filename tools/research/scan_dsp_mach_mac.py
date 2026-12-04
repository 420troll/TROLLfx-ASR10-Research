#!/usr/bin/env python3
"""Summarize MACH ALU writes and adjacent MAC+ patterns in local package checkpoints.

The checkpoint directory can contain proprietary programs. This tool emits only
program identities (existing SHA-256 values), instruction PCs, decoded register
operands and counts; it never emits encoded instruction words or checkpoint data.
"""
import argparse
import json
import pathlib
import struct
import sys

REG, DELAY = 1, 2
OPSEL = (
    (REG, REG, REG, REG), (REG, REG, REG, DELAY),
    (REG, REG, REG, REG | DELAY), (REG, REG, DELAY, REG),
    (REG, REG, DELAY, REG | DELAY), (REG, DELAY, REG, REG),
    (REG, DELAY, DELAY, REG), (REG, REG | DELAY, REG, REG),
    (REG, REG | DELAY, DELAY, REG), (DELAY, REG, REG, REG),
    (DELAY, REG, REG, DELAY), (DELAY, REG, REG, REG | DELAY),
    (DELAY, REG, DELAY, REG), (DELAY, REG, DELAY, REG | DELAY),
    (DELAY, REG | DELAY, REG, REG),
    (DELAY, REG | DELAY, DELAY, REG),
)
ALU = ("ADD", "SUB", "ADDU", "SUBU", "CMP", "AND", "OR", "XOR",
       "ABS", "MOV", "ASL2", "ASL8", "LS15", "DIFF", "ASR", "END")


def read_package(path):
    meta = json.loads((path / "package.json").read_text())
    blob = (path / "run-checkpoint.esp").read_bytes()
    if blob[:8] != b"ES5510C\0":
        raise ValueError(f"invalid checkpoint magic: {path}")
    version, header, nins = struct.unpack_from("<III", blob, 8)
    if version != 1 or header != 44 or nins != 160:
        raise ValueError(f"unsupported checkpoint header: {path}")
    count = int(meta["active_program_words"])
    words = [int.from_bytes(blob[44 + pc * 6:50 + pc * 6], "big")
             for pc in range(count)]
    if meta.get("active_program_words") != count:
        raise ValueError(f"program length mismatch: {path}")
    return meta, words


def scan(path):
    programs = []
    for package in sorted(path.glob("ROM-*")):
        if not package.is_dir() or not (package / "run-checkpoint.esp").is_file():
            continue
        meta, words = read_package(package)
        mach_writes, adjacent_mac_plus, signature = [], [], []
        for pc, word in enumerate(words):
            op, sel = (word >> 12) & 15, (word >> 8) & 15
            alu_dst, mac_dst = OPSEL[sel][1], OPSEL[sel][3]
            a, b, c, d = ((word >> shift) & 255 for shift in (16, 24, 32, 40))
            if op != 4 and (alu_dst & REG) and a == 243:  # register 243 is MACH
                mach_writes.append({"pc": pc, "alu": ALU[op], "source_register": b})
                if pc + 1 < len(words):
                    nxt = words[pc + 1]
                    nsel = (nxt >> 8) & 15
                    nc, nd = (nxt >> 32) & 255, (nxt >> 40) & 255
                    if ((nxt >> 6) & 1) and (OPSEL[nsel][3] & REG):
                        adjacent_mac_plus.append({"pc": pc + 1, "source_registers": [nc, nd], "destination_register": nc})
                # Distinctive Phase-Center / modulator form: MOV GPR -> MACH
                # while MAC+ state*ZERO -> state, followed by MAC+ state*GPR -> state.
                if (op == 9 and b < 192 and (word >> 6) & 1 and (mac_dst & REG)
                        and c < 192 and d == 255 and pc + 1 < len(words)):
                    nxt = words[pc + 1]
                    nsel = (nxt >> 8) & 15
                    nc, nd = (nxt >> 32) & 255, (nxt >> 40) & 255
                    if ((nxt >> 6) & 1) and (OPSEL[nsel][3] & REG) and nc == c and nd < 192:
                        signature.append({"pc": pc, "center_register": b,
                                         "modulation_state_register": c,
                                         "following_factor_register": nd,
                                         "following_pc": pc + 1})
        programs.append({
            "rom": int(meta["effect_id"]),
            "name": meta["display_name"],
            "active_program_words": len(words),
            "program_sha256": meta["active_program_sha256"],
            "alu_mach_write_count": len(mach_writes),
            "mach_then_adjacent_mac_plus_count": len(adjacent_mac_plus),
            "center_zero_mac_modulation_signatures": signature,
        })
    return {"schema": "asr10-dsp-mach-mac-scan-v1", "program_count": len(programs),
            "mach_write_program_count": sum(p["alu_mach_write_count"] > 0 for p in programs),
            "distinctive_signature_count": sum(len(p["center_zero_mac_modulation_signatures"]) for p in programs),
            "programs": programs}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("packages", type=pathlib.Path, help="local validated package directory")
    args = parser.parse_args()
    try:
        print(json.dumps(scan(args.packages), indent=2))
    except (OSError, ValueError, KeyError, json.JSONDecodeError) as exc:
        print(f"scan failed: {exc}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
