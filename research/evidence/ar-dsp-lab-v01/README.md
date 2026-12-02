# AR DSP Lab V0.1 validation results

Validation was performed on branch `chatgpt/ar-dsp-lab-v01`, based at
`6207409a280914ebac55267f47b003b5e95c75e6`. Only the research emulator,
diagnostic utility, research audio host, and derived evidence were used. No
production plugins were built or installed, and no DSP arithmetic was edited.
Proprietary firmware, live checkpoints, raw logs, and WAVs remain local.

## Reproduce the diagnostic build and utility checks

From the repository root:

```sh
python3 tools/ar_dsp_lab.py selftest
cmake -S . -B build/ar-dsp-lab \
  -DASR10_GUI=OFF -DASR10_MIDI=OFF -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_FLAGS=-DTROLLFX_ENABLE_ES5510_DIAGNOSTICS=1
cmake --build build/ar-dsp-lab --target asr10-cli -j2
cmake --build build/ar-dsp-lab --target trollfx-audio-host -j2
```

The self-test passed for 24-bit signed conversion, ESP trace parsing, relative
plot time, strictly increasing frames, and identical, changed-write, and
truncated instruction traces. The comparator command returns 0 for identical
recognized event sequences and 1 for mismatches. The controlled command-line
results are in `comparator-validation.json`; its mismatch identified the first
changed `RW` record after three matching records, and truncation identified the
missing `END` after five matches. These fixtures validate comparator behavior,
not cross-engine equivalence.

The native emulator build emits the `ESP f=...` trace format. The native
research audio host builds and runs with `FactoryRuntime`; its only validated
factory packages are ROM01 HALL and ROM02 REVERB.

## Original firmware execution and trace method

OS 3.53 was booted in the original emulator with the local ASR ROM pair and
private OS disk. A 20 Hz, 0.05-amplitude sine was routed to the effects input.
The analog selector was swept in ascending order until the requested effect was
selected; each final LCD effect name and active program image was checked. With
`ESP_TRACE` interval 32, the diagnostic reader sampled selected GPRs at the
start of each DSP `run_frame`. Each stable window contains 41,853 samples across
44.9993 seconds, at a verified 29,761.895 Hz DSP rate (about 930.06 observations
per second). Each trace covers a stable target selection after the selector
sweep. The separate ROM07 original-emulator WAV is local; it is PCM16 stereo at
44.1 kHz.

The capture set is intentionally limited to derived records:

- `capture-summary.json`: active program hashes, trace-log hashes, frame windows,
  the measured input/route, program write sites consuming MAC_HI, and monitor
  summaries. It contains no firmware bytes or raw trace values.
- `csv/ROM-07-GPR.csv`, `csv/ROM-08-GPR.csv`, `csv/ROM-37-GPR.csv`: sampled
  24-bit words and signed values for every traced GPR. The absolute DSP frame is
  retained; time is relative to the first sampled frame.
- `ROM-*-GPR-summary.json`: per-register observed bounds, average, peak-to-peak,
  mean-crossing estimate, and signed-rail sample count.
- `graphs/*.svg`: six plots generated from those CSVs by the stdlib-only tool.
  `*-oscillators.svg` shows time traces; `*-bounds.svg` compares observed
  extrema with the signed 24-bit rails.

## Observations

The program dataflow decoder reports destinations written from MAC_HI. Periodic
GPR candidates below are repeated data from those active effects; the
frequencies are estimated from positive mean crossings, not asserted firmware
rates or recovered formulas. Several ROM37 windows contain fewer than four full
periods; the captured cycle count is still more than three. Other candidates
track the 20 Hz test signal and are not called modulation oscillators here.

| Effect | Program SHA-256 | Periodic candidate GPRs | Observed signed bounds | Mean-crossing estimate |
|---|---|---|---|---|
| ROM07 PHASER+REVRB | `b77666aa1aeca2357b4a66416286d84817a2786f2fa83db164d185a16d0cd120` | `22`, `23` | `22`: −8,386,580..8,388,602; `23`: −8,386,578..8,388,593 | 105 crossings each; 2.33150 Hz |
| ROM07 | same | `2F`, `32`, and derived periodic `62`, `63` | `2F`: −8,379,927..8,388,466; `32`: −8,379,929..8,388,465; `62`: −6,284,946..6,291,349; `63`: −6,291,349..6,284,946 | 25 crossings each; 0.55506 Hz |
| ROM08 FLANGER+REV | `6b670218377c1fb52e0c01d33534fda5426aaa87558c9ba491c416b4c19d3fc4` | `19`, `1A` | `19`: −8,386,578..8,388,595; `1A`: −8,386,589..8,388,601 | 105 crossings each; 2.33150 Hz |
| ROM08 | same | `1B`, `1C`, `23`, `24` | `1B`: −8,381,638..8,388,607; `1C`: −8,380,859..8,388,607; `23`: −8,381,636..8,388,607; `24`: −8,380,858..8,388,607 | 25 crossings each; 0.55506 Hz |
| ROM08 | same | coefficient candidates `25`–`2C` | `25`,`27`: 12,800..38,656; `26`,`28`: 12,544..38,400; `29`,`2B`: 533,248..559,104; `2A`,`2C`: 532,992..558,848 | 25 crossings each; 0.55493 Hz |
| ROM37 PHASER+DDL | `228e89811afaff1c864975bda65d7af0dac5c414d98abcbbf6abee24b07a98a6` | `00`, `01`, and derived periodic `27`,`28`,`92`,`94` | `00`: −8,361,401..8,388,607; `01`: −8,361,164..8,388,607; `27`: −8,361,401..8,388,607; `28`: −8,388,608..8,361,276 | 7–8 positive crossings; 0.17108 Hz |

The complete numerical records are in the per-effect summary JSON files. The
bounds are observed extrema of sampled words, not proven saturation limits.
Rail samples occur for ROM08 GPRs `1B`,`1C`,`23`,`24`,`5E` and for some ROM37
candidates. A rail hit alone cannot distinguish a clamp, wrap, arithmetic
saturation, or representation effect; no overflow or clamp claim is made.
GPR `5E` reaches +8,388,607 in 419 samples, so it is not treated as a clean
periodic coefficient. Captured periodic data and microprogram write sites are
published as a diagnostic identification, not a firmware calculation result.

## Graph previews

![ROM07 periodic candidates](graphs/ROM-07-oscillators.svg)

![ROM08 coefficient candidates](graphs/ROM-08-bounds.svg)

![ROM37 periodic candidates](graphs/ROM-37-oscillators.svg)

## Renderer connections and differential-test limits

The original OS emulator path is connected: it loaded the local OS/ROM files,
selected ROM07, executed the original microprogram and produced a WAV while
GPR reads were sampled. The proprietary input images and original WAV stay local.

The production research renderer path is connected for its supported package
set. `build/ar-dsp-lab/trollfx-audio-host` validated both private HALL and ROM02
packages and completed an authenticated ROM01 HALL render through the existing
`FactoryRuntime`. The observed run reported 89 active words, a 29,761.8945 Hz
factory reference rate, SER2 stereo input to SER1 stereo output, 48 kHz host
processing, 384,000 input/output frames, and finite PCM16 stereo output. Its
output WAV stays local. The build did not alter or install any plugin.

The branch's runtime package contract and host support only ROM01 HALL and ROM02
REVERB. No validated ROM07/08/37 production descriptors, checkpoint loader
entries, or renderer adapters exist here. Therefore a matched original versus
production trace/audio comparison for the three oscillator effects is still
blocked. It requires the other research workstream to provide effect-specific,
locally validated RUN-boundary package descriptors/checkpoints, serial route,
factory rate, initialization write schedules, and a production `FactoryRuntime`
renderer adapter for ROM07/08/37. Keep all checkpoints and raw firmware captures
local. Once provided, align RUN-relative frames, stimulus, writes and clock;
compare equal complete `I/RQ/RR/RW/W/END` windows and independently compare
rendered samples. The existing comparator does not validate capture metadata,
trace completeness, or audio samples.

## Limitations

- The emulator DSP trace interval is 32 DSP frames; faster behavior can be
  undersampled. The 20 Hz input response is distinct from lower-rate periodic
  traces, but this is a register-monitor study rather than a complete spectral
  identity proof.
- Summary frequency is an approximate mean-crossing statistic; it does not
  establish an exact oscillator period or firmware computation.
- Traces use selected registers. The CSV exports are sampled, not every-frame
  snapshots.
- HALL rendering establishes the production engine connection, not
  ROM07/08/37 differential equivalence.
- Only generated CSV, summaries, plots, hashes, and instructions are published.
  Raw emulator logs, checkpoints, firmware, and WAVs are excluded.
