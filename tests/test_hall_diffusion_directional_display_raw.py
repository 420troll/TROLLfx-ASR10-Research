import json
from pathlib import Path


ARTIFACT = (
    Path(__file__).parents[1]
    / "docs/hall_interaction_recovery/HALL_DIFFUSION_DIRECTIONAL_DISPLAY_RAW_V1.json"
)


def test_directional_display_raw_capture_is_complete_and_consistent():
    data = json.loads(ARTIFACT.read_text())
    transitions = data["transitions"]
    assert len(transitions) == 198
    assert data["capture"]["tap_count"] == 198
    assert data["capture"]["matching_selector_a6_dispatch_count"] >= 198

    prior = None
    raw_values = set()
    for index, row in enumerate(transitions, 1):
        assert row["sequence"] == index
        assert row["selector"] == "0x06"
        assert row["dispatcher_pc"] == "0x0071C2"
        assert row["a6_state_address"] == "0x02A6EF"
        assert row["display_after"] - row["display_before"] in (-1, 1)
        assert row["direction"] == (
            "up" if row["display_after"] > row["display_before"] else "down"
        )

        observed = [int(value, 16) for value in row["raw_bytes_directly_observed_in_dispatch_order"]]
        before = int(row["raw_before"], 16)
        after = int(row["raw_after"], 16)
        assert observed
        assert observed[-1] == after
        assert 0 <= before <= 0x7F and 0 <= after <= 0x7F
        if index == 1:
            assert observed[0] == before
        else:
            assert before == prior
        if row["direction"] == "up":
            assert after >= before
        else:
            assert after <= before
        assert abs(after - before) in (1, 2)
        raw_values.add(after)
        prior = after

    arrivals = data["directional_arrivals"]
    assert len(arrivals["up"]) == 99
    assert len(arrivals["down"]) == 99
    assert arrivals["up"]["51"] == "0x41"
    assert arrivals["down"]["50"] == "0x40"
    assert raw_values == set(range(128))

    duplicates = data["direction_dependent_display_duplicates"]
    assert len(duplicates) == 28
    assert duplicates["1"] == {"up": "0x01", "down": "0x02"}
    assert duplicates["51"] == {"up": "0x41", "down": "0x42"}

    assert data["traversal"]["initial_segment_state"] == {
        "display": 78,
        "raw": "0x64",
        "source": "direct first-transition pre-edit dispatcher snapshot",
    }
    assert data["traversal"]["final_restored_state"] == {
        "display": 78,
        "raw": "0x64",
    }
