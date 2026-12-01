# Research Codex 1 — firmware accuracy for ROM14–24

Production Batch 02 source: c0ac884, chatgpt/pc-batch-02. Research baseline: 4ab99a5, research/all-rom-firmware-evidence. Follow docs/TROLLFX_DEVELOPMENT_WORKFLOW.md on chatgpt/rom35-numerical-audit-1321f9a. Production and listening tests proceed independently. Do not modify production code or reopen approved effects.

Prioritize direct local extraction over repeated adjacent-step traces. Start with ROM14/15/16/18/19 and extend shared tables to ROM17/20–24.

| Priority | Deliverable |
|---|---|
| 1 | Original decay display-to-raw tables, units, legal endpoints, rounding, per-ROM table selection. Existing anchors: ROM14 0.78/0.79s -> 32/33; ROM15 1.00/1.02s -> 35/36; ROM16 2.81/2.86s -> 56/57; ROM18 2.60/2.67s -> 81/82. |
| 2 | Exact signed LF-decay conversion and coupled GPR 0x5B arithmetic, selector 03/05 ordered writes, raw LF and decay context. Explain ROM14 display -4 mapping to 0xFA vs 0xFB; check whether display quantization explains direction dependence. |
| 3 | Direct detune-rate table extraction at 0xFB5F08, legal indices and entry width. Establish purpose and bounds of 0xFB5AAF and 0xFB564A; export relevant derived values. Existing raw indices 16/17/25/26 -> 97/107/209/226 need not be repeated. Recover depth arithmetic and coupling. |
| 4 | ROM19 reverse hold/attack/release legal display table, raw index and exact coefficient law; trigger threshold scale; diffusion destinations and BUS1 pair. Existing 100/125/500/533ms -> 2892/2314/578/542. |
| 5 | Actual serial directions and signal consumers, dry paths, reflection sends/levels, reverse trigger path, delay-memory bounds and wrap. ROM16 reflection-2 initialization at 120ms: 0x43=0xe6e300, 0x13=0xfa6c00. Do not repeat the 56 existing timing observations. |

Publish compact numerical evidence incrementally on research/all-rom-firmware-evidence. Include ROM, variation, control, display, raw index, effective table address/width/value, arithmetic intermediates, ordered register writes, first DSP consumer if available, and capture hash. Mark direct observations versus inference; null for missing facts. Keep original firmware and private raw captures local. Use existing captures first and targeted local probes only when necessary. Prioritize complete numerical tables over more narrative or isolated adjacent anchors.

Report commit SHA, newly recovered tables, numeric coverage, and unresolved fields. ChatGPT handles mathematical interpretation, C++ production code and source publishing. Build Codex handles compilation and installation only. Research is not a release gate for V0.1.
