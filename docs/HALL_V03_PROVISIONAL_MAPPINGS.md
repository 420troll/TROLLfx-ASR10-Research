# HALL V0.3 Experimental Mapping Notes

V0.3 retains the V0.1 ES5510 initialization, ROM-01 HALL Variation 1
microprogram, stereo routing, sample-rate handling and wet/dry engine. It
packages the captured parameter controls as a separate stereo insert product.

## Controls

| Control | Display range | Register path | Evidence and status |
|---|---:|---|---|
| DECAY | 0–99 | Existing 128-state OS raw-code path; ordered decay group including 0x6E, 0x5B, 0x03–0x05 | Production reference inherited from V0.1/V0.2; physically tested by the user. |
| LOW FREQ DECAY | −99…+99 | Packed upper byte of GPR 0x5B; low byte is the current DECAY raw code | Experimental joint model. The captured LFD table is applied at the current DECAY state. Trace evidence identifies separate packed bytes, but the full two-dimensional raw-state grid and direction/state interaction have not been exhaustively validated. |
| DIFFUSION | 0–99 | Ordered GPR group 0x07, 0x09, 0x0A, 0x0B, 0x0C, 0x14 | Captured selector map and directional display/raw arrival table. User heard changes in V0.2; continued listening requested. |
| HI FREQ DAMPING | 0–99 | Captured 0x6D/0x6C raw-state pair | Empirical register-state mapping; DSP formula and all background-write attribution remain incomplete. User confirmed it works in V0.2. |
| DETUNE RATE | 0–99 | Captured GPR 0x6A state | Original OS transition capture, with incomplete endpoint transition observations. Provisional table mapping; musical response needs listening. |
| DETUNE AMT | 0–99 | Captured GPR 0x68 state | Original OS transition capture with direction-dependent duplicate states; provisional table mapping. |
| PRE-DELAY | 0–500 ms | Ordered GPR group 0x01, 0x08 | Directly executed selector-07 map over the full documented domain; user found the prior layout hard to evaluate. |
| MIX | 0–100% | Existing V0.1 stereo wet/dry crossfade | Reuses the existing backend mixer exactly once; V0.3 defaults to 35% wet for insert use. |

HI FREQ BANDWIDTH is intentionally not exposed. Its register dependency and
safe mapping remain unresolved. The current captures and audio A/Bs establish
that parameter changes reach the production plugin's DSP path and alter
rendered output; they do not establish original Ensoniq fidelity for the
provisional controls.

## LFD/DECAY provisional relationship

The source captures show LFD edits changing the upper byte of 0x5B while the
lower byte retains the DECAY raw code. V0.3 therefore keeps the captured LFD
high-byte table and combines each write with the runtime's current DECAY raw
code. When DECAY edits rewrite the full decay group, V0.3 reapplies the selected
LFD 0x5B value after the queued decay writes have drained. It no longer resets
the user's LFD setting or blocks it at DECAY 40.

This is a reasonable experimental packed-state model, not a recovered complete
joint coefficient formula. The LFD-versus-DECAY grid and order-sensitive
hardware listening remain follow-up validation.
