# ROM-10 research evidence

Sanitized research package for the OS 3.53 CHOR+REV+DDL effect. It is intended to let an independent implementer separate confirmed mappings from provisional anchors and unknowns. It contains derived findings only: no ROM, firmware, EFE, microprogram image, raw capture, complete register dump, credential, or private log.

## Start here

- `parameter-inventory.json` contains the 16 live editor fields and V1 defaults. The first 15 rows are numeric controls; DDL feedback modulation is a source/amount compound control.
- `reverb-decay.json` and `low-frequency-decay.json` describe the currently unresolved ROM-10 transformations and compare the recovered HALL behavior without treating HALL math as portable.
- `ddl-feedback.json` contains the recovered coefficient pair and the critical unresolved final DSP destinations.
- `modulation.json` records the indirect state path and open routing questions.
- `dsp-register-usage.json` and `initialization-summary.json` explicitly record that the requested sanitized ROM-10 operand-use and initialized-value tables were not found.
- `routing.json` describes original bus-to-serial routing and the host topology.
- `source-index.json` points to existing local evidence by source path and marks private artifacts excluded.

## Confidence rules

**Recovered:** ROM-10 selector/handler paths, inventory/defaults, 89-word program identity, DDL time formula, DDL feedback coefficient arithmetic and operation-stream indices, and summarized bus routing. **Provisional/partial:** adjacent register anchors and mix interpolation between captured points. **Unresolved:** ROM-10 reverb/LF decay conversions and formulas, operand consumers for 6E/6C/71/72/73, initialized GPR values, DDL feedback destination including any relationship to GPR 06, and modulation runtime.

Do not promote a destination or formula based on parameter names or another effect's behavior. Host write ordering is distinct from DSP commit, operand consumption, or audible validation. HALL data below is comparison evidence only.

## Rebuilding indexes for the factory set

`tools/export_research_evidence.py` reads the manual-derived parameter catalog and creates per-effect inventories plus a path-only index of matching research files. It does not copy files or infer mappings. Run it with `--slot 1 ... --slot 50` omitted (all catalog effects) and choose an output directory separate from `research/evidence/rom10`, for example:

```sh
python3 tools/export_research_evidence.py \
  --catalog docs/ASR10_FACTORY_PARAMETER_CATALOG_V1.json \
  --source-root docs --source-root include --source-root tests \
  --output research/evidence/factory-effects
```

Review each index before new experiments. Add curated, source-attributed findings to the effect package; keep private artifacts outside the export. The generated inventory reports unknown raw domains and mappings explicitly.
