# Selectors 0x1A and 0x1B: shared descriptor/state helper

## Finding

The two entries are not no-op leaves. Selector `0x1A` at `0xFFFB78BE` calls `0xFFFB78CA` and returns; selector `0x1B` at `0xFFFB78C4` calls the same helper and returns. The shared routine advances A6 to a descriptor-relative position, reads a base pointer at `$0E92`, checks an `0xFF` sentinel, compares bytes and branches on the `0x0B` special value. On the sentinel path it passes a byte and destination pointer to `0xFFFB7B58`, whose disassembly bounds-checks A0 and conditionally stores one byte. There is no numerical scaling or display formatting in these shown paths.

The best-supported classification is therefore **descriptor/state comparison and conditional byte synchronization**. That is a structural description, not a recovered musical meaning. The 22-effects-per-selector count came from the task's fingerprint context and was not recomputed.

## Runtime evidence

An existing bounded trace records the instruction-side memory access sequence for both selectors. For selector 0x1A, dispatch 164 resolves `A3+8=0x1A00001C` to `0xFFFB78BE`, then the CPU memory trace records the selector entry, shared helper, sentinel branch, and copy helper. For selector 0x1B, dispatch 168 resolves `0x1B00001C` to `0xFFFB78C4` and records the analogous PCs. In both examples A6 points to ROM-backed data, the descriptor byte is `0x0B`, byte A6+7 is `0xFF`, and the conditional copy destination is also ROM-backed, outside the helper's writable range. Neither dispatch ID has a host request.

This establishes execution of these helper paths in those two observations. It does not establish that the whole family is display/raw conversion, nor that no other event in a wider callback window is related. The samples do not test a writable destination or other descriptor values.

The machine-readable artifact records the exact cycles, A6 contexts, byte values, trace hash, boot-ROM hash and emulator provenance. Private ROMs and trace logs are not copied into the repository.
