# ROM-08 FLANGER+REVERB evidence

Variation 1 isolated full-OS input probes now confirm audible paths from SER0/BUS1, SER2/BUS2 and SER3/BUS3 to the SER1 stereo output. SER3 is dry and preserves left/right ordering; SER0 and SER2 are processed stereo paths with tails. See [`routing.json`](routing.json) for the derived sine and impulse measurements, method and confidence.

The validated test package manifest reflects the batch capture runner route `ASR_ROUTE=-1,-1,1,-1,0`: it feeds SER2/BUS2 and reads SER1 output. That runner route omits SER0/BUS1 and SER3/BUS3, explaining the missing modulation and dry path in this test configuration. It does not prove the original hardware factory input patch.

The four LCD variation inventories show BUS1 and BUS2 reverb mix values fixed at 25, while the phaser/flanger controls change. Isolated variation 2–4 paths are now captured in [`rom07-08-variation-routing-probes.json`](../rom07-08-variation-routing-probes.json); the same serial assignments persist. A simultaneous three-bus variation-1 tone test matches the sum of the isolated bus outputs within 1.2–1.6 PCM-count RMSE; exact internal send coefficients remain unresolved. Parameter calculations and prior findings are in the other files in this directory.
