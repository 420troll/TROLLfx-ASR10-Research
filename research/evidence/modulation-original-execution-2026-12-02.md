# Original modulation and background execution: 2026-12-02

Derived from targeted OpenASR execution of the original OS 3.53 firmware. This publishes numerical findings only; no firmware, factory image, raw emulator capture, or private asset is included.

## ROM07 / ROM08 feedback state

The feedback target calculation and retained-byte slew are the same instruction sequence in both programs. ROM07's loaded routine is at `02A700`; ROM08's is at `FFF9E100`.

```text
index = byte(A5 + 0x0e)
offset = byte(table[index])                 // current index 0 selects 0x0a
K = signed16(word(A4 + offset))
scale = signed8(byte(A5 + 0x0f))
base = signed8(byte(A5 + 0x0c))
target = clamp(-128, 127, signed16(high16(2 * K * scale)) + base)
```

`high16` is the high word of the signed 32-bit product after the firmware's `MULS`, `ADD.L D0,D0`, `SWAP`, and word addition. Runtime captures for these settings had `A4=001488`, `word(001492)=0`, and `scale=0`, so the result reduced to the signed base byte:

| Program | Display edit observed | Base / target byte | Routine / state writer |
|---|---|---:|---|
| ROM07 Phase Feedback | `+50 → +51` | `40 → 41` | `02A700`, step at `02A750` |
| ROM08 Flange Feedback | `+58 → +59` | `4B → 4C` | `FFF9E100`, step at `FFF9E148` |

The retained signed byte is at `$8000`. The routine compares target to state, returns unchanged when equal, and otherwise changes state by exactly one toward the signed target. On a changed state it calls the per-program host writer (`A1+015C` for ROM07, `A1+0186` for ROM08); the observed feedback output is GPR `86`, with the state byte in bits 23–16.

In the captured settling sequences, ROM07 advanced `$8000` from `00` through `40` (64 one-byte updates); ROM08 advanced `00` through `4B` (75 updates). Median update intervals were 192,142 and 192,112 CPU cycles respectively, both 357 DSP frames at the selected 29,761.895 Hz rate. ROM07's observed interval range was 189,886–193,358 cycles (354–360 frames); ROM08's was 186,456–205,016 cycles (347–382 frames). The small scheduling variation is visible in the original callback timestamps.

The two display edits above are individual observed points. This evidence does not claim that other display values use a linear mapping.

## ROM11 Compressor threshold background update

The callback enters at `FFF9D5BE` and reads `word(A4+D0)` with the selected offset `0x0a` (`A4=001488`, address `001492`). Its fixed-point target calculation follows the signed high-word multiply/add pattern above, with its scale byte at `A5+0x0c`, base byte at `A5+0x0a`, and a signed-byte clamp to `[-128,127]`.

Captured operands were coefficient `0000`, scale `00`, and base `FE`; the resulting target is signed `-2`. Retained signed byte `$8000` started at `00`, moved to `FF`, then `FE`, and remained there because the next comparison was equal. The changed states were sent through GPR `86` as `00FFE000` and `00FFC000` respectively.

The callback continued reading its target at a median 192,078-cycle interval (189,100–207,600 cycles in the measured intervals). Its two actual state updates were 190,804 cycles apart, corresponding to 355 DSP frames from the adjacent host callback stamps.

## ROM12 Chorus Into Reverb mix background update

The callback begins at `FFF9FC8E`. It uses the same signed multiply and `SWAP` sequence, but combines that 8.16-style result with a nonnegative base byte placed in bits 23–16:

```text
K = signed16(word(A4 + offset))
scale = signed8(byte(A5 + 0x13))
target = clamp(0, 0x7fffff,
               (unsigned_byte(A5 + 0x05) << 16) + SWAP32(2 * K * scale))
next = ASR32(target + 3 * current, 2)
```

`current` is the retained 32-bit value at `$8000`. The multiply and `SWAP32` are the literal 68000 `MULS`, `ADD.L`, `SWAP` operations; the final arithmetic shift floors signed values as the processor does. At the captured operating point, `word(001492)=0`, `scale=00`, and base=`17`, giving target `00170000`.

The state starts at zero and approaches the target with a one-pole coefficient of 1/4: the first values were `0005C000`, `000A1000`, `000D4C00`, `000FB900`, `00118AC0`, … . It settles at `0016FFFD`, three counts below target; that value is a fixed point of the firmware's arithmetic-right-shift recurrence. GPR `85` carries the retained state. Its median callback interval was 192,068 CPU cycles / 357 DSP frames (187,232–194,214 cycles / 348–362 frames in the measured sequence).

## ROM13 Bus 1 Reverb After Distortion background update

The callback at `FA036A` directly writes byte `40` from `D0` to `$8000`; there is no multiply or slew in this path. It then dispatches the output descriptor at `A1+00FC`. The observed host register is GPR `91 = 400000`, and the state remains `40` on subsequent callbacks.

The selected program's callback interval had a median of 192,132 CPU cycles / 357 DSP frames (190,318–210,152 cycles / 354–391 frames in the ordinary measured intervals).

## Shared observations and limits

- These routines execute in the selected effect callback at roughly 12 ms intervals; the precise cycle/frame intervals vary slightly with scheduler phase.
- ROM07 and ROM08 use a signed-byte target with a one-count slew. ROM11 uses a signed-byte state and reaches `-2` in two callbacks. ROM12 uses a 32-bit quarter-step recurrence. ROM13 directly assigns a byte.
- The findings concern the captured original firmware paths and captured program states. They do not change or prescribe production DSP code.
