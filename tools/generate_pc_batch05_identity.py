#!/usr/bin/env python3
"""Generate a single batch slot from local validated factory assets."""
import argparse
import sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"force_plugin"/"tools"))
from generate_factory_program_batch import parse_index,make_target,write_target
CATALOG={"09":["ROT.SPKR+REV","ASR09 Rotary Reverb"],"26":["EQ+DELAY LFO","ASR26 EQ Delay LFO"],"37":["PHASER+DDL","AR ROM37 Phaser + Delay"],"38":["8-VOICE CHOR","ASR38 Eight Voice Chorus"],"39":["PITCH SHIFT","ASR39 Pitch Shift"],"40":["PITCH+DDL","ASR40 Pitch Delay"],"41":["FAST PITCHSH","ASR41 Fast Pitch Shift"]}
def main():
    p=argparse.ArgumentParser()
    p.add_argument("--slot",required=True,type=int)
    p.add_argument("--provider-index",required=True,type=Path)
    p.add_argument("--output",required=True,type=Path)
    args=p.parse_args()
    slot=args.slot
    expected,title=CATALOG[f"{slot:02d}"]
    row=next(r for r in parse_index(args.provider_index) if r["slot"]==slot)
    if row["name"]!=expected or row["active_words"]!=89 or abs(row["rate_hz"]-29761.895)>0.01:
        raise ValueError(f"ROM{slot:02d} package identity mismatch")
    ports=[i for i in range(4) if i!=row["output_port"] and not (row["host_serial"] & (1<<(i+2)))]
    if row["input_port"] not in ports:
        raise ValueError("Configured input is not an input serial port")
    write_target(make_target(row),args.output)
    version = "0.1"
    uid3 = "0xA11A3701u" if slot == 37 else f"(0xA91E2700u|{slot}u)"
    uid4 = "0x20261202u" if slot == 37 else "0xB0050001u"
    # Split only validated input serial ports, never the output port.
    if not ports:
        raise ValueError("No validated input serial ports")
    split = "true"
    state_magic = f"0x52470000u|{slot}u"
    # Distinct class ID and state signature for each effect.
    h=(f'#pragma once\n#include "trollfx/pc_batch05_handlers.hpp"\n'
       f'namespace generated_factory_mapping {{\n'
       f'using namespace trollfx::es5510::batch05::rom{slot:02d};\n'
       f'inline constexpr std::array<std::uint8_t,{len(ports)}> kInputPorts{{{{'+','.join(map(str,ports))+'}};\n'
       f'inline constexpr char kPluginName[]="{title} V{version}";\n'
       f'inline constexpr bool kSplitInput={split};\n'
       f'inline constexpr char kPluginVersion[]="{version}.0";\n'
       f'inline constexpr std::uint32_t kStateMagic={state_magic};\n'
       f'inline constexpr std::uint32_t kUidPart3={uid3};\n'
       f'inline constexpr std::uint32_t kUidPart4={uid4};\n'
       '}\n')
    (args.output/"FactoryMappedParameters.hpp").write_text(h,encoding="utf-8")
if __name__=="__main__":
    main()
