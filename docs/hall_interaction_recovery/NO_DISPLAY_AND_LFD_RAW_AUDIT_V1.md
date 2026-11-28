# No-display observations and HALL LFD raw-state audit

This note records a read-only audit of the accepted factory discovery dataset and the existing HALL LOW FREQ DECAY trace. The source datasets and raw emulator logs remain private; no frozen source artifact was edited.

## Hash-bound analysis artifact

Private machine artifact:

`/home/gamer/research/private-results/asr10-no-display-lfd-analysis-20261128/focused-audit-v1.json`

SHA-256: `95aa90186d077e1f336f1f9b93705dc05b6e9d3697bc6ab56d40541afe28fcb9`

It contains row-level classifications for the 233 no-display observations, all parsed HALL LFD display-step and direct memory-write records, and source hashes.

Sanitized display-to-raw observation table: [HALL_LFD_DISPLAY_RAW_OBSERVATION_TABLE_V1.json](HALL_LFD_DISPLAY_RAW_OBSERVATION_TABLE_V1.json), SHA-256 `ede519f0a3f0801e3ee55e3f78b366d139d2a9d0794765e794221441b18dce19`. The table has a row for each displayed value from −99 through +99, separate up/down arrival observations, and separate path-start states. Empty directional entries mean unobserved. It is a lookup evidence table; it does not assert a signed-linear formula.

Focused artifact validation: `python3 tests/test_hall_lfd_display_raw_evidence.py` (4 checks).

## 233 no-display observations

The accepted dataset is `factory-parameter-discovery-v1.json`, SHA-256 `30e09a6773d6b5fef9969db63f96e8c1c3e4aae2b7e793938a519637d6e55484`.

| Observed activity after the bounded Up input | Count | What the evidence supports |
|---|---:|---|
| No host request or register commit observed | 151 | No DSP write was observed in the correlated window. Cursor targeting, raw-only updates, an inactive control, and endpoint behavior remain indistinguishable. |
| Host request/commit observed, no register value changed | 66 | Includes 29 documented-maximum and 3 documented-minimum candidates. These may be saturation, a coefficient plateau, or same-value writes; raw state was not sampled. |
| Register values changed while LCD text stayed unchanged | 16 | A register change was temporally associated with the probe. The correlator does not prove every change was caused by the selected field. |

All 233 rows have a field-selection marker, an Up trace window, a no-change observation, and parameter timing; none has a Down trace. The pilot rows are partial. The dataset does not capture an underline/cursor state or raw parameter RAM for these probes. Therefore the strict counts are: **0 proven display-only**, **0 proven raw saturation**, **0 proven timeout/navigation failure**, and **233 unresolved at raw-state level**. The 32 endpoint cases are candidates only, not saturation findings.

## HALL LOW FREQ DECAY raw observations

The existing original OS range trace directly records writes to byte `A6+1 = 0x02A6EE`. The raw log SHA-256 is `878f885b556200f93126a131d5385bf841ac698a9bf5b5fbe68c232c57d42b57`.

The four captured paths contain 386 completed display transitions and 498 ordered byte writes. Each step has at least one raw write. Ordered old/new bytes are continuous within each path when initialized from its captured starting byte. One initial `to_min` step lacks a BEGIN marker; its DONE event and direct `0x09→0x08` memory write are preserved. The log also has four incomplete BEGIN markers without DONE; these are retained as incomplete and excluded from completed transitions.

| Display | Observed byte at `0x02A6EE` | Evidence context |
|---:|---:|---|
| −99 | `0x81` | Down-arrival endpoint; the separate up-segment starts at this display with `0x80`. |
| −98 | `0x82` | Up and down arrival. |
| −1 | `0xFF` | Down arrival. |
| 0 | `0x00` | Down arrival. |
| +1 | `0x02` | Down arrival. |
| +5 | `0x07` | Down arrival. |
| +6 | `0x08` | Initial state and down arrival. |
| +7 | `0x09` | Up and down arrival. |
| +99 | `0x7F` | Up endpoint. |

The display-to-byte relation is not a signed linear conversion: for example, display `+1` is observed at byte `0x02`, while display `−1` is `0xFF`. The trace associates 53 displayed values with two distinct raw bytes across captured directions. Four path starts are also recorded separately (`+6/08`, `+99/7F`, `+7/09`, `−99/80`). All 256 byte values occur somewhere in these path-start or ordered-write observations, but some are transient inside a single display step; this does not mean all 256 are stable selectable states. See the private JSON for the complete directional table and ordered writes.

This is original OS display/raw storage evidence for HALL variation 1. It does not provide coefficient formulas, establish other variation behavior, or classify the 233 unrelated no-display probes.
