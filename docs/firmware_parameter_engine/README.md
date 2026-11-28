# Original OS handler fingerprints

`EXISTING_HANDLER_FINGERPRINT_GROUPS_V1.json` consolidates existing ROM-01 HALL and ROM-03 ROOM dispatcher evidence. It groups exact shared ROM entry points and the `FFF97998` coefficient emitter, records the full 14-operation ROOM DECAY refresh pass, and separates directly observed handlers from descriptor/table-only candidates. The ROOM pass is not interpreted as saying every dispatched operation was caused by the selected DECAY edit.

The strongest reusable Pass A lead is the shared `FFF97998` three-output arithmetic emitter called from both selector-03 decay and selector-06 diffusion handlers. Its caller inputs, call/return PCs, destination order, existing HALL/ROOM value checks, and observed D3 upper-word precondition are recorded in the machine index. Selector 0A also shares entry `FFF97A2C` across HFD and bandwidth descriptors, but the operands select different output GPR pairs and its helper routines are outside the available OS payload.

The focused `EXISTING_HANDLER_FINGERPRINT_GROUPS_V1.json` retains HALL/ROOM code-analysis claims whose firmware-image provenance is under correction. A later audit found the imported floppy payload had been decoded at the boot-ROM address range; the runtime code at FFF97xxx is in the interleaved boot ROM. Therefore static instruction sequences attributed to those addresses must be considered unvalidated until boot-ROM-backed CPU traces confirm them. The new `PASS_A_ALL50_HANDLER_FINGERPRINT_INDEX_V1.json` is separate: it indexes the 50-slot automated discovery dataset with 1,612 bounded edit transactions, 2,303 observed dispatches, 4,161 ordered host GPR requests and 316 exact invocation fingerprints across 26 selectors. These are transaction-window invocation groupings, not unique formulas or proof that every write was caused by the selected field. Slot 1 HALL remains represented by its existing pre-collated compact capture.

Validate both indexes with:

```sh
python3 -m jsonschema -i docs/firmware_parameter_engine/EXISTING_HANDLER_FINGERPRINT_GROUPS_V1.json docs/firmware_parameter_engine/existing_handler_fingerprint_groups.schema.json
python3 -m jsonschema -i docs/firmware_parameter_engine/PASS_A_ALL50_HANDLER_FINGERPRINT_INDEX_V1.json docs/firmware_parameter_engine/pass_a_all50_handler_fingerprint_index.schema.json
python3 -m unittest tests.parameter_controls.test_existing_handler_fingerprint_groups tests.parameter_controls.test_pass_a_all50_handler_fingerprint_index
```

`SELECTOR_COVERAGE_TRIAGE_ALL50_V1.json` ranks the observed selectors by unique effect labels, field-name reach and transaction evidence volume. The ranking is a work-prioritization aid only: the source is windowed, some selectors are display/state operations with no observed host write, and reach does not prove a shared formula or causal write attribution. Rebuild it reproducibly with:

```sh
python3 tools/original_os_reference/rank_selector_coverage.py \
  docs/firmware_parameter_engine/PASS_A_ALL50_HANDLER_FINGERPRINT_INDEX_V1.json \
  docs/firmware_parameter_engine/SELECTOR_COVERAGE_TRIAGE_ALL50_V1.json
python3 -m unittest tests.parameter_controls.test_selector_coverage_triage
```

`HALL_SELECTOR03_BOUNDED_RUNTIME_TRACE_V1.json` records a bounded boot-ROM instruction trace of HALL Variation 1 selector 03 calling `FFF97998`. The observed normal OS call at D2=`0x3400`, D3=`0x00007fff` produces ordered GPR 03/04/05 payloads `0x340000`, `0xcc0000`, `0x6adfff`. The executable model now follows exact word and longword operations across all 16-bit arithmetic inputs, including the `NEG.W` overflow endpoint at `0x8000`; exhaustive arithmetic tests do not make those inputs legal or reachable from a caller. A separate direct helper probe matches D2=`0x4000` as `0x400000`, `0xc00000`, `0x5fffff`; it carries no DSP first-use claim. The same bounded trace documents adjacent DECAY/LFD writes and HALL PRE-DELAY's second selector-07 destination. See `FFF97998_EXACT_WIDTH_EXECUTABLE_REFERENCE_V1.json`; validate with:

```sh
python3 -m jsonschema -i docs/firmware_parameter_engine/HALL_SELECTOR03_BOUNDED_RUNTIME_TRACE_V1.json docs/firmware_parameter_engine/hall_selector03_bounded_runtime_trace.schema.json
python3 -m unittest tests.parameter_controls.test_hall_selector03_bounded_runtime_trace tests.parameter_controls.test_existing_handler_fingerprint_groups
python3 -m unittest tests.parameter_controls.test_fff97998_exact_instruction_reference
python3 -m json.tool docs/firmware_parameter_engine/FFF97998_EXACT_WIDTH_EXECUTABLE_REFERENCE_V1.json >/dev/null
```

`FFF97998_DIRECT_CALL_PROBE_V1.json` documents a minimal opt-in CLI probe for calling this routine in a normally booted, ROM-01 HALL Variation 1 session. It confirms the normal-path D2=`0x3400` output and one additional controlled D2=`0x4000` output by observing actual writes through the original OS host routine. This is useful for isolated input experiments, but not a general CPU checkpoint facility: current `.esp` checkpoints contain DSP state only, and the probe intentionally alters guest CPU/RAM/DSP state before terminating at a private RAM loop. The direct-call records contain no first-DSP-use measurement; do not transfer normal-edit use timing to these transactions. Both direct capture logs remain private and are hash-bound in the artifact. Validate the machine-readable record with:

```sh
python3 -m json.tool docs/firmware_parameter_engine/FFF97998_DIRECT_CALL_PROBE_V1.json >/dev/null
```

`HALL_SELECTOR07_PREDLAY_DIRECT_CALL_V1.json` provides a fixed selector-07 counterpart: raw `0x001e` with captured operation bytes `07 08 85 01` yields GPR08=`0x888600`, matching the normal OS write. `HALL_SELECTOR03_DECAY_LFD_DIRECT_CALL_V1.json` invokes the full DECAY/LFD handler for captured raw pairs `34:08` and `35:07`; both reproduce the five-write sequence including packed GPR5B (`080034` / `070035`). `HALL_SELECTOR0A_HFD_DIRECT_CALL_V1.json` checks HFD raw `00`, `29`, and `7F` against the two-output formula. `HALL_DETUNE_DIRECT_CALL_V1.json` checks selector-0B raw `1A/1B` and selector-0C raw `0C/0D` against existing OS captures. `HALL_DIFFUSION_SELECTOR06_DIRECT_CALL_V1.json` confirms the six ordered outputs at raw `0x41` against a captured HALL sweep tuple, but the raw-to-display link and second target-byte snapshot are not established. The detune probes lack a full panel handler-entry D/A/stack snapshot and were run without selected HALL audio; they validate bounded original handler→host outputs only. These direct calls do not establish unseen states or direct-call DSP first-use timing. The fixed probes are indexed in the ASRemu handoff.

`HALL_SELECTOR07_PREDLAY_DIRECT_CALL_V1.json` extends that experiment only for the fixed captured selector-07 PRE-DELAY operation: raw word `0x001e`, operation bytes `07:08:85:01`, and GPR08 result `0x888600`. The separate `--probe-fff979cc <seconds>` option runs FFF979CC against private RAM inputs and a terminal sentinel, leaving the existing FFF97998 probe unchanged. The direct host write matches the normal OS request/commit value. Only the normal OS transaction has a first-DSP-use observation; the direct probe makes no first-use claim. Validate both records with:

```sh
python3 -m json.tool docs/firmware_parameter_engine/HALL_SELECTOR07_PREDLAY_DIRECT_CALL_V1.json >/dev/null
```

`HALL_SELECTOR03_DECAY_LFD_DIRECT_CALL_V1.json` records an isolated call to the top-level HALL selector-03 handler FFF9792C with the captured operation stream and two already-observed raw-byte pairs. Both direct calls reproduce all five ordered GPR writes: `34:08` matches the bounded baseline selector-03 trace, and `35:07` matches the independent existing joint DECAY/LFD OS capture. The fixed `--probe-fff9792c <seconds>:<decay-raw-hex>:<lfd-raw-hex>` option rejects other pairs, uses its own terminal RAM sentinel, and leaves both earlier helper probes intact. It records host writes only; first DSP use belongs only to the original OS traces. Validate with:

```sh
python3 -m json.tool docs/firmware_parameter_engine/HALL_SELECTOR03_DECAY_LFD_DIRECT_CALL_V1.json >/dev/null
```

The all-50 index was generated from the private dataset at `/home/gamer/research/private-results/asr10-resumable-discovery-20261127/factory-parameter-discovery-v1.json` (SHA-256 `30e09a6773d6b5fef9969db63f96e8c1c3e4aae2b7e793938a519637d6e55484`). Raw traces and ROM/firmware payloads remain private.

The previous static selector-07 / selector-0B/0C interpretations in `HALL_SELECTOR_07_0B_0C_ROUTINE_STATUS_V1.json` are historical and superseded. The current bounded runtime report confirms selector 07 runs twice for HALL PRE-DELAY, targeting GPR01 and GPR08; it also captures the second raw word, descriptor offset and DSP first-use. Fixed direct probes reproduce FFF97998 and FFF979CC writes from bounded register/operation inputs. Correct boot-ROM selector-05 code establishes the joint DECAY/LFD transform using unsigned DECAY raw and signed LFD raw; selector-06's conditional two-call diffusion wrapper is decoded, with runtime coefficient output match but no PC sample inside the wrapper. A supplemental direction-aware OS trace now records selector-06 A6 raw state for all 198 HALL DIFFUSION display transitions; up/down arrivals cover all 128 observed raw states, with 28 displayed values having direction-dependent raw duplicates. The original sweep itself lacked RAM snapshots, so the mapping comes from this separate CPU transaction run. It remains OS observation evidence, not a formula, DSP-audio, production VST, or physical hardware claim. The separate `research/asr10-parameter-engine-hall-trace` branch contains corrected boot-ROM mappings for selector-0A HFD/BANDWIDTH, selectors-0B/0C DETUNE, selectors-0E/0F/17 complementary table lookups, selector-02 complementary table pair, selector-09 trampoline decode, selector-01 raw-byte emitter, selector-10 ROM-table-to-GPR transform, selector-0D offset-scale transform, selector-14 piecewise bound/scale, selector-08 masked complementary lookup, selector-16 repeated-byte broadcast, selectors-15/18 unsigned/signed scale with stream bias, and selector-19 repeated-byte negation. The HFD display/raw observation table records all captured 128 GPR pairs, including direction-dependent duplicate displays; runtime VST verification remains outside this research evidence. Selector-02's 7C/7D values are separate from selector-0A HFD's 6D/6C writes, and direct HFD causality remains unproven. Selector 09 does not itself calculate coefficients; its downstream inline operation bytes remain missing from the retained RAM snapshot. Corrected boot-ROM tracing also fixes the shared BRA.W branch target for selectors 0F/17 at FFF97900 (not FFF97902); the stack evidence and correction are recorded in the aggregate handoff. A three-case no-display replay triage is also linked from the handoff; it captures post-action raw reads and clean idle windows, but deliberately withholds initial-state or direct-causality claims where evidence is absent. It points to exact commits and hash-bound artifacts at `INCREMENTAL_ASREMU_HANDOFF_V1.json`.

Validate the aggregate handoff and current trace with:

```sh
python3 -m json.tool docs/firmware_parameter_engine/INCREMENTAL_ASREMU_HANDOFF_V1.json >/dev/null
python3 -m jsonschema -i docs/firmware_parameter_engine/HALL_SELECTOR03_BOUNDED_RUNTIME_TRACE_V1.json docs/firmware_parameter_engine/hall_selector03_bounded_runtime_trace.schema.json
python3 -m unittest tests.parameter_controls.test_hall_selector03_bounded_runtime_trace tests.parameter_controls.test_existing_handler_fingerprint_groups tests.parameter_controls.test_pass_a_all50_handler_fingerprint_index tests.parameter_controls.test_selector_coverage_triage
```

`HALL_SELECTOR0A_HFD_DIRECT_CALL_V1.json` records three bounded direct calls to original handler `FFF97A2C` with the captured HALL selector-0A operation bytes `0A:6D:6C:00`. At raw `00`, `29`, and `7F`, the original host path emitted ordered GPR 6D/6C writes matching the two stated expressions. The raw-29 result agrees with existing normal OS HFD evidence. Raw 00 and 7F are direct-call-only observations; this is not a complete-domain sweep, display mapping, audio test, or DSP first-use measurement. The probe uses private RAM and a terminal sentinel and is mutually exclusive with the existing direct probes. Validate the artifact with:

```sh
python3 -m json.tool docs/firmware_parameter_engine/HALL_SELECTOR0A_HFD_DIRECT_CALL_V1.json >/dev/null
```

`HALL_DETUNE_DIRECT_CALL_V1.json` records isolated calls to HALL selector 0B (DETUNE RATE) and selector 0C (DETUNE AMT), using only the already captured adjacent raw points. Rate raw `1A/1B` writes GPR `6A=000873/000937` through the original ROM lookup; amount raw `0C/0D` writes GPR `68=000600/000680` using the descriptor's `0x0080` multiplier. Each agrees with the corresponding existing normal OS parameter-window capture. These are bounded calls, not full-range validation; handler-entry context is not fully captured in the normal panel traces, and direct DSP first-use was not measured. The options reject other raw points and remain mutually exclusive with all existing direct-call probes. Validate with:

```sh
python3 -m json.tool docs/firmware_parameter_engine/HALL_DETUNE_DIRECT_CALL_V1.json >/dev/null
python3 -m unittest tests.parameter_controls.test_hall_detune_direct_call_probe
```

`HALL_DIFFUSION_SELECTOR06_DIRECT_CALL_V1.json` records a bounded selector-06 call to HALL handler `FFF97982` with raw byte `0x41`. The private call emits the six ordered GPR writes `07/09/0A/0B/0C/14` and exactly matches the original OS full-sweep tuple for the display transition `50→51`. The sweep does not directly tie that display state to raw `0x41`; the artifact preserves that uncertainty. The pilot directly captures entry registers and descriptor prefix `06:07:09:0A`; the second trio is corroborated by the observed second-call writes but is not an independent bytewise RAM snapshot. Direct DSP first use is unmeasured. Validate with:

```sh
python3 -m json.tool docs/firmware_parameter_engine/HALL_DIFFUSION_SELECTOR06_DIRECT_CALL_V1.json >/dev/null
python3 -m unittest tests.parameter_controls.test_hall_diffusion_selector06_direct_call
```

`SELECTOR0E_CONDITIONAL_BRANCH_DIRECT_CALL_V1.json` records both branches of original selector `0E` at raw `0x32` with operation destinations `7A/7B`. A nonzero flag follows the complementary table path and reproduces the existing ROOM runtime sample (`5A0000`, `7FFF00`); a zero flag emits two zero writes in a controlled direct call. The zero branch has no normal OS runtime example, and the ROOM sample does not establish a named edited-field cause. No broader domain, audio, or direct DSP-use claim is made. The bounded executable oracle is `tools/original_os_reference/selector0e_reference.py`; run it with `active` or `zero`. Validate using:

```sh
python3 -m unittest tests.parameter_controls.test_selector0e_reference
python3 -m json.tool docs/firmware_parameter_engine/SELECTOR0E_CONDITIONAL_BRANCH_DIRECT_CALL_V1.json >/dev/null
```

`SELECTOR0F_CONDITIONAL_BRANCH_DIRECT_CALL_V1.json` records both bounded branches of selector `0F` at its one runtime-observed raw input (`0x00`). The active output (`78=000000`, `79=7FFF00`) matches the existing HALL-context trace. Correct boot-ROM decode confirms the `BRA.W` at `FFF978F0` targets shared code at `FFF97900`; this corrects the prior `FFF97902` interpretation. The zero-flag path is verified only by an isolated direct handler call. No parameter-field, DSP-use, or audio claim is made. Run the executable reference with `active` or `zero`; validate with:

```sh
python3 -m unittest tests.parameter_controls.test_selector0f_reference
python3 -m json.tool docs/firmware_parameter_engine/SELECTOR0F_CONDITIONAL_BRANCH_DIRECT_CALL_V1.json >/dev/null
```

`SELECTOR08_MASKED_COMPLEMENTARY_TABLE_REFERENCE_V1.json` records selector `08`'s full 8-bit input-to-index arithmetic and the existing slot-25 runtime pair. The mask maps all byte inputs to even complementary table byte offsets in `0x00..0xFE`, but this does not establish the parameter's legal raw range. At the captured raw `0x00`, the ordered writes `08=5B1100`, `00=59F200` match requests, commits, and DSP-use observations. The panel label is only temporally associated; no field meaning is assigned. The reference module's full-domain tests use synthetic table readers, while its CLI embeds only the two exact raw-zero table words. Validate with:

```sh
python3 -m unittest tests.parameter_controls.test_selector08_reference
python3 -m json.tool docs/firmware_parameter_engine/SELECTOR08_MASKED_COMPLEMENTARY_TABLE_REFERENCE_V1.json >/dev/null
python3 tools/original_os_reference/selector08_reference.py 0x00
```

`SELECTOR0A_PAIRED_RAW_EXECUTABLE_REFERENCE_V1.json` records the exact selector-0A byte transform from corrected interleaved boot-ROM instructions at `FFF97A2C`: first streamed GPR receives `raw<<16`; second receives the low 24 bits of 32-bit `-raw<<16 + 0x7FFFFF`, in stream order. The legal descriptor raw domain is `00..7F`; exhaustive `00..FF` arithmetic tests describe instruction behavior only. The direct HFD probes at raw `00/29/7F` and two HFD plus two BANDWIDTH runtime examples are kept distinct. No display conversion or DSP coefficient meaning is inferred. Run `python3 -m unittest tests.parameter_controls.test_selector0a_paired_raw_reference` and `python3 tools/original_os_reference/selector0a_paired_raw_reference.py 0x29 0x6d 0x6c`.

`SELECTOR02_COMPLEMENTARY_PAIR_EXECUTABLE_REFERENCE_V1.json` models selector `02`'s table addressing over its evidenced raw domain `00..7F`: word offsets `2*raw` and `0xFE-2*raw`, two 16-bit table words shifted left eight, and sequential A2 destination bytes. It records raw `24` request/commit/DSP-use matches for `7C/7D` plus a separate raw `12` table sample. A matched no-edit interval lacked the selector-02 dispatch, supporting edit-run/state-refresh association only; it does not establish HFD causality or parameter identity. No table contents are copied into the implementation. Validate with `python3 -m unittest tests.parameter_controls.test_selector02_complementary_pair_reference` and `python3 tools/original_os_reference/selector02_complementary_pair_reference.py 0x24 0x3d00 0x7fff`.

`SELECTOR17_VERIFIED_ROM_ORACLE_V1.json` documents a local-only oracle for selector `17` at `FFF978E4`. The CLI requires the exact known interleaved OS image hash and separately checks the extracted table hash before querying; ROM/table bytes are not stored in Git. The slot-44 raw `43` lookup reproduces the ordered `72=5E5700`, `71=568100` pair, matching captured host requests, commits, and DSP use. The supported lookup index interval `0..127` keeps both indices within the table; it does not establish descriptor legality. Validate with `python3 -m unittest tests.parameter_controls.test_selector17_verified_rom_oracle` and `python3 tools/original_os_reference/selector17_verified_rom_oracle.py --rom /home/gamer/research/private-results/asr10-loader-disassembly-v2-20261124/bootrom-interleaved-private.bin 0x43 0x72 0x71`.

`SELECTOR06_DIFFUSION_VERIFIED_CASE_V1.json` is intentionally limited to the directly probed HALL raw byte `0x41` and its six ordered writes (`07`, `09`, `0A`, `0B`, `0C`, `14`). Those writes match the original OS DIFFUSION display 50→51 tuple, but that sweep did not capture the raw byte. This executable is a verified-case fixture, not a formula or full-range mapping, and it makes no direct-call DSP-use claim. Validate with `python3 -m unittest tests.parameter_controls.test_selector06_diffusion_verified_case` and `python3 tools/original_os_reference/selector06_diffusion_verified_case.py 0x41`.

`HALL_BANDWIDTH_MICROPROGRAM_GPR02_GPR00_CROSS_REFERENCE_V1.md` explains the captured selector-0A pair against the HALL Variation 1 instruction schedule. GPR02 is consumed as PC02's implicit delay-memory address offset, independently of ALU/MAC operands; the modeled read returns to DIL at PC04, with no DIL arithmetic consumer found in the 89-slot schedule. GPR00 is explicitly multiplied in the state update at PCs 27 and 54 and is complementary to GPR02 for the cited state. Physical ESPRAM transaction and audible role remain unresolved. See the hash-bound JSON for source details.

`HALL_DETUNE_PREDELAY_MICROPROGRAM_CROSS_REFERENCE_V1.md` records explicit MAC uses of GPR6A/68 and implicit RAM-offset uses of GPR01/08. Under the two-slot model, the PC01 and PC08 reads reach the first DIL-consuming instructions at PC03 and PC0A, respectively. The DETUNE/PRE-DELAY labels remain capture associations; no coefficient formula or musical signal interpretation is claimed. Hash provenance and exact instruction words are in the JSON companion.

`EFFECT_DESCRIPTOR_FIELDS_AND_SELECTOR1C_1D_HELPERS_V1.md` cross-references the guide-defined parameter layout with the verified HALL DECAY record and the selector-1C/1D metadata trace. It distinguishes effect-header offsets `+0x36/+0x38` from helper `A1+0x36/+0x38`: in the sampled helper A1 is the OS metadata base from global pointer `0x0E92`, not the effect-file base. The helper fields are described by their observed table/common-structure use; no undocumented source field names are guessed.

`SELECTOR07_HALL_PREDELAY_EXECUTABLE_REFERENCE_V1.json` implements the exact 68000 word/long arithmetic for the two runtime-captured HALL Variation 1 streams at raw words `001E` and `001F`. It preserves the signed 16×16 multiplication, low-word-only additions and increment, 32-bit shift wrap, and 24-bit host value. The initial/up/down trace has both ordered GPR writes and DSP-use matches; the separate synthetic direct call reproduces only the GPR08 case at raw `001E`. This is not a full 0..500 model. Validate with:

```sh
python3 -m unittest tests.parameter_controls.test_selector07_predelay_reference
python3 -m json.tool docs/firmware_parameter_engine/SELECTOR07_HALL_PREDELAY_EXECUTABLE_REFERENCE_V1.json >/dev/null
python3 tools/original_os_reference/selector07_predelay_reference.py 0x001e gpr08
```

`SELECTOR01_RAW_Q23_EXECUTABLE_REFERENCE_V1.json` records selector `01`'s decoded zero-extend, `SWAP D2`, and single streamed GPR write. Tests cover all 256 possible raw bytes for arithmetic and the existing slot-40 runtime sequence (`9D`, `9E`, `9D`) at destination `89`, whose requests, commits, and DSP uses match. The byte-level input domain is not a claim about legal parameter states or field meaning. Validate with:

```sh
python3 -m unittest tests.parameter_controls.test_selector01_raw_q23_reference
python3 -m json.tool docs/firmware_parameter_engine/SELECTOR01_RAW_Q23_EXECUTABLE_REFERENCE_V1.json >/dev/null
python3 tools/original_os_reference/selector01_raw_q23_reference.py 0x9d 0x89
```

`SELECTOR16_BYTE_BROADCAST_EXECUTABLE_REFERENCE_V1.json` records selector `16`'s three unsigned byte reads, two 32-bit left shifts, one streamed GPR destination, and low-24-bit host value. Arithmetic tests cover all byte inputs and check output independence from the incoming upper D2 bits. The existing slot-08 runtime sample (`raw=7F`, GPR `88`) matches request, commit, and DSP first use at `7F7F7F`. The BUS1 REVERB MIX label is temporal correlation only; parameter range and meaning remain unknown. Validate with:

```sh
python3 -m unittest tests.parameter_controls.test_selector16_byte_broadcast_reference
python3 -m json.tool docs/firmware_parameter_engine/SELECTOR16_BYTE_BROADCAST_EXECUTABLE_REFERENCE_V1.json >/dev/null
python3 tools/original_os_reference/selector16_byte_broadcast_reference.py 0x7f 0x88
```

`SELECTOR19_REPEATED_BYTE_NEGATION_EXECUTABLE_REFERENCE_V1.json` models selector `19`'s repeated-byte construction followed by full-width `NEG.L`, then the host helper's low-24-bit output. Tests exhaust all 256 possible input bytes and check initial-D2 independence. The slot-38 runtime sample raw `11` to GPR `8A` matches request, commit, and DSP first use at `EEEEEF`. The effect field's meaning and its legal raw range remain unverified. Validate with:

```sh
python3 -m unittest tests.parameter_controls.test_selector19_repeated_byte_negation_reference
python3 -m json.tool docs/firmware_parameter_engine/SELECTOR19_REPEATED_BYTE_NEGATION_EXECUTABLE_REFERENCE_V1.json >/dev/null
python3 tools/original_os_reference/selector19_repeated_byte_negation_reference.py 0x11 0x8a
```

`SELECTOR18_SIGNED_SCALE_BIAS_EXECUTABLE_REFERENCE_V1.json` reproduces the one captured tuple for selector `18`: raw word `015E`, stream destination `0B`, and bias `0000` produce `3C2900`, matching host request, commit, and DSP first use. Its model follows signed `MULS.W`, low-word `ADD.W`/`ADDQ.W`, full-width `ASL.L`, and the low-24-bit host payload. Negative raw values, other biases, parameter legality, and the temporal BUS1 DELAY MIX field association remain unverified. Validate with:

```sh
python3 -m unittest tests.parameter_controls.test_selector18_signed_scale_bias_reference
python3 -m json.tool docs/firmware_parameter_engine/SELECTOR18_SIGNED_SCALE_BIAS_EXECUTABLE_REFERENCE_V1.json >/dev/null
python3 tools/original_os_reference/selector18_signed_scale_bias_reference.py 0x015e 0x0b 0x0000
```

`SELECTOR14_PIECEWISE_BOUND_EXECUTABLE_REFERENCE_V1.json` implements the decoded 16-bit piecewise bound and signed `BLE`, followed by unsigned `MULU.W 0x0202` and low-24-bit host output. Tests exhaust all 65,536 byte-input pairs, including negative bound words and the unsigned multiplication that follows. The captured slot-08 example (candidate/bound `19/19`, destination `8D`) produces `003232`, matching request, commit, and DSP use. These are feasible byte inputs to the handler; legal parameter states, field meaning, and display mapping are unknown. Validate with:

```sh
python3 -m unittest tests.parameter_controls.test_selector14_piecewise_bound_reference
python3 -m json.tool docs/firmware_parameter_engine/SELECTOR14_PIECEWISE_BOUND_EXECUTABLE_REFERENCE_V1.json >/dev/null
python3 tools/original_os_reference/selector14_piecewise_bound_reference.py 0x19 0x19 0x8d
```

`SELECTOR15_UNSIGNED_SCALE_BIAS_EXECUTABLE_REFERENCE_V1.json` models selector `15`'s unsigned multiply, logical longword right shift, low-word bias/increment, longword left shift, and low-24 host output. It intentionally accepts only the captured tuple `raw=19, GPR=68, scale=01FC, bias=0000`, which yields `006400` and matches the slot-8 request, commit, and DSP use. Bias meaning, legal range, and field semantics remain unresolved. Validate with:

```sh
python3 -m unittest tests.parameter_controls.test_selector15_unsigned_scale_bias_reference
python3 -m json.tool docs/firmware_parameter_engine/SELECTOR15_UNSIGNED_SCALE_BIAS_EXECUTABLE_REFERENCE_V1.json >/dev/null
python3 tools/original_os_reference/selector15_unsigned_scale_bias_reference.py 0x19 0x68 0x01fc 0
```

`SELECTOR0D_OFFSET_SCALE_EXECUTABLE_REFERENCE_V1.json` models the one captured selector-0D tuple: raw `18`, destination `90`, signed stream multiplier `07F7`. It reproduces the 16-bit add-eight, signed multiply, arithmetic 32-bit shift, and low-24 output `0007F7`, matching request, commit, and DSP use. Other tuples and negative multiplier behavior are not evidenced; field/range semantics remain unknown. Validate with:

```sh
python3 -m unittest tests.parameter_controls.test_selector0d_offset_scale_reference
python3 -m json.tool docs/firmware_parameter_engine/SELECTOR0D_OFFSET_SCALE_EXECUTABLE_REFERENCE_V1.json >/dev/null
python3 tools/original_os_reference/selector0d_offset_scale_reference.py 0x18 0x90 0x07f7
```
