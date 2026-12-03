# ROM-07 PHASER+REVERB evidence

Variation 1 isolated full-OS input probes now confirm audible paths from SER0/BUS1, SER2/BUS2 and SER3/BUS3 to the SER1 stereo output. SER3 is dry and preserves left/right ordering; SER0 and SER2 are processed stereo paths with tails. See [`routing.json`](routing.json) for the derived sine and impulse measurements, method and confidence.

The validated test package manifest reflects the batch capture runner route `ASR_ROUTE=-1,-1,1,-1,0`: it feeds SER2/BUS2 and reads SER1 output. That runner route omits SER0/BUS1 and SER3/BUS3, explaining the missing modulation and dry path in this test configuration. It does not prove the original hardware factory input patch.

The four LCD variation inventories show BUS1 and BUS2 reverb mix values fixed at 25, while the phaser/flanger controls change. Isolated variation 2–4 paths are now captured in [`rom07-08-variation-routing-probes.json`](../rom07-08-variation-routing-probes.json); the same serial assignments persist. A simultaneous three-bus variation-1 tone test matches the sum of the isolated bus outputs within 1.2–1.6 PCM-count RMSE; exact internal send coefficients remain unresolved. Parameter calculations and prior findings are in the other files in this directory.

## Phase Depth

Variation 1 Phase Depth was swept over the complete 0–99 domain in both directions while Phase Width stayed at 75. The original display table maps raw state to display; duplicate display values yield direction-dependent retained bytes. The DSP parameter law is `GPR[0x88] = raw * 0x010101` (24-bit), confirmed at every display step. Full directional tables, descriptor evidence, observed CPU addresses and remaining limits are in [`phase-depth-calculation.json`](phase-depth-calculation.json). The raw CPU/DSP capture remains local. The exact selector dispatch handler and live DSP instruction execution order are not yet established.
