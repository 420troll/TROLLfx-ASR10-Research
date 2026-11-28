# HALL BANDWIDTH: GPR 0x02 and GPR 0x00 microprogram cross-reference

## Finding

The matched original OS 3.53 HALL BANDWIDTH 50→51 edit writes `GPR 0x02=0x410000`, then `GPR 0x00=0x3EFFFF`. Selector 0A's decoded transform makes these a complementary pair for the observed state byte: `raw<<16` and `0x7FFFFF-(raw<<16)`. The pair sums to `0x7FFFFF` for this case.

The two registers have different microprogram data paths. `GPR 0x02` is **not** an explicit ALU or MAC operand in HALL PC 0x02. It is consumed implicitly by the ESP RAM address generator as the per-slot offset for PC 0x02's RAM operation. `GPR 0x00` is an explicit multiplier in MAC state-update operations at PCs 0x27 and 0x54. Thus the observed `0x00` value is the complement-side MAC multiplier in this captured program state. These findings do not establish the full audible meaning of the BANDWIDTH control.

## GPR 0x02: implicit delay-memory address input

HALL instruction word `0xEE7BFFFF9168` at PC 0x02 has RAM-control bits `101b`, decoded as a delay-line read / dump-FIFO operation. The instruction's explicit MAC uses `GPR 0x7B` and `SER2R`; its explicit ALU operands do not use `GPR 0x02`. The ESP specification and MAME implementation describe a separate address path: for RAM-accessing slot `p`, `GPR[p]` supplies that slot's offset. Therefore PC 0x02 uses `GPR[0x02]` to form its RAM address independently of the ALU/MAC operands.

In the referenced MAME pipeline model, a delay RAM read issued at slot `p` reaches DIL at `p+2`. The PC 0x02 result therefore reaches DIL at PC 0x04, whose decoded arithmetic has no DIL operand. PC 0x03 issues a newer delay read that reaches DIL at PC 0x05 before any later DIL consumer. A full scan of the 89-slot Variation 1 schedule found no DIL consumer of the PC 0x02 read result.

The address audit reconstructs example word addresses from a checkpoint and the modeled DBASE/DLENGTH/MEMSIZ behavior. For `GPR02=0x6E0000`, it estimates `0x4A8D–0x4A8E`; for `0x700000`, `0x4C66–0x4C67`. These have a one-word phase ambiguity and are not observed bus transactions. The source capture has no ESPRAM events. Instruction memory stayed static while the host changed GPR02 values.

## GPR 0x00: explicit MAC multiplier

The decoded instructions at PCs 0x27 and 0x54 both execute `MAC+ g5F*g00 -> g5F` with D-RAM writes. This establishes explicit multiplier use in the state update. PC 0x00 also assigns `GPR[0x00]` its generic implicit offset role if that RAM slot accesses memory; the cross-reference does not identify that use as the BANDWIDTH pair's primary role.

## Limits

The address-generation and two-slot latency claims are emulator/specification-model evidence, not a fresh hardware timing measurement. There is no direct ESPRAM bus trace for the bandwidth probe. The lack of a DIL consumer for the PC 0x02 read does not prove that the request has no audible or indirect effect. The GPR0 complement relationship is directly supported for the cited selector-0A sample and exact handler transform; no coefficient units, full display/raw mapping, production VST behavior, or exclusive parameter semantics are claimed.

Machine-readable fields, exact hashes, PC words, values, and limitations are in [`HALL_BANDWIDTH_MICROPROGRAM_GPR02_GPR00_CROSS_REFERENCE_V1.json`](HALL_BANDWIDTH_MICROPROGRAM_GPR02_GPR00_CROSS_REFERENCE_V1.json).
