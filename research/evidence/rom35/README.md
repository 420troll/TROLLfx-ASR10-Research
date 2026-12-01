# ROM-35 EQ+FLNGR+DDL — PC listening candidate

## Verified repository evidence

- `docs/ASR10_ROM_EFFECT_CATALOG.json`: 89 active program words; 29761.895 Hz.
- `docs/ASR10_FACTORY_RUN_BOUNDARY_STATUS.json`: slot 35 RUN frame 2578411, 140 firmware schedule events, identity and registry checks passed, DSP load/audio render successful, finite output RMS 0.0844096 and peak 0.195892. These are historical capture results, NOT tests of the new VST3.
- `docs/ASR10_FACTORY_EDITOR_REGISTRY_V04.json`: 19 documented entries including VAR, zero verified runtime mappings.
- `parameter-inventory.json`: manual-derived discovery inventory, not an executable mapping.
- The two large live editor JSON files in `tools/force_simulator/data/` could not be retrieved through the GitHub connector. Read them locally before requesting new captures.

## Build the current PC candidate

Use the existing working ROM-10 Windows VST3 toolchain and private provider assets. In a separate worktree/build directory, retain the existing compiler/SDK flags and add:
```
-DASR10_ROM35_PC=ON
-DROM35_FACTORY_ASSET_ROOT=<build machine absolute path containing provider-index.tsv>
-DROM35_RUNTIME_ASSET_ROOT=<Windows-visible absolute asset path if different>
```
Build target `TrollfxASR10Rom35V01` in Release. The generator uses the existing validated package parser, currently requiring all 50 indexed slots, and writes private generated identity files only into the build tree. Install only the separate ROM-35 VST3. Verify the host loads it, 100% Mix produces wet output, bypass works, and assets resolve on the actual host. No proprietary assets in Git.

The present source is an uncompiled program-only candidate: one original ES5510 program, Mix/Bypass, state serialization, and a build-generated mapping-array interface; there are zero verified DSP edit controls or variations wired into this build. It is not a fully mapped V0.1. Preserve this baseline independently.

## Local firmware evidence: highest priority for mapped V0.1

Read canonical standalone production handoff and existing local slot-35 discovery captures, not a fresh all-50 run.
1. Extract the actual live editor inventory from the V04 inventory and PC schema for slot 35. Split compound controls; include four observed variation names/defaults, exact display steps, selectors, bus mixes, and external modulation classification.
2. Read validated slot-35 package identity and serial routing. Probe isolated physical input pairs; determine whether multiple bus sends are needed. Check variation-specific program identity and initialization.
3. Recover ordered register groups for flange rate/width/center/feedback, notch depth, phase and sample/hold; delay and echo L/R, feedback and level; bass/treble frequency and gain, EQ trim, and any additional actual internal controls. Minimum/default/maximum plus interior and reverse edits; repeat coupled controls at another peer value. Compare handler arithmetic with ROM-10 only where original traces justify reuse. Never copy ROM-10 addresses.
4. Export derived evidence in this directory (inventory, routing, initialization summary, selected operand usage, per-control numerical evidence and source index). Keep raw traces, program words, firmware and private assets local.
5. Integrate mapped controls with full safe ranges through FactoryProgramController; do not expose inert sliders. Prefer bounded provisional arithmetic when destinations/limits are evidenced; label assumptions. Add four variation buffers and host output parameter updates using ROM-10 V0.5.1 reference. Preserve unique VST3 identity and stable IDs within the candidate series; handle older state explicitly or use a distinct ID for incompatible revisions.
6. Compile/install on Windows; do brief load/audio/control checks and let the user listen in Ableton. Report the exact commit, bundle path, mapped/unmapped count, and binary hash.

No Force work or changes to ROM-10 in this task.
