# Factory parameter memory windows: ROM07, ROM08 and ROM37

A targeted second CPU capture records a 32-byte neighborhood centered on the retained-byte pointer (A6) for every display conversion read, across all four factory variations of ROM07, ROM08 and ROM37. The per-event window and the directly identified retained byte are in [`factory-parameter-memory-windows.json`](../research/evidence/ar-dsp-lab-v01/factory-parameter-memory-windows.json).

This extends the prior exact lookup-backed raw-byte inventory with neighboring memory evidence. The bytes outside the center pointer are intentionally not labeled as parameters: they may include other controls, descriptors or editor data. Mapping every neighboring byte to its semantic control still requires descriptor-pointer attribution. Firmware and raw traces stay local.
