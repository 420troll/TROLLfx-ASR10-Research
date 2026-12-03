# Original OS research policy — mandatory project workflow

Original OS execution and callback tracing is the primary research methodology for TROLLfx ASR-10 development.

Prioritize instrumented original firmware execution through OpenASR over guessed formulas, interpolation, isolated parameter observations or subjective audio matching.

Recover complete handler and callback behavior, including initialization, raw operands, arithmetic, retained state, timing, ordered DSP writes and actual DSP consumption.

Automate tracing across all 50 factory effects and four variation positions per effect. Record unavailable positions explicitly. Reuse existing captures and avoid redundant investigations.

ChatGPT owns numerical reconstruction, production architecture and implementation. Research Codex performs local original firmware execution and evidence capture. Build Codex handles compilation and deployment. The user performs listening approval.

Production implementations must remain compact, native, real-time safe and suitable for Windows VST3 and Akai Force. Do not embed the original OS merely to implement control callbacks.

Where emulator behavior cannot establish original silicon behavior, document the limitation and seek targeted hardware evidence. The objective is original firmware-derived behavior, not approximate audible resemblance.

## Required workflow
1. Pin source and evidence commits; inspect existing per-ROM evidence, callback catalog and current production handoff before collecting anything.
2. Identify the exact unresolved question, ROM, variation, control and transition; include initialization and reset/recall if relevant.
3. Capture original execution locally: CPU PC/handler, descriptor bytes, raw operands with widths/signedness, retained state before/after, frame/cycle cadence, requested/committed/consumed DSP writes in order. Record source hashes and trace tool revision.
4. Derive arithmetic from instructions and verify against captures. Distinguish observed, derived, provisional and unavailable facts. Do not claim exactness from isolated anchors.
5. Compare production against original execution using reproducible vectors, including boundaries, reversals and variation changes.
6. Publish compact derived evidence, limitations and exact commit pins; never publish private firmware, raw captures or credentials. Preserve approved builds and existing user changes.
7. Use bounded build validation and listening tests; unresolved fidelity research need not block an explicitly authorized experimental release.

## Python workflow
Run `python tools/research/original_os_workflow.py plan --rom 7 8 --question "feedback slew initialization"` to generate a 4-variation-per-ROM investigation checklist. Supply `--root` pointing at the evidence checkout if necessary. Existing evidence is listed for inspection, not assumed complete.
Run `python tools/research/original_os_workflow.py validate report.json` to check a new evidence manifest against the required metadata contract. A successful validation means metadata is present, not that the conclusions are true. The `capture` subcommand delegates execution to an existing OpenASR runner; it does not itself emulate the OS or fabricate observations.

Use `python tools/research/original_os_workflow.py capture --runner /path/to/existing-openasr-runner --output /path/outside/repo/private-capture.log --env ASR_CALLBACK_TRACE=1 -- runner-arguments...` to invoke an existing instrumented runner and keep its raw log outside Git. The command records the runner hash/revision, argument vector, environment variable names and private log hash; it does not interpret the capture or create evidence claims. Prefer the existing targeted runner and its ROM/variation controls. Never use this wrapper to repeat a completed broad sweep.
