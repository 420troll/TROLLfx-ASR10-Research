# AR DSP Lab V0.1 — offline diagnostic toolkit
Base: Batch10 ae8e3162712a10437f23ca87aafb2b79f70191e2. No changes to approved DSP, plugins or routing.
## 1. GPR monitor and oscillator tracer
Use a research executable built with `TROLLFX_ENABLE_ES5510_DIAGNOSTICS`. Existing `ESP_TRACE` format is interval,hex-register,hex-register. Capture stderr to a local log. Trace rate is actual DSP rate, not DAW rate. A register associated with a parameter is not necessarily the running oscillator; inspect microprogram dataflow and include its mutable destination GPRs in subsequent traces. Validated ROM07/08/37 candidate sets, hashes and derived measurements are in the report. These are observed periodic GPRs and extrema, not recovered firmware formulas.
Run:
    python3 tools/ar_dsp_lab.py monitor local.log local.csv --registers 86,88,8c,8d,8e --rate 29761.895
Use the actual verified rate. CSV contains absolute frame, time relative to the first retained sample, hex and signed values. JSON summary reports extrema, mean, peak-to-peak, tentative mean-crossing frequency and samples on signed rails. Use `python3 tools/ar_dsp_lab.py plot input.csv output.svg --registers 22,23` for a trace or `--style bounds` for extrema against signed 24-bit rails. Frequency is meaningful only for a sufficiently sampled periodic waveform; rails do not establish arithmetic overflow.
## 2. Original/production A/B
Existing `ES5510::set_diagnostic_trace(FILE*)` emits I,RQ,RR,RW,W,END CSV records with frame and instruction PC. Attach to both offline runners using identical original RUN boundary checkpoint, program, serial input sequence, ordered original firmware writes, clock and state. Use original firmware capture as reference, not production-generated coefficients. Start at corresponding frame counters, collect equal frame windows. Never attach file I/O to a live audio callback.
    python3 tools/ar_dsp_lab.py compare reference.csv candidate.csv
Reports first differing record or first unequal length; zero exit means recorded events match, not proof of full state equality or audio equivalence. Empty recognized traces are rejected. The tool does not validate matching capture metadata, trace completeness or compare audio samples; keep matching metadata and independently verify complete END counts. Use the repository audio parity script for matched audio comparison once target-effect renderer adapters are available.
## 3. Local execution
Run `python3 tools/ar_dsp_lab.py selftest` before analysis. To validate actual execution, boot each effect in the original emulator with known routing and stimulus, enable `ESP_TRACE`, confirm the final effect display and active program hash, then monitor program-written GPRs discovered from dataflow over enough sampled cycles. Compare against a production renderer only when the same validated target package, route, clock, input and ordered writes are available. Keep proprietary captures private; publish derived evidence, exact source hashes, observed bounds and first divergence. Do not infer clamps from sampled rails.
## Validation status

Validated on branch `chatgpt/ar-dsp-lab-v01`. The diagnostic CLI and offline
`FactoryRuntime` WAV host both build. Python self-tests cover signed conversion,
trace parsing, relative time, monotonic frame validation, and equal/different/
truncated A/B instruction traces. The original OS emulator produced a ROM07 WAV
and ROM07/08/37 GPR traces. The native production research engine rendered
validated ROM01 HALL state through `FactoryRuntime`.

The current public production runtime package registry only exposes validated
ROM01 HALL and ROM02 REVERB. There are no target-effect descriptors or renderer
adapters for ROM07/08/37 in this branch, so cross-engine A/B audio or instruction
comparison for those targets remains unavailable. No private firmware or raw
trace logs are published. See the validation report for exact limitations,
reproduction steps, and result files.
