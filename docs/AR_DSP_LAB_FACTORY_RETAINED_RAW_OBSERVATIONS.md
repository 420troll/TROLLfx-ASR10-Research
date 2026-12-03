# Factory retained raw bytes: ROM07, ROM08 and ROM37

Original-OS parameter rendering was traced for all four displayed variations of ROM07, ROM08 and ROM37. At the shared display conversion routine (`0x004A50`), the trace records A6, the retained byte read from `(A6)`, the lookup-table address/index, and current LCD text. The evidence file preserves those ordered reads and deduplicates repeated display refreshes by retained-byte address.

Coverage is 14 unique table-rendered retained bytes per variation for ROM07 and ROM08, and 11 per variation for ROM37. A few refreshes read the same byte twice; those events remain in the event list. This is an exact raw-value inventory for values observed via the original display lookup path, not a claim that every stored factory control was observed. Discrete fields and controls bypassing this lookup are outside this capture, so the request for every raw factory parameter byte remains partially open.

The source hashes identify the local captures without publishing them. Firmware and raw traces remain local; only derived bytes, pointers, lookup indices and event metadata are published.
