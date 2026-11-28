# Original ASR-10 Diagnostic Laboratory Audit

**Audit date:** 2026-11-28  
**Scope:** local OpenASR source and private runtime, ASRemu Studio diagnostics, standalone ES5510 tools, REA MCP/Ghidra, and the existing all-50 discovery records. Firmware, ROMs, effect payloads, raw traces, and audio captures remain private.

The prior `firmware_trace`, `hall_recovery`, and `trace_instrumentation` subagents reached usage limits. Their worktrees, committed changes, and any in-progress files were preserved and inspected; no agent-owned changes were reset or overwritten. Those agents are not currently executing. This audit proceeds from the preserved artifacts and does not depend on restarting them.

## Findings

The laboratory already has the essential components, but they are separate tools rather than one end-to-end transaction recorder. OpenASR can boot and drive the original OS, read panel output, capture ordered host writes, and generate effect/audio evidence. Specialized probes additionally capture raw RAM and handler execution. ASRemu and standalone ES5510 can report their own parameter, register, instruction, and audio observations. The trace comparator can find earliest divergences without inventing absent events. The missing capability is a common experiment manifest and transaction/event identity joining those tools; complete restorable 68000-machine snapshots are also not available.

REA MCP is connected and operational in this Codex session. I opened the private, interleaved OS 3.53 boot-ROM image with Ghidra 12.1.4, read analyzed bytes, inspected instructions, and requested procedure metadata, decompilation, callers/callees, and xrefs. The OS 3.53 floppy payload is a different image and must not be loaded at the boot-ROM base to explain boot-ROM runtime PCs. The existing loader-disassembly work documents that prior provenance error and the trace-seeded Ghidra workflow.

## Capability inventory

| Capability | Status | Evidence and limits |
|---|---|---|
| OpenASR 68000 execution | **Implemented and exercised** | `src/asr10.cpp`, Musashi 68000; private headless `asr10-cli`; `tools/run_rom50_capture_pipeline.sh`. The 50-effect inventory/capture run already exists. The CLI requires explicit private ROM/disk paths; running it without them fails closed. |
| Effect selection and variation | **Implemented and exercised** | Timed panel input plus display-gated selection in `tools/parameter_controls/run_display_driven_probe.py`; full collection selection in `tools/capture_asr10_rom_effects.py`. Navigation is UI-driven and relatively expensive. |
| LCD text/display values | **Implemented and exercised** | `--panel-log`, `PANEL_*` markers and display parsing in the capture/probe scripts. Display text is associated to an edit through panel events; it is not automatically the raw-state identity. |
| OS parameter edit / Up-Down-restore | **Implemented and exercised** | `run_display_driven_probe.py` performs display-gated reversible probes and matched idle windows; `run_os_parameter_probe.py` provides a recipe path. It requires an inventory and currently boots/navigates for each probe. |
| Raw parameter RAM | **Partial, specialized** | CPU-mapped `ESP_PARAM_MEM` and targeted raw-read/write instrumentation are present in private captures and selector audit tools (e.g. `audit_selector0b_captured_transactions.py`). It is not a universal parameter descriptor snapshot at every edit. Flat RAM dumps are not interchangeable with CPU-mapped reads. |
| CPU instruction and handler trace | **Partial, exercised** | Bounded trace PCs, dispatch records and targeted instruction logs exist; OpenASR uses Musashi. Direct handler probes exist for selected selectors and use a private sentinel. No general single-command, all-register entry/exit trace for every handler is established. |
| Breakpoints and RAM read/write watchpoints | **Partial** | Targeted probes and trace-seeded disassembly can bound selected PCs/addresses. A generic externally controllable breakpoint/watchpoint API for arbitrary experiments is not established by the current capture interface. |
| Dispatcher / operation stream | **Partial, exercised** | Tagged `ESP_PARAM_DISPATCH`, selector, A3/A3+8, handler and operation records exist in selected instrumentation. `PASS_A_ALL50_HANDLER_FINGERPRINT_INDEX_V1.json` covers 1,612 bounded edit transactions, 2,303 dispatches, 4,161 ordered host GPR requests and 316 exact invocation fingerprints across 26 selectors. These are windowed fingerprints, not 316 proven formulas. |
| Host writes, DSP commits and first use | **Partial to strong on instrumented paths** | OpenASR tagged transactions and the MAME-derived ES5510 probes distinguish host requests/commits/use for selected paths. This coverage is not uniform across every all-50 discovery row. CPU cycles and DSP frames are separate clock domains. |
| Full machine snapshot/restore | **Missing** | `.esp` run snapshots capture selected ES5510 state, not a resumable whole machine. They do not include the complete 68000/peripheral/UI state plus pending host transactions needed for deterministic CPU branching. Existing repeatability uses a fresh deterministic boot and repeated UI navigation. |
| Direct selector invocation | **Implemented, bounded** | Existing selector reference/probe scripts reconstruct isolated handler calls from prepared contexts. It is explicitly different from a normal OS edit; direct-call evidence must not be represented as a full editor transaction. |
| MAME-derived ES5510 | **Implemented and exercised** | `third_party/trollfx_mame_es5510`, factory/runtime replay and audio validation tools. It models the ESP separately from the original OS CPU and does not by itself provide an equivalent complete OS CPU transaction. |
| Audio capture and deterministic rendering | **Implemented and exercised** | OpenASR `--wav` and audio validation harnesses; ASRemu `FactoryRuntime` diagnostic runner; standalone/MAME ES5510 replay tools. Audio comparisons are meaningful only with matched state, clock, routing, stimulus and frame boundaries. |
| First-divergence analysis | **Implemented and unit-tested; partially used on factory data** | `tools/divergence/analyzer.py`, schema and synthetic examples. It reports earliest confirmed mismatch and unknown coverage; it does not auto-align clocks or infer missing events. Existing factory HALL replay is blocked by state-manifest disagreement, which the gate correctly reports. |
| REA MCP | **Connected and exercised** | Current session exposes binary loading, Ghidra procedure inventory, assembly/decompilation, callers/callees, xrefs, instruction and byte inspection, and evidence export. `list_documents` before opening a target correctly reported no app; opening the local raw M68K image succeeded. |
| Ghidra headless | **Installed and exercised** | Local Ghidra 12.1.4 at `/home/gamer/tools/ghidra/ghidra_12.1.4_PUBLIC`; `asr10-loader-disassembly-v2` includes boot-ROM interleave and trace-seeded scripts. The correct-base run decoded five helper roots and 12 trace PCs. A separate RAM snapshot run decoded the dispatcher and the loaded 30-entry table was cross-checked against the all-50 runtime index (26/26 observed targets agree). A full call graph/function export remains to be automated. |
| REA/Ghidra address and xref coverage | **Partial, exercised** | Correct boot ROM procedure/disassembly/decompilation works. REA `read_bytes` on the runtime RAM snapshot returns `0x71C2` bytes, but default analysis leaves it `not-in-listing` and provides no xrefs until a headless script seeds it. The `0xFF8048` handler table was independently extracted from seven runtime RAM snapshots and matched to captured selector targets. |
| Lua / emulator automation | **Installed or available in MAME; ASR-10 research use unverified** | The local MAME-derived executable lists `asr10booth`, but the parameter campaign uses the native OpenASR CLI and scheduled panel actions. No research Lua driver or Lua-to-OpenASR control contract was found in the audited workflow. |
| ASRemu diagnostics | **Implemented and exercised for HALL; general effect adapters incomplete** | `/home/gamer/TROLLfx-ASR10-FX-Studio/tools/diagnostics/README.md`, `asremu_trace_runner.cpp`, `compare_reference.py`, and `original_trace_analyzer.py`. It uses the actual factory runtime, can normalize native tagged traces, compare reference traces and report unsupported clocks; current adapter demonstrates HALL and is not a complete all-effect OS transaction join. |

## REA/Ghidra integration result

The active REA session accepted the private interleaved boot-ROM image as big-endian 68000 at `0xFFF80000` (SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`). Ghidra reported an initialized 256 KiB region and 240 procedures. The tested Ghidra calls returned decoded instruction data, procedure assembly/decompilation, relationship coverage, and explicit limitations.

Static/runtime correlation confirms the value of trace seeding: `FFF97346` decoded as a direct call to `FFF977B0`; `FFF97998` is listed and its helper body is queryable. `FFF97792` remains `not-in-listing` in fresh REA default analysis but is recovered by the existing trace-seeded headless script.

The dispatcher address `0x71C2` is executable code in an **OpenASR runtime RAM snapshot**, not in the high boot-ROM or OS floppy payload. The snapshot is 16 MiB and uses CPU address as file offset. A bounded 12 KiB window based at `0x6000` was imported into Ghidra. Headless disassembly of the trace-confirmed code at `0x71C2` yields:

```text
LEA 8(A3),A2; read selector byte; return for zero or selector >= 0x1e;
scale selector by four; load handler pointer from 0xff8048 + selector*4;
JSR (A0); advance to next operation byte and repeat.
```

The encoded `MOVEA.W #-0x7fb8,A0` sign-extends to `0xffff8048`; on the ASR-10's 24-bit bus the effective table address is `0xff8048`, not `0x00008048`. The loaded OS table contains 30 longword entries. Seven HALL LFD/HFD RAM snapshots have byte-identical contents. The derived public index `LOADED_SELECTOR_HANDLER_TABLE_V1.json` cross-checks every table entry against the independently captured all-50 runtime fingerprints: all 26 observed selector targets matched, zero mismatches; selectors 04/11/12/13 have no current transaction fingerprints. The index contains addresses and source hashes only, not RAM bytes.

REA was also opened on the bounded runtime window. `read_bytes(0x71c2)` returned the expected 34 bytes, while REA's default Ghidra auto-analysis left the address `not-in-listing` and returned no xrefs for it. This is an analysis-flow limitation, not evidence that the routine is absent: trace-seeded headless disassembly decoded it successfully. The boot-ROM headless import also required an explicit base. An initial command without loader options mapped the raw image at zero and consequently reported all `FFFxxxxx` seeds unavailable. Re-running with `-loader BinaryLoader -loader-baseAddr 0xFFF80000` decoded all five helper roots and all 12 trace PCs listed by the script. Verify image base, memory block, CPU address and artifact hash before accepting any static result.

Useful REA operations actually exercised: `open_binary`, `binary_session`, `binary_overview`, `inspect_native_instruction`, `procedure_info`, `procedure_assembly`, `procedure_pseudo_code`, `procedure_callers`, `procedure_callees`, `read_bytes`, and `xrefs`. For broader reconstruction, combine `SeedAsr10TraceFlow.java` on boot ROM with bounded runtime-RAM imports seeded from captured 68000 PCs; resolve indirect table calls against the loaded 24-bit address map. Export private complete call graphs and commit redacted maps/hashes. REA's raw-binary session is ephemeral and metadata edits are not checkpointed.

## Existing workflow entry point

Use this page as the lab entry point; it composes the established tools rather than duplicating their capture logic.

### Full factory inventory/capture (expensive; already completed)

```sh
tools/run_rom50_capture_pipeline.sh \
  /private/asr10/boot-roms /private/asr10/os353.img \
  /private/asr10/results/rom50 [build/research-cli/asr10-cli]
```

This enumerates the UI-visible factory slots, captures the selected effects, validates/package-indexes the resulting private records, and resumes into the supplied output directory. It refuses output inside the Git checkout.

### Single normal OS edit experiment

```sh
python3 tools/parameter_controls/run_display_driven_probe.py \
  --cli /path/to/asr10-cli --roms /private/asr10/boot-roms \
  --disk /private/asr10/os353.img --inventory /private/asr10/inventory.json \
  --slot 1 --candidate 'DECAY TIME' \
  --output /private/asr10/results/hall-decay
```

The runner records display-gated selection, baseline, reversible Up/Down edits, exact restoration flag, ordered host writes and WAV. Its report is a correlation candidate; it does not prove register causality without raw-state/handler/DSP evidence.

### Compile a captured OS report without re-running it

```sh
python3 tools/original_os_reference/compile_os_reference_trace.py \
  --report /private/asr10/results/hall-decay/slot-01-decay-time-report.json \
  --output /private/asr10/results/hall-decay/transaction-evidence.json
```

### Compare normalized execution records

```sh
python3 tools/divergence/analyzer.py import-csv /private/a.csv \
  --trace-id original-run --implementation openasr-os353 \
  --sample-rate 44100 --frame-basis 'ES5510 DSP frame' \
  --output /private/asr10/results/original.json
python3 tools/divergence/analyzer.py compare \
  /private/asr10/results/original.json /private/asr10/results/candidate.json \
  --json /private/asr10/results/divergence.json \
  --markdown /private/asr10/results/divergence.md
```

Direct selector calls use the corresponding `tools/original_os_reference/selector*_reference.py` executable reference and remain a separately labeled experiment. ASRemu comparison uses the Studio checkout's `python3 tools/diagnostics/compare_reference.py` interface. REA/Ghidra is currently a separate static-analysis session rather than a shell subcommand of the OS experiment runner.

## Snapshot/reproducibility result

The current automation provides deterministic *reinitialization*, not deterministic full-machine snapshot branching. OpenASR is launched as a fresh process with fixed ROM/disk paths, scheduled controls and stimulus. ES5510 `run-frame-*.esp` snapshots are useful for DSP replay but are incomplete for restoring the OS CPU, panel, peripherals and queued host-write state. Therefore an edit experiment must record its initialization recipe and hashes and replay from boot; it must not claim a complete machine snapshot.

Exact restoration is measured by the UI probe's `restored_exactly` observation; repeated tests can compare report/log/WAV hashes. Existing traces preserve CPU cycles and DSP frames separately. Host wall time can be measured around the subprocess, but no standardized timing/throughput report (boot seconds, experiments/minute, tracing overhead, output bytes, manual interventions) is currently emitted. These are instrumentation gaps, not values to estimate from simulated seconds.

## Handler-family and ROOM pilot

The existing 50-effect handler database is `PASS_A_ALL50_HANDLER_FINGERPRINT_INDEX_V1.json` plus `EXISTING_HANDLER_FINGERPRINT_GROUPS_V1.json`; use `SELECTOR_COVERAGE_TRIAGE_ALL50_V1.json` to prioritize observed reach. Do not equate selector frequency with parameter causality.

The loaded handler table extraction is reproducible with the following command (repeat `--ram` for independent snapshots):

```sh
python3 tools/original_os_reference/extract_loaded_dispatch_table.py \
  --ram /private/hall/os-ram-after-edit.bin \
  --ram /private/hfd/final.ram \
  --fingerprints docs/firmware_parameter_engine/PASS_A_ALL50_HANDLER_FINGERPRINT_INDEX_V1.json \
  --output /private/lab/loaded-selector-map.json
```

The checked-in derived artifact was built from seven private snapshots. Unit tests cover big-endian pointer extraction, stability enforcement, runtime-target comparison and invalid RAM size. The command rejects unequal tables and returns failure on any observed target mismatch.

The retained ROM-driven pilot evidence is reproducible from its private run logs and committed parsers:

- HALL ROM-01 Variation 1 pilot: all eight documented control labels were selected, incremented, decremented, and restored; one boot, 8.771 simulated seconds, 16 uniquely identified Up/Down parameter transactions. Its compact summary explicitly limits the WAV metrics to captured-only and the write correlation to temporal association.
- ROOM ROM-03 Variation 1 v4 pilot: 13/13 discovered fields had an observed Up/Down display transition, exact display restoration, and cycle-window-correlated transactions; 26 parameter transactions total. Recorded wall time was 22.044 seconds for the effect run, host-side pilot duration 3.625 seconds, and simulated pilot duration 14.054 seconds. Per-field wall-time median was 0.249 seconds (range 0.234–0.353 seconds). This does not include the separate ROM boot/inventory campaign cost and does not prove formula/audio causality.
- The newer selector-09 trace is a narrower calculation-level follow-up, not a replacement for ROOM's discovery pilot. Its exact source hashes and bounded claims are validated below.

ROOM selector 09 now has a validated bounded output-path artifact: `SELECTOR09_ROOM_DECAY_OUTPUT_PATH_V1.json`, commit `8e8fa3c3610f91dc0fdffc53a275708c00f7fb11`. For ROM-14 SMALL ROOM Variation 1, adjacent context bytes `0x22` and `0x23` execute `SWAP D2` and `NEG.L D2`, issuing ordered GPR `0x71/0x72` values `220000/DE0000` and `230000/DD0000`; both are observed applied and consumed. Validation command:

```sh
python3 tools/firmware_parameter_engine/validate_selector09_room_decay_output_path.py \
  --context22-log /home/gamer/research/private-results/asr10-selector09-room-calculation-trace-20261128/room-decay-26-27-targeted-instructions.log \
  --context23-log /home/gamer/research/private-results/asr10-selector09-room-calculation-trace-20261128/room-decay-26-27-input23-complete-path.log
```

It passes. This is a two-state ROOM observation, not a general decay formula or full transaction capture. The restorable source logs and ROM remain local.

## Concrete gaps and next work

1. Add a versioned experiment manifest (effect/variation, UI path, initial-state recipe, stimulus, binary/source hashes, clocks, event coverage, private output paths) to existing runners. Add transaction IDs in post-processing first; do not falsely equate CPU cycle, DSP frame, WAV sample, and host monotonic time.
2. Add a bounded OS runtime snapshot contract containing CPU registers, mapped RAM pages, peripheral/UI state and pending host transactions—or explicitly keep deterministic boot reinitialization if complete capture proves impractical. Validate A/B identical edits and audio after two restores.
3. Standardize emitted event records across OpenASR and ASRemu: request/raw/display/handler/operation, requested write, applied write, DSP consumer, audio window. Preserve source event order and source clock domain.
4. Extend the trace-seeded runtime Ghidra export to decompile dispatcher callers, type the `0xFF8048` pointer table, resolve indirect calls, and export structured cross-references. Cross-check each candidate against OpenASR execution PCs and CPU-mapped bytes.
5. Add automatic ROOM selector-09 transition batches to the existing reversible UI runner, paired with idle windows and exact state restore. Keep direct handler invocations in a separate manifest kind.
6. Emit wall-clock durations, simulated CPU cycles, DSP frames, file sizes and intervention counts per experiment. Run this on the existing HALL/ROOM fixtures before scaling across 50 slots.

## Reproduction checks performed for this audit

- `python3 tools/capture_asr10_rom_effects.py --help` and `capture-sweep --help` succeeded.
- `python3 tools/divergence/analyzer.py --help` succeeded.
- `python3 tools/original_os_reference/compile_os_reference_trace.py --help` succeeded.
- REA/Ghidra import and the inspection calls above succeeded on the private correct boot-ROM artifact.
- The ROOM selector-09 provenance validator passed using the exact-hash private context logs.

This audit does not claim that all 50 effects have complete parameter mappings, that the three emulators share identical initialized states, or that emulator agreement proves original hardware fidelity.
