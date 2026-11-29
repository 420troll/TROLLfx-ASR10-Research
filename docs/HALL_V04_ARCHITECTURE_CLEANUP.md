# HALL Reverb V0.4 Clean: architecture record

## Frozen comparison point

V0.3 remains archived and must not be edited in place. Its source tag is
`asr10-hall-v0.3-working` at `eee73dafb506bbbece9ea23103aa1d6a1f660d91`.
The V0.3 ARM32 plugin SHA-256 is
`bdabb66cb0c48025859d7290ff2dec300655024bd9b8fce4a921fa24f8716824`.
Its immutable local candidate and package archive are retained in the prior
V0.3 worktree. V0.4 is a new product with VST ID `TRV4`; it does not replace
V0.3 or claim compatibility with V0.3 host projects under that different ID.

## Scope removed

V0.4 registers eight host parameters: DECAY TIME, DIFFUSION, LOW FREQ DECAY,
HI FREQ DAMPING, DETUNE RATE, DETUNE AMT, PRE-DELAY TIME and Mix. The V0.3
collection registered 70 host parameters, including 50 effect selection,
status, bus, bank, dynamic edit-slot and compatibility routes. The dedicated
entry point removes those routes and their collection-specific dispatch and
synchronization. Runtime count changes from two `FactoryRuntime` slots to one;
the effect-switching worker is removed. The provider validates and registers
only the ROM-01 HALL REVERB package, while continuing to reference the existing
external factory asset tree. Proprietary factory assets are not copied into
this repository or candidate.

The single HALL parameter controller preserves the V0.3 write maps, ordered
register groups and deferred applied-generation checks. DECAY retains the
versioned `HDC1` raw-state extension so duplicate display values survive save
and restore. LOW FREQ DECAY remains provisional: it uses the captured mapping
at the V0.3 anchor and reapplies the selected packed high byte after DECAY
rewrites GPR 0x5B. It is not represented as a fully recovered joint Ensoniq
calculation.

## Processing-rate behavior

The existing `RateMode::Experimental48000` is retained exactly. It runs the
ES5510 runtime at a 48,000 DSP-frame rate and adapts to the host rate. The
factory HALL reference frame rate recorded in its package is approximately
29,761.895 Hz. The mode does not rewrite the microprogram or the initialized
coefficient words; it changes the wall-clock rate at which frame-based DSP
instructions and delays advance. Consequently, real-time delay and decay
lengths may differ from operation at the factory reference rate. V0.4 makes no
rate or coefficient change, so this cleanup isolates architecture from sound.

## Original manual specification

Section 6, pages 2–3, documents HALL controls as follows: Decay Time 0–99 for
RT60 decay duration; Low Frequency Decay −99 to +99 for relative bass decay;
Diffusion 0–99 for reflection density; High Frequency Damping 0–99, with
increasing values shortening high-frequency decay; High Frequency Bandwidth
0–99 for low-pass filtering the signal entering the reverb; Detune Rate 0–99
for modulation LFO speed; Detune Amount 0–99 for pitch-modulation depth; and
Pre-delay 0–500 ms. The stereo insert adds Mix 0–100%.

V0.4 exposes all of these except High Frequency Bandwidth, which remains a
future requirement. The manual does not provide exact decay seconds, LFO rates
in Hz, or pitch depth in cents. No such physical-unit values are claimed here.
The existing captured control transformations remain experimental where their
original firmware calculation is not completely recovered.

## Focused acceptance

The release candidate build runs generated-skin/catalog validation and a
native SDK VST2 A/B test using deterministic stereo input. It checks that the
baseline produces finite, non-silent output below clipping and that each of the
eight exposed controls changes rendered output, including LOW FREQ DECAY at a
non-default DECAY setting. This is a functional check, not proof of original
hardware fidelity. Force listening remains required before claiming that the
cleaned version sounds identical to V0.3.
