#!/usr/bin/env python3
"""Offline AR DSP Lab: inspect ESP_TRACE and compare native DSP diagnostic CSV.
No firmware assets required for the tool itself. Python standard library only.
"""
import argparse
import csv
import json
import math
import re
import statistics
from pathlib import Path
from itertools import zip_longest

def signed24(word):
    return word - (1 << 24) if word & (1 << 23) else word

def samples(path):
    pattern = re.compile(r"^ESP f=(\d+)((?: [0-9a-fA-F]{2}=[0-9a-fA-F]{6})+) machl=([0-9a-fA-F]{12})$")
    previous = -1
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            m = pattern.fullmatch(line.strip())
            if not m:
                continue
            frame = int(m[1])
            if frame <= previous:
                raise ValueError("Non-monotonic frame index; use one DSP instance per log")
            previous = frame
            words = {int(k,16): int(v,16) for k,v in re.findall(r"([0-9a-fA-F]{2})=([0-9a-fA-F]{6})",m[2])}
            yield frame, words

def monitor(args):
    registers = [int(x,16) for x in args.registers.split(",")]
    if len(set(registers)) != len(registers) or any(not 0 <= x < 192 for x in registers):
        raise ValueError("Use distinct GPR addresses 00..BF")
    rows = list(samples(args.log))
    if not rows:
        raise ValueError("No ESP_TRACE samples")
    if any(not all(r in words for r in registers) for _,words in rows):
        raise ValueError("Requested GPR missing from trace")
    frames = [f for f,_ in rows]
    with open(args.output,"w",newline="",encoding="utf-8") as out:
        writer=csv.writer(out)
        writer.writerow(["frame","time_seconds"] + [f"GPR_{r:02X}_hex" for r in registers]+[f"GPR_{r:02X}_signed" for r in registers])
        for f,words in rows:
            writer.writerow([f,f/args.rate]+[f"{words[r]:06x}" for r in registers]+[signed24(words[r]) for r in registers])
    report={}
    for r in registers:
        values=[signed24(w[r]) for _,w in rows]
        avg=statistics.mean(values)
        crossings=[]
        for i in range(1,len(values)):
            a,b=values[i-1],values[i]
            if a < avg <= b and b != a:
                crossings.append(frames[i-1]+(frames[i]-frames[i-1])*(avg-a)/(b-a))
        periods=[b-a for a,b in zip(crossings,crossings[1:])]
        report[f"{r:02X}"]={"min":min(values),"max":max(values),"mean":avg,
                            "peak_to_peak":max(values)-min(values),
                            "positive_mean_crossings":len(crossings),
                            "estimated_hz":args.rate/statistics.median(periods) if len(periods)>=2 else None,
                            "signed_rail_samples":sum(v in (-8388608,8388607) for v in values)}
    print(json.dumps({"frames":len(rows),"first_frame":frames[0],"last_frame":frames[-1],
                      "rate_hz":args.rate,"registers":report,
                      "note":"Frequency is a mean-crossing estimate, not proof of oscillator identity; rail samples are not overflow events."},indent=2))

def events(path):
    with open(path,encoding="utf-8",newline="") as f:
        for row in csv.reader(f):
            if row and row[0] in {"I","RQ","RR","RW","W","END"}:
                yield tuple(row)

def compare(args):
    count=0
    for a,b in zip_longest(events(args.reference),events(args.candidate)):
        if a!=b:
            print(json.dumps({"match":False,"matched_events":count,"reference":a,"candidate":b},indent=2))
            return 1
        count+=1
    if not count:
        raise ValueError("No instruction events found in either file")
    print(json.dumps({"match":True,"matched_events":count},indent=2))
    return 0

def selftest():
    import tempfile
    assert signed24(0xffffff)==-1 and signed24(0x800000)==-8388608
    with tempfile.TemporaryDirectory() as d:
        p=Path(d)/"gpr.log"
        p.write_text("noise\nESP f=1 8c=ff0000 8d=010000 machl=000000000000\nESP f=2 8c=000000 8d=020000 machl=000000000000\n")
        assert list(samples(p))==[(1,{0x8c:0xff0000,0x8d:0x10000}),(2,{0x8c:0,0x8d:0x20000})]
        p.write_text("I,0,00,000000000000\nW,0,00,08c,010000\nEND,0,00\n")
        assert len(list(events(p)))==3
    print("AR DSP Lab parser self-test passed")

def main():
    p=argparse.ArgumentParser(description=__doc__)
    sub=p.add_subparsers(dest="cmd",required=True)
    m=sub.add_parser("monitor")
    m.add_argument("log",type=Path);m.add_argument("output",type=Path)
    m.add_argument("--registers",required=True,help="comma-separated hexadecimal GPR addresses")
    m.add_argument("--rate",type=float,required=True,help="actual DSP frame rate, not host sample rate")
    c=sub.add_parser("compare");c.add_argument("reference",type=Path);c.add_argument("candidate",type=Path)
    sub.add_parser("selftest")
    a=p.parse_args()
    if a.cmd=="selftest": selftest();return 0
    if a.cmd=="monitor":
        if not math.isfinite(a.rate) or a.rate<=0: p.error("rate must be positive and finite")
        monitor(a);return 0
    return compare(a)

if __name__=="__main__":
    raise SystemExit(main())
