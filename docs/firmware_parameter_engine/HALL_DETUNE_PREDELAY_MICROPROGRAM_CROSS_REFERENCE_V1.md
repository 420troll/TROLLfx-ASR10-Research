# HALL DETUNE and PRE-DELAY microprogram dataflow

This note uses the existing decoded 89-slot ROM-01 HALL Variation 1 listing and pipeline audit. It makes no new capture and assigns only instruction-level roles.

## PRE-DELAY-associated GPRs 0x01 and 0x08

Neither register is an explicit ALU or MAC operand in the program schedule. Each is nevertheless read by the RAM address path because the instruction slot's GPR index supplies the implicit address offset whenever that slot accesses RAM:

| Slot | Instruction | RAM field | Implicit offset | Model read reaches DIL | First listed DIL consumer |
|---|---|---|---|---|---|
| PC 0x01 | `EA7DFFFF9128` | `dumpD` | GPR 0x01 | PC 0x03 | PC 0x03 ALU: `MOV g66,DIL -> g66` |
| PC 0x08 | `EB7D79699168` | `dumpD` | GPR 0x08 | PC 0x0A | PC 0x0A ALU: `MOV g67,DIL -> g67` |

The two-slot DIL arrival timing is from the referenced MAME model and schedule audit. This establishes that both GPRs affect RAM offsets and that their returned reads can reach explicit DIL consumers. It does not establish the physical delay-line meaning or the relationship between the two values.

## DETUNE-associated GPRs 0x6A and 0x68

These registers have explicit MAC use:

| GPR | Slot / word | ALU | MAC | RAM field |
|---|---|---|---|---|
| 0x6A | PC 0x36 `6A1C24599128` | `MOV g59,g24 -> g59` | `MAC g1C*g6A -> +DOL` | `dumpD` |
| 0x6A | PC 0x39 `6A1559419128` | `MOV g41,g59 -> g41` | `MAC g15*g6A -> +DOL` | `dumpD` |
| 0x68 | PC 0x37 `1568F3150128` | `ADD g15,MACH -> g15` | `MAC g68*g15 -> +DOL` | `dumpD` |

The existing write map correlates these GPRs with DETUNE RATE and DETUNE AMT. The decoded program confirms multiplier use but not musical signal names, units, scale, or complete original calculation.

## Evidence boundary

The complete cross-reference and SHA-256 provenance are in [`HALL_DETUNE_PREDELAY_MICROPROGRAM_CROSS_REFERENCE_V1.json`](HALL_DETUNE_PREDELAY_MICROPROGRAM_CROSS_REFERENCE_V1.json). Firmware, EFE/program bytes, manuals, and private captures remain local. The described pipeline timing is emulator/spec-model evidence rather than a new physical ES5510 measurement.
