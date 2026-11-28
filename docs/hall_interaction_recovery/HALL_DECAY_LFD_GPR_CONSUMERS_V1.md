# HALL DECAY / LOW FREQ DECAY register consumers

This cross-reference annotates GPRs `0x6E`, `0x5B`, `0x03`, `0x04`, and `0x05` in the existing decoded 89-instruction HALL Variation 1 listing. The machine artifact hash-binds the listing, schedule audit, local simulator model, and existing OS joint-parameter evidence. No new emulator capture was made.

## Direct consumers

| GPR | Explicit instruction consumers | Result destination / commit | Additional role |
| --- | --- | --- | --- |
| `0x6E` | PC `1F`: `g6e*g64`; PC `4C`: `g6e*g61` | `+DOL`, one instruction later (`20`, `4D`) | Both MACs accumulate with the internal MAC state. |
| `0x5B` | PC `20`: `g5b*g65`; PC `4D`: `g5b*g62` | `+DOL`, one instruction later (`21`, `4E`) | Inputs `g65` and `g62` are state GPRs also updated at PCs `2B` and `58`. |
| `0x03` | PCs `11`, `1B`, `2E`, `48`: `g5d*g03` | Writes `g5d` one slot later (`12`, `1C`, `2F`, `49`) | Also the implicit delay-RAM address offset for slot PC `03`. |
| `0x04` | PCs `10`, `1A`, `2D`, `47`: `DIL*g04` | `ZERO+DOL`, one slot later (`11`, `1B`, `2E`, `48`) | Also the implicit delay-RAM address offset for slot PC `04`. |
| `0x05` | PCs `0F`, `19`, `2C`, `46`: `DIL*g05` | `ZERO` sink, one slot later (`10`, `1A`, `2D`, `47`) | MAC without `+` seeds/replaces the internal accumulator; also the implicit delay-RAM address offset for slot PC `05`. |

The decoded MAC operations matter as an ordered stream. `MAC` replaces the internal accumulator with its product; `MAC+` adds to the current accumulator. `ZERO` is a write-ignored destination, but the MAC accumulator still changes. Thus the `0x05` product is available to the following `0x04` `MAC+`, whose result is sent to DOL. The later `0x03` `MAC+` writes to `g5d`; it also depends on the global accumulator and on the pipeline ordering of the neighboring `MOV MACH,DIL -> MACH` ALU instruction. These facts make the five-register block a coupled microprogram sequence, not five isolated destinations.

The four repeated DIL sequences are:

| First multiplier operation | Second multiplier operation | `g5d` state-register operation | DIL request slots |
| --- | --- | --- | --- |
| `0F` (`0x05`) | `10` (`0x04`) | `11` (`0x03`) | `0D`, `0E` |
| `19` | `1A` | `1B` | `17`, `18` |
| `2C` | `2D` | `2E` | `2A`, `2B` |
| `46` | `47` | `48` | `44`, `45` |

The schedule audit places each delayed-RAM read at DIL two instruction slots after its request. GPRs `0x03`–`0x05` have a second, independent use as the address offset in their same-numbered instruction slots (`03`/`04`/`05`, each marked `dumpD`). GPRs `0x6E` and `0x5B` have no implicit address slot because the active program ends at PC `0x58`.

## OS joint-write evidence

The existing HALL Variation 1 OS 3.53 captures repeatedly write these five registers in order: `0x6E`, `0x5B`, `0x03`, `0x04`, `0x05`. In the documented small interaction grid, `0x6E`, `0x03`, `0x04`, and `0x05` track DECAY raw state; `0x5B`'s high byte tracks LOW FREQ DECAY and its low byte tracks DECAY raw state. The six-probe grid likewise records both edit orders at DECAY 0/50/99, while explicitly withholding a complete joint formula.

Those OS correlations do not label each DSP operation's musical purpose. The 24-bit value in GPR `0x5B` is used as a whole multiplier operand; its captured high/low byte correlations do not prove separate DSP-byte semantics. This report does not assign a register to a named coefficient or a specific acoustic behavior beyond the literal operand/state flow above. It provides no formula, scaling, saturation model, or extrapolation beyond the captured grid.

## Validation

```sh
python3 tools/validate_hall_decay_lfd_consumer_crossref.py
```

The validator checks evidence hashes, all listed consumer instructions, the DIL request-to-arrival links, the implicit address slots, and the OS group order. It does not validate a musical interpretation or derive coefficients.
