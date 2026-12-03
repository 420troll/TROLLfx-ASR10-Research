# AR12 factory-sum experimental release handoff

Build source pin: 43df5ba2fd290f28a44608a52b80442b1bf633d1.
Branch: chatgpt/ar-unified-production-v01.
AR11B installed baseline: source 8210d3063e604b07e9d1d0cb51c08f9b9eacb89d, build report dd611815d704f81a97668f3e60f67de07c71a867. User reported all ten generally sounding OK; provisional listening pass, not exhaustive certification. Preserve installed binaries.

AR12: slots 11,13,14,15,16,17,18,19,25,42. ASR10_PC_AR12=ON; AR12_FACTORY_ASSET_ROOT and AR12_RUNTIME_ASSET_ROOT; aggregate TrollfxASR10PCAR12. Distinct bundle targets and class IDs; use side-by-side installation.

User correction: original factory output already sums processed and dry paths. Shared production bus adapter now directly returns the DSP stereo output, with no additional host dry blend (00a6c26, ee80633). Legacy Hall compatibility path remains unchanged. New standalone frontend mode TROLLFX_PC_FACTORY_SUM hides the legacy host mix and labels bus gains separately (c8bc32f). Original factory parameter controls and routing are unchanged. Bus3 is not universally dry; do not relabel it without evidence.

Source only: no compilation or listening verification of AR12. Require portable regressions and bounded VST3 checks, verify direct factory sum, inactive bus zeroing, independent gain control, no dry leakage with all sends zero after tails, clipping/headroom with correlated inputs, state and variation recall. Do not silently normalize or add limiter. Verify bypass and reported latency. Confirm generated asset identities and fail individual targets independently where feasible. Preserve earlier releases. All-50 legacy frontend and Force adoption audit remains open; shared production engine policy is not equivalent to 50 validated releases.

Research head 9255d093ae37466f7e5de3f5aa6b961a4cc30e53 publishes ROM09 and ROM11-13 operand derivations. These are not yet integrated into this release; review in parallel and do not claim exact callback parity. ROM11/13 are experimental. Read docs/ORIGINAL_OS_RESEARCH_POLICY.md.

Next: build/validate AR12, compare mixer behavior against AR11B and known-good references, integrate verified callback evidence separately, complete all-50 frontend audit, publish build hashes and user listening results.