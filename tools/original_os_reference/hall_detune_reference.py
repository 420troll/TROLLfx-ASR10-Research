"""Small empirical references for the captured HALL DETUNE handlers.

This module is a research oracle over checked-in capture results, not a DSP
implementation. Selector 0B is keyed by the 0..99 display sweep index because
only raw 0x1a/0x1b have direct raw/index confirmation. Selector 0C reflects the
observed FFF97A66 word multiply by 0x0080 and is bounded to 128 captured states.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path

_DATA_PATH = Path(__file__).resolve().parents[2] / "docs/firmware_parameter_engine/HALL_DETUNE_REFERENCE_TABLES_V1.json"
_DATA = json.loads(_DATA_PATH.read_text())
_RATE = tuple(int(value, 16) for value in _DATA["selector_0b"]["captured_gpr6a_by_display_index"])
_AMOUNT_OBSERVED = tuple(int(value, 16) for value in _DATA["selector_0c"]["captured_gpr68_values_by_raw_candidate"])


def detune_rate_capture_reference(display_index: int) -> int:
    """Return captured GPR6A for a displayed sweep index in 0..99.

    This is not a claim that every original raw byte equals the display index.
    Direct raw alignment is independently checked only for 0x1a and 0x1b.
    """
    if not isinstance(display_index, int) or not 0 <= display_index <= 99:
        raise ValueError("rate display index must be an integer in 0..99")
    return _RATE[display_index]


def detune_amount_handler_reference(raw_candidate: int) -> int:
    """Return selector-0C's captured instruction result, raw * 0x80.

    The legal candidate domain is bounded to 0..127 by 128 distinct OS sweep
    states. The routine evidence is an emulator/firmware reference only.
    """
    if not isinstance(raw_candidate, int) or not 0 <= raw_candidate <= 127:
        raise ValueError("amount raw candidate must be an integer in 0..127")
    return raw_candidate * 0x80


def amount_observed_gpr_states() -> tuple[int, ...]:
    """Return the 128 distinct GPR68 values captured during the OS sweep."""
    return _AMOUNT_OBSERVED


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="parameter", required=True)
    rate = sub.add_parser("rate", help="lookup the captured displayed-value index (0..99)")
    rate.add_argument("index", type=int)
    amount = sub.add_parser("amount", help="evaluate the captured selector-0C byte multiply (0..127)")
    amount.add_argument("raw", type=int)
    args = parser.parse_args()
    if args.parameter == "rate":
        print(json.dumps({"selector": "0B", "display_index": args.index,
                          "gpr": "6A", "value24": f"0x{detune_rate_capture_reference(args.index):06X}",
                          "classification": "captured lookup output; raw/index identity directly checked only at 26 and 27"}))
    else:
        value = detune_amount_handler_reference(args.raw)
        print(json.dumps({"selector": "0C", "raw_candidate": args.raw,
                          "gpr": "68", "value24": f"0x{value:06X}",
                          "classification": "bounded handler arithmetic reference; not audio validation"}))


if __name__ == "__main__":
    main()
