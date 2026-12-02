# ROM09 original execution: rotor state and five-register update

Captured from the original OS 3.53 firmware in OpenASR on 2026-12-02. This note publishes derived CPU observations and arithmetic only; it does not include firmware, factory binaries, or private capture data.

## Dispatch and cadence

- The effect task enters the ROM09 routine at `FFF9F408` with return PC `00781C`.
- The caller path is the OS effect task at `007818` (`JSR $71E6`). Its helper loads the program data pointer into `A5`, sets `A4` to `001488`, then dispatches through the effect entry at `00721E` (`JMP (A1,D0.w)`). The ROM09 update returns to `00781C`.
- The routine emits the ordered group `GPR 6C, 6A, 69, 03, 96` through the common host writer at `FFF97792` (which calls `FFF97694`).
- At the selected ROM09 rate of 29,761.895 DSP frames/s, 1,282 successive five-write groups (1,281 intervals) were observed. The median start-to-start interval was 192,040 CPU cycles / 357 DSP frames. Ordinary intervals were 187,808–215,588 cycles / 349–401 frames; one 1,643,360-cycle / 3,140-frame gap occurred during the capture. The median corresponds to about 12 ms.

## State update

Runtime operands at `FFF9F408` in the settled capture:

| Operand | Value | Meaning established by execution |
|---|---:|---|
| `A5` | `FFF9F572` | selected program data |
| `A5+8` | `00` | index into the routine's selector table |
| selector table `FFF9F53A[0]` | `0A` | word offset used with `A4` |
| `A4+0A` (`001492`) | `0000` | speed target word for this captured state |
| `A5+7` | `32` | byte used in the step calculation |
| `$8000` on entry | `0104` | retained rotor state |
| `D1 = A0 - byte(A5+7)` | `006E` (110) | per-update state step |

In the observed branch, the target word is below `4000`, so the routine subtracts 110 from the retained 16-bit state. It then bounds the result to the inclusive range `0104..6000` using the two words saved on the stack. For the captured `0104` state, the proposed `0096` is clamped back to `0104`; the state therefore remains at its lower bound. The routine writes the retained state back to `$8000` before deriving the registers.

In instruction terms, for this branch:

```text
step = (0x00A0 - unsigned_byte(A5 + 7)) mod 256
candidate = state - step                 // target word < 0x4000
next_state = clamp(candidate, 0x0104, 0x6000)
```

The complementary branch adds the same `step` when the selected target is at or above `4000`; the routine applies the same saved bounds. This describes the observed 68000 branch structure, not a replacement control model.

At this operating point, the selected target word is zero and the step source byte is `32`, producing step `6E`. The capture establishes that this byte drives the step calculation; it does not equate the ROM data byte with the displayed `ROTOR INERTIA` value.

## Five fixed point outputs

All multiplies below are signed 16-bit `MULS`; `ASR` is arithmetic. The common host writer sends each result as a 24-bit GPR value.

1. `GPR 6C`: signed high word of twice the product, then add `0310`:

   ```text
   GPR6C = sign16(high16(2 * sign16(3CF0) * state)) + 0310
   ```

   The exact implementation is `MULS`, `ADD.L D2,D2`, `SWAP`, `EXT.L`, `ADD.W #$0310`.

2. `GPR 6A`: `ASR32(sign16(0CCC) * state, 7) + 599998`.
3. `GPR 69`: `ASR32(sign16(F334) * state, 7) + 26665D`.
4. `GPR 03`: `ASR32(sign16(F99A) * state, 7) + 399999`.
5. `GPR 96`: `ASR32(sign16(FFF0) * state, 7) + 001900`.

Results are the low 24 bits passed to the host writer. Direct evaluation reproduces two independently observed rotor output sets:

| Retained state | GPR 6C | GPR 6A | GPR 69 | GPR 03 | GPR 96 |
|---:|---:|---:|---:|---:|---:|
| `0104` (captured settled state) | `00038B` | `59B396` | `264C5E` | `398C99` | `0018DF` |
| `0204` (state inferred from the earlier rotor transaction's five outputs) | `000405` | `59CD2E` | `2632C6` | `397FCD` | `0018BF` |

The second row is an arithmetic cross-check against existing host-register observations: all five values invert to the same `0204` input state under the captured formulas. It does not establish that a displayed rotor parameter maps directly to that state. In the existing `ROTOR FAST 75→76→75` and `ROTOR INERTIA 39→40→39` panel observations, the display steps are not themselves evidence of a new five-register mapping; the captured transactions include repeated writes of the current five values.

## Evidence boundaries

- The CPU trace proves the routine, operand addresses, branch, state bounds, update order, and output arithmetic above for the captured ROM09 program state.
- The `0104` settled state and zero target are from the targeted original-execution capture. The `0204` row is inferred from previously recorded five-register values and verified by exact forward calculation.
- No interpolation or control-value mapping is asserted for the displayed `ROTOR FAST` or `ROTOR INERTIA` controls.
- No production plugin or DSP source was changed.
