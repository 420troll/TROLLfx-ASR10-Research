# Modulation differential preparation — 2026-12-02 Pacific

Installed Batch10 source ae8e3162712a10437f23ca87aafb2b79f70191e2; original transaction evidence a5a8de750e629891a751fb0380a5122e5819765d. User listening: ROM01/26/39 pass; 07/08 audible controls but wrong sound; 09 reverb okay, motion strange; 35 closer but questionable; 37 periodic ringing at sweep limits; 38/40 untested. Factory routing preferred. Next versions use display prefix *AR, filename AR (Windows forbids asterisk), remove diagnostic input slider, retain factory input; preserve old builds. Batch10 is standalone without custom editor, so consolidation/custom UI alone cannot explain remaining faults.

## Verified original dispatch bindings
Read research/evidence/rom07,08,37/control-transactions.json at evidence pin. Use register_requests, not only changed commits.
| ROM | Control | Selector | Handler | Ordered GPRs |
|---|---|---|---|---|
|07|Center|01|FFF9787C|8C|
|07|Width|01|FFF9787C|8D|
|07|Feedback|01|FFF9787C|86,86|
|07|Rate|0B|FFF97A4E|8E|
|08|Center|15|FFF979F4|68,67,64,63,8D,8E|
|08|Width|14|FFF97B10|8D,8E|
|08|Rate|0B|FFF97A4E|85,84|
|08|Feedback|01|FFF9787C|86,86|
|07/08|Detune amount|0C|FFF97A66|6D|
|37|Center|01|FFF9787C|8C|
|37|Width|01|FFF9787C|8D|
|37|Phase feedback|01|FFF9787C|8A|
|37|Rate|09|FFF97A0A|8E|
|37|Notch depth|16|FFF9788A|98|
|37|Sample/Hold|09|FFF97A0A|99|
|37|Delay feedback|01|FFF9787C|89|

ROM37 Width original 79->80->79 raw 101->103->102. This is not a simple wrong anchor: same LCD value can alias distinct retained raw codes. ROM07 and ROM37 Center same handler and destination but distinct legal domains; production floor vs nearest estimates. ROM08 center re-emits width even unchanged; exact observed group at 19->20 with width19: 006800,006800,085900,085900,003232,003232. Feedback double writes 07/08 identical at observed edits; effect of duplicate timing not established. ROM07/08 rate selector0B table already recovered; ROM37 selector09 table at FB5F08 previously recovered, do not repeat. ROM07/08 detune observed q*128; production still display+3/+4 estimates. ROM07 depth candidate from initialization only; isolated edit needed. See source files include/trollfx/rom07_factory_mapped_handlers.hpp (f59d46278bd1d62124fc744c6cf9ec1aead46bf5), rom08_factory_mapped_handlers.hpp (efae1edd8c0b3af7884468ea2cddbee73fd74867), pc_batch05_handlers.hpp (3ed76c425fe04acbdb996c2312ee6119aba8c838) at Batch10 pin.

## Minimal local Codex assignment
Use existing local OpenASR original firmware and validated TROLLfx assets. Do not rebuild research pipeline or repeat rate tables. First variation1 ROM07/08/37, factory routing. Capture raw state and ordered transactions at isolated center/width/feedback edits including negative/zero/positive endpoints where legal, both directions, coupled width/center extremes, and isolated depth. For selector01 inspect actual operand/raw storage and display transform; selector14/15 inspect coupled raw arithmetic and any bounds; selector16 packing. Capture idle CPU writes over several modulation periods; distinguish static duplicates from timed updates. Export machine-readable records with cycle/frame, selector, handler, raw operands, descriptor, display before/after, ordered requests/commits, first DSP use. Include initial program/clock/routing/GPR/DRAM/accumulator/oscillator state or hashes plus exact local capture locations. If possible replay the exact same initial state and ordered writes in both engines with identical low-level stereo stimulus and compare first divergence; report blocked state fields explicitly. Do not modify production or publish private firmware. ChatGPT handles numerical analysis, integration and source changes. Existing Windows parity script can supply stimulus/comparison; adapters not yet validated for these ROMs.

## Status
Static source and original transaction comparison complete for listed controls; no native execution or audio parity test yet. No conclusion that raw aliases or duplicated writes cause ringing. No arbitrary clamps or replacement oscillator. Scope is a focused evidence request, not broad repeat research.
