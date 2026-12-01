# ROM-35 selector-09: independent analysis and evidence handoff

Source: research/all-rom-firmware-evidence commit c0e95f96913ed7c282d172f97c3e46cda3029194, research/evidence/rom35/selector09-flangerate-dispatch.json, group 4 dispatch 32. The source is a bounded trace for FLANGERATE 31 -> 32; not a full-range sweep.

## Observed data and inference

- Selector 09 dispatch descriptor A3+8 = 0x0900123c; dispatch target 0xfff97a0a. Descriptor subfields are not decoded.
- Event 22, PC 0x02bb06: byte at 0x02b9e6 is 0x20 (32).
- Event 23, PC 0x02bb08: long at 0x02bb0a is 0xfffb5f08 (candidate base, low 24 bits 0xfb5f08).
- Event 24, PC 0x02bb10: word at 0x02bb12 is 0x2000 (instruction extension/immediate candidate, not a table entry).
- Event 25, same PC: word at ROM address 0xfb5f48 is 0x015d. Address difference is 0x40 = 2 * 32.
- Host request and commit event 27602 update GPR 0x90 from 0x000145 to 0x00015d. First DSP use PC 0x1e, MAC right operand, uses 0x00015d.

Candidate for this specific FLANGERATE operation: read big-endian ROM word at (0xfb5f08 + 2 * raw_rate) in 24-bit CPU address space, with the observed positive word passed through to GPR 0x90. This is supported at raw=32 only. The old register value 0x145 is not itself proof of the raw=31 table entry. Do not generalize selector 09 to a lookup-only handler, infer signedness from positive values, or ship a production mapping based on one point.

## Next minimal local evidence

Read the candidate table at 0xfb5f08 over the actual valid raw index range, including adjacent raw=31, endpoints and factory default. Export address, raw index, word value and paired host request/commit for a few distinct edits; include actual operation instruction words or disassembly at 0x02bb06..0x02bb14 to establish addressing and extension. Prefer existing captures and read-only inspection before new sweeps.

## Shared selector 09 dataset

Commit 9c85b9f91aad242de3738b2865fec37c437bb1a7 adds research/evidence/shared-calculations/rom14-24-selector09-operands.json. GitHub connector returned zero content for both UTF-8 and base64, including line-range fetch; blob lookup rejected the returned non-40-character SHA. This is an access blocker, not a judgment of the dataset's correctness.

Please publish a lossless connector-readable split (one file per ROM, with further numbered parts if necessary, preferably under 100 KiB per file), plus a small manifest with record counts, original capture hash and source commit, and record IDs. Preserve the original. A compact per-dispatch index can additionally retain ROM/variation, target control and before/after display if present, transaction boundaries, descriptor bytes, handler target, raw input addresses/values, candidate table base/effective address/width/value, host request/commit/DSP use IDs and ambiguity flags. Unknown fields must remain unknown; keep candidates separate from confirmed semantics. Correlate by transaction windows and dispatch/event IDs, not proximity alone. Do not repeat the 298 captures.

ChatGPT owns cross-ROM grouping, lookup/formula derivation, comparison with previously verified calculations, and production implementation once the evidence is readable. Codex supplies only local firmware access and compact export. Hardware-first release work remains independent of this broader research.
