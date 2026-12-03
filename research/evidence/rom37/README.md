# ROM-37 PHASER+DDL evidence index

Generated from the manual-derived catalog and local source-path index. Review existing evidence before running new experiments. `parameter-inventory.json` is not a recovered mapping. JSON report files explicitly distinguish missing curated findings from facts. Private captures, ROMs, firmware, credentials and full memory dumps are never copied by this tool.

Existing one-step transaction evidence, when available, is in `control-transactions.json`. These are observed points with event-correlation caveats, not full-range mappings.

## Width and modulation pulse

An original OS-driven ROM37 capture with Phase Rate 30, Width 99, Phase Center -21, feedback +83 and Notch Depth +80 shows a 5.85 s output-envelope pulse. Width reached GPR `0x8D` as `0x7F0000`; Phase Center reached GPR `0x8C` as `0xE50000`. The CPU made no further Width-register writes after the final edit during the 19.1 s capture. Parameter laws, DSP instruction operands, pulse measurement, and comparison limitations are recorded in [`width-and-modulation-pulse.json`](width-and-modulation-pulse.json). The audio and raw trace remain local.

A 200,000-frame custom Width 99 replay is now recorded in [`matched-width99-comparison.json`](matched-width99-comparison.json). The FactoryRuntime diagnostic and registry audio adapter match the direct original-core output bit for bit after latency alignment. The independent MAME-derived core diverges at frame 1 after a one-word delay RAM address difference, so physical hardware attribution remains open.

The decoded modulation path explains the emulator's asymmetric excursion: signed 24-bit Q1.23 coefficients at Width 99 and Phase Center -21 give approximately `-1.2031` at the negative LFO peak and `+0.7813` at the positive peak. The direct ES5510 core writes a saturated result at the signed rail, and GPR `0x92` repeatedly approaches its negative rail over the 19.1 s wide-Width capture. The hardware owner confirms the original ASR-10 does not produce this periodic pulse, so the rail event is an emulator symptom, not an accepted factory characteristic. See [`es5510-mac-diagnostic-variants.json`](es5510-mac-diagnostic-variants.json) for isolated diagnostic variants, test results, and unresolved hardware-specific behavior.

## ES5510 address and pulse arithmetic

The targeted follow-up isolates ROM37 frame 1, PC `0x00`: the direct core requests word `0x6478`, while the MAME-derived implementation requests `0x6477`. The cause is byte-domain versus word-domain delay-ring wrapping, not signedness, rounding, or END timing. A two-word synthetic program and the complete wrap intermediates are recorded in [`es5510-address-and-pulse-arithmetic.json`](es5510-address-and-pulse-arithmetic.json).

The previous arithmetic artifact records a snapshot-seeded trace of the PC `0x0D` MAC accumulation and its one-cycle-later writeback. It establishes the emulator arithmetic for that seed, not a cycle-perfect hardware value or the earliest hardware divergence. The ES5510 specification leaves the ROM37 PC `0x0C` ALU write to MACH undefined. Clearing MACL on that write and wrapping the accumulator to 50 bits did not remove the pulse in isolated tests; disabling signed-48 output saturation reduced it but was not a valid correction. A hardware-derived MACH/MACL and GPR `0x92` trace around PC `0x0C`-`0x0E` remains necessary before changing the production core.
