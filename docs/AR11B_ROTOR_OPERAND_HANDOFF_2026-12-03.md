# AR11B continuation — 2026-12-03

Production helper commit: 6bb4f025adeda5530b1a5d2483110495a795e62d (parent c8c87da). Adds explicit full-word rotor bounds, retains legacy tick behavior. No live rotor integration, no binary release, no change to approved builds. Compile-time assertions added, not compiled. Independent mathematical endpoint check: 32,768 cases (128 bound high bytes × 128 inertia bytes × two outward directions), not execution of C++ or original firmware.

Evidence: production research/evidence/rom09/rotor-raw-bounds-static-audit.json at c8c87da. Raw fast/slow/inertia offsets 5/6/7; inertia step (160-raw)&255. Factory rows (96,1,50) for variations 1–3, (96,7,64) for variation 4. Low bytes of bound words remain unverified; do not infer +4 on both bounds. Special source-index 11 switching unresolved. Next: confirm full bound words and target source, extend state adoption domain, connect runtime after captured startup, test ordered five-register writes and switching. No invented bound values.

ROM07/08 callback already integrated for variation 1 factory-reference mode; other variations require verified startup ownership. Raw factory aliases present for selected ROM07/08/37 controls. ROM37 evidence fdf0a4e separates address wrap (6478 vs 6477) from coefficient saturation at PC 0D. DSP lab 588c13f establishes downstream slider slew but not absolute ADC mapping. Do not change common core or clamp coefficients without original hardware evidence.

Build Codex: no new release pin issued; preserve AR11A and all approved builds. Research Codex: continue existing ROM37 diagnostics; obtain ROM09 full bound operands and switching source only if not already captured. Production ChatGPT owns subsequent runtime integration.
