# Factory Mapping-Family Research Checkpoint — 2026-11-30

The offline analyzer consumes the sparse reversible V2 catalog, V05 adjacent
transitions, the ROM-42 compressor-ratio domain, and matched HALL/ROOM LFD
captures. The current scan contains **84 ordered transitions**, **8 exact
ordered-destination/delta signatures**, **9 cross-destination delta-vector
candidates**, and **21 multi-point register-pair invariants**. These counts
are evidence groupings, not recovered production mappings or shared firmware
handlers. See [`FACTORY_MAPPING_FAMILY_CANDIDATES_V2.json`](FACTORY_MAPPING_FAMILY_CANDIDATES_V2.json)
and the source capture artifacts cited below.

## New calculation-level evidence

- **Delay-time handler family:** ROM-04 DUAL DELAYS raw selector `0x07`
  indexes table offset `0x1C` and calls `0xFFF979CC`; ROM-05 44KHZ DELAYS raw
  selector `0x06` indexes offset `0x18` and calls `0xFFF979E0`. The handlers
  multiply by `0x1E` (30) and `0x2C` (44), respectively, then add the
  operation-stream addend, add one, shift left eight and write GPR `0x0B`.
  ROM-25 MULTITAP DDL reuses ROM-04's selector `0x07`/handler `0xFFF979CC`
  with destination GPR `0x1F` and addend 8. This establishes a parameterized
  arithmetic family, not one universal handler: constants, destinations and
  offsets come from separate operation records. Ranges and overflow remain
  untested. A bounded native ES5510 probe confirms GPR `0x0B` first affects
  the implicit `READ,A_DELAY` address at PC `0x0B`: the request moves +30
  words in ROM-04 and +44 in ROM-05. The two-cycle pipeline return is recorded,
  but neither returned value is shown to feed a later arithmetic operand in
  this probe. This is address-use evidence, not complete audible lineage.
  Durable compact evidence and private-trace hashes are in
  [`ASR10_HANDLER_CALCULATION_EVIDENCE_V1.json`](ASR10_HANDLER_CALCULATION_EVIDENCE_V1.json).
- **ROM-42 COMP RATIO:** the normal editor exposed 35 choices, from 1:1
  through INF:1. All are preserved as ordered GPR `0x8B` observations in
  [`ASR10_ROM42_COMP_RATIO_OS_CAPTURE_V1.json`](ASR10_ROM42_COMP_RATIO_OS_CAPTURE_V1.json).
  The 4:1 and 5:1 values match `floor(0x7FFFFF / ratio)`, but that arithmetic
  does not reproduce the complete 35-choice domain. Do not implement it as
  the general mapping.
- **ROM-42/46/47 COMP RATIO anchors:** normal UI edits and reversals at 4:1,
  5:1 and 10:1 match across all three effects (`0x1FFFFF`, `0x199999`,
  `0x0CCCCC`). A bounded runtime trace now shows ROM-42 selector `0x09` →
  handler `0xFFF97A0A`, which reads raw indices into 24-bit table
  `0xFFFB5972` and writes GPR `0x8B`; ROM-46 at 10:1 uses the same selector,
  handler and table, and ROM-47 40:1 also uses that same path (`raw=0x21`,
  output `0x033333`). ROM-42 4:1, 5:1 and 10:1 map from directly traced raw
  indices `0x15/0x16/0x1B`. The 35-entry ROM-42 table now matches all 35
  previously captured GPR outputs; unique inverse matches establish each
  display-choice index in order. This is a captured discrete lookup, not a
  division formula. The other 32 ROM-42 indices are inverse-matched, not each
  directly traced from A6; the invalid-index guard remains unknown. Details and hashes are in
  [`ASR10_HANDLER_CALCULATION_EVIDENCE_V1.json`](ASR10_HANDLER_CALCULATION_EVIDENCE_V1.json);
  cross-effect panel report: `/tmp/trollfx_ratio_cross_effect_4647.md`.
- **BASS FC / EQ frequency pair:** existing transaction records show ROM-33
  through ROM-36, ROM-42 and ROM-49 use selector `0x09` → handler
  `0xFFF97A0A`, writing ordered complementary GPRs `0x57/0x58`. For ROM-33
  through ROM-36 the exact commits are also matched to first DSP-use values.
  The measured 1-Hz deltas differ (`0x6BC`, `0x6BD`, `0x666` by sampled
  point), so the shared handler does not justify a single linear coefficient
  increment. A bounded ROM-33 trace shows `0xFFF884BE` runs after the writes,
  services I/O status and queued RAM records, and accesses no coefficient
  table in the observed segment. Treat it as post-write housekeeping there;
  its occurrence in slots 36/42/49 is consistent but not directly attributed.
  Hashes and reversible anchors are in
  [`ASR10_HANDLER_CALCULATION_EVIDENCE_V1.json`](ASR10_HANDLER_CALCULATION_EVIDENCE_V1.json).
- **Distortion/guitar scalar writes:** ROM-11 DIST GAIN IN, ROM-12 DIST GAIN
  IN and ROM-27 DIST LEVEL IN use selector `0x10` → handler `0xFFF97A86`.
  Their operation words encode different target GPRs (`0x8F`, `0x05`, `0xA2`)
  and their coefficient scales differ. Each matched UI edit/reversal has an
  applied register commit and a matching first DSP-use event. This is strong
  evidence for shared selector-level dispatch, including use by guitar-amp
  levels, but the downstream value paths differ: ROM-27's callback emits
  `0x000B00`, while ROM-11 enters `0xFFF884BE` then table-driven helpers. Do
  not treat selector `0x10` as a common coefficient formula. Compact
  hash-bound evidence is in
  [`ASR10_HANDLER_CALCULATION_EVIDENCE_V1.json`](ASR10_HANDLER_CALCULATION_EVIDENCE_V1.json);
  report: `/tmp/trollfx_specialized_selector10_audit.md`.
- **ROM-07/08 PHASER/FLANGER RATE:** the previously missed dispatch window is
  now captured. Both controls use selector `0x0B`, handler `0xFFF97A4E` and
  word lookup table `0xFFF856D6`; raw `0x14/0x15` returns `0x03D7/0x049C`.
  PHASER writes GPR `0x8E`; FLANGER applies the same lookup result to GPRs
  `0x85` then `0x84`. The full 100-entry table is recovered and all UI values
  0–99 in variation 1 for both effects matched the table exactly in both
  directions. The direct lookup has no interpolation and emits the 16-bit
  table word zero-extended to 24 bits. Raw/display identity is supported for
  the tested variation-1 domains; operation streams in other variations were
  not live-tested. Periodic GPR `0x86` traffic is outside this handler and
  remains unassociated. Table and provenance are in
  [`ASR10_ROM07_08_RATE_TABLE_V1.json`](ASR10_ROM07_08_RATE_TABLE_V1.json);
  handler evidence is in [`ASR10_HANDLER_CALCULATION_EVIDENCE_V1.json`](ASR10_HANDLER_CALCULATION_EVIDENCE_V1.json).
- **HALL/ROOM LOW FREQ DECAY:** a matched OS edit trace at HALL DECAY 50/raw
  `0x40` shows selector `0x05` → handler `0xFFF97922`; GPR `0x5B` changes
  with LFD while the HALL companion group is refreshed. The HALL handler
  calls `0xFFF97998` to recalculate GPRs `0x03/0x04/0x05` from the unchanged
  decay input. ROOM instead uses selector `0x01` → `0xFFF9787C` and only GPR
  `0x5B` was observed in the matched window. Do not generalize the HALL
  schedule to ROOM.
- At HALL DECAY display 99/raw `0x7F`, LFD +6/+7 both produce GPR
  `0x5B=0x00007F`: the traced add-and-clamp path saturates at `0x7F`, then
  subtracts the decay byte. The remaining HALL writes are recalculated and
  remain constant across those two LFD edits. This resolves the specific
  boundary question only. A separate restored full-domain sweep did capture all 199
  displayed labels and 396/396 host-write transitions, yielding 128 distinct
  signed high-byte raw codes (−52…+75); 29 display labels resolve to different
  raw codes depending on traversal direction. Positive-side packing follows
  `min(LFD_raw, 0x7F−DECAY_raw)` in the tested contexts, with the DECAY byte
  in the low byte of GPR `0x5B`. The older CPU-range trace is incomplete
  (386/389 transition windows), and neither the negative quantizer nor its
  edge arithmetic is fully recovered. The exact direction-specific GPR output
  for every display label at baseline DECAY raw `0x34` is in
  [`ASR10_HALL_LFD_DIRECTION_MAP_V1.json`](ASR10_HALL_LFD_DIRECTION_MAP_V1.json).
  It is not a direct CPU descriptor-byte read or a formula proven to
  generalize across DECAY values. Structured handler/boundary evidence is in
  [`ASR10_HALL_ROOM_LFD_INTERACTION_CAPTURE_V1.json`](ASR10_HALL_ROOM_LFD_INTERACTION_CAPTURE_V1.json).

## Earlier family candidates and limits

- HALL/ROOM DETUNE RATE show a matching adjacent GPR `0x6A` delta; DETUNE
  AMOUNT has matching local GPR `0x68` deltas. Their handler relationship is
  unknown.
- HALL/ROOM PRE-DELAY both update ordered GPRs `[0x01, 0x08]` by `0x001E00`
  at the captured adjacent step. Range and conversion identity are unproven.
- ROM-49 BASS FC at 100/101 Hz writes GPRs `0x57/0x58` as signed 24-bit
  negatives at the observed points; the frequency curve and shared EQ
  routine remain unestablished.
- Reverb GPR pairs `0x6C/0x6D` sum to `0x7FFFFF` at recorded HFD points;
  ROOM bandwidth `0x02/0x00` has the same sum at its recorded points. This
  does not establish common semantics or conversion routines.

The combined V2+V5 evidence totals 14 of 50 slots with at least some mapping
evidence, 19 indexed historical point mappings, and zero mappings promoted
here to complete end-to-end production status. New OS captures add independent
research evidence but do not silently change the readiness registry counts.
The manual-derived 594 catalog entries include compound/documentation fields
and are not 594 independent DSP controls.

## Next high-value work

1. Investigate raw descriptor/display choice generation and any invalid-index
   guard for the now-mapped 35-choice COMP RATIO table; ROM-47 runtime evidence
   is established at 40:1, with other anchors still panel-only.
2. Trace HALL LFD negative and positive display conversion from raw mutation
   through arithmetic at multiple DECAY values and both edit orders. Keep the
   DECAY-99 saturation result as a boundary-specific fact.
3. Check operation-stream destinations and variation behavior for the
   recovered selector-0B rate table, then test another modulation control
   only if existing captures identify a promising shared selector/table.
4. Extend delay-time traces to range limits and DSP operand use. The exact
   350/351 arithmetic is established for the two handlers; do not substitute
   nominal sample rates for their observed constants.
5. Trace the BASS FC helper/table reads on ROM-33 or ROM-34 and compare the
   varying frequency steps against a second point; keep complementary-pair
   behavior separate from the nonlinear frequency conversion.
6. Trace selector-10's handler entry/exit and caller inputs for one clean
   distortion control and ROM-27 DIST LEVEL IN to determine whether conversion
   is performed before dispatch or by reusable handler logic.

Use initialized checkpoints and bounded traces. Do not repeat all-50 editor
discovery or infer shared routines from names, adjacent deltas or sparse
coefficient matches. No captured or proprietary payloads are placed in this
repository; detailed raw traces remain local.
