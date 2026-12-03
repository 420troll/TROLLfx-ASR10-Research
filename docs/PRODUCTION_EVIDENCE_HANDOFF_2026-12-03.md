# Production evidence handoff — routing and ROM07 Phase Depth

This handoff pins the published research sources for production integration. The
repository is `420troll/TROLLfx-ASR10-Research`; all paths below are relative to
the repository root. Source evidence is data and documentation only; it does
not include production implementation.

## Complete serial routing screen

Pin: `179948d503788802b7424e1e31d70236b8c5740d`

Primary files:

- `research/evidence/serial-routing-matrix.json`
- `research/evidence/serial-routing-impulse-classification.json`
- `research/evidence/serial-routing-isolated-tone-probes.json`
- `research/evidence/serial-routing-empirical-gain-ratios.json`
- `research/evidence/validated-package-route-audit.json`
- Per-effect entries: `research/evidence/romNN/routing.json`

Coverage is 50 ROM slots × 3 serial input buses (150 route observations),
using variation-1 isolated probes. The impulse artifact provides standardized
numerical windows for 144 routes and reuses earlier summaries for the other 6.
Its classifications indicate response shape; they do not identify an effect
algorithm or by themselves prove exact mix coefficients.

Physical serial mapping supported by the isolated probes and OpenASR pump
source: BUS1→SER0, BUS2→SER2, BUS3→SER3; stereo output→SER1. The matrix's
default stereo-insert field remains intentionally null where no single
production default was directly verified. Package route audit data describes
capture-runner input selection separately from hardware bus topology.

Related routing pins:

- `8037c6dc365627b29b0894a80f4b27781fd39282` — ROM07/08 variation 2–4 routing consistency; paths `research/evidence/rom07/routing.json`, `research/evidence/rom08/routing.json`.
- `21441c5ceaf3628e96dde1d7898155571553a6c8` — ROM07/08 additive bus-mix observations; path `research/evidence/rom07-08-bus-mix-coefficients.json`.
- `78aba000d8a53f83a23a1e4e8be8b13329493bc6` — ROM06 and ROM09–13 route classification; paths `research/evidence/rom06/routing.json`, `research/evidence/rom09/routing.json` through `rom13/routing.json`.
- `7927cfd88504ebc76e1ffe5d49434f1f7cc5759d` — empirical gain-ratio and validated package route audit; paths `research/evidence/serial-routing-empirical-gain-ratios.json`, `research/evidence/validated-package-route-audit.json`.

For production, use the serial assignments above as the physical ports, and
consult the route-specific observations before choosing active input buses.
Do not infer that every bus is a stereo duplicate or that every measured route
has the same gain.

## ROM07 Phase Depth

Full-domain pin: `c3ad1472dde3ba4cc3c33215f76821e83dbd18ca` (includes the
factory raw values for all four variations). The full 0–99 sweep was introduced
at `e794754afa03e027078c4a989c1906eb6cfa46ca`.

Primary sources:

- `research/evidence/rom07/phase-depth-calculation.json`
- `research/evidence/rom07/parameter-mappings.json`
- `research/evidence/rom07/parameter-inventory.json`
- `research/evidence/rom07/README.md`

Recovered facts:

- UI control `PHASE DEPTH`, display domain 0–99, descriptor byte `0x0D`.
- Full directional display-to-raw table is in `phase-depth-calculation.json`;
  the editor's raw index is an unsigned byte and duplicate display values are
  skipped by the original editor stepping path.
- DSP write: `GPR[0x88] = raw * 0x010101` (24-bit repeated-byte coefficient).
- Factory raw is `0x7F` in Variations 1–4, giving `GPR[0x88]=0x7F7F7F`.
- The first statically identified ROM07 program instruction with GPR `0x88`
  as a source is word index `0x3C`, `0x8844F3321128`.

Evidence caveats: selector byte `0x0D` is observed in the descriptor but the
dispatch target was not isolated; the first consumer is a static program
operand match, not a live execution-order trace. These qualifications are
recorded in the JSON. Keep Phase Width and Phase Depth as independent controls.

## Research checkpoint

The ROM37 ES5510 diagnostic comparison is closed and deferred until physical
hardware instrumentation is available. Production ChatGPT owns its ROM37-only
modulation limiter; no shared ES5510 core change is requested or implied by
the research evidence in this branch.

## Continuous CPU processing evidence

- ROM09 rotor switch state and reversed-byte bound-word construction:
  commit `af5d7e7` (`research/evidence/rom09/rotor-switch-retained-state.json`).
  Correction: the 2026-12-03 targeted operand trace supersedes the earlier
  low-RAM state addresses and bound-word explanation. See
  `docs/ROM09_ROM11_13_TARGETED_OPERAND_HANDOFF_2026-12-03.md` and the updated
  evidence file.
  The selector threshold, edge-toggle state, step update and bound words are
  recovered. The exact per-source selected endpoint truth table and direct
  dynamic reads of the retained words remain open.
- ROM11–13 continuous callback equations: commit `aa20479`
  (`research/evidence/cpu-continuous-processing-rom11-13.json`). ROM11's
  one-byte slew, ROM12's 3/4 recurrence to GPR 0x85, and ROM13's direct signed
  byte state assignment associated with GPR 0x91 are specified in terms of
  live table/descriptor operands. ROM11's helper destination and the 0x801E
  signed-byte packing for ROM13 remain unresolved.
  Correction: the 2026-12-03 focused capture confirms ROM11 writes GPR 0x86,
  resolves all four ROM12 factory first-update vectors (including unsigned
  source-word arithmetic), and confirms the four ROM13 GPR 0x91 writes. The
  updated `research/evidence/cpu-continuous-processing-rom11-13.json`
  supersedes the destination and factory-operand gaps above.
