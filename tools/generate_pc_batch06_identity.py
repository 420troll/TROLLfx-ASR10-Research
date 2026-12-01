#!/usr/bin/env python3
"""Generate a single batch slot from local validated factory assets."""
import argparse
import math
import sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"force_plugin"/"tools"))
from generate_factory_program_batch import parse_index,make_target,write_target
CATALOG={"11":["CMP+DIST+REV","ASR11 Comp Dist Rev"],"12":["DIST+CHO+REV","ASR12 Dist Chor Rev"],"13":["WAH+DIST+REV","ASR13 Wah Dist Rev"],"17":["SMALL PLATE","ASR17 Small Plate"],"27":["VCF+DISTORT","ASR27 VCF Dist"],"31":["SPKR CABINET","ASR31 Speaker Cabinet"],"32":["TUNABLE SPKR","ASR32 Tunable Speaker"],"50":["VAN DER POL","ASR50 Van Der Pol"],"01":["HALL REVERB","ASR01 Hall Reverb"],"02":["44KHZ REVERB","ASR02 44k Reverb"],"03":["ROOM REVERB","ASR03 Room Reverb"],"04":["DUAL DELAYS","ASR04 Dual Delays"],"05":["44KHZ DELAYS","ASR05 44k Delays"]}
def main():
    p=argparse.ArgumentParser()
    p.add_argument("--slot",required=True,type=int)
    p.add_argument("--provider-index",required=True,type=Path)
    p.add_argument("--output",required=True,type=Path)
    args=p.parse_args()
    slot=args.slot
    expected,title=CATALOG[f"{slot:02d}"]
    row=next(r for r in parse_index(args.provider_index) if r["slot"]==slot)
    # Manifest and hash validation are already performed by parse_index.
    # Do not assume every factory program is 89 words / 29.76 kHz.
    if row["name"]!=expected or not 1<=row["active_words"]<=160 or not math.isfinite(row["rate_hz"]) or not 8000<=row["rate_hz"]<=96000:
        raise ValueError(f"ROM{slot:02d} package identity mismatch")
    ports=[i for i in range(4) if i!=row["output_port"] and not (row["host_serial"] & (1<<(i+2)))]
    if row["input_port"] not in ports:
        raise ValueError("Configured input is not an input serial port")
    write_target(make_target(row),args.output)
    version = "0.1"
    uid4 = "0xB0060001u"
    # Split only validated input serial ports, never the output port.
    if not ports:
        raise ValueError("No validated input serial ports")
    # One-bus insert for ROM04/05; retain the validated package input.
    if slot in (4,5):
        ports=[row["input_port"]]
    split = "true"
    state_magic = f"0x52480000u|{slot}u"
    # Distinct class ID and state signature for each effect.
    h=(f'#pragma once\n#include "trollfx/pc_batch06_handlers.hpp"\n'
       f'namespace generated_factory_mapping {{\n'
       f'using namespace trollfx::es5510::batch06::rom{slot:02d};\n'
       f'inline constexpr std::array<std::uint8_t,{len(ports)}> kInputPorts{{{{'+','.join(map(str,ports))+'}};\n'
       f'inline constexpr char kPluginName[]="{title} V{version}";\n'
       f'inline constexpr bool kSplitInput={split};\n'
       f'inline constexpr double kFinalMixDefault={100 if slot in (4,5) else 35}.0;\n'
       f'inline constexpr char kPluginVersion[]="{version}.0";\n'
       f'inline constexpr std::uint32_t kStateMagic={state_magic};\n'
       f'inline constexpr std::uint32_t kUidPart3=0xA91E2700u|{slot}u;\n'
       f'inline constexpr std::uint32_t kUidPart4={uid4};\n'
       '}\n')
    (args.output/"FactoryMappedParameters.hpp").write_text(h,encoding="utf-8")
if __name__=="__main__":
    main()
