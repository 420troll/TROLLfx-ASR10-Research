# Original OS parameter-reference evidence compiler

This directory documents the first small, reusable component of the original-OS reference workflow. It consumes a private JSON report from the existing `tools/parameter_controls/run_display_driven_probe.py` and compiles the observed transitions into ordered, traceable evidence.

The compiler preserves every host write with its order, 68000 PC, cycle, frame, register class and 24-bit value. It keeps idle-baseline windows separate; groups forward/reverse display transitions; compares repeated sequences; emits bounded longest-common-ordered-subsequence candidates for differing repeats; and flags broad first-edit windows without dropping their writes. It leaves raw state null unless the source report actually contains it. It always emits `mapping_verified: false`: repeatability alone does not prove attribution, DSP application or audio response.

Raw GPR data should remain in the existing private results area, outside Git.

## Example using an existing private capture

```sh
python3 tools/original_os_reference/compile_os_reference_trace.py \
  --report /home/gamer/research/private-results/asr10-parameter-discovery-v2/slot-03-decay-time-report.json \
  --output /home/gamer/research/private-results/asr10-parameter-discovery-v2/slot-03-decay-time-transition-evidence.json
```

A new capture still uses the existing OS 3.53 display-driven runner:

```sh
python3 tools/parameter_controls/run_display_driven_probe.py \
  --cli /path/to/asr10-cli --roms /path/to/local/roms --disk /path/to/local/disk.img \
  --inventory /path/to/private/slot-inventory.json --slot 1 --candidate 'DECAY TIME' \
  --output /home/gamer/research/private-results/asr10-new-probe
```

Then point the compiler at the generated `slot-01-decay-time-report.json`. The capture runner starts from its configured emulator/disk boot and uses display-gated panel actions; it does not yet offer an arbitrary deterministic internal-parameter checkpoint or a CLI interface for jointly setting multiple effects parameters. Those are still necessary extensions for the proposed arbitrary-state query engine.

## Interpretation

- `repeatable exact ordered sequence candidate`: at least two clean-sized reports for the same displayed edge had the same exact ordered `(PC, register, value)` sequence. This is a candidate, not an attribution claim. For differing traces, an ordered common-subsequence candidate may help locate stable writes, but it does not filter the full sequences or identify their cause.
- `conflicting repeats`: keep both traces and inspect timing, initial state, variation, startup/live path and background writes.
- `broad edit window`: full writes retained, not automatically assigned or filtered.
- `single clean-sized observation`: insufficient to establish repeatability.

The utility does not currently capture CPU instruction traces beyond each host-write PC already present in the source report, nor SPR reads/writes or instruction-level state snapshots. The existing runner also does not accept raw target-state vectors. These are explicit next engineering steps, not claimed capabilities.
