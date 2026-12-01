#!/usr/bin/env python3
"""Generate ROM-35 local-only identity and mapping headers from validated assets."""
import argparse
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "force_plugin" / "tools"))
from generate_factory_program_batch import parse_index, make_target, write_target

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--provider-index", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    rows = parse_index(args.provider_index)
    row = next(r for r in rows if r["slot"] == 35)
    if (row["name"] != "EQ+FLNGR+DDL" or row["active_words"] != 89
            or abs(row["rate_hz"] - 29761.895) > 0.01):
        raise ValueError("ROM-35 validated identity differs from reviewed catalog")
    target = make_target(row)
    write_target(target, args.output)
    # Only the Windows candidate uses the independently reviewed ROM-35 handlers.
    # Preserve the package-derived identity; no other slot's GPR destinations.
    (args.output / "FactoryMappedParameters.hpp").write_text(
        '#pragma once\n#include "trollfx/rom35_factory_mapped_handlers.hpp"\n'
        'namespace generated_factory_mapping {\n'
        'using trollfx::es5510::rom35::kMappings;\n}\n',
        encoding="utf-8")
    print("ROM-35 identity generated; seven experimental mapped controls.")

if __name__ == "__main__":
    main()
