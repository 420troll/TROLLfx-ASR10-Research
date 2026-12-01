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
    # No mappings are verified yet. Do not apply other ROMs' register addresses.
    target = make_target(row)
    write_target(target, args.output)
    print("ROM-35 original program identity generated; Mix/Bypass only.")

if __name__ == "__main__":
    main()
