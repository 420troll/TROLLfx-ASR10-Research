#!/usr/bin/env python3
"""Generate the ROM-03 ROOM DECAY transition table from a private OS sweep JSON."""
import argparse
import json
import re
from pathlib import Path

REGS = ("0x6e", "0x03", "0x04", "0x05")

def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("input", type=Path, help="private full-range ROOM DECAY sweep JSON")
    ap.add_argument("output", type=Path, help="repository C++ mapping header")
    a = ap.parse_args()
    data = json.loads(a.input.read_text())
    if (data.get("schema") != "trollfx-asr10-full-parameter-range-sweep-v1" or
        data.get("slot") != 3 or data.get("variation") != 1 or
        data.get("parameter_label") != "DECAY TIME" or
        data.get("observed_domain") != {"minimum": 0, "maximum": 99, "step": 1}):
        raise SystemExit("input is not the complete ROM-03 VAR 1 DECAY TIME sweep")
    points = data.get("reversible_points", [])
    if len(points) != 100 or {p.get("display_value") for p in points} != set(range(100)):
        raise SystemExit("sweep lacks one or more display values 0..99")
    up, down = {}, {}
    for point in points:
        value = point["display_value"]
        for direction, target in (("up_register_state", up), ("down_register_state", down)):
            state = point.get(direction)
            if state is None:
                continue
            missing = [reg for reg in REGS if reg not in state]
            if missing:
                raise SystemExit(f"display {value} {direction} missing register(s) {missing}")
            target[value] = [int(state[reg], 16) for reg in REGS]
    # The OS sweep starts at 64, travels to both endpoints and restores to 64:
    # upward target values 1..99 and downward targets 0..98 are observed.
    if set(up) != set(range(1, 100)) or set(down) != set(range(0, 99)):
        raise SystemExit(f"directional evidence incomplete: up={sorted(up)}, down={sorted(down)}")
    up[0] = down[0]
    down[99] = up[99]
    digest = __import__("hashlib").sha256(a.input.read_bytes()).hexdigest()
    lines = [
        "// Generated from the private original OS 3.53 ROM-03 ROOM DECAY 0..99 sweep.",
        f"// Evidence SHA-256: {digest}",
        "// Each row is the complete captured target state for GPR 6E, 03, 04, 05.",
        "// Choose the up/down row according to the direction from the current display.",
        "#pragma once", "#include <array>", "#include <cstdint>",
        "namespace trollfx::es5510::room_v01_maps {",
        "using DecayGroup = std::array<std::uint32_t, 4>;",
    ]
    for name, table in (("kDecayUp", up), ("kDecayDown", down)):
        lines.append(f"inline constexpr std::array<DecayGroup, 100> {name} = {{{{")
        for display in range(100):
            row = ", ".join(f"0x{x:06x}u" for x in table[display])
            lines.append(f"    DecayGroup{{{{{row}}}}}, // {display}")
        lines.extend(("}};", ""))
    lines.extend(("} // namespace trollfx::es5510::room_v01_maps", ""))
    a.output.parent.mkdir(parents=True, exist_ok=True)
    a.output.write_text("\n".join(lines))
    print(f"generated {a.output} from {len(points)} display states; evidence sha256={digest}")

if __name__ == "__main__":
    main()
