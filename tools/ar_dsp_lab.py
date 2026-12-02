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
import xml.sax.saxutils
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
            # Frame remains the absolute ESP_TRACE coordinate; plot time is
            # relative to the first sample in this particular capture window.
            writer.writerow([f,(f-frames[0])/args.rate]+[f"{words[r]:06x}" for r in registers]+[signed24(words[r]) for r in registers])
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

def plot(args):
    with args.csv.open(newline="",encoding="utf-8") as stream:
        reader=csv.DictReader(stream)
        if not reader.fieldnames or "time_seconds" not in reader.fieldnames:
            raise ValueError("monitor CSV must contain time_seconds")
        available=[x[:-7] for x in reader.fieldnames if x.endswith("_signed")]
        names=[f"GPR_{x.upper()}" for x in args.registers.split(",")] if args.registers else available
        columns={name:[ ] for name in names}
        times=[]
        for row in reader:
            times.append(float(row["time_seconds"]))
            for name in names:
                column=name+"_signed"
                if column not in row: raise ValueError(f"missing CSV column {column}")
                columns[name].append(int(row[column]))
    if not times or any(not values for values in columns.values()):
        raise ValueError("no monitor samples to plot")
    esc=xml.sax.saxutils.escape
    width=1200; left=100; right=30; plot_width=width-left-right
    svg_height=100+len(names)*190 if args.style=="trace" else 660
    title=esc(args.title or args.csv.stem)
    parts=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{svg_height}" viewBox="0 0 {width} {svg_height}">',
           '<rect width="100%" height="100%" fill="#101820"/>',
           f'<text x="24" y="34" fill="#f0f4f8" font-size="22" font-family="sans-serif">{title}</text>']
    if args.style=="trace":
        for panel,(name,values) in enumerate(columns.items()):
            top=64+panel*190; bottom=top+142; vmin=min(values);vmax=max(values)
            pad=max(1,(vmax-vmin)*0.05);lo=vmin-pad;hi=vmax+pad
            def xy(i,v):
                x=left+plot_width*(times[i]-times[0])/(times[-1]-times[0] or 1)
                y=bottom-(v-lo)/(hi-lo)*(bottom-top)
                return x,y
            points=[]
            # Preserve extrema and temporal order within each pixel bucket.
            buckets=max(1,plot_width//2); n=len(values)
            for b in range(buckets):
                a=b*n//buckets; z=max(a+1,(b+1)*n//buckets)
                z=min(z,n); group=values[a:z]
                if not group: continue
                imin=a+group.index(min(group)); imax=a+group.index(max(group))
                for i in sorted(set((imin,imax))):
                    x,y=xy(i,values[i]);points.append(f'{x:.2f},{y:.2f}')
            color=('#56b4e9','#e69f00','#009e73','#cc79a7','#f0e442','#d55e00')[panel%6]
            parts += [f'<text x="24" y="{top+18}" fill="#f0f4f8" font-size="15" font-family="monospace">{esc(name)} min={vmin} max={vmax} p-p={vmax-vmin}</text>',
                      f'<line x1="{left}" y1="{bottom}" x2="{left+plot_width}" y2="{bottom}" stroke="#73808c"/>',
                      f'<polyline fill="none" stroke="{color}" stroke-width="1.4" points="{" ".join(points)}"/>']
        parts.append(f'<text x="{left+plot_width/2:.1f}" y="{len(names)*190+82}" text-anchor="middle" fill="#c4cbd2" font-size="13" font-family="sans-serif">time since first retained sample (s)</text>')
    else:
        top=82;bottom=top+470
        ymin=-(1<<23);ymax=(1<<23)-1
        def yy(v): return bottom-(v-ymin)/(ymax-ymin)*(bottom-top)
        parts += [f'<line x1="{left}" y1="{yy(ymax):.1f}" x2="{width-right}" y2="{yy(ymax):.1f}" stroke="#d55e00" stroke-dasharray="6 4"/>',
                  f'<line x1="{left}" y1="{yy(ymin):.1f}" x2="{width-right}" y2="{yy(ymin):.1f}" stroke="#d55e00" stroke-dasharray="6 4"/>']
        step=plot_width/len(names)
        for i,(name,values) in enumerate(columns.items()):
            x=left+step*(i+.5);lo=min(values);hi=max(values)
            parts += [f'<line x1="{x:.2f}" y1="{yy(hi):.2f}" x2="{x:.2f}" y2="{yy(lo):.2f}" stroke="#56b4e9" stroke-width="5"/>',
                      f'<circle cx="{x:.2f}" cy="{yy(hi):.2f}" r="4" fill="#009e73"/>',
                      f'<circle cx="{x:.2f}" cy="{yy(lo):.2f}" r="4" fill="#e69f00"/>',
                      f'<text x="{x:.2f}" y="{bottom+22}" text-anchor="middle" fill="#f0f4f8" font-size="12" font-family="monospace">{esc(name[-2:])}</text>',
                      f'<text x="{x:.2f}" y="{max(78,yy(hi)-8):.2f}" text-anchor="middle" fill="#c4cbd2" font-size="10" font-family="sans-serif">{hi}</text>',
                      f'<text x="{x:.2f}" y="{min(bottom-4,yy(lo)+18):.2f}" text-anchor="middle" fill="#c4cbd2" font-size="10" font-family="sans-serif">{lo}</text>']
        parts += [f'<text x="24" y="{top+10}" fill="#f0f4f8" font-size="14" font-family="sans-serif">green=max · amber=min · dashed=24-bit signed rail</text>',
                  f'<text x="{left+plot_width/2:.1f}" y="{bottom+50}" text-anchor="middle" fill="#c4cbd2" font-size="13" font-family="sans-serif">GPR</text>']
    parts.append('</svg>')
    args.output.write_text("\n".join(parts)+"\n",encoding="utf-8")
    print(json.dumps({"svg":str(args.output),"samples":len(times),"registers":names,"style":args.style},indent=2))

def selftest():
    import tempfile
    import contextlib
    import io
    import argparse
    assert signed24(0xffffff)==-1 and signed24(0x800000)==-8388608
    with tempfile.TemporaryDirectory() as d:
        p=Path(d)/"gpr.log"
        p.write_text("noise\nESP f=1 8c=ff0000 8d=010000 machl=000000000000\nESP f=2 8c=000000 8d=020000 machl=000000000000\n")
        assert list(samples(p))==[(1,{0x8c:0xff0000,0x8d:0x10000}),(2,{0x8c:0,0x8d:0x20000})]
        csv_path=Path(d)/"monitor.csv"
        with contextlib.redirect_stdout(io.StringIO()):
            monitor(argparse.Namespace(log=p,output=csv_path,registers="8c,8d",rate=2.0))
        with csv_path.open(newline="") as f:
            rows=list(csv.DictReader(f))
        assert [float(x["time_seconds"]) for x in rows]==[0.0,0.5]
        p.write_text("ESP f=2 8c=ff0000 8d=010000 machl=000000000000\nESP f=2 8c=000000 8d=020000 machl=000000000000\n")
        try:
            list(samples(p))
        except ValueError:
            pass
        else:
            raise AssertionError("non-monotonic frame indices must be rejected")
        p.write_text("I,0,00,000000000000\nW,0,00,08c,010000\nEND,0,00\n")
        assert len(list(events(p)))==3
        ref=Path(d)/"reference.csv";candidate=Path(d)/"candidate.csv"
        ref.write_text(p.read_text());candidate.write_text(p.read_text())
        args=argparse.Namespace(reference=ref,candidate=candidate)
        with contextlib.redirect_stdout(io.StringIO()):
            assert compare(args)==0
        candidate.write_text("I,0,00,000000000000\nW,0,00,08c,020000\nEND,0,00\n")
        with contextlib.redirect_stdout(io.StringIO()):
            assert compare(args)==1
        candidate.write_text("I,0,00,000000000000\nW,0,00,08c,010000\n")
        with contextlib.redirect_stdout(io.StringIO()):
            assert compare(args)==1
    print("AR DSP Lab self-test passed (GPR parsing, relative time, frame order, A/B equality and divergence)")

def main():
    p=argparse.ArgumentParser(description=__doc__)
    sub=p.add_subparsers(dest="cmd",required=True)
    m=sub.add_parser("monitor")
    m.add_argument("log",type=Path);m.add_argument("output",type=Path)
    m.add_argument("--registers",required=True,help="comma-separated hexadecimal GPR addresses")
    m.add_argument("--rate",type=float,required=True,help="actual DSP frame rate, not host sample rate")
    c=sub.add_parser("compare");c.add_argument("reference",type=Path);c.add_argument("candidate",type=Path)
    g=sub.add_parser("plot",help="render an SVG trace or signed-boundary graph from monitor CSV")
    g.add_argument("csv",type=Path);g.add_argument("output",type=Path)
    g.add_argument("--registers",help="comma-separated hexadecimal GPRs; default is every signed GPR column")
    g.add_argument("--style",choices=("trace","bounds"),default="trace")
    g.add_argument("--title")
    sub.add_parser("selftest")
    a=p.parse_args()
    if a.cmd=="selftest": selftest();return 0
    if a.cmd=="monitor":
        if not math.isfinite(a.rate) or a.rate<=0: p.error("rate must be positive and finite")
        monitor(a);return 0
    if a.cmd=="plot": plot(a);return 0
    return compare(a)

if __name__=="__main__":
    raise SystemExit(main())
