# HFD full-range append-only ABI proposal

Status: proposal only. No parameter, chunk format, or runtime semantics have
been changed for this proposal.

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

For extension-free or HDC1-only legacy MPCP v1/v2 chunks, migrate the old
index30 choice record only when its old plain/normalized values exactly match
choice 0 or 1. Keep that index30 record unchanged, initialize index64 to the
corresponding displayed value 31 or 32, and seed the HFD raw restore target to
raw40 or raw41 respectively. The mapping is the requested legacy conversion;
it must be locked by a real legacy chunk fixture before implementation. New
MPCP v3 chunks must not re-run this migration. A repository-owned SDK overlay
would need to distinguish legacy v1/v2 from new v3 while preserving the
existing parameter-record layout and accepting all three versions.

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

The current safe route remains index30 with choices 31/32. The 65th parameter,
MPCP v3, HFD1 state extension, and raw40/raw41 migration are not implemented.
