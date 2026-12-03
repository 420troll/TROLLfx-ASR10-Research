# ROM-08 FLANGER+REVERB evidence

Variation 1 isolated full-OS input probes now confirm audible paths from SER0/BUS1, SER2/BUS2 and SER3/BUS3 to the SER1 stereo output. SER3 is dry and preserves left/right ordering; SER0 and SER2 are processed stereo paths with tails. See [`routing.json`](routing.json) for the derived sine and impulse measurements, method and confidence.

The validated factory package manifest enables serial input port 2 and output port 1 only. That input assignment omits SER0/BUS1, which carries the modulation path, explaining the missing modulation in the current package configuration. It also omits the separately observed SER3 dry path.

Only variation 1 has been measured. Other variations, exact bus mix coefficients and simultaneous input summation remain unresolved. Parameter calculations and prior findings are in the other files in this directory.
