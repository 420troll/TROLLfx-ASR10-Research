# ROM12 variation-3 callback full trace — 2026-12-05

A targeted full-register OpenASR trace of callback `0x02A76A` was captured after ROM12 variation 3 was selected. It records instruction words, full D/A registers, address operands, retained state, ordered store and host write. The machine-readable vector and private-log hash are in [`variation-3-callback-full-trace-2026-12-05.json`](../research/evidence/rom12/variation-3-callback-full-trace-2026-12-05.json); proprietary firmware and raw captures remain local.

The runtime vector is: selector `05` chooses table index `1A`; the observed word at `A4 + 1A` (`0x14A2`) is zero; scale byte `20`; base byte `03`; callback target `0x030000`. With retained state `0x030111`, it computes `target−state = FFFEFEEF`, `4×state = 000C0444`, sum `000C0333`, arithmetic shift right two → state `000300CC`, then writes `GPR 85 = 0300CC`.

This resolves the prior `0x38FFF7` observation: it is the pre-shift weighted state-update sum for the earlier vector (`target 030000`, state `11FFFD`), not the callback target. That earlier vector gives `target−state=FFF10003`, `4×state=0047FFF4`, sum `0038FFF7`, and output `0E3FFD`. This corrects the prior report's “target 38FFF4” wording.
