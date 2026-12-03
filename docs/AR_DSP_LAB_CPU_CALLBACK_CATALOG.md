# Original OS effect callback catalog

The callback catalog is [published here](../research/evidence/ar-dsp-lab-v01/cpu-callback-catalog.json). It covers all 50 effect slots and all four live VAR selectors (200 slot/variation positions). Eight positions in ROM04 and ROM05 follow the OS no-work path; the other 192 positions dispatched a callback.

The catalog contains 16,809 callback executions and 91 unique absolute callback entry addresses. Each dispatched observation confirms the calculated `A1 + sign_extend_16(D0.w)` destination against the next CPU PC and confirms the callback's return at `00781C`. Entries include variation associations, median CPU-cycle and DSP-frame cadence, duration, CPU memory writes, changed CPU registers, DSP host register destinations, per-log hashes and confirmation counts. ROM02's VAR field was absent from the earlier editor inventory, so the four live selector positions were stepped and confirmed dynamically; their labels remain unavailable in that inventory.

## Address identity and confidence

- An identical absolute entry address executed by multiple effects is tagged `shared_absolute_entry`. The observed shared addresses are `02A684` (ROM02/ROM09), `02BAAE` (ROM22–ROM24), `02BAC8` (ROM14/ROM15) and `02BB24` (ROM28/ROM29).
- Reuse of one address by multiple variations of an effect is tagged `same_entry_reused_across_variations`.
- Other addresses are tagged `effect_local_entry; relocation identity not established`. These are distinct executed addresses; the catalog does not claim relocated copies without comparing instruction bodies.
- ROM07's observed `02A706` is six bytes from its previously recovered `02A700` routine, and ROM08's `F9E0FE` is two bytes from `F9E100`. These are low-risk alternate-entry candidates, not proven aliases. All callback addresses, next-PC checks, returns, selectors and cadence values have high dynamic confidence; no-work classifications are supported by the observed `007222` no-dispatch path.

## Reproduce or aggregate

The optional OpenASR trace patch is [here](../tools/audio_validation/openasr-callback-trace.patch). It adds an opt-in dispatcher hook and CPU write observation without changing firmware or DSP calculations. Source commit, patch, binary and private input hashes are recorded in the JSON. Proprietary images and raw logs are excluded from this repository.

Apply the patch to the matching OpenASR checkout, build its research CLI using that checkout's normal build script, then run:

```sh
python3 tools/audio_validation/run_cpu_callback_catalog.py \
  --cli /path/to/asr10-cli \
  --rom-dir /path/to/asr10boot-roms \
  --os-image /path/to/private/os353-disk.img \
  --selector-inventory /path/to/private/inventory.json \
  --output /path/outside/repository/private-callback-logs \
  --catalog research/evidence/ar-dsp-lab-v01/cpu-callback-catalog.json
```

The 50-slot capture takes tens of minutes. Re-aggregate existing private captures without launching the emulator again by adding `--reuse-captures`; use `--slots 1,2,...` to resume a selected subset. The Python utility was syntax-checked after changes. Its completed aggregation produced a `complete` status for 50/50 slots with no address or return mismatches and no unpaired dispatches.

## Remaining work

This pass catalogs effect-task callbacks only. It does not exercise MIN/MAX pages, recover callback arithmetic, or compare the instruction bodies behind distinct addresses. The follow-up is to trace CPU reads of the original display-conversion table while editing ROM37 Width.
