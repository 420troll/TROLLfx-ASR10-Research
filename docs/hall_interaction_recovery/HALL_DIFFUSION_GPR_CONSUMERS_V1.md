# HALL DIFFUSION-correlated GPR consumers

This is a static operand and pipeline cross-reference for GPRs `0x07`, `0x09`, `0x0A`–`0x0C`, and `0x14` in the existing decoded 89-word HALL Variation 1 program. The companion JSON binds the private decoded listing, schedule audit, local ES5510 model, and the existing selector `0x06` 50→51 dispatch artifact. No new capture was run.

## Explicit operands and additional address uses

| GPR | Explicit MAC consumers | Result / timing | Same-numbered RAM offset |
| --- | --- | --- | --- |
| `0x07` | PC `21`, `4E`: `DIL*g07` | `ZERO+DOL`, commits at `22`, `4F`; `MAC+` uses prior accumulator | PC `07`, `rdD` |
| `0x09` | PC `23`, `50`: `g5d*g09` | Writes `g5d`, commits at `24`, `51`; `MAC+` depends on prior accumulator | PC `09`, `dumpD` |
| `0x0A` | PC `22`, `4F`: `DIL*g0a` | `ZERO` sink, commits at `23`, `50`; `MAC` seeds/replaces the accumulator consumed by the next PC | PC `0A`, `rdD` |
| `0x0B` | PC `26`, `53`: `g5e*g0b` | `+DOL`, commits at `27`, `54`; operand `g5e` is loaded from DIL at PC `24`/`51`, committing at `25`/`52` | PC `0B`, `rdD` |
| `0x0C` | PC `25`, `52`: `g5d*g0c` | `+DOL`, commits at `26`, `53`; `MAC+` consumes the accumulator seeded by preceding `DIL*g14` | PC `0C`, `dumpD` |
| `0x14` | PC `24`, `51`: `DIL*g14` | `ZERO` sink, commits at `25`, `52`; seeds/replaces the accumulator used by next `g5d*g0c` step | PC `14`, `rdD` |

Every explicit `DIL` operand above is tied by the schedule audit to a delayed-RAM request two instruction slots earlier. For example, PC `0x1F` requests the value used at `0x21`, PC `0x20` supplies `0x22`, and PC `0x22` supplies `0x24`. The second schedule half repeats at `0x4C`→`0x4E`, `0x4D`→`0x4F`, and `0x4F`→`0x51`.

These GPRs also have implicit address roles: at any listed same-numbered slot with RAM access, the GPR value is used as that instruction's delay-RAM address offset, independently of explicit MAC operands. Thus the register sets are consumed by both explicit data paths and delay-memory addressing.

## Ordered accumulator observations

The program uses a single pipelined MAC accumulator. `MAC` replaces its prior value with the new product; `MAC+` accumulates with the current value. `ZERO` ignores a destination write but does not suppress the internal accumulator update. This explains why PC `0x22`'s `DIL*g0a` accumulator product feeds PC `0x23`'s `g5d*g09` update, and why PC `0x24`'s `DIL*g14` result participates in PC `0x25`'s `g5d*g0c` DOL operation. Each result commits one slot after issue. Nearby ALU operations and accumulator updates must be evaluated in the emulator's documented order; the table does not reduce these sequences to independent formulas.

## Selector 0x06 OS capture

The existing matched DIFFUSION 50→51 trace records selector `0x06` at handler `0xFFF97982`, followed by these ordered writes:

`0x07=0x410000`, `0x09=0xBF0000`, `0x0A=0x5EFDFF`, `0x0B=0x33CC00`, `0x0C=0xCC3400`, `0x14=0x6B0A2A`.

That is an OS edit-to-write correlation for one adjacent display transition. It does not label the audible role of the instruction consumers, reveal a complete display/raw/register map, or justify a diffusion formula. No acoustic interpretation is inferred here.

## Validation

```sh
python3 tools/validate_hall_diffusion_gpr_consumers.py
```
