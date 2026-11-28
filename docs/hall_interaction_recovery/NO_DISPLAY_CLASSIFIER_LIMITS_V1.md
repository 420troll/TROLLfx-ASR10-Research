# No-display classifier: evidence boundary

## Decision

The current corpus supports a **cycle-correlated observation classifier**. It does not support reliable root-cause classification of the 233 no-display observations. Do not label these rows as saturation, ignored controls, non-editable fields, or display-only updates from the present evidence.

The accepted audit has five event-observation groups: 151 rows with no host write in the correlated window; 34 with host writes but no changed register value; 29 such rows at a documented maximum candidate; 3 at a documented minimum candidate; and 16 with register changes while LCD text stayed constant. All 233 have `selected=true` and an Up trace. None has a Down trace. The audit rows contain no raw-state, handler/dispatcher identity, or encoder cursor/underline fields. A documented range endpoint is only an endpoint candidate, not proof of raw saturation.

## What the three bounded replays establish

The companion [replay artifact](NO_DISPLAY_TRIAGE_REPLAY_V1.json) contributes one representative from each broad observation class. It directly captures post-action raw bytes and identifies target dispatches, but it also exposes an important aggregation problem: a single Up window can contain multiple dispatches with different outcomes. PRIMARY SEND has an earlier changed commit followed by a repeated same-value commit. BUS1 MIX has a changed 0x7C commit at dispatch 610 followed by unchanged 0x7C/0x7D requests at dispatch 621. These events are temporally associated with the input window; direct parameter causality is unproven.

Therefore, the event classes are useful labels for **what was observed in that window**, not explanations for why the display did not change. The three examples cannot be generalized to the other 230 rows.

## Smallest useful next instrumentation

Before any wider replay, add a bounded input-event transaction capture that records (1) direct CPU-mapped A6 raw byte at selected-field idle before input, (2) cursor/underline state, (3) exact key/encoder event boundaries, (4) A3+8 selector/table target and caller PC for each dispatcher invocation, (5) ordered host requests, commits, register changes and DSP-use values, then (6) reverse transition and direct raw/display restoration. Keep matched no-edit idle windows. This allows per-action classification and avoids treating unrelated dispatches inside a broad tap window as one control's writes.

Flat `--dump-ram` output is not a substitute: it mismatches the CPU-mapped `ESP_PARAM_MEM` values at the nominal A6 offsets, and that mirroring is unexplained. The private evidence remains hash-bound in the JSON artifacts.
