# ROM07/08/37 matched factory renderer validation

The checkpoint and control evidence came from [Research Codex's differential
artifact at commit `ca85a2b`](https://github.com/420troll/TROLLfx-ASR10-Research/blob/ca85a2bb8c7a89874f1e26576e5d321ac49b6ee7/research/evidence/modulation-differential-2026-12-02.json).
The local package importer revalidated the private collection: 50 captured,
50 registry eligible, 0 quarantined. Package checkpoints, event schedules,
OS/firmware images, raw traces, and WAVs stayed outside Git.

## Reproduction

Run from the repository root with the authorized local validated package tree:

```sh
python3 tools/audio_validation/run_ar_dsp_lab_matched_replay.py \
  --packages /path/to/validated-packages \
  --output /path/to/private-results/ar-dsp-lab-matched-replay
```

The script reruns the fail-closed collection importer, checks the three package,
checkpoint, program, and event-schedule identities against the published
metadata, builds the research comparison executable, and runs each target for
the captured 32,768-frame schedule window. Its private output includes the
import audit, machine-readable numerical report, and single-frame instruction
traces at MAME divergence points. Do not move those private outputs into Git.

The runner loads each first-instruction RUN checkpoint into the original
OpenASR-compatible `ES5510` core, the isolated MAME-derived ES5510 reference,
and the generic production `FactoryRuntime`. All three receive the same fixed
asymmetric PCM16 multitone, at the measured 29,761.895 Hz DSP clock, on SER2 L/R
input with SER1 L/R output. The exact ordered `firmware-schedule.csv` host GPR
writes are replayed at their captured RUN-relative DSP frames. It then compares
both GPR state and serial output between direct and MAME engines, and compares
production runtime audio with the direct core after the runtime's measured
latency alignment.

It also calls the existing production `RegistryFactoryRuntimeProcessor` at a
48 kHz host rate, using the same validated registry package, host input, factory
DSP rate, and event schedule as a direct `FactoryRuntime` instance. Both paths
run through the same host frames until 32,770 DSP frames have executed, covering
the complete captured event schedule plus the two-frame comparison tail.

The C++ driver is
[`ar_dsp_lab_matched_renderer.cpp`](../../../../tools/audio_validation/ar_dsp_lab_matched_renderer.cpp);
the package adapter/reproduction wrapper is
[`run_ar_dsp_lab_matched_replay.py`](../../../../tools/audio_validation/run_ar_dsp_lab_matched_replay.py).
Derived results are in [`matched-factory-execution.json`](matched-factory-execution.json).

## Results

| Slot | Captured CPU writes | Last scheduled frame | Runtime/direct after latency alignment | Registry host adapter | Direct/MAME reference |
|---|---:|---:|---|---|---|
| ROM07 PHASER+REVRB | 205 | 22,973 | Bit exact; all schedule writes applied | Bit exact to 48 kHz FactoryRuntime reference; schedule complete in reference | 0 initial register differences; 0 register/output differences across 32,768 frames |
| ROM08 FLANGER+REV | 223 | 26,924 | Bit exact; all schedule writes applied | Bit exact to 48 kHz FactoryRuntime reference; schedule complete in reference | First state difference at frame 3,164, GPR `0x5F` (`0x00DF40` vs `0x00DD1A`); 11,178 serial samples differed, RMS 0.9001 LSB, peak 78 LSB |
| ROM37 PHASER+DDL | 125 | 375 | Bit exact; all schedule writes applied | Bit exact to 48 kHz FactoryRuntime reference; schedule complete in reference | First state difference at frame 1, GPR `0x27` (`0x7FFFFD` vs `0x7FFFFE`); 64,861 serial samples differed, RMS 23,708.7 LSB, peak 42,247 LSB |

The initial 256-register state comparison found zero differences in all three
packages. The active instruction words match at the first divergent frame for
ROM08 and ROM37. The per-frame schedule has no same-frame multiple-write groups
in these captures; all captured ordered host writes are consumed and the
production runtime reports initialization complete with no pending writes.

The first differing delay-memory request recorded in the private one-frame
traces is one address lower in MAME:

- ROM08: frame 3,164, PC `0x04`, direct `0x474B`, MAME `0x474A`.
- ROM37: frame 1, PC `0x00`, direct `0x6478`, MAME `0x6477`.

These first request differences precede the reported state/audio divergence.
They locate a direct-versus-MAME delay-address behavior mismatch; they do not
identify which model matches physical silicon. Initialization and captured CPU
write replay do not explain these mismatches in this experiment: the starting
register states matched, the program words matched, the captured schedule was
replayed, and the production adapter matched direct OpenASR-core execution.

## Remaining limits

The CPU schedule evidence covers only the first 32,768 DSP frames after RUN.
The replay applies the actual recorded background host writes over that window;
it does not boot or run the MC68302 firmware concurrently, and it makes no
claim about later CPU behavior outside the supplied event capture. The direct
OpenASR core and `FactoryRuntime` share the repository's DSP arithmetic, so
their bit-exact agreement validates package loading, routing, schedule replay,
rate conversion and latency handling rather than independent arithmetic.

ROM08 and ROM37 remain blocked on resolving the one-word RAM-address difference
between the direct engine and the MAME-derived reference. Do not alter production
coefficient calculations based on these results. No full host-rate audio parity
claim against a concurrently running OS CPU is made.
