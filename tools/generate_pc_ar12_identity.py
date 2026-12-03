#!/usr/bin/env python3
"""Separate listening candidates; validated asset identity, shared registry."""
import argparse
import math
import sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"force_plugin"/"tools"))
from generate_factory_program_batch import parse_index,make_target,write_target
CATALOG={
 11:("CMP+DIST+REV","Compressor Distortion Reverb","batch06::rom11"),
 13:("WAH+DIST+REV","Wah Distortion Reverb","batch06::rom13"),
 14:("SMALL ROOM","Small Room","batch02::rom14"),
 15:("LARGE ROOM","Large Room","batch02::rom15"),
 16:("HALL REVERB2","Hall Reverb 2","batch02::rom16"),
 17:("SMALL PLATE","Small Plate","batch06::rom17"),
 18:("LARGE PLATE","Large Plate","batch02::rom18"),
 19:("REVRSE REVRB","Reverse Reverb","batch02::rom19"),
 25:("MULTITAP DDL","Multitap Delay","batch01::rom25"),
 42:("EQ+CMPRESSOR","EQ Compressor","rom42"),
}
def main():
    p=argparse.ArgumentParser()
    p.add_argument("--slot",required=True,type=int,choices=CATALOG)
    p.add_argument("--provider-index",required=True,type=Path)
    p.add_argument("--output",required=True,type=Path)
    a=p.parse_args()
    slot=a.slot
    expected,title,ns=CATALOG[slot]
    row=next(r for r in parse_index(a.provider_index) if r["slot"]==slot)
    if row["name"]!=expected or not 1<=row["active_words"]<=160 or not math.isfinite(row["rate_hz"]) or not 8000<=row["rate_hz"]<=96000:
        raise ValueError(f"ROM{slot:02d} package identity mismatch")
    ports=[i for i in range(4) if i!=row["output_port"] and not(row["host_serial"] & (1<<(i+2)))]
    if row["input_port"] not in ports:
        raise ValueError("Factory input not eligible")
    if ports != [0,2,3]:
        raise ValueError(f'ROM{slot:02d}: expected three eligible input ports, got {ports}')
    write_target(make_target(row),a.output)
    h=(f'#pragma once\n#include "trollfx/fx_unit_registry.hpp"\n'
       'namespace generated_factory_mapping {\n'
       f'using namespace trollfx::es5510::{ns};\n'
       f'inline constexpr unsigned kSlot={slot};\n'
       f'inline constexpr std::array<std::uint8_t,{len(ports)}> kInputPorts{{{{'+','.join(map(str,ports))+'}};\n'
       f'inline constexpr char kPluginName[]="ASR{slot:02d} {title} AR12 V0.1";\n'
       'inline constexpr bool kSplitInput=false;\n'
       f'inline constexpr bool kDefaultSplit={str(slot in (9,26,37,38,39,40) and len(ports)>1).lower()};\n'
       'inline constexpr char kPluginVersion[]="0.1.0";\n'
       f'inline constexpr std::uint32_t kStateMagic=0x411C0000u|{slot}u;\n'
       f'inline constexpr std::uint32_t kUidPart3=0xA91E2700u|{slot}u;\n'
       'inline constexpr std::uint32_t kUidPart4=0xA11C0001u;\n'
       '}\n')
    (a.output/"FactoryMappedParameters.hpp").write_text(h,encoding="utf-8")
if __name__=="__main__":
    main()
