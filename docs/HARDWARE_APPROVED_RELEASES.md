# Hardware-Approved Common Engine Validation Builds

Updated: 2026-11-30. Approval is based on the user's physical Akai Force listening and control test. Source for both builds: `832b9c3ad39356c454895764645edbf86f41a1ca` on `feature/common-production-engine-v1`.

| Plugin | VST ID | User result | Installed directory | ARM32 binary SHA-256 | Package archive SHA-256 | Source tag |
|---|---|---|---|---|---|---|
| TROLLfx ASR10 ROOM Shared V0.2 | `TRR3` | FULL PASS; user reports excellent sound and confirms every parameter works correctly | `/media/SSD250g/VST2 Plugins/TROLLfx - VST - TROLLfx ASR10 ROOM Shared V0.2` | `505744a29d9a772ef43d1d1f06e8116e2bff693b30dd0cd56cf7cf03d0faf06c` | `c0b241c10d046600530d50ec48bdd6f917cffa2703fc89f73c63b6f450b77c38` | `asr10-room-shared-v0.2-hardware-approved` |
| TROLLfx ASR10 PLATE V0.2 | `TRP1` | PASS; user reports it sounds great and every parameter is visible and works | `/media/SSD250g/VST2 Plugins/TROLLfx - VST - TROLLfx ASR10 PLATE V0.2` | `94375aa3eaa8e74108d57667a9a1fd771b7281e9438d1348a977d754f93acab7` | `a3d2aee550115170d946bad4d2bb5d49d6e9ade4aa31a489c9b2830775827f03` | `asr10-small-plate-v0.2-hardware-approved` |

The immutable package directories are the corresponding `force_plugin/dist/candidates/0.2.0-candidate-*` paths named in each candidate manifest. Both complete `SHA256SUMS` manifests passed before and after installation; installed ARM32 files matched the hashes above. Exact bundles are preserved under `force_plugin/dist/hardware-approved/` and attached to the GitHub releases for the two tags.

The experimental package metadata remains `playable:false`; user hardware approval records successful test use and does not silently rewrite the experimental release classification. SMALL PLATE's extrapolated non-anchor parameter mappings remain provisional with respect to original Ensoniq fidelity, although the user confirms the exposed controls work as expected on the Force.

No approved ROOM V0.2 (`TRR2`), HALL V0.4, ROM-02 44KHZ REVERB, or ROM-04 DUAL DELAYS installation was overwritten.
