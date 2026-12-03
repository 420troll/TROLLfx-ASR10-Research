# ROM09 Rotor Fast editor trace

A targeted original-OS trace confirms the factory Rotor Fast display value 75 is retained as raw byte `0x60` in ROM and copied to active RAM at `0x0002A7F3`. The display lookup table at `0xFFF825A9` maps raw indices `0x60`, `0x61`, `0x62`, `0x63` to 75, 76, 76, 77.

One increment writes `0x61` and displays 76. The next increment reads the duplicate values at `0x61` and `0x62`, then writes `0x62` followed by `0x63` and displays 77. This confirms the duplicate-skipping editor path for ROM09 Rotor Fast.

The capture includes DSP host writes, but they continue throughout the run and this probe does not isolate a Rotor Fast-specific DSP operand. Rotor Fast/Slow/Inertia control-to-operand arithmetic remains open. Exact step bytes, table indices, trace hash and limitations are in [`rom09-rotor-fast-edit-trace.json`](../research/evidence/ar-dsp-lab-v01/rom09-rotor-fast-edit-trace.json). Raw logs and firmware remain local.
