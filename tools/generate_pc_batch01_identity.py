#!/usr/bin/env python3
"""Generate a single batch slot from local validated factory assets."""
import argparse
import sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"force_plugin"/"tools"))
from generate_factory_program_batch import parse_index,make_target,write_target
CATALOG={"6":["CHORUS+REVRB","ASR06 Chorus+Rev"],"25":["MULTITAP DDL","ASR25 MultiTap Dly"],"33":["EQ+CHOR+DDL","ASR33 EQ+Chor+Dly"],"34":["EQ+VIBR+DDL","ASR34 EQ+Vibr+Dly"],"36":["EQ+TREM+DDL","ASR36 EQ+Trem+Dly"]}
def main():
    p=argparse.ArgumentParser()
    p.add_argument("--slot",required=True,type=int)
    p.add_argument("--provider-index",required=True,type=Path)
    p.add_argument("--output",required=True,type=Path)
    args=p.parse_args()
    slot=args.slot
    expected,title=CATALOG[str(slot)]
    row=next(r for r in parse_index(args.provider_index) if r["slot"]==slot)
    if row["name"]!=expected or row["active_words"]!=89 or abs(row["rate_hz"]-29761.895)>0.01:
        raise ValueError(f"ROM{slot:02d} package identity mismatch")
    ports=[i for i in range(4) if i!=row["output_port"] and not (row["host_serial"] & (1<<(i+2)))]
    if row["input_port"] not in ports:
        raise ValueError("Configured input is not an input serial port")
    write_target(make_target(row),args.output)
    version = "0.3" if slot == 25 else "0.1"
    uid4 = "0xB0010003u" if slot == 25 else "0xB0010001u"
    if slot == 25 and len(ports) != 3:
        raise ValueError("ROM25 split input requires three validated input serial ports")
    split = "true" if slot == 25 else "false"
    state_magic = "0x52432503u" if slot == 25 else f"0x52420000u|{slot}u"
    # Distinct class ID and state signature for each effect.
    h=(f'#pragma once\n#include "trollfx/pc_batch01_handlers.hpp"\n'
       f'namespace generated_factory_mapping {{\n'
       f'using namespace trollfx::es5510::batch01::rom{slot:02d};\n'
       f'inline constexpr std::array<std::uint8_t,{len(ports)}> kInputPorts{{{{'+','.join(map(str,ports))+'}};\n'
       f'inline constexpr char kPluginName[]="{title} V{version}";\n'
       f'inline constexpr bool kSplitInput={split};\n'
       f'inline constexpr char kPluginVersion[]="{version}.0";\n'
       f'inline constexpr std::uint32_t kStateMagic={state_magic};\n'
       f'inline constexpr std::uint32_t kUidPart3=0xA91E2700u|{slot}u;\n'
       f'inline constexpr std::uint32_t kUidPart4={uid4};\n'
       '}\n')
    (args.output/"FactoryMappedParameters.hpp").write_text(h,encoding="utf-8")
if __name__=="__main__":
    main()
