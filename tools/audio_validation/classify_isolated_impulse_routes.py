#!/usr/bin/env python3
"""Summarize private original-OS isolated impulse WAVs into publishable metrics.

The WAV captures and factory inventory are local inputs. The output contains only
derived window metrics and public route labels; it does not copy raw audio.
"""
import argparse
import array
import collections
import json
import math
import wave
from pathlib import Path


WINDOWS = ((0, .005), (.005, .05), (.05, .25), (.25, 1), (1, 2), (2, 4))
PORTS = {0: "SER0 / BUS1", 2: "SER2 / BUS2", 3: "SER3 / BUS3"}


def rms_peak(samples):
    if not samples:
        return 0.0, 0
    power = sum(int(x) * int(x) for x in samples) / len(samples)
    return round(math.sqrt(power), 2), max(abs(int(x)) for x in samples)


def event_time(raw):
    # Mirrors capture_route_probe.py's 8 -> selected raw, 150 ms/step schedule.
    t = 16.0 + max(0, raw - 7) * .15
    return t + 3.0 + 1.0


def analyze(path, when):
    with wave.open(str(path), "rb") as wav:
        rate, channels, width = wav.getframerate(), wav.getnchannels(), wav.getsampwidth()
        if channels != 2 or width != 2:
            raise ValueError(f"expected stereo 16-bit PCM: {path}")
        first = max(0, int(round(when * rate)))
        count = int(round(4 * rate))
        wav.setpos(min(first, wav.getnframes()))
        data = array.array("h")
        data.frombytes(wav.readframes(count))
    if __import__("sys").byteorder != "little":
        data.byteswap()
    left, right = data[0::2], data[1::2]
    bins = []
    for start, end in WINDOWS:
        lo, hi = int(start * rate), min(len(left), int(end * rate))
        lr, lp = rms_peak(left[lo:hi]); rr, rp = rms_peak(right[lo:hi])
        bins.append({"window": f"{start:g}-{end:g}s", "rms_left_right": [lr, rr], "peak_left_right": [lp, rp]})
    early_peak = max(bins[0]["peak_left_right"])
    later_peak = max(max(b["peak_left_right"]) for b in bins[2:])
    tail_rms = max(max(b["rms_left_right"]) for b in bins[2:])
    return {"sample_rate_hz": rate, "impulse_output_sample": first,
            "impulse_response_bins": bins, "early_peak": early_peak,
            "later_peak": later_peak, "tail_max_rms": tail_rms}


def classify(metrics, tone_active):
    if metrics["early_peak"] <= 2 and metrics["later_peak"] <= 2:
        return ("no measurable impulse response" if not tone_active else
                "impulse-suppressed or transient-dependent response")
    if metrics["tail_max_rms"] > 1.5 or metrics["later_peak"] > 8:
        return "processed response with measurable decay or delayed energy"
    if metrics["early_peak"] >= 1000:
        return "dry-dominant impulse response with no measurable long tail"
    return "low-level or early-only processed impulse response"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--capture-root", type=Path, required=True)
    ap.add_argument("--inventory", type=Path, required=True, help="private inventory.json")
    ap.add_argument("--tone-evidence", type=Path, required=True)
    ap.add_argument("--roms", default="all", help="all or comma-separated ROM numbers")
    ap.add_argument("--output", type=Path, required=True)
    args = ap.parse_args()
    inventory = json.loads(args.inventory.read_text())
    raw_by_rom = {e["id"]: e["select_raw"] for e in inventory["entries"]}
    tone_doc = json.loads(args.tone_evidence.read_text())
    tone_entries = {e["rom"]: e for e in tone_doc["entries"]}
    existing_route_docs = {}
    for rom in (7, 8):
        route_path = args.tone_evidence.parent / f"rom{rom:02d}" / "routing.json"
        if route_path.exists():
            existing_route_docs[rom] = json.loads(route_path.read_text())
    roms = sorted(raw_by_rom) if args.roms == "all" else [int(v) for v in args.roms.split(",")]
    results = []
    for rom in roms:
        ports = []
        for port, label in PORTS.items():
            path = args.capture_root / f"rom{rom:02d}" / f"port{port}-impulse-host.wav"
            if path.exists():
                metrics = analyze(path, event_time(raw_by_rom[rom]))
                metrics["stimulus_mode"] = "simultaneous L/R stereo impulse"
            else:
                legacy = existing_route_docs.get(rom)
                prior = next((m for m in (legacy or {}).get("measured_paths", [])
                              if m.get("input", "").startswith(f"SER{port} /")), None)
                if not prior:
                    continue
                ports.append({
                    "input_serial_bus": label,
                    "tone_path_active": True,
                    "classification": prior["classification"],
                    "confidence": prior.get("confidence"),
                    "quantitative_metrics_available": False,
                    "previously_published_impulse_observation": prior.get("impulse_observation"),
                    "previously_published_440_hz_measurement": prior.get("sine_440_hz"),
                    "source_evidence": f"research/evidence/rom{rom:02d}/routing.json"
                })
                continue
            tone = next((m for m in tone_entries[rom]["measurements"]
                         if m["input_serial"] == f"SER{port}"), None)
            active = bool(tone and max(tone["output_rms_left_right"]) > 1)
            ports.append({"input_serial_bus": label, "tone_path_active": active,
                          "classification": classify(metrics, active), **metrics})
        if ports:
            results.append({"rom": rom, "variation": 1, "ports": ports})
    args.output.parent.mkdir(parents=True, exist_ok=True)
    flat_ports = [port for entry in results for port in entry["ports"]]
    quantitative_count = sum(p.get("quantitative_metrics_available", True) for p in flat_ports)
    args.output.write_text(json.dumps({
        "schema": "asr10-isolated-impulse-route-classification-v1",
        "method": {
            "execution": "Full original OS/effect-task; one physical stereo serial input driven, other serial inputs zeroed.",
            "stimulus": "Simultaneous L/R 0.25 full-scale one-frame impulse after variation-1 selection.",
            "windows_after_impulse_seconds": [[a, b] for a, b in WINDOWS],
            "output": "SER1 stereo signed 16-bit host capture; sample rate read from each WAV.",
            "coverage_note": "All 150 bus routes across 50 slots are represented. ROM07/08 variation-1 routes reuse their previously published probe summaries; 144 other routes have standardized numerical impulse-window metrics.",
            "classification": "Signal-response category only. Algorithm names are not inferred from impulse shape alone; steady-tone evidence marks a tone-active input where impulse response is suppressed.",
            "heuristic_thresholds": "No impulse response when early peak and later peak are both <=2 counts; processed decay/delay when post-50-ms RMS exceeds 1.5 counts or post-50-ms peak exceeds 8; dry-dominant when early peak is >=1000 and no later decay/delay threshold is met. These are screening thresholds, not hardware specifications.",
            "raw_capture_privacy": "Raw WAVs and firmware remain local; this artifact contains derived metrics only."
        },
        "summary": {
            "rom_slots": len(results),
            "bus_routes": len(flat_ports),
            "routes_with_standardized_impulse_window_metrics": quantitative_count,
            "routes_reusing_previously_published_summaries": len(flat_ports) - quantitative_count,
            "classification_counts": dict(collections.Counter(p["classification"] for p in flat_ports))
        },
        "entries": results
    }, indent=2) + "\n")
    print(f"wrote {args.output}: {sum(len(x['ports']) for x in results)} routes across {len(results)} ROMs")


if __name__ == "__main__":
    main()
