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
 1:("HALL REVERB","Hall Reverb","batch06::rom01"),
 2:("44KHZ REVERB","44kHz Reverb","batch06::rom02"),
 3:("ROOM REVERB","Room Reverb","batch06::rom03"),
 4:("DUAL DELAYS","Dual Delays","batch06::rom04"),
 5:("44KHZ DELAYS","44kHz Delays","batch06::rom05"),
 6:("CHORUS+REVRB","Chorus Reverb","batch01::rom06"),
 7:("PHASER+REVRB","Phaser Reverb","rom07"),
 8:("FLANGER+REV","Flanger Reverb","rom08"),
 9:("ROT.SPKR+REV","Rotary Reverb","batch05::rom09"),
 10:("CHOR+REV+DDL","Chorus Reverb Delay","fx_unit::rom10_adapter"),
 11:("CMP+DIST+REV","Compressor Distortion Reverb","batch06::rom11"),
 12:("DIST+CHO+REV","Distortion Chorus Reverb","batch06::rom12"),
 13:("WAH+DIST+REV","Wah Distortion Reverb","batch06::rom13"),
 14:("SMALL ROOM","Small Room","batch02::rom14"),
 15:("LARGE ROOM","Large Room","batch02::rom15"),
 16:("HALL REVERB2","Hall Reverb 2","batch02::rom16"),
 17:("SMALL PLATE","Small Plate","batch06::rom17"),
 18:("LARGE PLATE","Large Plate","batch02::rom18"),
 19:("REVRSE REVRB","Reverse Reverb","batch02::rom19"),
 20:("REVRSE REVB2","Reverse Reverb 2","batch03::rom20"),
 21:("GATED REVERB","Gated Reverb","batch03::rom21"),
 22:("NLIN REVRB 1","Nonlinear Reverb 1","batch03::rom22"),
 23:("NLIN REVRB 2","Nonlinear Reverb 2","batch03::rom23"),
 24:("NLIN REVRB 3","Nonlinear Reverb 3","batch03::rom24"),
 25:("MULTITAP DDL","Multitap Delay","batch01::rom25"),
 26:("EQ+DELAY LFO","EQ Delay LFO","batch05::rom26"),
 27:("VCF+DISTORT","VCF Distortion","batch06::rom27"),
 28:("GUITAR AMP1","Guitar Amp 1","batch04::rom28"),
 29:("GUITAR AMP2","Guitar Amp 2","batch04::rom29"),
 30:("GUITAR AMP3","Guitar Amp 3","batch04::rom30"),
 31:("SPKR CABINET","Speaker Cabinet","batch06::rom31"),
 32:("TUNABLE SPKR","Tunable Speaker","batch06::rom32"),
 33:("EQ+CHOR+DDL","EQ Chorus Delay","batch01::rom33"),
 34:("EQ+VIBR+DDL","EQ Vibrato Delay","batch01::rom34"),
 35:("EQ+FLNGR+DDL","EQ Flanger Delay","rom35"),
 36:("EQ+TREM+DDL","EQ Tremolo Delay","batch01::rom36"),
 37:("PHASER+DDL","Phaser Delay","batch05::rom37"),
 38:("8-VOICE CHOR","Eight Voice Chorus","batch05::rom38"),
 39:("PITCH SHIFT","Pitch Shift","batch05::rom39"),
 40:("PITCH+DDL","Pitch Delay","batch05::rom40"),
 41:("FAST PITCHSH","Fast Pitch Shift","batch05::rom41"),
 42:("EQ+CMPRESSOR","EQ Compressor","rom42"),
 43:("EXPANDER","Expander","batch04::rom43"),
 44:("KEYED EXPNDR","Keyed Expander","batch04::rom44"),
 45:("INVRS EXPNDR","Inverse Expander","batch04::rom45"),
 46:("DE-ESSER","De-Esser","batch04::rom46"),
 47:("DUCKER","Ducker","batch04::rom47"),
 48:("RUMBLE FILTR","Rumble Filter","batch04::rom48"),
 49:("PARAM EQ","Parametric EQ","batch04::rom49"),
 50:("VAN DER POL","Van Der Pol","batch06::rom50"),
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
    if slot in (4,5):
        required=[0]
    elif slot in (1,44,47):
        required=[row["input_port"]]
    else:
        required=[0,2,3]
    if any(port not in ports for port in required):
        raise ValueError(f"ROM{slot:02d}: production ports unavailable: {required}, eligible {ports}")
    ports=required
    write_target(make_target(row),a.output)
    h=(f'#pragma once\n#include "trollfx/fx_unit_registry.hpp"\n'
       'namespace generated_factory_mapping {\n'
       f'using namespace trollfx::es5510::{ns};\n'
       f'inline constexpr unsigned kSlot={slot};\n'
       f'inline constexpr std::array<std::uint8_t,{len(ports)}> kInputPorts{{{{'+','.join(map(str,ports))+'}};\n'
       f'inline constexpr char kPluginName[]="ARR01 ROM{slot:02d} {title} V0.1";\n'
       'inline constexpr bool kSplitInput=false;\n'
       'inline constexpr bool kDefaultSplit=false;\n'
       'inline constexpr char kPluginVersion[]="0.1.0";\n'
       f'inline constexpr std::uint32_t kStateMagic=0x41520000u|{slot}u;\n'
       f'inline constexpr std::uint32_t kUidPart3=0xA91E2700u|{slot}u;\n'
       'inline constexpr std::uint32_t kUidPart4=0xA2210001u;\n'
       '}\n')
    (a.output/"FactoryMappedParameters.hpp").write_text(h,encoding="utf-8")
if __name__=="__main__":
    main()
