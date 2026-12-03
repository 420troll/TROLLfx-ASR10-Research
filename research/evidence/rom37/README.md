# ROM-37 PHASER+DDL evidence index

Generated from the manual-derived catalog and local source-path index. Review existing evidence before running new experiments. `parameter-inventory.json` is not a recovered mapping. JSON report files explicitly distinguish missing curated findings from facts. Private captures, ROMs, firmware, credentials and full memory dumps are never copied by this tool.

Existing one-step transaction evidence, when available, is in `control-transactions.json`. These are observed points with event-correlation caveats, not full-range mappings.

## Width and modulation pulse

An original OS-driven ROM37 capture with Phase Rate 30, Width 99, Phase Center -21, feedback +83 and Notch Depth +80 shows a 5.85 s output-envelope pulse. Width reached GPR `0x8D` as `0x7F0000`; Phase Center reached GPR `0x8C` as `0xE50000`. The CPU made no further Width-register writes after the final edit during the 19.1 s capture. Parameter laws, DSP instruction operands, pulse measurement, and comparison limitations are recorded in [`width-and-modulation-pulse.json`](width-and-modulation-pulse.json). The audio and raw trace remain local.

A 200,000-frame custom Width 99 replay is now recorded in [`matched-width99-comparison.json`](matched-width99-comparison.json). The FactoryRuntime diagnostic and registry audio adapter match the direct original-core output bit for bit after latency alignment. The independent MAME-derived core diverges at frame 1 after a one-word delay RAM address difference, so physical hardware attribution remains open.

The decoded modulation path explains the asymmetric excursion: signed 24-bit Q1.23 coefficients at Width 99 and Phase Center -21 give approximately `-1.2031` at the negative LFO peak and `+0.7813` at the positive peak. The direct ES5510 core MAC clamps overflow to the signed rail, and GPR `0x92` repeatedly approaches its negative rail over the 19.1 s wide-Width capture. This calculation and instruction sequence are in the pulse evidence JSON; physical silicon attribution remains conditional on the separately recorded delay-address mismatch.

## ES5510 address and pulse arithmetic

The targeted follow-up isolates ROM37 frame 1, PC `0x00`: the direct core requests word `0x6478`, while the MAME-derived implementation requests `0x6477`. The cause is byte-domain versus word-domain delay-ring wrapping, not signedness, rounding, or END timing. A two-word synthetic program and the complete wrap intermediates are recorded in [`es5510-address-and-pulse-arithmetic.json`](es5510-address-and-pulse-arithmetic.json).

The same artifact records a snapshot-seeded trace of the PC `0x0D` MAC accumulation and its one-cycle-later writeback. The signed 48-bit accumulator crosses its negative limit and writes the negative Q1.23 rail to GPR `0x92`; this is upstream coefficient clipping that drives the periodic output pulse. The artifact marks the saved-pipeline limitation and gives a physical ES5510 fixture procedure for deciding which address arithmetic matches silicon.
