# ROM37 Width display-table trace

The machine-readable evidence is [rom37-width-display-table-trace.json](../research/evidence/ar-dsp-lab-v01/rom37-width-display-table-trace.json). It traces ROM37, VAR1, `PHASE RATE WIDTH` while editing.

The display conversion reads use `A0 = FFF825A9` and `D0.w` as a byte index. The LCD formatter reads through `004A50` (`move.b (A0,D0.w),D0`). The edit-step comparison uses `FFF8AEBC` and `FFF8AEC2`; it compares the displayed byte at the current raw index with the adjacent index selected by `D7`. The edit helper returns through `005054`; its direction caller return is `003592` for increment and `003598` for decrement. The formatter returns through `004A42` with outer caller return `004708`.

For the selected Width field, `A6` points at retained one-byte CPU RAM value `2A6A1`. The observed table entries are 100→78, 101→79, 102→79 and 103→80. A short increment from raw 101 reads table indices 101 and 102, sees the duplicate display value 79, increments the stored byte at `FFF8AEC8`, then the outer handler increments again at `00DBBA`; raw becomes 103 and the LCD changes to 80. Decrementing from raw 103 to 102 changes the display to 79 with one write at `00DB8E`. Decrementing from raw 102 crosses the duplicate 79 entry: `FFF8AEC8` first writes 101 and `00DB8E` then writes 100, producing 78. The trace therefore confirms that the OS skips adjacent raw values which map to the same displayed value in both directions.

The generic handler loads minimum and maximum bytes from descriptor offsets +2/+3 and checks the stored byte at `A6`; the observed bounds are 0–127. The existing independent firmware analysis verified all 128 display-table entries at `420troll/asrPRIVATE` commit `f3871d4a6d618b3e12d189a652492c08e842aedd`; this dynamic probe independently verifies the four entries used in the Width steps above.

## Reproduce

The [OpenASR display-read patch](../tools/audio_validation/openasr-display-table-read-trace.patch) includes the callback-dispatch trace hook and the filtered CPU bus-read/write tracing used here. Apply it to OpenASR source commit `e63dd1c2c18cfc62285715fcf7cc567ca460d779`, then build only the research CLI:

```sh
patch -p1 < /path/to/openasr-display-table-read-trace.patch
bash tools/build_research_cli.sh
```

Run the capture helper with local firmware paths; the raw log must remain outside this repository:

```sh
python3 tools/audio_validation/capture_display_table_reads.py \
  --cli /path/to/asr10-cli \
  --rom-dir /path/to/private/asr10boot-roms \
  --os-image /path/to/private/os353-disk.img \
  --selector-inventory /path/to/private/inventory.json \
  --output /path/outside/repository/rom37-width.log
```

This is a focused ROM37 Width edit trace, not a repeat of the 50-slot capture. The patch and capture helper affect only the research emulator and do not alter firmware or production calculations. Source, binary, patch and private-log hashes are in the JSON evidence; no firmware or raw capture is included here.
