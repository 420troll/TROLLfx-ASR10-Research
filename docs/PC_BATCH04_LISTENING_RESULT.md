# PC Batch 04 listening feedback — 2026-12-01

User report: "batch four I think was just missing filter frequency stuff, but everything else seemed to work fine in all the amp and expanders, duckers, compressors".

Context: ten Batch 04 V0.1 Windows listening candidates, handoff d61cad1. Broad positive listening feedback; exact installed hashes, per-ROM/control results, and sidechain behavior not supplied. Preserve these working builds. Treat missing filter-frequency controls as an outstanding functional issue, not a failure of the core DSP. Handoff documents omitted guitar low-pass (eight-write family), ROM43/48 low-pass, ROM46/47 high-pass and other unmapped settings. Do not infer which exact controls user encountered.

Research priorities remain original guitar low-pass tables and high-pass index/coefficients, plus detector routing. A later focused Batch 04 update should add confirmed filter destinations and bounded ordered-write capacity, with a new version, without changing accepted mappings unnecessarily. Continue Batch 05 independently; no release gate from missing filters. No production DSP edits made in this feedback commit.
