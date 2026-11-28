# HFD selector 0x02 / 0x0A association review

This review reuses the accepted matched HALL Variation 1 traces; it runs no new emulator capture. The companion JSON binds both private logs by SHA-256, and `tools/validate_hfd_association_review.py` checks those hashes, dispatcher snapshots, ordered host commits, the matched control windows and the independent HFD display/raw table.

## Result

In the single HFD display 31→32 edit trace, the observed dispatcher record for selector `0x0A` resolves to handler `0xFFF97A2C`, with A3+8 bytes `0A6D6C00` and A6 byte `0x28` (raw 40). Its ordered host commits are `GPR 0x6D = 0x280000`, then `GPR 0x6C = 0x57FFFF`. A later commit pair on the same operation-byte pattern updates A6 to `0x29` (raw 41) and writes `0x6D = 0x290000`, then `0x6C = 0x56FFFF`; the log has no separate dispatcher trigger for that later raw update. The raw/display table independently records 40→31 and 41→32.

The edit callback also contains selector `0x02` → `0xFFF978F4`, followed by ordered writes to `0x7C` and `0x7D`. A second, distinct selector `0x0A` operation writes other GPRs (`0x02`, `0x00`, `0x6A`, `0x68`, `0x01`, `0x08`). This means the callback cannot be described as strictly containing only the HFD pair.

Most decisively, the matched no-edit trace contains 37 writes each to `0x7C` and `0x7D` from 26.325 through 26.750 seconds, after the HALL ROM selection and before the edit page was opened. `0x7C` changes through the recorded setup sequence while `0x7D` is repeatedly written as `0x7FFF00`. In the matched stable no-edit interval 30.0–30.6 seconds, the four observed GPRs `0x6C`, `0x6D`, `0x7C`, and `0x7D` have no commits and there are no dispatcher snapshots.

## Claim boundary

- The observed adjacent HFD states use the recorded ordered `0x6D`/`0x6C` pair in this OS scenario.
- `0x7C`/`0x7D` are not established as HFD coefficient outputs. Their occurrence during pre-editor setup shows they can be written without an HFD edit; their broader purpose remains unknown.
- The evidence does not establish a complete HFD mapping, formula, plugin integration, or hardware behavior. Dispatch and host commits are directly correlated in the trace; timing proximity alone is not used as proof.

Run from this worktree:

```sh
python3 tools/validate_hfd_association_review.py
```
