# HALL selector 05/06 revalidation against mapped OS 3.53 boot ROM

This bounded update separates correct-image static decoding from runtime association. It supersedes the older claim that DIFFUSION's selector/target was wholly unknown for the sampled 50→51 edit. It does not establish a complete raw/display mapping or generalize the samples to other variations.

## Provenance

Static source is the locally mapped, interleaved OS 3.53 boot ROM `/home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin`, SHA-256 `fe290ea4e52e7c9d229cc6e19529fdc6e5b33e74ddfcd54345660121a19cabbf`, mapped at `0xFFF80000`. Decodes are Motorola 68000 big-endian. The previous attribution artifact's disassembly source at the same base was a different OS payload; its captured runtime facts remain useful, but its static code identity is superseded here.

Runtime evidence is pre-existing and private: the LFD CPU trace and DIFFUSION midpoint dispatch trace listed in the JSON. No new sweep or capture was performed. The 198-transition DIFFUSION display sweep remains an independent display-domain result; it does not expose raw bytes for every display value.

## Selector 05: HALL LFD wrapper and shared DECAY/LFD routine

At `FFF97922`, selector 05's wrapper decrements A6, calls `FFF9792C`, restores A6, and returns. The shared routine reads `(A6)` as unsigned DECAY, writes the first streamed target, then reads `(A6+1)` as signed LFD, computes `clamp(DECAY + LFD, 0, 127) - DECAY`, and writes the second streamed target. The second target is conditional on the next operation-stream byte being nonzero. This routine has no explicit display-range clamp; it clamps the intermediate sum to 0..127. It does not mutate either parameter byte.

The existing runtime window identifies selector 05 at A3+8, table `FFFF8048` offset `0x14`, target `FFF97922`, A6 `02A6EE`; the wrapper makes the shared body see DECAY at `02A6ED` and LFD at `02A6EE`. The bounded stream prefix is `05 6E 5B`; the two ordered targets are therefore GPR 6E then GPR 5B. At DECAY raw `0x34`, LFD raw `+8 -> +7` yielded `6E=00340000`, `5B=00070034`; reverse edit restored `5B=00080034`. Existing sweep validation covers 385 completed LFD steps at fixed DECAY raw `0x34` and 197 completed DECAY steps across 0..127 at fixed LFD raw `0x08`; no claim is made that the LFD sweep covered all 256 possible bytes. The four co-emitted GPRs 03/04/05/6E are re-emitted on LFD edits; whether 03/04/05 are recalculated or copied from cached state remains unresolved.

Static code byte hashes: wrapper `FFF97922..FFF9792C`, SHA-256 `f98bd540889c028d0385147d3979e73c83d0a0b0cb451e74b593063e4f7e20c2`; shared routine `FFF9792C..FFF97962`, SHA-256 `f38632e68b5af396247f27b8ed5f82ed8860f802e734dc07ae8c6e015321befc`.

## Selector 06: HALL DIFFUSION

The correct boot-ROM wrapper at `FFF97982` forms its first input as raw byte `(A6) << 8` and calls `FFF97998`. After that three-write group, it tests the next operation-stream byte. Zero returns; nonzero forms a second input `(A6) * 0xCC` and calls the same helper again. The helper emits three ordered values using streamed GPR destinations: `x<<8`, `-x<<8`, and `ASR32((-x*x + 0x3fffffff), 7)`, where multiplication is signed 16×16 and the addition/shift are 32-bit. There is no explicit display or legal-domain clamp in these instructions. The exact active raw domain and any upstream clamp are not established by this sample.

At the existing midpoint capture, the panel edit is display 50→51 and the dispatch record shows selector `06`, table target `FFF97982`, A3 `02A4E6`, A6 `02A6EF`, and state byte `0x41` at A6. The captured stream prefix is `06 07 09 0A`, sufficient to identify the selector and first group's targets. Six consecutive output values match two helper invocations: first `07=410000, 09=BF0000, 0A=5EFDFF`; second `0B=33CC00, 0C=CC3400, 14=6B0A2A`. The latter destinations are evidenced by the ordered runtime writes, not by the four-byte logged stream prefix. For raw 0x41, helper inputs are `0x4100` and `0x33CC`; the third outputs match the decoded 32-bit arithmetic exactly.

Evidence limit: the trace records the indirect dispatch target and output writes but has no instruction sample at PCs `FFF97982` or `FFF97998`; static code proves that target's call structure, and the runtime group is a strong arithmetic/output match, not direct PC-level proof that the helper executed in this window. The trace does not show the before/after write to the diffusion state byte, and therefore does not prove whether the control's raw state itself changed from 0x41 or whether that byte is the selected value after the edit. The display sweep covers 0..99 transitions (198 requested transitions) but no complete display→raw table is currently tied to the traced A6 address.

Static code byte hashes: wrapper `FFF97982..FFF97998`, SHA-256 `dce760d620d52e23e515f3003b20c864dffa218adcb9d60776a9965a28c637d1`; helper `FFF97998..FFF979CC`, SHA-256 `ef706de6146b97093922a2533160d177ad82eca2a144bf0f45c54dc18212bb23`.

`FFF97998` is called by selector 06's decoded wrapper (first group unconditionally, second group conditionally). Selector 05 instead calls `FFF9792C`; it does not use `FFF97998` in this path. The two selectors must not be conflated.

## Remaining evidence needed

For DIFFUSION, link the full display→raw table to A6 `02A6EF`, capture the state byte before and after a known single edit, and log operation stream bytes beyond the four-byte prefix if exact second-group destination provenance is needed. This is a narrow instrumentation follow-up, not a reason to repeat the 198-step display sweep. For LFD, resolve DECAY-first versus LFD-first equivalence and the source of the other co-emitted coefficients only if a matched checkpoint/instruction-memory trace becomes available.
