# PC batch 01 — listening previews
ROM42 V0.1 (16aee6b): user reports all exposed parameters and presets working in Ableton. Preserve unchanged. ROM35 V0.3 and ROM07 V0.1 previously listening-approved. No claim of exact firmware equivalence.

Five independent VST3s built by one aggregate target TrollfxASR10PCBatch01 (ASR10_PC_BATCH01=ON). BATCH01_FACTORY_ASSET_ROOT points to existing local provider-index.tsv directory, BATCH01_RUNTIME_ASSET_ROOT to same assets as seen by Windows. Common frontend, per-slot generated identities and parameter mappings; original ES5510 programs and validated default package routes. Short labels, four display-default variation selections for each effect. No optional tests required. Keep approved binaries and assets intact.

ROM33: 16 effect controls, chorus rate, coupled width/center, stereo delay/echo, signed regeneration, EQ. Bus1 mix and L/R phase reused provisionally from related slots.
ROM34: 15 controls, vibrato rate/width, sample hold, stereo delay, right echo and level, EQ. Left echo time destination not established, omitted. Bus2 mix and L/R phase reused provisionally.
ROM36: 16 controls, tremolo rate/depth, sample hold, phase, stereo delay and echo, EQ.
ROM06: 14 controls, chorus rate/amount/mix/feedback, reverb mix/decay/diffusion/HF/early/detune.
ROM25: 15 controls, all four tap times and regeneration, tap 1 level, tap 1 and 3 pan, three bus mixes, damping. Remaining tap levels and pan destinations not established; omitted. Delay maximum 2184 ms avoids 24-bit rollover in provisional arithmetic (manual lists 2186 ms).
All mappings are listening candidates with captured anchors and provisional conversions; not complete firmware recovery. EQ trim and external performance modulation omitted. Raw variation initialization and physical bus assignments remain unverified. No Windows compile or installation performed here.
Sources: research/all-rom-firmware-evidence, ROM33/34/36/06/25 control-transactions.json, variations.json, ROM25 coefficient-calculations.json, shared-calculations/calculation-families.json. Existing ROM35, ROM08, ROM10 shared coefficient code.
