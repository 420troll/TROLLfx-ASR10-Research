#!/usr/bin/env python3
"""Run and validate the original OS 3.53 selector-06 HALL code mapping."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile


ROOT = Path(__file__).resolve().parents[1]
ARTIFACT = ROOT / "docs/hall_interaction_recovery/HALL_DIFFUSION_SELECTOR06_DIRECT_MAP_V1.json"
ROM = Path("/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin")
RUNTIME_LOG = Path("/home/gamer/research/private-results/asr10-time-mod-control/hall-diffusion-raw-supplement-20261128/diffusion-198-cpu-transaction-trace.log")
RAW_TABLE = ROOT / "docs/hall_interaction_recovery/HALL_DIFFUSION_DIRECTIONAL_DISPLAY_RAW_V1.json"
ROM_SHA = "fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf"
WRAPPER_HASH = "dce760d620d52e23e515f3003b20c864dffa218adcb9d60776a9965a28c637d1"
HELPER_HASH = "ef706de6146b97093922a2533160d177ad82eca2a144bf0f45c54dc18212bb23"
RUNTIME_SHA = "db8f548e2e13726b75360115a15fdaa545167aeac72df198ea007980d3608041"
RAW_TABLE_SHA = "5be9a59d85c6eb055c6b4efe3780ce90251a6bf3a03bda2c20b8cee112fd370d"
MUSASHI_HASHES = {
    "m68kcpu.c": "0d98c1bfd104929ca393ab6020c05adaa3de5433961cbf924d0ab78a82778405",
    "m68kops.c": "f36a23ff55ba012081b0b28815c23c975782dbca5eb1e10dbaf8825d14bb117e",
    "m68kdasm.c": "c31b1d3a9863c4271fd0ddcddf3cde8fadac691909ca994db6ec41941696dca2",
    "softfloat.c": "a9249098c1be64f346a20d72250be47e779764819afed2c6ecce7f8687476db6",
    "m68k.h": "7fb10f51ee36d45f6e2be38d72aa0c57853810a816f1cf19e0f0c600bd1afa4a",
}
ORDER = [0x07, 0x09, 0x0A, 0x0B, 0x0C, 0x14]
DISPATCH_RE = re.compile(
    r"ESP_PARAM_DISPATCH group=(\d+) dispatch=(\d+) cycles=(\d+).*?selector=([0-9a-f]+).*?"
    r"a6=([0-9a-f]+).*?state=([0-9a-f:]+)"
)
COMMIT_RE = re.compile(
    r"ESP_PARAM_REGISTER_COMMIT group=(\d+) dispatch=(\d+).*?reg=([0-9a-f]+).*?new=([0-9a-f]+)"
)


def sha(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def code_hash(rom: bytes, start: int, end: int) -> str:
    base = 0xFFF80000
    return hashlib.sha256(rom[start - base : end - base]).hexdigest()


def build_and_run(rom_path: Path) -> list[tuple[int, list[tuple[int, int]]]]:
    musashi = ROOT / "musashi"
    with tempfile.TemporaryDirectory(prefix="asr10-diffusion-rom-") as td:
        td = Path(td)
        objects = []
        for source in (musashi / "m68kcpu.c", musashi / "m68kops.c", musashi / "m68kdasm.c", musashi / "softfloat/softfloat.c"):
            obj = td / (source.stem + ".o")
            subprocess.run(["cc", "-O2", f"-I{musashi}", f"-I{musashi / 'softfloat'}", "-c", str(source), "-o", str(obj)], check=True)
            objects.append(obj)
        exe = td / "hall-diffusion-probe"
        subprocess.run(["c++", "-O2", "-std=c++17", f"-I{musashi}", str(ROOT / "tools/hall_diffusion_direct_probe.cpp"),
                        *map(str, objects), "-o", str(exe)], check=True)
        run = subprocess.run([str(exe), str(rom_path)], check=True, capture_output=True, text=True)
    rows = []
    for expected_raw, line in enumerate(run.stdout.splitlines()):
        fields = line.strip().split(",")
        if len(fields) != 7 or int(fields[0], 16) != expected_raw:
            raise ValueError(f"direct run produced malformed or reordered row {expected_raw}: {line!r}")
        writes = []
        for field in fields[1:]:
            gpr, value = field.split("=", 1)
            writes.append((int(gpr, 16), int(value, 16)))
        if [g for g, _ in writes] != ORDER:
            raise ValueError(f"selector-06 direct output order mismatch at raw {expected_raw:#04x}")
        rows.append((expected_raw, writes))
    if len(rows) != 128:
        raise ValueError(f"expected 128 raw-code runs, received {len(rows)}")
    return rows


def run_map(rom_path: Path, runtime_log: Path, raw_table_path: Path) -> dict:
    rom = rom_path.read_bytes()
    if len(rom) != 0x40000 or sha(rom_path) != ROM_SHA:
        raise ValueError(f"wrong/missing OS 3.53 boot ROM: expected SHA-256 {ROM_SHA}")
    if code_hash(rom, 0xFFF97982, 0xFFF97998) != WRAPPER_HASH:
        raise ValueError("selector-06 wrapper bytes do not match the accepted OS listing")
    if code_hash(rom, 0xFFF97998, 0xFFF979CC) != HELPER_HASH:
        raise ValueError("shared arithmetic helper bytes do not match the accepted OS listing")
    if sha(runtime_log) != RUNTIME_SHA:
        raise ValueError("preserved Variation 1 raw/transaction trace hash mismatch")
    if sha(raw_table_path) != RAW_TABLE_SHA:
        raise ValueError("directional display/raw table hash mismatch")
    musashi = ROOT / "musashi"
    musashi_paths = {
        "m68kcpu.c": musashi / "m68kcpu.c", "m68kops.c": musashi / "m68kops.c",
        "m68kdasm.c": musashi / "m68kdasm.c", "softfloat.c": musashi / "softfloat/softfloat.c",
        "m68k.h": musashi / "m68k.h",
    }
    for name, expected_sha in MUSASHI_HASHES.items():
        if sha(musashi_paths[name]) != expected_sha:
            raise ValueError(f"Musashi input hash mismatch: {name}")

    direct_rows = build_and_run(rom_path)
    direct_by_raw = {raw: values for raw, values in direct_rows}
    digest = hashlib.sha256()
    artifact_rows = []
    for raw, values in direct_rows:
        digest.update(bytes([raw]))
        for gpr, value in values:
            digest.update(bytes([gpr]))
            digest.update(value.to_bytes(3, "big"))
        artifact_rows.append({
            "raw_byte": f"0x{raw:02X}",
            "ordered_register_writes": [{"gpr": f"0x{gpr:02X}", "value": f"0x{value:06X}"} for gpr, value in values],
        })

    raw_table = json.loads(raw_table_path.read_text())
    transitions = raw_table["transitions"]
    lines = runtime_log.read_text().splitlines()
    dispatches = {}
    commits = {}
    for line in lines:
        m = DISPATCH_RE.search(line)
        if m and int(m.group(4), 16) == 0x06:
            key = int(m.group(3))
            dispatches[key] = (int(m.group(1)), int(m.group(2)), int(m.group(5), 16), m.group(6))
        m = COMMIT_RE.search(line)
        if m:
            commits.setdefault((int(m.group(1)), int(m.group(2))), []).append((int(m.group(3), 16), int(m.group(4), 16)))

    compared = []
    extras = {}
    for transition in transitions:
        cycle = int(transition["dispatch_cycles"][-1])
        if cycle not in dispatches:
            raise ValueError(f"missing matching selector-06 dispatch for transition {transition['sequence']}")
        group, dispatch, a6, state = dispatches[cycle]
        raw = int(transition["raw_after"], 16)
        if a6 != int(transition["a6_state_address"], 16) or int(state.split(":", 1)[0], 16) != raw:
            raise ValueError(f"raw/A6 mismatch for transition {transition['sequence']}")
        rows = commits.get((group, dispatch), [])
        target = rows[:6]
        if [g for g, _ in target] != ORDER:
            raise ValueError(f"runtime ordered group mismatch for transition {transition['sequence']}: {target}")
        if target != direct_by_raw[raw]:
            raise ValueError(f"ROM direct execution differs from runtime transition {transition['sequence']} raw {raw:#04x}")
        for gpr, _ in rows[6:]:
            extras[f"0x{gpr:02X}"] = extras.get(f"0x{gpr:02X}", 0) + 1
        compared.append({"transition": transition["sequence"], "direction": transition["direction"],
                         "display_before": transition["display_before"], "display_after": transition["display_after"],
                         "raw_byte": f"0x{raw:02X}", "matched_dispatch_cycle": cycle})
    unique_raw = sorted({int(x["raw_byte"], 16) for x in compared})
    if len(compared) != 198 or unique_raw != list(range(128)):
        raise ValueError(f"expected 198 runtime transitions spanning all 128 raw codes; got {len(compared)} / {len(unique_raw)}")
    if extras and set(extras) != {"0x7C", "0x7D"}:
        raise ValueError(f"unexpected extra registers after six selector-06 outputs: {extras}")

    return {
        "schema": "trollfx.asr10.hall_diffusion_selector06_direct_map.v1",
        "status": "original 68000 handler execution; runtime sweep rows independently match; not an audio/DSP-runtime equivalence claim",
        "scope": {"factory_slot": 1, "effect": "ROM-01 HALL REVERB", "variation": 1,
                  "selector": "0x06", "handler": "0xFFF97982", "helper": "0xFFF97998",
                  "input": "raw unsigned byte 0x00..0x7F read from A6+0",
                  "operation": {
                      "descriptor_fxesp_bytes": "0607090a",
                      "captured_descriptor_destinations": ["0x07", "0x09", "0x0A"],
                      "observed_second_group_destinations": ["0x0B", "0x0C", "0x14"],
                      "direct_call_a2_stream_bytes": "07090a0b0c14",
                      "stream_note": "The first three bytes are the descriptor FxESP destination operands; the second trio comes from the existing OS ordered-write capture. In this wrapper, 0x0B is also the nonzero guard byte tested after the first three streamed destinations. A2 tail bytes are a bounded direct-call input and are not asserted as a byte-for-byte capture of full-system A2 memory.",
                      "helper_calls": ["raw << 8", "raw * 0xCC"],
                      "per_call_outputs": ["x << 8", "-x << 8", "ASR32((-x*x + 0x3FFFFFFF), 7)"],
                      "arithmetic_provenance": "executed original 68000 instructions from the SHA-pinned OS image; no formula-derived table values"
                  }},
        "provenance": {
            "private_boot_rom_path": str(rom_path), "boot_rom_sha256": ROM_SHA,
            "wrapper_code_range": {"start": "0xFFF97982", "end_exclusive": "0xFFF97998", "sha256": WRAPPER_HASH},
            "helper_code_range": {"start": "0xFFF97998", "end_exclusive": "0xFFF979CC", "sha256": HELPER_HASH},
            "direct_probe_source": "tools/hall_diffusion_direct_probe.cpp", "direct_probe_sha256": sha(ROOT / "tools/hall_diffusion_direct_probe.cpp"),
            "private_runtime_trace_path": str(runtime_log), "private_runtime_trace_sha256": RUNTIME_SHA,
            "directional_display_raw_artifact": str(raw_table_path.relative_to(ROOT)),
            "directional_display_raw_sha256": RAW_TABLE_SHA,
            "musashi_source_sha256": MUSASHI_HASHES,
            "display_map_separation": "direction-sensitive display/raw arrivals remain in the linked artifact; this register map is keyed only by raw byte",
            "rom_payload_committed": False
        },
        "direct_execution": {"cpu": "Motorola 68000", "invocations": 128, "raw_domain": ["0x00", "0x7F"],
                              "register_order": [f"0x{x:02X}" for x in ORDER],
                              "canonical_ordered_rows_sha256": digest.hexdigest(),
                              "raw_to_ordered_registers": artifact_rows},
        "runtime_comparison": {"existing_panel_transitions_compared": len(compared), "unique_raw_codes_compared": len(unique_raw),
                               "matching_transition_rows": len(compared), "mismatches": 0,
                               "matched_immediate_register_order": [f"0x{x:02X}" for x in ORDER],
                               "nonmatching_or_extra_later_writes_after_immediate_group": extras,
                               "extra_write_interpretation": "The preserved trace records later 0x7C/0x7D traffic under the same coarse dispatch transaction key; it is excluded from the six immediate selector-06 outputs and is not attributed to DIFFUSION.",
                               "transitions": compared},
        "limits": ["This is original CPU code execution with controlled A6/A2 inputs, cross-checked to existing OS trace commits; it is not a fresh full-OS sweep.",
                   "The A2 tail destination bytes beyond FxESP's captured first three are supplied from the independently captured ordered runtime group; exact full-system A2 memory bytes were not recorded.",
                   "No ES5510 audio replay, physical DSP execution, production plugin, or Ensoniq fidelity claim is made.",
                   "Display-direction duplicates are preserved separately and are not collapsed into this raw-keyed register map."]
    }


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--boot-rom", type=Path, default=ROM)
    ap.add_argument("--runtime-log", type=Path, default=RUNTIME_LOG)
    ap.add_argument("--raw-table", type=Path, default=RAW_TABLE)
    ap.add_argument("--write", action="store_true", help="write refreshed map artifact")
    args = ap.parse_args()
    result = run_map(args.boot_rom, args.runtime_log, args.raw_table)
    if args.write:
        ARTIFACT.write_text(json.dumps(result, indent=2) + "\n")
        print(f"WROTE {ARTIFACT}")
    else:
        existing = json.loads(ARTIFACT.read_text())
        if existing != result:
            raise ValueError("committed direct map does not match a fresh hash-verified execution/comparison")
        print("PASS: selector-06 direct map and 198 existing runtime transition rows reproduce exactly")
    print(f"PASS: 128 ROM-executed raw codes; row digest {result['direct_execution']['canonical_ordered_rows_sha256']}")
    print(f"PASS: {result['runtime_comparison']['matching_transition_rows']} runtime rows match across {result['runtime_comparison']['unique_raw_codes_compared']} raw codes")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, KeyError, ValueError, json.JSONDecodeError, subprocess.CalledProcessError) as exc:
        print(f"FAIL: {exc}", file=sys.stderr)
        raise SystemExit(1)
