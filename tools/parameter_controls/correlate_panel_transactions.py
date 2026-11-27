#!/usr/bin/env python3
"""Join 68000/ES5510 trace rows to stable panel-action markers and no-edit baselines.

The emulator's 0x71c2 operation dispatcher is not a UI-edit boundary. This
postprocessor therefore assigns transaction_id only from observed panel
begin/stable-display cycle markers. Idle baselines are duration-matched to the
corresponding button-to-display interval. A small tail is derived in CPU cycles
from the measured panel-cycle/DSP-frame slope; dispatch-gap group IDs remain
separate callback-group metadata.
"""
import argparse
import collections
import hashlib
import json
import re
from pathlib import Path

PANEL = re.compile(r"^PANEL_PROBE_(IDLE|UP|DOWN)_(BEGIN|END|DISPLAY)\b.*?\bid=([^ ]+)(?:.*?\biteration=(\d+))?.*?\bcycles=(\d+).*?\bframe=(\d+)")
LOWER = re.compile(r"^(ESP_PARAM_(?:MEM|DISPATCH|HANDLER|HOST_REQUEST|REGISTER_COMMIT|DSP_USE|DISPATCH_GROUP))\b.*?\bcycles=(\d+)")
HOST_GPR = re.compile(r"^ESPHOST event=\d+ cycles=(\d+) frame=(\d+) pc=([0-9a-f]+)(?: caller=([0-9a-f]+))? gpr ([0-9a-f]{2}) <- ([0-9a-f]{6})", re.I)
GROUP = re.compile(r"\bgroup=(\d+)")


def _event_summary(events, memory_event_limit=64):
    selectors, handlers, commits, host_writes, memory = {}, {}, {}, {}, collections.Counter()
    dispatch_rows = {}
    memory_sequence_max = {}
    for event in events:
        record, kind = event["record"], event["event"]
        if kind == "ESP_PARAM_DISPATCH":
            selector = re.search(r"\bselector=([0-9a-f]+)", record)
            target = re.search(r"\btable_target=([0-9a-f]+)", record)
            key = "unknown" if not selector else selector.group(1)
            row = selectors.setdefault(key, {"count": 0, "targets": {}})
            row["count"] += 1
            target_key = "unknown" if not target else target.group(1)
            row["targets"][target_key] = row["targets"].get(target_key, 0) + 1
            group = re.search(r"\bgroup=(\d+)", record)
            dispatch = re.search(r"\bdispatch=(\d+)", record)
            dispatch_rows[(int(group.group(1)) if group else 0, int(dispatch.group(1)) if dispatch else 0)] = {
                "group_id": int(group.group(1)) if group else 0,
                "dispatch_id": int(dispatch.group(1)) if dispatch else 0,
                "cycles": event["cycles"], "selector": key, "table_target": target_key,
                "handler_target": None, "ordered_host_requests": [],
                "ordered_register_commits": [], "first_dsp_uses": []}
        elif kind == "ESP_PARAM_HANDLER":
            target = re.search(r"\btarget=([0-9a-f]+)", record)
            key = "unknown" if not target else target.group(1)
            handlers[key] = handlers.get(key, 0) + 1
            group = re.search(r"\bgroup=(\d+)", record)
            dispatch = re.search(r"\bdispatch=(\d+)", record)
            row = dispatch_rows.get((int(group.group(1)) if group else 0, int(dispatch.group(1)) if dispatch else 0))
            if row is not None: row["handler_target"] = key
        elif kind == "ESP_PARAM_REGISTER_COMMIT":
            m = re.search(r"\breg=([0-9a-f]+) old=([0-9a-f]+) new=([0-9a-f]+) changed=(\d+)", record)
            if m:
                row = commits.setdefault(m.group(1), {"count": 0, "changed_count": 0, "ordered_values": []})
                row["count"] += 1
                row["changed_count"] += int(m.group(4))
                row["ordered_values"].append({"old": m.group(2), "new": m.group(3), "changed": bool(int(m.group(4)))})
                group = re.search(r"\bgroup=(\d+)", record)
                dispatch = re.search(r"\bdispatch=(\d+)", record)
                target = dispatch_rows.get((int(group.group(1)) if group else 0, int(dispatch.group(1)) if dispatch else 0))
                if target is not None:
                    target["ordered_register_commits"].append({"event": int(re.search(r"\bevent=(\d+)", record).group(1)),
                        "reg": m.group(1), "old": m.group(2), "new": m.group(3), "changed": bool(int(m.group(4)))})
        elif kind == "ESP_PARAM_HOST_REQUEST":
            m = re.search(r"\bevent=(\d+).*?\breg=([0-9a-f]+)\s+before=([0-9a-f]+)\s+requested=([0-9a-f]+)", record)
            if m:
                group = re.search(r"\bgroup=(\d+)", record)
                dispatch = re.search(r"\bdispatch=(\d+)", record)
                target = dispatch_rows.get((int(group.group(1)) if group else 0,
                                            int(dispatch.group(1)) if dispatch else 0))
                if target is not None:
                    target["ordered_host_requests"].append({"event": int(m.group(1)),
                        "reg": m.group(2), "before": m.group(3), "requested": m.group(4)})
        elif kind == "ESP_PARAM_DSP_USE":
            group = re.search(r"\bgroup=(\d+)", record)
            dispatch = re.search(r"\bdispatch=(\d+)", record)
            target = dispatch_rows.get((int(group.group(1)) if group else 0, int(dispatch.group(1)) if dispatch else 0))
            if target is not None:
                m = re.search(r"\bcommit_event=(\d+).*?\bframe=(\d+).*?\bdsp_pc=([0-9a-f]+)\s+reg=([0-9a-f]+)\s+role=(\S+)\s+commit_value=([0-9a-f]+)\s+used_value=([0-9a-f]+)\s+value_match=(\d+)", record)
                if m:
                    target["first_dsp_uses"].append({"commit_event": int(m.group(1)), "frame": int(m.group(2)),
                        "pc": m.group(3), "reg": m.group(4), "role": m.group(5),
                        "commit_value": m.group(6), "used_value": m.group(7), "value_match": bool(int(m.group(8)))})
        elif kind == "ESPHOST_GPR":
            m = re.search(r"\bgpr=([0-9a-f]+) value=([0-9a-f]+)", record)
            if m:
                row = host_writes.setdefault(m.group(1), {"count": 0, "ordered_values": []})
                row["count"] += 1
                row["ordered_values"].append(m.group(2))
        elif kind == "ESP_PARAM_MEM":
            m = re.search(r"\bkind=(\w+) region=(\w+).*?\baddr=([0-9a-f]+).*?\bbefore=([0-9a-f]+) value=([0-9a-f]+)", record)
            if m:
                access, region, address, before, value = m.groups()
                memory[f"{access}:{region}"] += 1
                if access == "write" and before != value:
                    memory[f"changed_write:{region}"] += 1
                    memory[f"changed_write_address:{address}"] += 1
                group = event.get("group_id") or 0
                dispatch = re.search(r"\bdispatch=(\d+)", record)
                dispatch_key = (group, int(dispatch.group(1)) if dispatch else 0)
                counter = re.search(r"\bevent=(\d+)", record)
                if counter:
                    memory_sequence_max[dispatch_key] = max(memory_sequence_max.get(dispatch_key, 0), int(counter.group(1)))
    register_activity = {}
    for reg in set(commits) | set(host_writes):
        # ESP_PARAM_REGISTER_COMMIT includes old/new and is the stronger record;
        # otherwise use the host's immediate GPR-write log for idle baselines.
        register_activity[reg] = commits.get(reg, host_writes.get(reg, {"count": 0}))
    return {"dispatch_selectors": selectors, "handler_targets": handlers,
            "register_commits": commits, "memory_access_counts": dict(memory),
            "memory_event_sequences": [{"group_id": k[0], "dispatch_id": k[1], "max_event": v,
                                         "cap_reached": v >= memory_event_limit}
                                        for k, v in sorted(memory_sequence_max.items())],
            "memory_event_limit_per_dispatch": memory_event_limit,
            "memory_trace_capped": any(v >= memory_event_limit for v in memory_sequence_max.values()),
            "memory_trace_empty_interpretation": "no rows means no emitted trace rows; the per-dispatch budget may already have been exhausted",
            "host_gpr_writes": host_writes, "register_write_activity": register_activity,
            "ordered_dispatches": list(dispatch_rows.values()),
            "event_counts": dict(collections.Counter(e["event"] for e in events))}


DISPLAY = re.compile(r'\b(display|before|after|baseline)="([^"]*)"')
PANEL_TIME = re.compile(r"\btime=([0-9.]+)")


def _marker_records(text):
    records = collections.defaultdict(dict)
    for line in text.splitlines():
        if not line.startswith("PANEL_"):
            continue
        identity = re.search(r"\bid=([^ ]+)", line)
        if not identity:
            continue
        key = identity.group(1)
        name = line.split(" ", 1)[0]
        displays = {field: value.rstrip() for field, value in DISPLAY.findall(line)}
        timing = PANEL_TIME.search(line)
        records[key][name] = {"line": line, "displays": displays,
                              "time": None if timing is None else float(timing.group(1))}
    return records


def _selected_value(parameter, display):
    if not display:
        return None
    if parameter == "DETUNE RATE":
        m = re.search(r"DETUNE RATE=(\d+)", display)
    elif parameter == "DETUNE AMT":
        m = re.search(r"AMT=(\d+)", display)
    else:
        m = re.search(r"=([+-]?\d+)", display)
    return None if m is None else m.group(1)


def _dispatch_projection(action):
    projected = []
    for dispatch in action["summary"]["ordered_dispatches"]:
        uses = dispatch["first_dsp_uses"]
        projected.append({"dispatch_id": dispatch["dispatch_id"],
            "selector": dispatch["selector"], "table_target": dispatch["table_target"],
            "handler_target": dispatch["handler_target"],
            "ordered_gpr_requests": dispatch["ordered_host_requests"],
            "ordered_gpr_commits": dispatch["ordered_register_commits"],
            "first_dsp_uses": uses,
            "first_dsp_use_value_match": all(use["value_match"] for use in uses) if uses else None})
    return projected


def project_compact(text, correlated, pilot_report, source_log, tool_sha256):
    """Project eight verified HALL panel edits into a compact handoff artifact."""
    markers = _marker_records(text)
    actions = collections.defaultdict(dict)
    for action in correlated["transactions"]:
        if action["window_type"] == "action":
            actions[action["action_id"]][action["direction"]] = action
    control_reports = {row["action_id"]: row for row in pilot_report.get("controls", [])}
    records = []
    limitations = {
        "memory_trace": "Memory-read tracing is capped per dispatch; absence of a row is not evidence of no access.",
        "audio": "The pilot WAV is captured-only. Its short RMS/peak windows are descriptive and do not establish parameter-caused audio response.",
        "causality": "Cycle-window correlation establishes temporal association, not proof that every nearby event was caused by the edit."
    }
    for number in range(1, 9):
        action_id = f"hall_pilot_{number}"
        up, down = actions.get(action_id, {}).get("up"), actions.get(action_id, {}).get("down")
        control = control_reports.get(action_id, {})
        target = control.get("parameter")
        marks = markers.get(action_id, {})
        selected = marks.get("PANEL_FIELD_SELECTED", {})
        idle_begin = marks.get("PANEL_PROBE_IDLE_BEGIN", {})
        up_begin = marks.get("PANEL_PROBE_UP_BEGIN", {})
        up_display = marks.get("PANEL_PROBE_UP_DISPLAY", {})
        down_begin = marks.get("PANEL_PROBE_DOWN_BEGIN", {})
        down_display = marks.get("PANEL_PROBE_DOWN_DISPLAY", {})
        restore = marks.get("PANEL_PROBE_RESTORE", {})
        before_lcd = up_display.get("displays", {}).get("before")
        after_up_lcd = up_display.get("displays", {}).get("after")
        after_down_lcd = down_display.get("displays", {}).get("after")
        idle_lcd = idle_begin.get("displays", {}).get("display")
        baseline = None if up is None else up.get("baseline_comparison")
        up_dispatches = [] if up is None else _dispatch_projection(up)
        down_dispatches = [] if down is None else _dispatch_projection(down)
        unrelated = []
        for dispatch in up_dispatches:
            for commit in dispatch["ordered_gpr_commits"]:
                if commit["reg"] == "7f" and commit["changed"]:
                    unrelated.append("changed GPR 0x7F write present in UP window")
        if len(up_dispatches) > 1:
            unrelated.append(f"UP window contains {len(up_dispatches)} dispatches; temporal association is mixed")
        memory_capped = bool(up and up["summary"]["memory_trace_capped"])
        records.append({
            "action_id": action_id, "manual_name": target,
            "selected_lcd": selected.get("displays", {}).get("display"),
            "idle_lcd": idle_lcd, "before_up_lcd": before_lcd,
            "after_up_lcd": after_up_lcd, "after_down_lcd": after_down_lcd,
            "restored_lcd": restore.get("displays", {}).get("display"),
            "values": {"before": _selected_value(target, before_lcd),
                       "up": _selected_value(target, after_up_lcd),
                       "down": _selected_value(target, after_down_lcd)},
            "variation": pilot_report.get("variation"),
            "timing": {"up_button_to_display_seconds": None if up_begin.get("time") is None or up_display.get("time") is None else round(up_display["time"] - up_begin["time"], 6),
                       "down_button_to_display_seconds": None if down_begin.get("time") is None or down_display.get("time") is None else round(down_display["time"] - down_begin["time"], 6),
                       "pilot_report_control_elapsed_seconds": control.get("simulated_elapsed_seconds"),
                       "up_cycles": None if up is None else [up["begin_cycles"], up["stable_display_cycles"]],
                       "down_cycles": None if down is None else [down["begin_cycles"], down["stable_display_cycles"]]},
            "up_dispatch_handler_registers": up_dispatches,
            "down_dispatch_handler_registers": down_dispatches,
            "matched_idle": None if baseline is None else {
                "window_cycles": baseline["duration_matched_idle_window_cycles"],
                "register_activity_deltas": baseline["register_activity_comparison"],
                "dispatch_count_delta": baseline["dispatch_count_delta_vs_matched_idle"],
                "handler_count_delta": baseline["handler_count_delta_vs_matched_idle"]},
            "limitations": {"up_window_mixed_or_contaminated": bool(unrelated),
                            "contamination_details": unrelated,
                            "memory_trace_capped": memory_capped,
                            "memory_trace_note": limitations["memory_trace"],
                            "audio_evidence": limitations["audio"],
                            "causality": limitations["causality"]}
        })
    audio_path = Path(pilot_report["audio_file"]) if pilot_report.get("audio_file") else None
    audio_hash = hashlib.sha256(audio_path.read_bytes()).hexdigest() if audio_path and audio_path.is_file() else None
    return {"schema": "openasr-hall-compact-parameter-transactions-v1",
        "provenance": {"source_log": str(source_log),
            "source_log_sha256": hashlib.sha256(text.encode("utf-8")).hexdigest(),
            "correlator_sha256": tool_sha256,
            "pilot_source_commit": pilot_report.get("source_commit"),
            "pilot_cli_binary_sha256": pilot_report.get("cli_binary_sha256"),
            "pilot_exit_code": pilot_report.get("exit_code"),
            "pilot_audio_file": str(audio_path) if audio_path else None,
            "pilot_audio_sha256": audio_hash,
            "pilot_audio_metrics_status": pilot_report.get("audio_segment_metrics", {}).get("status")},
        "scope": {"factory_effect": pilot_report.get("factory_name"),
            "rom_slot": pilot_report.get("expected_slot"), "variation": pilot_report.get("variation"),
            "pilot_complete": pilot_report.get("pilot_complete"),
            "all_controls_restored": pilot_report.get("all_controls_restored"),
            "simulated_elapsed_seconds": pilot_report.get("simulated_elapsed_seconds")},
        "limitations": limitations, "controls": records}


def correlate(text, tail_frames=1, memory_event_limit=64):
    lines = text.splitlines()
    panel = []
    for i, line in enumerate(lines):
        m = PANEL.search(line)
        if m:
            panel.append({"line": i, "direction": m.group(1).lower(), "edge": m.group(2).lower(),
                          "id": m.group(3), "iteration": int(m.group(4) or 1), "cycles": int(m.group(5)),
                          "frame": int(m.group(6)), "text": line})
    pending, idle_pending, idle_pairs = {}, {}, {}
    windows = []
    for event in panel:
        if event["direction"] == "idle":
            if event["edge"] == "begin": idle_pending[event["id"]] = event
            elif event["edge"] == "end" and event["id"] in idle_pending:
                idle_pairs[event["id"]] = {"start": idle_pending.pop(event["id"]), "stable": event}
            continue
        key = (event["id"], event["iteration"], event["direction"])
        if event["edge"] == "begin":
            pending[key] = event
        else:
            start = pending.pop(key, None)
            if start is None:
                continue
            windows.append({"kind": "action", "start": start, "stable": event,
                            "start_cycles": start["cycles"], "stable_cycles": event["cycles"]})
    # Compare each single-button phase against the trailing, duration-matched
    # part of that field's own idle baseline. This keeps the baseline window
    # comparable while avoiding the full 500 ms probe wait.
    action_windows = list(windows)
    added_baselines = set()
    for action in action_windows:
        key = action["start"]["id"]
        if key in added_baselines:
            continue
        idle = idle_pairs.get(key)
        if idle is None:
            continue
        duration = action["stable_cycles"] - action["start_cycles"]
        idle_end = idle["stable"]["cycles"]
        idle_start = max(idle["start"]["cycles"], idle_end - duration)
        windows.append({"kind": "baseline_full", "start": idle["start"], "stable": idle["stable"],
                        "start_cycles": idle["start"]["cycles"], "stable_cycles": idle_end,
                        "action_id": key, "matched_duration_cycles": idle_end - idle["start"]["cycles"]})
        windows.append({"kind": "baseline_matched", "start": idle["start"], "stable": idle["stable"],
                        "start_cycles": idle_start, "stable_cycles": idle_end,
                        "action_id": key, "matched_duration_cycles": idle_end - idle_start})
        added_baselines.add(key)
    # Derive a small CPU-cycle tail from the observed panel CPU-cycle/DSP-frame
    # slope for each window rather than using a long fixed-time window.
    for window in windows:
        span_frames = window["stable"]["frame"] - window["start"]["frame"]
        span_cycles = window["stable"]["cycles"] - window["start"]["cycles"]
        cycles_per_frame = span_cycles / span_frames if span_frames > 0 else 0.0
        window["cycles_per_frame_estimate"] = cycles_per_frame
        window["end_cycles"] = window["stable_cycles"] + int(round(cycles_per_frame * tail_frames))
    output = []
    actions_by_key = {}
    for window in windows:
        if window["kind"] == "action":
            actions_by_key.setdefault(window["start"]["id"], {})[window["start"]["direction"]] = window
    serialized = []
    for n, window in enumerate(sorted(windows, key=lambda w: (w["start_cycles"], w["kind"])), 1):
        start, stable = window["start"], window["stable"]
        events = []
        for i, line in enumerate(lines):
            m = LOWER.search(line)
            host = HOST_GPR.search(line)
            if m:
                cycles = int(m.group(2))
                event_kind = m.group(1)
                group = GROUP.search(line)
                event = {"line": i + 1, "cycles": cycles, "event": event_kind,
                         "group_id": None if not group else int(group.group(1)), "record": line}
            elif host:
                cycles = int(host.group(1))
                event = {"line": i + 1, "cycles": cycles, "event": "ESPHOST_GPR",
                         "group_id": None, "record": f"ESPHOST_GPR cycles={cycles} gpr={host.group(5)} value={host.group(6)} raw={line}"}
            else:
                continue
            if window["start_cycles"] <= cycles <= window["end_cycles"]:
                events.append(event)
        summary = _event_summary(events, memory_event_limit)
        transaction_id = n if window["kind"] == "action" else None
        start_frame = start["frame"]
        if window["kind"] == "baseline_matched" and window["cycles_per_frame_estimate"] > 0:
            start_frame = stable["frame"] - int(round((window["stable_cycles"] - window["start_cycles"]) /
                                                       window["cycles_per_frame_estimate"]))
        row = {"transaction_id": transaction_id, "window_type": window["kind"],
               "action_id": start["id"], "iteration": start["iteration"],
               "direction": start["direction"], "begin_cycles": window["start_cycles"],
               "stable_display_cycles": window["stable_cycles"], "end_cycles_with_tail": window["end_cycles"],
               "begin_frame": start_frame, "stable_frame": stable["frame"],
               "tail_frames": tail_frames, "cycles_per_frame_estimate": window["cycles_per_frame_estimate"],
               "matched_duration_cycles": window.get("matched_duration_cycles"),
               "boundary_basis": "panel begin/stable-display markers; baseline is trailing equal-duration idle interval",
               "tail_basis": "bounded DSP-frame tail converted using marker cycle/frame slope",
               "panel_begin": start["text"], "panel_stable": stable["text"],
               "summary": summary, "events": events}
        serialized.append(row)
    # Per-field baseline comparisons preserve the ordered register sequences and
    # quantify counts against a duration-matched idle window.
    baseline_full_by_id = {w["action_id"]: w for w in serialized if w["window_type"] == "baseline_full"}
    baseline_matched_by_id = {w["action_id"]: w for w in serialized if w["window_type"] == "baseline_matched"}
    for row in serialized:
        if row["window_type"] != "action":
            continue
        baseline_full = baseline_full_by_id.get(row["action_id"])
        baseline_matched = baseline_matched_by_id.get(row["action_id"])
        activity = row["summary"]["register_write_activity"]
        matched_activity = {} if baseline_matched is None else baseline_matched["summary"]["register_write_activity"]
        full_activity = {} if baseline_full is None else baseline_full["summary"]["register_write_activity"]
        action_duration = row["stable_display_cycles"] - row["begin_cycles"]
        matched_duration = row["stable_display_cycles"] - (0 if baseline_matched is None else baseline_matched["begin_cycles"])
        full_duration = 0 if baseline_full is None else baseline_full["stable_display_cycles"] - baseline_full["begin_cycles"]
        register_deltas = {}
        for reg in set(activity) | set(matched_activity) | set(full_activity):
            action_count = activity.get(reg, {}).get("count", 0)
            matched_count = matched_activity.get(reg, {}).get("count", 0)
            full_count = full_activity.get(reg, {}).get("count", 0)
            register_deltas[reg] = {
                "action_count": action_count, "matched_idle_count": matched_count,
                "full_idle_count": full_count,
                "matched_idle_count_delta": action_count - matched_count,
                "action_per_mcycle": None if not action_duration else action_count * 1_000_000 / action_duration,
                "full_idle_per_mcycle": None if not full_duration else full_count * 1_000_000 / full_duration,
            }
        row["baseline_comparison"] = None if baseline_full is None or baseline_matched is None else {
            "full_idle_window_cycles": [baseline_full["begin_cycles"], baseline_full["stable_display_cycles"]],
            "duration_matched_idle_window_cycles": [baseline_matched["begin_cycles"], baseline_matched["stable_display_cycles"]],
            "baseline_full_summary": baseline_full["summary"],
            "baseline_duration_matched_summary": baseline_matched["summary"],
            "register_activity_comparison": register_deltas,
            "activity_rate_basis": "count per 1,000,000 CPU cycles; full 0.5s baseline rate is compared with button-to-stable-display action rate",
            "dispatch_count_delta_vs_matched_idle": row["summary"]["event_counts"].get("ESP_PARAM_DISPATCH", 0) -
                (0 if baseline_matched is None else baseline_matched["summary"]["event_counts"].get("ESP_PARAM_DISPATCH", 0)),
            "handler_count_delta_vs_matched_idle": sum(row["summary"]["handler_targets"].values()) -
                (0 if baseline_matched is None else sum(baseline_matched["summary"]["handler_targets"].values())),
        }
    return {"schema": "openasr-panel-transaction-correlation-v2",
            "method": "offline cycle-window join; this is temporal association and does not prove every nearby memory access was caused by the panel edit",
            "tail_frames": tail_frames,
            "unclosed_panel_actions": [{k: v for k, v in x.items() if k != "line"} for x in pending.values()],
            "unclosed_idle_actions": [{k: v for k, v in x.items() if k != "line"} for x in idle_pending.values()],
            "transactions": serialized}


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--log", type=Path, required=True)
    ap.add_argument("--output", type=Path, required=True)
    ap.add_argument("--compact-output", type=Path,
                    help="also write the compact eight-control HALL handoff projection")
    ap.add_argument("--pilot-report", type=Path,
                    help="pilot JSON report used for control names, audio provenance and run metadata")
    ap.add_argument("--tail-frames", type=int, default=1,
                    help="include this many DSP frames after each stable display marker (default: 1; pilot first-use events preceded stable display)")
    ap.add_argument("--memory-event-limit", type=int, default=64,
                    help="per-dispatch memory event output limit used by the instrumented CLI (default: 64)")
    args = ap.parse_args()
    raw = args.log.read_bytes()
    text = raw.decode("utf-8", errors="replace")
    result = correlate(text, args.tail_frames, args.memory_event_limit)
    result["source_log"] = str(args.log)
    result["source_sha256"] = hashlib.sha256(raw).hexdigest()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, indent=2) + "\n")
    print(f"panel_transactions={len(result['transactions'])} unclosed={len(result['unclosed_panel_actions'])} output={args.output}")
    if args.compact_output:
        if not args.pilot_report:
            ap.error("--compact-output requires --pilot-report")
        pilot_report = json.loads(args.pilot_report.read_text())
        tool_sha256 = hashlib.sha256(Path(__file__).read_bytes()).hexdigest()
        compact = project_compact(text, result, pilot_report, args.log, tool_sha256)
        compact["provenance"]["source_log_sha256"] = hashlib.sha256(raw).hexdigest()
        args.compact_output.parent.mkdir(parents=True, exist_ok=True)
        args.compact_output.write_text(json.dumps(compact, indent=2) + "\n")
        print(f"compact_controls={len(compact['controls'])} output={args.compact_output}")


if __name__ == "__main__":
    main()
