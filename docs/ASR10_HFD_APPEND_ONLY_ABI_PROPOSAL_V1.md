# HFD full-range append-only ABI proposal

Status: blocked design proposal. No parameter, chunk format, or runtime
semantics have been changed for this proposal. The original raw40/raw41
migration values below are withdrawn: current evidence does not establish
them as HFD raw states.

## Public parameter plan

Keep the current 64 parameters byte-for-byte stable in order, identity,
registered names, ranges, and behavior. In particular, index30
`factory_v4_slot1_hi_freq_damping` remains its two-choice 31/32 parameter, and
index49 `factory_edit_slot_4` keeps its existing dynamic-bank meaning and
normalized choice behavior.

Append a 65th parameter at index64 for HALL HFD's full range. Give it a new
stable ID such as
`factory_v5_slot1_hi_freq_damping_full_range`, a distinct host name, and
integer display values 0–99. Its VST automation applies the observed OS-step
transition path and waits for the matching HFD write generation before
reporting application. It does not reuse index30 or index49 as a 0–99 float.

When index30 is automated, retain its current 31/32 behavior. When index64 is
automated, it controls the full-range value. It is unresolved which parameter
owns the shared DSP state when both receive host automation. VST2 delivers
`setParameter` callbacks without chunk-version or lane-origin context, and
processing may queue writes for later blocks. A "last callback wins" rule
would depend on host callback ordering and could let a legacy index30 lane
continually override index64; a "new parameter wins" rule would break old
automation. The SDK provides no evidence for a host-safe priority rule.

Before implementation, test and specify arbitration for interleaved host
callbacks, writes queued across process blocks, and project recall with both
parameters present. Until a deterministic host-compatible rule is proven,
the proposed pair must not be exposed as simultaneously writable controls and
the full-range ABI proposal remains blocked. The HALL page may show a future
full-range control only after that arbitration gate is resolved.

## Chunk migration and raw-state persistence

New chunks should store index64's display value and a versioned HFD extension
with the exact applied raw state. On load, restore raw identity only when its
display mapping agrees with the saved index64 value. If they disagree, ignore
the stale raw extension and let index64's display value drive the ordinary
OS-step path. This handles `getChunk` while a new value is queued but not yet
applied. Keep the existing HDC1 HALL DECAY extension readable; a versioned
outer extension envelope with length-delimited HDC1 and HFD1 records is one
compatible way to carry both records.

For extension-free or HDC1-only legacy MPCP v1/v2 chunks, preserve the existing
index30 choice record exactly. Do not seed an HFD raw restore target from an
ordinal inferred from its display value. The captured HFD map records ordered
GPR pairs, not a 0–127 scalar raw code. The hash-bound research artifact
`HALL_HFD_OS_RANGE_MAP_V1.json` (SHA256
`0de062aec251c927ec46d97be489231a12519d886d0915ca3c36bcbb2b292cfd`) is
classified `OS_CAPTURED_OBSERVATIONS_NOT_PRODUCTION_MAPPING`; it has 128 unique
pairs with 28 duplicate display buckets. In particular, display 31/32 do not
provide evidence for scalar raw40/raw41. There is no frozen legacy HFD chunk
fixture in this repository; the two frozen v2 fixtures cover HALL DECAY only.

Before defining migration of legacy HFD state, capture an actual pre-change
v1/v2 HFD chunk and prove its index30 values, current selected effect/bank,
display and corresponding ordered `0x6c/0x6d` pair. Only then can migration
preserve a legacy choice and initialize an appended control without guessing.
New MPCP v3 chunks must not re-run a legacy conversion. A repository-owned SDK
overlay would need to distinguish legacy v1/v2 from new v3 while preserving
the existing parameter-record layout and accepting all three versions.

The legacy index30 automation callback has no chunk-version context. Keeping
its two-choice meaning at index30 is the compatibility boundary: do not claim
that old 0/1 automation can be interpreted as a new 0–99 lane.

## Count limits and open gates

The pinned SDK exposes `AEffect.numParams` as signed `VstInt32`; its internal
parameter store is a vector, and its state writer stores the parameter count
as `uint32_t`. The SDK source has no explicit 64-parameter cap. `gen_ui.py`
allows at most 32 pages of 16 cells (512 controls), while `Q-Links.json`
addresses 16 encoder entries per tab. These are UI limits, not proof that the
Akai Force host accepts more than 64 VST parameters. The MPC/Force host's
parameter-count and project-recall limits are not specified in the inspected
SDK. A 65-parameter build therefore needs exact-candidate host simulation and
target-Force validation before release; neither was performed for this
proposal.

## Compatibility audit and implementation gate

The current relevant public state is:

| Index | Stable ID | Current meaning/state behavior |
|---:|---|---|
| 30 | `factory_v4_slot1_hi_freq_damping` | HALL HFD choice 31/32, normalized choices 0/1; production VST2 callbacks schedule the corresponding ordered `0x6c/0x6d` writes. |
| 49 | `factory_edit_slot_4` | Generic normalized `[0,1]` dynamic edit-bank route; the target control depends on selected effect and EDIT BANK. For HALL it currently routes the verified HFD 31/32 choices. |

The plugin exposes 64 parameters. The pinned SDK writer emits MPCP v2 as a
parameter count followed by ID/plain/normalized records and one length-delimited
extra-state blob. Its parser accepts v1/v2 and matches saved records to current
parameters by ID. The SDK stores parameters in a vector, writes the count as
`uint32_t`, and exposes `AEffect.numParams` as `VstInt32`; no explicit 64-item
SDK cap was found. This does not establish that the Force host, UI, or saved
projects accept a 65th host parameter.

There is no compatible route to writable HFD 0–99 under the current 64-ID
contract: index30 and index49 both have existing meanings, and chunk-version
migration cannot identify the origin of ordinary VST2 `setParameter` events.
The smallest plausible future route is append-only index64 with a new stable
ID, unchanged indices0–63, and a versioned HFD1 raw-pair extension alongside
HDC1. It is blocked until (1) a real legacy HFD v1/v2 chunk fixture and exact
state migration are established, (2) deterministic precedence for simultaneous
index30/index64 automation and queued writes is specified and host-safe, and
(3) the exact MPC/Force host accepts 65 parameters and round-trips the new
chunk. The raw transition map alone cannot satisfy these gates. No 65th
parameter, MPCP v3, HFD1 plugin integration, or raw40/raw41 migration is
implemented.
