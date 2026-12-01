# ROM-10 CHOR+REV+DDL parameter recovery

Status: implementation-ready inventory and route evidence; complete coefficient
math is not yet recovered. Evidence is variation 1 unless stated otherwise.
Private captures and firmware are retained locally; this document contains no
ROM or firmware payload.

## Effect identity and route

ROM-10 is the 89-word `CHOR+REV+DDL` program at 29,761.895 Hz. Validated
package identity: `20e6fe0f4df56c54b9dfdea4d5b0bd02d1d67558525e89078dcafa15372afd29`.
The package route metadata is host serial `0x48`, configured input port 2 and
output port 1. Verified emulator physical bus mapping is BUS1→SER0, BUS2→SER2,
BUS3→SER3, with SER1 as the main output. These bus labels do not equal serial
port numbers. ROM-10 V0.3 feeds three independently controlled stereo sends to
those serial input pairs within one ES5510 instance. The existing single-bus
controller path remains the default for effects without a multi-bus definition.

## Live editor inventory

The OS 3.53 live editor exposes four variations and these 16 fields. Ranges are
the observed editor domains; defaults below are Variation 1 and can differ by
variation. Shared reverb controls are inherited by the ROM-10 cross-reference.

| Control | Domain | V1 default | Handler / selector | Current evidence |
|---|---:|---:|---|---|
| BUS1 REV AFTER CHOR | 0..99 | 25 | FFF978F4 / 02 | Exact table B pair; ordered GPR 7C/7D |
| BUS2 REVERB MIX | 0..99 | 25 | FFF978C6 / 0E | Exact table B pair; ordered GPR 7A/7B |
| REVERB DECAY TIME | 0..99 | 24 | FFF9792C / 03 | Ordered 6E/6C/71/72/73; raw-state/complete function open |
| LOW FREQ DECAY | -99..+99 | +5 | FFF97922 / 05 | Same ordered five-register family; only one adjacent step recorded |
| HI FREQ DAMPING | 0..99 | 1 | FFF97A2C / 0A | GPR 01/02 complementary pair; direction-sensitive; full table open |
| REVERB DETUNE RATE | 0..99 | 36 | FFF97A4E / 0B | GPR 6A; one adjacent step; handler table/math open |
| REVERB DETUNE AMT | 0..99 | 12 | FFF97A66 / 0C | GPR 6D; one adjacent step; handler math open |
| CHORUS RATE | 0..99 | 10 | FFF97A74 / 0D | Ordered GPR 90/91; one adjacent step; full table/math open |
| CHORUS AMT | 0..99 | 28 | FFF97A66 / 0C | GPR 8D; one adjacent step; shared dispatch does not prove shared formula |
| CHORUS MIX | 0..99 | 50 | FFF978E4 / 17 | Exact table A pair; ordered GPR 76/77 |
| CHORUS FEEDBACK | -99..+99 | +0 | FFF9787C / 01 | GPR 86; full signed sweep, 56 labels direction-sensitive |
| BUS3 DDL MIX | 0..99 | 25 | FFF978DE / 0F | Exact table A pair; ordered GPR 00/05 |
| DDL TIME L | 0..1500 ms | 100 | FFF979CC / 07 | Exact compact arithmetic; GPR 1A |
| DDL TIME R | 0..1500 ms | 200 | FFF979CC / 07 | Exact compact arithmetic; GPR 1B |
| DDL FEEDBACK | 0..99 | 25 | FFF97A0A / 09 | Exact complementary coefficient pair and indirect operation indices recovered; final DSP GPR destinations unresolved |
| DDL FB MOD source + amount | source choice; amount -99..+99 | WHEEL, +0 | FFF97A84 / 00 | Source WHEEL↔PBEND and amount 0↔1 edit transactions found; indirect OS state only; DSP modulation runtime unresolved |

Variation evidence: V2 changes chorus rate to 24 and mix to 99; V3 uses rate
1, amount 62 and feedback +50; V4 uses rate 30, amount 4, mix 99, DDL
feedback 0, and WHEEL +99 modulation. Do not collapse these fields to
variation-specific captured points: the editor domains above are broader.

The live editor contains no ROM-10 diffusion, HF bandwidth, or early-reflection
fields. They should not be added to this ROM-10 definition without contrary
original-editor evidence. Host wet/dry and bypass are host controls, separate
from all original bus mixes.

## Handler and calculation findings

The reusable OS dispatch families are identified above from the existing
34-transaction ROM-10 Variation 1 capture. The trace records caller selector,
handler address, parameter record and memory operations. The current evidence
establishes handler dispatch and adjacent reversible output changes, not full
coefficient functions. In particular, FFF97A4E and FFF97A66 dispatch different
control records (rate, amount, chorus amount); a shared address is not proof
that their raw transforms or tables are interchangeable.

DDL time uses selector 07 and handler FFF979CC for both independent channels,
with distinct destinations GPR 1A and 1B. ROM-10 reads the millisecond value,
multiplies by 30, adds operation-stream word `0x4EDC` and one, then shifts left
eight bits with 24-bit output. The two records share the same addend. This is
the compact implementation in `include/trollfx/rom10_delay_time.hpp`.

ROM-10 DDL feedback dispatches selector 09 to FFF97A0A, also used by unrelated
EQ controls. The handler prologue dispatches through the effect operation
stream; its feedback branch shifts the raw byte left 16 bits for the first
24-bit coefficient, then computes the complementary coefficient as
`0x7FFFFF - first`. The live operation record at A2 contains the ordered bytes
`0x60, 0x00`; these select the OS table-update operations, not direct DSP GPR
write destinations. The helper at FFFF8030 copies the updated per-effect state
row, while no feedback-correlated DSP GPR write appears in the live capture.
Thus the actual DSP GPR destinations remain unresolved. The standalone
coefficient calculation in `include/trollfx/rom10_ddl_feedback.hpp` gives raw
0 → `0x000000/0x7FFFFF`, 25 → `0x190000/0x66FFFF`, and
99 → `0x630000/0x1CFFFF`.

DDL FB MOD selector 00 dispatches to FFF97A84, whose captured path returns
without a DSP GPR write. Source changes enter indirect OS state through the
firmware's state update path; amount changes likewise touch OS state, not a
direct DSP destination. The editor/manual source choices and signed amount
domain remain represented as WHEEL, PBEND, PRESS, PEDAL, XCTRL, KBD, VEL,
KEYDN, SUSTN, FSW-L, PATCH, OFF and -99..+99 respectively. The complete
source-to-modulator routing, signed amount transform, and runtime update
cadence are not established by the available focused captures, so no host
modulation enhancement or narrowed source subset is asserted.

## Production integration status

The shared `FactoryProgramController` accepts bounded, allocation-free
arithmetic and transition-aware encoders in addition to exact point arrays.
ROM-10 Variation 1 now exposes twelve controls: four table-driven mixes,
independent DDL left/right times, high-frequency damping, reverb detune rate
and amount, chorus rate and amount, and signed chorus feedback. The feedback
encoder preserves both OS 3.53 raw-state maps and selects the increasing or
decreasing map from the previously applied host value. Its full-domain
variation-1 sweep visits all 199 labels; 56 produce different raw coefficients
by direction. The original factory program remains loaded unchanged. Host input
sends and solo controls are separate from the twelve original mappings. DDL
feedback and its original modulation route remain research-only: the OS
coefficient pair and operation indices are known, but the pair's effective DSP
destination and ordered runtime writes are not yet proven.

## Reusable local evidence

- Editor and variations: `tools/force_simulator/data/ASR10_FACTORY_EFFECT_EDITOR_INVENTORY_V04.json`, slot 10; `ASR10_PC_EDITOR_PARAMETER_SCHEMA_V1.json`.
- Full reversible Variation 1 handler transactions: local `/home/gamer/research/private-results/asr10-resumable-discovery-20261127/batch-a-v1/slot-10/slot-10-variation-1-transactions.json`.
- Repeated clean feedback/modulation checks: local `/home/gamer/research/private-results/asr10-time-mod-control/rom10-ddl-feedback/` and related `rom10-*` directories.
- Validated package/checkpoint/schedule: local `asr10-all-50-effects/validated-packages/packages/ROM-10-CHOR-REV-DDL/`; identity hashes are recorded above.
- Existing cross-effect handler calculations: `docs/FACTORY_MAPPING_FAMILY_RESEARCH_CHECKPOINT_20261130.md` and `docs/ASR10_HANDLER_CALCULATION_EVIDENCE_V1.json`.
- Physical bus mapping: emulator `src/asr10.h` and `src/asr10.cpp` in the local research checkout; isolated lane impulse work is retained in local private-results.

The native inspection CLI has bounded `--trace-read-range` and
`--trace-write-range` probes for live 68000 memory. Both accept CPU addresses
and are capped at 4096 events per run; `--trace-memory-after` gates events by
emulated time so boot-time traffic does not consume the cap. Traces contain
addresses, access sizes, values and PCs and must remain in private results.

## Production boundary

Implementation should use full editor domains and firmware-derived formulas or
lookup tables. DDL feedback GPR destinations, its modulation routing and signed
amount transform, coupled reverb/low-frequency decay calculations, and other
chorus/reverb mappings remain unresolved. The three-port input path has a
focused adapter check; Ableton listening must confirm chorus and delay
audibility and independent solo/send behavior.

## Provisional mix handler added after table extraction attempt

The local Ghidra-seeded OS segment maps at `0xFFF80000`; its payload ends at
`0xFFFAFC00`, before tables `0xFFFBAA02` and `0xFFFBAB02`. The emulator's
local split low/high ROMs are boot ROM, not the running OS address space. The
four handler bodies confirm word indexing, 16-bit reads, an 8-bit left shift,
then a second complementary lookup at index `0xFE - 2*raw`. Direct lookup uses
`2*raw`. The shared implementation is
`include/trollfx/rom10_mix_coefficients.hpp`.

The module preserves the available captures at raw 25/26 for BUS1/BUS2/BUS3,
and raw 50/51 for CHORUS MIX. Between/beyond those knots the current monotonic
piecewise-linear lookup is **provisional**, uses bounded endpoint values, and
is for listening tests only. It is not a recovered firmware table. Replace
the provisional knots with directly extracted table words when the OS runtime
memory image is accessible.
