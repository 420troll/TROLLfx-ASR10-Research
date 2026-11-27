# Current candidate and GUI artifacts

Frozen/untracked artifacts below are indexed only; do not add, rewrite, rebuild over, or delete them as part of ordinary touchscreen work.

| Artifact | Location / identity | Evidence and hash |
|---|---|---|
| V1.1.0 experimental candidate | `force_plugin/dist/candidates/1.1.0-candidate-f159ea5c7489-20261127T061341.112592Z/` in touchscreen worktree | Source `2cbe369`; source inputs SHA-256 `f159ea5c748996872891ca623d059b1fa626ef3c425af664f3d8c069302cd5b5`; release manifest SHA-256 `8784c3a563fea696ebbb626fa19b3177d0b0045b1c2ee99663e02f4bc890172a`; not playable. |
| Candidate ARM32 binary | same candidate `VST/asr10-fx-collection-arm32.so` | SHA-256 `058c9e000d5ce26b6746fd45b1bf42ded597d709b186e97d5cde74015ee6e803`; exact candidate QEMU not tested. |
| Candidate ARM64 binary | same candidate `VST/asr10-fx-collection-arm64.so` | SHA-256 `6819058422b23778b429aa0c9652ca7e0b822ea6c3e52e747023fa55b7c18230`. |
| Candidate skin | same candidate `Plugin Skins/TUI.json`, `Q-Links.json` | TUI `606c77c7ef3d01b85c3b360b284b4588f32b38517387d213a15962d094394e7e`; Q-Links `227a7a8cff63e0a1bc11b80acd784b52104f81c631c855fc96348e6db193d60a`. All Screen and Program assignments in packaged maps are `-1`. |

Manifest reports native VST parameter dump and binary-bound packaged audio PASS, SDK validation PASS (0 errors/warnings), ARM32 max GLIBC 2.27; playable false because Force editor validation is not run. ARM32 QEMU is explicitly not tested for this exact binary. No physical installation, Force UI, Q-Link or project recall evidence.

The frozen worktree is separately located at `/home/gamer/worktrees/asr10-v11-experimental`, branch `release/asr10-v1.1-experimental`, HEAD `cf227a6`. Keep that checkout and its untracked candidate directory unchanged.
