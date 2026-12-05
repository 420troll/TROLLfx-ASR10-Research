# ROM37 V0.4 reflection independent replay — 2026-12-05

Candidate `chatgpt/arr50-retro-v04` at `b71cc1aebc2a5e43a95baf19dfae5949f80d4062` was replayed with the existing private ROM37 checkpoint, ordered firmware schedule, fixed asymmetric 431/997-Hz input, SER2-to-SER1 routing, and 600,000 DSP frames (20.160007 s). The complete machine-readable per-case comparison is in [`v04-reflection-independent-replay-2026-12-05.json`](../../research/evidence/rom37/v04-reflection-independent-replay-2026-12-05.json). Private asset hashes are recorded there; no firmware or raw captures are published.

## Results

At Center −21, Width 99, Feedback 0 and 83, V0.4 output and register trajectories match the earlier experimental reflection byte-for-byte across all 600,000 frames. Negative-rail occupancy falls from 126,185 frames with 36,104 consecutive frames under the previous guard to 19 frames with a maximum run of 3.

The 30-case matrix covers Centers −75, −50, −21, 0, +21; Widths 50, 79, 99; and Feedback 0, 83. Across those cases total near-negative-rail frames are 8,116 with reflection versus 2,407,558 with the previous guard. The worst candidate dwell is 718 frames, however, and two settings (Center −50/Width 50 and Center −21/Width 79) retain 718 and 602 consecutive rail frames respectively, unchanged from the guard. Center +21/Width 99 also shows a large rise in peak 50-ms RMS: 8,376→24,179 LSB at Feedback 0 and 16,340→30,990 LSB at Feedback 83.

## Recommendation

**FAIL — do not install on this evidence.** The target Width-99 symptom is substantially reduced and the candidate reproduces the experimental reflection exactly. The full matrix still contains long rail dwell, and the positive-center Width-99 output excursion needs comparison/listening review. This is diagnostic emulation evidence, not verified original hardware behavior. No production source or branch was changed.
