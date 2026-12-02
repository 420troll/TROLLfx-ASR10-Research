#!/usr/bin/env python3
"""Generate a single batch slot from local validated factory assets."""
import argparse
import math
import sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"force_plugin"/"tools"))
from generate_factory_program_batch import parse_index,make_target,write_target
CATALOG={"28":["GUITAR AMP1","ASR28 Guitar Amp1"],"29":["GUITAR AMP2","ASR29 Guitar Amp2"],"30":["GUITAR AMP3","ASR30 Guitar Amp3"],"43":["EXPANDER","ASR43 Expander"],"44":["KEYED EXPNDR","ASR44 Keyed Expander"],"46":["DE-ESSER","ASR46 De-Esser"],"47":["DUCKER","ASR47 Ducker"],"48":["RUMBLE FILTR","ASR48 Rumble Filter"],"50":["VAN DER POL","ASR50 Van Der Pol"]}
def main():
    p=argparse.ArgumentParser()
    p.add_argument("--slot",required=True,type=int)
    p.add_argument("--provider-index",required=True,type=Path)
    p.add_argument("--output",required=True,type=Path)
    args=p.parse_args()
    slot=args.slot
    expected,title=CATALOG[str(slot)]
    row=next(r for r in parse_index(args.provider_index) if r["slot"]==slot)
    if row["name"]!=expected or not 1<=row["active_words"]<=160 or not math.isfinite(row["rate_hz"]) or not 8000<=row["rate_hz"]<=96000:
        raise ValueError(f"ROM{slot:02d} package identity mismatch")
    if slot!=50 and (row["active_words"]!=89 or abs(row["rate_hz"]-29761.895)>0.01):
        raise ValueError(f"ROM{slot:02d} package identity mismatch")
    ports=[i for i in range(4) if i!=row["output_port"] and not (row["host_serial"] & (1<<(i+2)))]
    if row["input_port"] not in ports:
        raise ValueError("Configured input is not an input serial port")
    write_target(make_target(row),args.output)
    version = "0.4" if slot in (28,29,30) else "0.3"
    group = "batch06" if slot == 50 else "batch04"
    uid4 = "0xB0090001u"
    # Split only validated input serial ports, never the output port.
    if not ports:
        raise ValueError("No validated input serial ports")
    # Dynamics/EQ use the validated factory input only; never fan audio into unknown key ports.
    if 43 <= slot < 50:
        ports = [row["input_port"]]
    split = "true"
    state_magic = f"0x524C0000u|{slot}u"
    # Distinct class ID and state signature for each effect.
    h=(f'#pragma once\n#include "trollfx/pc_{group}_handlers.hpp"\n'
       f'namespace generated_factory_mapping {{\n'
       f'using namespace trollfx::es5510::{group}::rom{slot:02d};\n'
       f'inline constexpr std::array<std::uint8_t,{len(ports)}> kInputPorts{{{{'+','.join(map(str,ports))+'}};\n'
       f'using trollfx::es5510::batch04::kRatioLabels;\n'
       f'inline constexpr char kPluginName[]="{title} V{version}";\n'
       f'inline constexpr bool kSplitInput={split};\n'
       f'inline constexpr bool kGuitarDiscrete={str(slot in (28,29,30)).lower()};\n'
       f'inline constexpr double kRevisionMixDefault={35 if slot==50 else 100}.0;\n'
       f'inline constexpr char kPluginVersion[]="{version}.0";\n'
       f'inline constexpr std::uint32_t kStateMagic={state_magic};\n'
       f'inline constexpr std::uint32_t kUidPart3=0xA91E2700u|{slot}u;\n'
       f'inline constexpr std::uint32_t kUidPart4={uid4};\n'
       '}\n')
    (args.output/"FactoryMappedParameters.hpp").write_text(h,encoding="utf-8")
if __name__=="__main__":
    main()
