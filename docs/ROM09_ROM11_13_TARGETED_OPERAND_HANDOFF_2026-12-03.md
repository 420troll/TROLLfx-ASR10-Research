# ROM09 and ROM11–13 targeted CPU operand evidence — 2026-12-03

Research base: `6dd9d2487087cd043d98eaa752b9eac513f4aaa3`; evidence commit is the commit adding this handoff and its JSON sources.
Production comparison pin: `8210d3063e604b07e9d1d0cb51c08f9b9eacb89d` (`chatgpt/ar-unified-production-v01`).

This continues from already collected callback captures. It does not repeat the 50-slot survey. Proprietary firmware and raw logs remain local. No production source was changed.

## ROM09 — rotor bound words and first callback writes

Focused capture: private log SHA-256 `732ab3910756d310f68b03462135988f27440a7073f1958467371f8ad3cadd42`; callback IDs 1029, 1318, 1369, 1427 are variations 1–4. Callback entry is `FFF9F408` for v1 and relocated `02A684` for v2–4; return is `00781C`.

The absolute-short operands `$8000.w` and `$8002.w` are 68k sign-extended addresses, physically `FF8000` and `FF8002` on the 24-bit bus. The previous operand-hook snapshot field sampled low RAM at `00008000/00008002`; disregard those snapshot values. D2 immediately after the real state load and before store showed state zero in the captured first callbacks.

The routine builds its two bound words from endpoint bytes at `A5+5` and `A5+6`. Byte pushes through A7 consume two stack bytes, and the adjacent low byte observed in the resulting lower bound is `04`. Captured bounds and first state updates:

| Variation | Endpoint bytes | Lower / upper word | First state update |
|---|---|---|---|
| 1 | `60,01` | `0104 .. 6000` | `0000 → 0104` |
| 2 | `60,01` | `0104 .. 6000` | `0000 → 0104` |
| 3 | `60,01` | `0104 .. 6000` | `0000 → 0104` |
| 4 | `60,07` | `0704 .. 6000` | `0000 → 0704` |

For the captured neutral source (`D0.w=0`), the state takes the down path and clamps at the per-variation lower word. Step is `0xA0 - u8[A5+7]` (`6E` for v1–3, `60` for v4). The callback emits the five coefficients in this order:

| Variation | GPR writes |
|---|---|
| 1–3 | `6C=00038B`, `6A=59B396`, `69=264C5E`, `03=398C99`, `96=0018DF` |
| 4 | `6C=000667`, `6A=5A4D26`, `69=25B2CE`, `03=393FD1`, `96=00181F` |

The published instruction equations for the coefficients and inertia are unchanged. The source edge/toggle path still lacks an active-source stimulus; do not treat source-menu labels or source polarity as dynamically verified.

## ROM11 — retained threshold slew destination

Focused log SHA-256: `dacbc4e262d9a55ec0bd55ef960a8ae5232aea020a8d7715b950c0825a1961a2`; selected callback IDs 1248, 1537, 1587, 1646 cover v1–4. Entry is `FFF9D5AC` for v1 and `02B878` for v2–4, return `00781C`.

The prior evidence omitted the final GPR destination. The focused trace observes v1's callback helper write `GPR 86 <- FFE000`, which is compressor packing of retained state −1 (`−1 × 8192`, masked to 24 bits). In the captured v1 descriptor, selector `00`, multiplier `00`, addend `FE` produce target −2. The state therefore transitions `0 → −1` on this first captured update. The callback's `byte[FF8000]` state is stepped by one signed unit toward `clamp_s8(floor(s16(table_word) * s8(multiplier) / 32768) + s8(addend))` per callback. Focused v2–4 callbacks emitted no GPR write in their callback blocks. All state memory references are `FF8000`, not `00008000`.

## ROM12 — unsigned source word, target and factory initialization

Focused log SHA-256: `82246a4ac51225dbe21d201d5f2a1d269cf2155e0196e59eaf9ebda9bd19c02c`; callback IDs 1358, 1647, 1698, 1756 cover v1–4. Entry is `FFF9FC7C` for v1 and `02A76A` for v2–4, return `00781C`. State is a longword at `FF8000`; all four focused first callbacks start at zero.

Target construction is `T = clamp24_nonnegative(2 * u16(table_word) * s8(scale) + (u8(base) << 16))`, bounded to `0..7FFFFF`. The state recurrence is `S' = ASR((T + 3*S),2)`. When `T != S`, it writes `S'` to GPR `85`. Exact factory first updates:

| Variation | Selector / table word | Scale / base | Target `T` | `S: 0 → S'` / ordered GPR write |
|---|---|---|---|---|
| 1 | selector `00`, no table lookup | `00 / 17` | `170000` | `000000 → 05C000`; `85=05C000` |
| 2 | selector `00`, no table lookup | `00 / 12` | `120000` | `000000 → 048000`; `85=048000` |
| 3 | selector `05`, offset `1A`, unsigned word `D7FF` | `20 / 03` | `38FFF4` | `000000 → 0E3FFD`; `85=0E3FFD` |
| 4 | selector `03`, offset `10`, word `1200` | `40 / 06` | `0F0000` | `000000 → 03C000`; `85=03C000` |

Variation 3 resolves the signedness question: `D7FF` must be zero-extended. Sign-extending it as `−10241` would make the target clamp to zero and cannot yield the captured `0E3FFD` first GPR state. The output value plus the exact recurrence reconstructs `T=38FFF4` and the source word `D7FF`.

## ROM13 — direct signed-byte assignment

Focused log SHA-256: `de43f045445186bd7dca763be8225ba9f7ecc381580522bea3ee6e2f742a5450`; callback IDs 1467, 1756, 1806, 1865 cover v1–4. Entry is `FA0318` for v1 and `02B870` for v2–4, return `00781C`. State is assigned each callback at `FF8000`; helper writes GPR `91` as the byte value in bits 23..16. Captured first variation writes are ordered single writes: `91=400000`, `91=7F0000`, `91=940000` (signed −108), `91=000000`.

## Schedule confirmation

All captured callbacks returned to `00781C`; each variation's median interval is 357 DSP frames. The catalog's per-variation counts and CPU-cycle intervals are:

| ROM | v1 | v2 | v3 | v4 |
|---|---|---|---|---|
| 09 | 66 / 192054 cycles | 51 / 192074 | 58 / 192258 | 175 / 191998 |
| 11 | 66 / 192058 | 50 / 192072 | 59 / 192072 | 175 / 192078 |
| 12 | 66 / 192008 | 51 / 191978 | 58 / 192092 | 175 / 192056 |
| 13 | 66 / 192150 | 50 / 192134 | 59 / 192102 | 175 / 192136 |

## Native integration handoff

Production reference reviewed read-only at `chatgpt/ar-unified-production-v01`:

- **Correct ROM12 source signedness** in `include/trollfx/original_cpu_background.hpp`: `rom12_target(std::int16_t source, ...)` currently sign-extends the selected word. Change this input to `std::uint16_t` (and zero-extend the selected A4 word); retain signed-byte scale, unsigned base, 24-bit target clamp and the existing quarter-step recurrence. The current implementation fails ROM12 v3 (`D7FF × 20`); it must produce target `38FFF4`, first state/write `0E3FFD`.
- **ROM12 startup adoption:** preserve zero initial retained state for these captured factory starts. Current `Rom12Smoothing::current=0` and runtime ownership handover are consistent with all four first writes. Keep the 357-frame cadence.
- **ROM09:** coefficient arithmetic and ordered register vectors in `Rom09Runtime` match the captured values. Preserve per-variation raw Fast/Slow bounds: v1–3 lower `0104`; v4 lower `0704`; upper `6000`. The current adapter computes these from unequal Fast/Slow raw values. Do not route ROM09 through the separate fixed-default `Rotor::tick()` helper. Active external modulation source direction remains unverified.
- **ROM11:** the generic helper already emits GPR `86` at `current << 16`; keep the one-unit-per-357-frame slew. Do not initialize its current state from the low-RAM snapshot; initialize only from a captured firmware handover value or preserve the original callback.
- **ROM13:** direct signed-byte-to-GPR91 packing matches all four captured first writes; no arithmetic correction indicated.

## Reproduction and limits

Raw logs are local at `/home/gamer/research/private-results/asr10-targeted-callback-operands-20261203/ROM-{09,11,12,13}/callback.log`; hashes are above and in `research/evidence/cpu-continuous-processing-rom11-13.json`. The private targeted capture catalog confirms four variations for each selected slot, zero dispatch-address mismatches and zero unpaired dispatches. Original firmware hashes and routine addresses are in the JSON evidence files. The capture runner reused the previous callback catalog; its partial-slot completeness check returned status 1 after producing all four requested ROM logs, so that runner exit is not an emulator failure. No new firmware sweep, build or production test was run for this handoff.
