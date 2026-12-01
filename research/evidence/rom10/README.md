# ROM-10 research evidence

Sanitized research package for the OS 3.53 CHOR+REV+DDL effect. It is intended to let an independent implementer separate confirmed mappings from provisional anchors and unknowns. It contains derived findings only: no ROM, firmware, EFE, microprogram image, raw capture, complete register dump, credential, or private log.

## Start here

- `parameter-inventory.json` contains the 16 live editor fields and V1 defaults. The first 15 rows are numeric controls; DDL feedback modulation is a source/amount compound control.
- `reverb-decay.json` and `low-frequency-decay.json` include exact ROM-10 24→25 and +5→+6 before/after writes. HALL remains a separately labeled comparison.
- `ddl-feedback.json` contains the recovered coefficient pair, observed GPR 0x06 updates after the 25→26 edit, and its decoded delay-loop consumer.
- `modulation.json` records the indirect state path and open routing questions.
- `dsp-register-usage.json` and `initialization-summary.json` contain selected numeric values and decoded relationships derived from the validated ROM-10 program and trace.
- `routing.json` describes original bus-to-serial routing and the host topology.
- `source-index.json` points to existing local evidence by source path and marks private artifacts excluded.

## Confidence rules

**Recovered:** ROM-10 selector/handler paths, inventory/defaults, 89-word program identity, DDL time formula, DDL feedback coefficient arithmetic and operation-stream indices, and summarized bus routing. **Provisional/partial:** adjacent register anchors and mix interpolation between captured points. **Recovered numeric anchors:** DECAY 24→25 and LF DECAY +5→+6 ordered register changes, initial values for GPR 06/6E/6C/71/72/73, decoded consumers and fixed-point MAC relationships, and the GPR 06 delay feedback multiply at PC 0x14. The full range transforms for decay/LF decay and full 0..99 raw-feedback-to-time-varying-GPR06 law remain open.

GPR 0x06 host updates are correlated with the 25→26 transaction and its multiply consumer is decoded. The full display-to-time-varying-coefficient recurrence is not solved. Host write requests remain distinct from DSP commit and first operand consumption. HALL data below is comparison evidence only.

## Rebuilding indexes for the factory set

`tools/export_research_evidence.py` reads the manual-derived parameter catalog and creates per-effect inventories plus a path-only index of matching research files. It does not copy files or infer mappings. Run it with `--slot 1 ... --slot 50` omitted (all catalog effects) and choose an output directory separate from `research/evidence/rom10`, for example:

```sh
python3 tools/export_research_evidence.py \
  --catalog docs/ASR10_FACTORY_PARAMETER_CATALOG_V1.json \
  --source-root docs --source-root include --source-root tests \
  --output research/evidence/factory-effects
```

Review each index before new experiments. Add curated, source-attributed findings to the effect package; keep private artifacts outside the export. The generated inventory reports unknown raw domains and mappings explicitly.

Existing one-step transaction evidence, when available, is in `control-transactions.json`. These are observed points with event-correlation caveats, not full-range mappings.
