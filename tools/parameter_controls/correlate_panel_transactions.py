#!/usr/bin/env python3
"""Join bounded 68000/ES5510 trace rows to existing stable panel-action markers.

The emulator's 0x71c2 operation dispatcher is not a UI-edit boundary. This
postprocessor therefore assigns transaction_id only from observed
PANEL_PROBE_UP/DOWN_BEGIN through the matching stable DISPLAY marker, plus a
small frame-alignment tail. ESP_PARAM_DISPATCH group IDs remain separate
callback-gap groups and are preserved as group_id.
"""
import argparse
import hashlib
import json
import re
from pathlib import Path

PANEL = re.compile(r"^PANEL_PROBE_(UP|DOWN)_(BEGIN|DISPLAY)\b.*?\bid=([^ ]+).*?\biteration=(\d+).*?\bcycles=(\d+)")
LOWER = re.compile(r"^(ESP_PARAM_(?:MEM|DISPATCH|HANDLER|HOST_REQUEST|REGISTER_COMMIT|DSP_USE|DISPATCH_GROUP))\b.*?\bcycles=(\d+)")
GROUP = re.compile(r"\bgroup=(\d+)")


def correlate(text, tail_cycles=800_000):
    lines = text.splitlines()
    panel = []
    for i, line in enumerate(lines):
        m = PANEL.search(line)
        if m:
            panel.append({"line": i, "direction": m.group(1).lower(), "edge": m.group(2).lower(),
                          "id": m.group(3), "iteration": int(m.group(4)), "cycles": int(m.group(5)),
                          "text": line})
    pending = {}
    windows = []
    for event in panel:
        key = (event["id"], event["iteration"], event["direction"])
        if event["edge"] == "begin":
            pending[key] = event
        else:
            start = pending.pop(key, None)
            if start is None:
                continue
            windows.append({"start": start, "stable": event,
                            "start_cycles": start["cycles"],
                            "end_cycles": event["cycles"] + tail_cycles})
    output = []
    for n, window in enumerate(sorted(windows, key=lambda w: w["start_cycles"]), 1):
        start, stable = window["start"], window["stable"]
        events = []
        for i, line in enumerate(lines):
            m = LOWER.search(line)
            if not m:
                continue
            cycles = int(m.group(2))
            if window["start_cycles"] <= cycles <= window["end_cycles"]:
                group = GROUP.search(line)
                events.append({"line": i + 1, "cycles": cycles, "event": m.group(1),
                               "group_id": None if not group else int(group.group(1)),
                               "record": line})
        output.append({"transaction_id": n, "action_id": start["id"],
                       "iteration": start["iteration"], "direction": start["direction"],
                       "begin_cycles": start["cycles"], "stable_display_cycles": stable["cycles"],
                       "end_cycles_with_tail": window["end_cycles"],
                       "boundary_basis": "existing panel begin/stable-display cycle markers",
                       "tail_cycles": tail_cycles, "panel_begin": start["text"],
                       "panel_stable": stable["text"], "events": events})
    return {"schema": "openasr-panel-transaction-correlation-v1",
            "method": "offline cycle-window join; event inclusion is temporal correlation, not proof that every nearby memory event was caused by the edit",
            "tail_cycles": tail_cycles,
            "unclosed_panel_actions": [{k: v for k, v in x.items() if k != "line"} for x in pending.values()],
            "transactions": output}


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--log", type=Path, required=True)
    ap.add_argument("--output", type=Path, required=True)
    ap.add_argument("--tail-cycles", type=int, default=800_000,
                    help="include this many emulator cycles after the stable display marker (default: 50 ms at 16 MHz)")
    args = ap.parse_args()
    raw = args.log.read_bytes()
    result = correlate(raw.decode("utf-8", errors="replace"), args.tail_cycles)
    result["source_log"] = str(args.log)
    result["source_sha256"] = hashlib.sha256(raw).hexdigest()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, indent=2) + "\n")
    print(f"panel_transactions={len(result['transactions'])} unclosed={len(result['unclosed_panel_actions'])} output={args.output}")


if __name__ == "__main__":
    main()
