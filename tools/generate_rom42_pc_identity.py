#!/usr/bin/env python3
"""Generate ROM-42 identity from the local validated factory package."""
import argparse
import sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "force_plugin" / "tools"))
from generate_factory_program_batch import parse_index, make_target, write_target

def main():
    p = argparse.ArgumentParser()
    p.add_argument("--provider-index", required=True, type=Path)
    p.add_argument("--output", required=True, type=Path)
    args = p.parse_args()
    row = next(r for r in parse_index(args.provider_index) if r["slot"] == 42)
    if row["name"] != "EQ+CMPRESSOR" or row["active_words"] != 89 or abs(row["rate_hz"]-29761.895)>0.01:
        raise ValueError("ROM42 package identity mismatch")
    ports = [i for i in range(4) if i != row["output_port"] and not (row["host_serial"] & (1 << (i+2)))]
    if row["input_port"] not in ports:
        raise ValueError("ROM42 configured input port is not an input")
    write_target(make_target(row), args.output)
    (args.output / "FactoryMappedParameters.hpp").write_text(
        '#pragma once\n#include "trollfx/rom42_factory_mapped_handlers.hpp"\n'
        'namespace generated_factory_mapping {\n'
        'using namespace trollfx::es5510::rom42;\n'
        'inline constexpr std::array<std::uint8_t,'+str(len(ports))+'> kInputPorts{{'+','.join(map(str,ports))+'}};\n}\n',
        encoding="utf-8")
if __name__ == "__main__":
    main()
