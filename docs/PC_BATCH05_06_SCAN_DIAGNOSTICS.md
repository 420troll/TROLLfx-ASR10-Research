# PC Batch 05/06 Ableton VST3 scan investigation

Date: 2026-12-01 (Windows host local time)

## Outcome

The reported Ableton scan hang was not reproducible during this investigation. No Batch 05 or Batch 06 plug-in timed out, crashed, or failed its independent cold/warm load check. No source-level fault was identified, so no DSP, mapping, identity, or initialization changes were made and no binaries were rebuilt.

## Isolation and host evidence

- Preserved all existing bundles outside Batch 05/06.
- Temporarily moved exactly 20 Batch 05/06 `.vst3` bundles from `%LOCALAPPDATA%\Programs\Common\VST3` to `%LOCALAPPDATA%\Temp\TROLLfx-PCBatch05-06-quarantine`.
- With those bundles isolated, the existing Ableton Live 11.3.43 process (PID 21696) remained responsive. The quarantine was then emptied by restoring all 20 bundles to their original paths. Batches 01–04 and all other prior bundles were left in place.
- Ableton's `Preferences\PluginScanner.txt` records successful VST3 scan completion at 06:06:36.308, 06:24:22.835, 06:24:25.866, 06:24:29.976, and 06:24:45.751. These runs occurred with Batch 05/06 installed. The 06:06:36 scan explicitly found all seven Batch 05 components, including ROM26 as `ASR26 EQ Delay LFO V0.1` and ROM37 as `ASR37 Phaser Delay V0.1`; it then logged `finished scanning plugins`.
- After bundle restoration, the Ableton Live process was still responsive and no Ableton scanner process was left running.

A standalone invocation of Ableton's scanner executable with an invented communication-channel ID is not a valid host scan: it initialized but waited for Live's IPC peer. That probe was stopped and is not counted as a scan result. The host's own completed scans above are the scan evidence.

## Per-binary loading

Each of the 20 isolated bundles was passed separately to Pluginval 1.0.4 in its own process, with a 30-second validator timeout and a 40-second outer process timeout. All 20 completed in about 0.9–1.2 seconds and reported `SUCCESS`; cold open, warm open, and plug-in information completed. None timed out or crashed.

The output for every bundle also logged `TROLLfx factory package validated from local assets` on cold and warm open. All 20 bundles point to the existing Windows factory-assets directory `C:\Users\Gamer\research\TROLLfx-Windows-VST\.tmp\asr10-factory-assets`. This exercises the provider's manifest, package identity, checkpoint and sidecar validation and the component initialization path, including DSP preparation. No missing asset or checkpoint error appeared.

## Comparison and identities

- Batch 05/06 use the same `pc_batch01_effect.cpp` component initialization and `FactoryPackageProvider.cpp` implementation as Batch 04; those files are unchanged relative to the Batch 04 worktree.
- Their class IDs are distinct from Batch 04 and from one another. The IDs carry the expected batch discriminator (`B005` or `B006`) and ROM slot. No Batch 04/05/06 class-ID collision was found.
- The ROM26 and ROM37 bundle directory labels (`EQ+CHOR+DDL`, `EQ+FLNGR+DDL`) differ from their generated VST3 names (`ASR26 EQ Delay LFO`, `ASR37 Phaser Delay`). Ableton enumerated both using the generated names and expected unique class IDs; these folder-label differences did not cause a load or scan failure.
- Batch 05's multi-register and coupled pitch handlers are not involved in component construction or factory asset discovery. The host scan and per-binary initialization checks did not expose an issue in those handlers.

## Disposition

All 20 original bundles are restored at their original install paths. No corrected version exists because testing identified no fault to correct. The reported Ableton hang remains unconfirmed from the available host logs; the user should report the exact Ableton version, scan-log excerpt, and last bundle path if it recurs so that host-specific behavior can be isolated.
