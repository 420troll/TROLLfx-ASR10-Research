# HALL GPR 0x6C / 0x6D microprogram use

This cross-reference uses the existing redacted 89-word HALL Variation 1 decode and schedule audit. Their hashes and private paths are recorded in the JSON companion. The one-slot MAC writeback/accumulation semantics were checked against the pinned MAME-model and local ES5510 implementation source hashes listed there. It makes no new emulator capture and changes no firmware or plugin code.

## Decoded consumers and pipeline order

The first state branch is:

1. PC `0x26` issues a delayed-RAM read. The model audit places its DIL arrival two instruction slots later, at PC `0x28`.
2. PC `0x28` consumes DIL in `MAC DIL*g6c -> ZERO`. `ZERO` is a write-ignored constant destination in the inspected model, but the MAC accumulator still receives the product; the one-slot pending accumulator value is therefore available to the next `MAC+`. In the same instruction, the ALU moves DIL to `g5d`.
3. PC `0x29` issues `MAC+ g64*g6d -> g64`. The one-slot MAC pipeline first commits PC `0x28`'s product; PC `0x29` then multiplies the current `g64` value by `g6d` and accumulates that pending product. The resulting write to `g64` commits at PC `0x2A`.
4. PC `0x1F` occurs earlier in each program pass and uses the prior pass's `g64` in `MAC+ g6e*g64 -> +DOL`. The newly updated state is used on the following pass.

The second branch repeats the same shape: PC `0x53` requests a delayed sample, PC `0x55` uses `DIL*g6c -> ZERO`, PC `0x56` uses `MAC+ g61*g6d -> g61`, and the pending state write commits at PC `0x57`. PC `0x4C` occurs earlier in each pass and uses the prior pass's `g61` in `MAC+ g6e*g61 -> +DOL`.

So the decoded topology is a two-term recursive state update: a delayed sample weighted by `0x6C` is accumulated with a prior state weighted by `0x6D`, and the result updates `g64` or `g61`. That structure is consistent with a damping or filter section. The static evidence does not establish its measured frequency response or fully recover the original musical semantics.

## Comparison with 0x7C / 0x7D

The decoded `0x7C`/`0x7D` consumers instead multiply `SER0R`/`SER0L` at PCs `0x01`, `0x04`, `0x08`, and `0x0C`, with the MAC destination including `+DOL`. They contribute through a separate SER0-to-DOL path. They are not the GPR operands in the recursive `g64`/`g61` update.

This distinction supports keeping the OS `0x7C`/`0x7D` setup writes separate from the `0x6C`/`0x6D` pair associated with the observed HFD edit. The existing HFD OS trace covers only one adjacent display transition; it does not provide a full coefficient formula.

## Evidence limits

- The one-instruction MAC and two-slot RAM timing statements come from the existing simulator/model schedule audit, not a new hardware measurement.
- The OS association is one matched adjacent HFD edit. It supports the pair association but not full-range mapping, scaling, saturation, or variation coverage.
- No independent audio perturbation was run to measure coefficient response.
- This is not a production plugin or physical Force validation claim.
