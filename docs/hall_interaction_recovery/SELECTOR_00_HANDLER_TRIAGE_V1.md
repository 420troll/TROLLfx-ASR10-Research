# Selector 0 handler triage

## Result

The dispatch table target reported for selector `0x00` is `0xFFF97A84`. A focused disassembly of the original boot ROM gives bytes `4E 75`, decoded as `RTS`. The next address, `0xFFF97A86`, begins a separate instruction (`MOVEQ #0,D2`). This makes the selected target an empty return leaf: if invoked, it performs no calculation or host write itself.

Runtime trace snapshots independently show selector `0x00` resolving to `0xFFF97A84`. The current instrumentation does not log the CPU PC at the indirect call target, so those snapshots prove target resolution, not instruction-level execution. The task's aggregate context (47 effects and 12 host-write transactions) was not recomputed here.

## Bounded runtime evidence

1. In the slot 31 SPKR CABINET / BUS1 MIX replay, dispatch 620 resolves selector 0 to `0xFFF97A84` and carries no host requests with dispatch ID 620. The next dispatch, 621, resolves selector 2 to `0xFFF978F4`; that dispatch carries GPR `0x7C` and `0x7D` requests. This establishes event ordering and dispatch association, not parameter semantics.
2. In a separate trace, dispatch 171 resolves selector 0 to the same target. Host requests retain dispatch ID 171 but begin 141,597,348 cycles later. This is a concrete warning that dispatch ID alone can remain stale and cannot safely bind later host activity to the selector handler.

Thus selector 0 is not supported as a calculation or conditional host-write gate. It is a no-op handler target. Later transactions can occur in a broader stream or retain stale event labels; neither is evidence that the RTS handler caused them.

## Provenance and limits

Machine-readable details, trace paths, hashes, and values are in [SELECTOR_00_HANDLER_TRIAGE_V1.json](SELECTOR_00_HANDLER_TRIAGE_V1.json). The static disassembly used the private interleaved boot-ROM image and OS disk through `asr10-cli` from loader-analysis commit `d199d234accc2bfbfc838962db7e743d4df0bd5d`; exact hashes and command are recorded in the JSON. No ROM or copyrighted binary is committed.

No new runtime capture was made. To establish execution and causal boundaries, the next minimal instrumentation should record the indirect-call destination PC and return boundary, and assign host request/commit events only to a bounded input/handler transaction. Until then, report target resolution separately from reach, and reach separately from causality.
