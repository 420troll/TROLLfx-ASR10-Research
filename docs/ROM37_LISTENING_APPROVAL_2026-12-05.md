# ROM37 proportional headroom — user listening approval

2026-12-05. User report: “I love how ROM 37 sounds. It's great”. Treat as functional listening approval of the installed standalone candidate, not a claim of exhaustive control-sweep testing or physical ES5510 equivalence.

Approved DSP source: dfe636a494701a06dad1d63dbc9b17b643c27ce9. Build report: be2e449c2b7b6932aafb8a91befbfa5f568e9704. Windows x64 standalone TROLLfx AR ROM37 Headroom Test, UID 8D21B9647C054F62A91E273748525431, module SHA-256 4694f92a03e3f7c18315441e5edb8268f378c9eb1ee815f3b6bad092169de2a2. Regression 881280 vectors, validator 47/47; 98 bundles installed, previous 97 preserved. Temporary local identity overlay was used; pinned DSP source unchanged.

Freeze this listening-approved implementation. Stop alternative limiter/reflection investigations for functional release. Next collection integration must retain the exact guarded proportional headroom processing, verify the ROM37 guard is enabled in the collection runtime, compare equivalent settings with approved standalone and verify other ROMs unchanged, state migration and distinct release identity. Extended audio matrix and silicon equivalence remain unverified; do not claim them. Preserve installed standalone binary and V0.5 delay candidate. No changes to production binaries in this approval record.
