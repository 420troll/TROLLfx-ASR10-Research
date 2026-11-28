#!/usr/bin/env python3
"""Execute and validate the bounded HALL Variation-1 PRE-DELAY raw domain."""

from __future__ import annotations

import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ARTIFACT = ROOT / "docs/hall_interaction_recovery/HALL_PREDELAY_SELECTOR07_DIRECT_DOMAIN_V1.json"
ROM = Path("/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin")
RAM = Path("/home/gamer/research/private-results/asr10-full-factory-parameter-recovery/v5-hall-lfd-cpu-trace/os-ram-after-edge.bin")
RUNTIME = Path("/home/gamer/research/private-results/asr10-selector07-bounded-trace-20261128/run-03/selector07-bounded.log")
PRIOR_REF = Path("/home/gamer/worktrees/asr10-hardware-functional-gap/tools/original_os_reference/selector07_predelay_reference.py")
PRIOR_EVIDENCE = Path("/home/gamer/worktrees/asr10-parameter-engine-hall-trace/docs/firmware_parameter_engine/SELECTOR07_HALL_PREDELAY_V1.json")
ROM_SHA = "fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf"
RAM_SHA = "310d0eef3d05b2c8e2cfee14e45e9b88561f5ea0d32d80c4ba72ade85b54908e"
RUNTIME_SHA = "93303ab7b36a23945c4cadb148a33d404d1e08e0e53c73344b03aab6056fd0c7"
PRIOR_REF_SHA = "6dfb56eb222c66547d9bba167b4a55fc073384a0a6fe87645b3a74a28e844773"
PRIOR_EVIDENCE_SHA = "1d44c799b937534af19ab3a18990fd5f078377e50387fdd47b0bcd043ea50474"
HANDLER_SHA = "9215b540bc95bb2e1ca5998b759178befe3a48664f2a3e09790fce38a60a15db"
MUSASHI_HASHES = {
    "m68kcpu.c": "0d98c1bfd104929ca393ab6020c05adaa3de5433961cbf924d0ab78a82778405",
    "m68kops.c": "f36a23ff55ba012081b0b28815c23c975782dbca5eb1e10dbaf8825d14bb117e",
    "m68kdasm.c": "c31b1d3a9863c4271fd0ddcddf3cde8fadac691909ca994db6ec41941696dca2",
    "softfloat.c": "a9249098c1be64f346a20d72250be47e779764819afed2c6ecce7f8687476db6",
    "m68k.h": "7fb10f51ee36d45f6e2be38d72aa0c57853810a816f1cf19e0f0c600bd1afa4a",
}
EXPECTED_STREAM = bytes.fromhex("07 01 4a 67 07 08 85 01 00 ff")
DISPATCH_RE = re.compile(r"ESP_PARAM_DISPATCH group=(\d+) dispatch=(\d+) cycles=(\d+).*?a3=([0-9a-f]+).*?selector=([0-9a-f]+).*?a6=([0-9a-f]+).*?state=([0-9a-f:]+)")
COMMIT_RE = re.compile(r"ESP_PARAM_REGISTER_COMMIT group=(\d+) dispatch=(\d+) event=(\d+).*?reg=([0-9a-f]+).*?new=([0-9a-f]+)")
DSP_USE_RE = re.compile(r"ESP_PARAM_DSP_USE group=(\d+) dispatch=(\d+) commit_event=(\d+).*?reg=([0-9a-f]+).*?used_value=([0-9a-f]+).*?value_match=(\d+)")


def sha(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def module_from(path: Path, name: str):
    spec = importlib.util.spec_from_file_location(name, path)
    if spec is None or spec.loader is None:
        raise ValueError(f"cannot import reference module: {path}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def compile_and_execute(rom_path: Path) -> list[tuple[int, int, int]]:
    musashi = ROOT / "musashi"
    paths = {"m68kcpu.c": musashi / "m68kcpu.c", "m68kops.c": musashi / "m68kops.c",
             "m68kdasm.c": musashi / "m68kdasm.c", "softfloat.c": musashi / "softfloat/softfloat.c",
             "m68k.h": musashi / "m68k.h"}
    for name, expected in MUSASHI_HASHES.items():
        if sha(paths[name]) != expected:
            raise ValueError(f"Musashi source mismatch: {name}")
    with tempfile.TemporaryDirectory(prefix="asr10-predelay-direct-") as td:
        td = Path(td)
        objects = []
        for name in ("m68kcpu.c", "m68kops.c", "m68kdasm.c", "softfloat.c"):
            source = paths[name]
            obj = td / (Path(name).stem + ".o")
            subprocess.run(["cc", "-O2", f"-I{musashi}", f"-I{musashi / 'softfloat'}", "-c", str(source), "-o", str(obj)], check=True)
            objects.append(obj)
        exe = td / "predelay-probe"
        subprocess.run(["c++", "-O2", "-std=c++17", f"-I{musashi}", str(ROOT / "tools/hall_predelay_direct_probe.cpp"),
                        *map(str, objects), "-o", str(exe)], check=True)
        proc = subprocess.run([str(exe), str(rom_path)], check=True, capture_output=True, text=True)
    result = []
    for expected_raw, line in enumerate(proc.stdout.splitlines()):
        values = line.split(",")
        if len(values) != 3 or int(values[0], 16) != expected_raw:
            raise ValueError(f"malformed/reordered direct output at raw {expected_raw}: {line!r}")
        result.append((expected_raw, int(values[1], 16), int(values[2], 16)))
    if len(result) != 501:
        raise ValueError(f"expected 501 direct raw values, got {len(result)}")
    return result


def main_data(rom_path: Path, ram_path: Path, runtime_path: Path, prior_ref_path: Path) -> dict:
    rom = rom_path.read_bytes()
    if len(rom) != 0x40000 or sha(rom_path) != ROM_SHA:
        raise ValueError("boot ROM is missing, wrong sized, or not the hash-pinned OS 3.53 image")
    if hashlib.sha256(rom[0x179CC:0x179DE]).hexdigest() != HANDLER_SHA:
        raise ValueError("FFF979CC handler bytes do not match the pinned selector-07 listing")
    if sha(ram_path) != RAM_SHA or len(ram_path.read_bytes()) != 1 << 24:
        raise ValueError("RAM snapshot is missing or does not match its pinned 24-bit image")
    if sha(runtime_path) != RUNTIME_SHA:
        raise ValueError("PRE-DELAY runtime anchor log hash mismatch")
    if sha(prior_ref_path) != PRIOR_REF_SHA:
        raise ValueError("prior captured-point reference module hash mismatch")
    if sha(PRIOR_EVIDENCE) != PRIOR_EVIDENCE_SHA:
        raise ValueError("prior selector-07 evidence JSON hash mismatch")

    ram = ram_path.read_bytes()
    a1, a3 = 0x02A400, 0x02A528
    desc = ram[a3:a3+12]
    if desc[1] != 0x17 or desc[2:4] != b"\x01\xF4" or desc[4:6] != b"\x00\x0C":
        raise ValueError("HALL PRE-DELAY descriptor type/limit/VAR offset mismatch")
    if ram[a3+8:a3+8+len(EXPECTED_STREAM)] != EXPECTED_STREAM:
        raise ValueError("captured Variation-1 selector-07 operation stream mismatch")
    var1 = a1 + int.from_bytes(ram[a1+46:a1+48], "big")
    raw_addr = var1 + int.from_bytes(desc[4:6], "big")
    if int.from_bytes(ram[raw_addr:raw_addr+2], "big") != 30:
        raise ValueError("expected Variation-1 snapshot raw word 30")

    # Execute the original 68000 code for every value in the documented domain.
    direct = compile_and_execute(rom_path)
    ref = module_from(ROOT / "tools/selector07_predelay_reference.py", "selector07_predelay_reference_v2")
    expanded = []
    digest = hashlib.sha256()
    for raw, out01, out08 in direct:
        model01 = ref.run_selector07_predelay(raw, 0x01, 0x4A67)["host_value24"]
        model08 = ref.run_selector07_predelay(raw, 0x08, 0x8501)["host_value24"]
        if (out01, out08) != (model01, model08):
            raise ValueError(f"68000/reference differential mismatch at raw {raw}")
        digest.update(raw.to_bytes(2, "big") + b"\x01" + out01.to_bytes(3, "big") + b"\x08" + out08.to_bytes(3, "big"))
        expanded.append({"raw_word": f"0x{raw:04X}", "ordered_writes": [
            {"gpr": "0x01", "value24": f"0x{out01:06X}"},
            {"gpr": "0x08", "value24": f"0x{out08:06X}"}
        ]})

    # The existing anchor-only module is unchanged; compare its supported 30/31 points.
    prior = module_from(prior_ref_path, "prior_selector07_predelay_reference")
    anchors = {}
    for raw in (30, 31):
        modeled = [prior.run_selector07_predelay(raw, dest, off)["host_value24"]
                   for dest, off in ((0x01, 0x4A67), (0x08, 0x8501))]
        direct_pair = direct[raw][1:]
        if tuple(modeled) != tuple(direct_pair):
            raise ValueError(f"prior reference anchor mismatch at raw {raw}")
        anchors[str(raw)] = [f"0x{x:06X}" for x in direct_pair]

    # Independently bind the three normal-OS runtime write batches at raw 30/31/30.
    lines = runtime_path.read_text().splitlines()
    dispatches, commits, uses = [], {}, {}
    for line in lines:
        m = DISPATCH_RE.search(line)
        if m and int(m.group(5), 16) == 0x07 and int(m.group(4), 16) == a3 and int(m.group(6), 16) == raw_addr:
            state_bytes = bytes(int(x, 16) for x in m.group(7).split(":"))
            dispatches.append({"group": int(m.group(1)), "dispatch": int(m.group(2)),
                               "raw": int.from_bytes(state_bytes[:2], "big"), "cycle": int(m.group(3))})
        m = COMMIT_RE.search(line)
        if m:
            commits.setdefault((int(m.group(1)), int(m.group(2))), []).append(
                {"event": int(m.group(3)), "gpr": int(m.group(4), 16), "value": int(m.group(5), 16)})
        m = DSP_USE_RE.search(line)
        if m:
            uses.setdefault((int(m.group(1)), int(m.group(2))), []).append(
                {"event": int(m.group(3)), "gpr": int(m.group(4), 16),
                 "value": int(m.group(5), 16), "matched": m.group(6) == "1"})
    if [x["raw"] for x in dispatches] != [30, 31, 30]:
        raise ValueError(f"expected normal OS raw anchor dispatch sequence 30,31,30; got {dispatches}")
    runtime_anchors = []
    for d in dispatches:
        key = (d["group"], d["dispatch"])
        # The emulator reuses the dispatch id for delayed/background writes
        # much later. The two PRE-DELAY outputs are the immediate 01/08 pair;
        # retain exactly those identities instead of treating the stale id as
        # a causal join for every later register transaction.
        batch = [x for x in commits.get(key, []) if x["gpr"] in (0x01, 0x08)]
        if [(x["gpr"], x["value"]) for x in batch] != [(0x01, direct[d["raw"]][1]), (0x08, direct[d["raw"]][2])]:
            raise ValueError(f"runtime ordered commit mismatch at raw={d['raw']} dispatch={d['dispatch']}")
        commit_events = {x["event"] for x in batch}
        dsp = [x for x in uses.get(key, []) if x["event"] in commit_events]
        if [(x["gpr"], x["value"], x["matched"]) for x in dsp] != [
                (0x01, direct[d["raw"]][1], True), (0x08, direct[d["raw"]][2], True)]:
            raise ValueError(f"runtime DSP-use anchor mismatch at dispatch={d['dispatch']}")
        runtime_anchors.append({"raw_word": f"0x{d['raw']:04X}", "dispatch_cycle": d["cycle"],
                                "ordered_writes": [{"gpr": f"0x{x['gpr']:02X}", "value24": f"0x{x['value']:06X}"} for x in batch],
                                "dsp_use_value_match": True})

    return {
        "schema": "trollfx.asr10.hall_predelay_selector07_direct_domain.v1",
        "status": "bounded Variation-1 raw domain 0..500 directly executed and differential-checked",
        "scope": {"factory_slot": 1, "effect": "ROM-01 HALL REVERB", "variation": 1,
                  "parameter": "PRE-DELAY TIME", "manual_display_range": "0..500",
                  "descriptor": {"a3": "0x02A528", "fx_parm_type": "0x17 ParmNumericW16",
                                 "limits_bytes": "01 F4", "encoded_upper_bound": "0x01F4 = 500",
                                 "var_offset": "0x000C", "snapshot_raw_word": "0x001E"},
                  "raw_words_executed": 501, "outside_range_arithmetic_claim": False},
        "operation_stream": {"descriptor_fxesp_and_tail_bytes": EXPECTED_STREAM.hex(" "),
                              "records": [{"selector": "0x07", "destination_gpr": "0x01", "offset_word": "0x4A67"},
                                          {"selector": "0x07", "destination_gpr": "0x08", "offset_word": "0x8501"}],
                              "terminator": "00 FF", "execution": "handler FFF979CC called twice per raw word, in stream order"},
        "handler": {"address": "0xFFF979CC", "end_exclusive": "0xFFF979DE", "bytes_sha256": HANDLER_SHA,
                    "instruction_sequence": ["MOVE.W (A6),D2", "MULS.W #$1E,D2", "MOVE.B (A2)+,D1",
                                             "ADD.W (A2)+,D2", "ADDQ.W #1,D2", "ASL.L #8,D2", "JSR $8030", "RTS"],
                    "host_write_stub": "bounded RTS at 0xFFFF8030; no OS dispatcher, DSP runtime, or audio processing executed"},
        "provenance": {"boot_rom_path": str(rom_path), "boot_rom_sha256": ROM_SHA,
                       "ram_snapshot_path": str(ram_path), "ram_snapshot_sha256": RAM_SHA,
                       "runtime_anchor_log_path": str(runtime_path), "runtime_anchor_log_sha256": RUNTIME_SHA,
                       "prior_anchor_only_reference_path": str(prior_ref_path), "prior_anchor_only_reference_sha256": PRIOR_REF_SHA,
                       "prior_selector07_evidence_path": str(PRIOR_EVIDENCE), "prior_selector07_evidence_sha256": PRIOR_EVIDENCE_SHA,
                       "full_domain_reference_source": "tools/selector07_predelay_reference.py",
                       "full_domain_reference_sha256": sha(ROOT / "tools/selector07_predelay_reference.py"),
                       "direct_probe_source": "tools/hall_predelay_direct_probe.cpp",
                       "direct_probe_sha256": sha(ROOT / "tools/hall_predelay_direct_probe.cpp"),
                       "musashi_source_sha256": MUSASHI_HASHES, "rom_payload_committed": False},
        "validation": {"differential_reference": "selector07_predelay_reference.py", "raw_values_compared": 501,
                       "reference_mismatches": 0, "anchor_only_prior_reference_points": [30, 31],
                       "canonical_ordered_rows_sha256": digest.hexdigest(), "runtime_anchor_cases": runtime_anchors,
                       "runtime_anchor_sequence": ["initial raw 30", "up raw 31", "down raw 30"],
                       "runtime_anchor_batches_matched": len(runtime_anchors)},
        "raw_word_to_register_map": expanded,
        "limits": ["Raw words 0..500 are supported by the cited manual/Variation-1 word descriptor and were directly executed; inputs beyond 500 were not enumerated or claimed.",
                   "The earlier anchor-only reference was not modified; its existing raw 30/31 outputs independently match the direct CPU runs.",
                   "The direct run executes the original 68000 handler with captured operation records and a host-write stub, not the full OS dispatcher or ES5510.",
                   "Dispatch IDs persist across much later background writes; runtime anchor validation joins only the immediate GPR 0x01/0x08 commit event pair and excludes unrelated later GPR activity.",
                   "No GUI, audio, physical hardware, other variation, other algorithm, or global selector-07 claim is made."]
    }


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--boot-rom", type=Path, default=ROM)
    ap.add_argument("--ram-snapshot", type=Path, default=RAM)
    ap.add_argument("--runtime-log", type=Path, default=RUNTIME)
    ap.add_argument("--prior-reference", type=Path, default=PRIOR_REF)
    ap.add_argument("--write", action="store_true", help="write the refreshed machine-readable map")
    args = ap.parse_args()
    result = main_data(args.boot_rom, args.ram_snapshot, args.runtime_log, args.prior_reference)
    if args.write:
        ARTIFACT.write_text(json.dumps(result, indent=2) + "\n")
        print(f"WROTE {ARTIFACT}")
    else:
        if json.loads(ARTIFACT.read_text()) != result:
            raise ValueError("committed map differs from fresh direct execution and anchored OS comparison")
        print("PASS: committed PRE-DELAY map reproduces from original 68000 code")
    print(f"PASS: 501 raw words, 1002 handler calls, digest {result['validation']['canonical_ordered_rows_sha256']}")
    print("PASS: prior reference points 30/31 and normal OS runtime anchors 30/31/30")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, KeyError, ValueError, json.JSONDecodeError, subprocess.CalledProcessError) as exc:
        print(f"FAIL: {exc}", file=sys.stderr)
        raise SystemExit(1)
