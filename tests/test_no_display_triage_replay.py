import hashlib
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
ARTIFACT = ROOT / "docs/hall_interaction_recovery/NO_DISPLAY_TRIAGE_REPLAY_V1.json"


def test_no_display_triage_replay_is_evidence_bounded_and_complete():
    data = json.loads(ARTIFACT.read_text())
    assert data["schema"] == "asr10.no_display_triage_replay.v1"
    assert data["status"] == "partial_replay_triage"
    assert len(data["cases"]) == 3
    assert {case["case_id"] for case in data["cases"]} == {
        "no_correlated_host_write",
        "host_commit_unchanged_register",
        "register_changed_lcd_unchanged",
    }
    for case in data["cases"]:
        replay = case["replay"]
        assert len(replay["sha256"]) == 64
        assert replay["process_exit"] == 0
        assert all(window["host_requests"] == 0 for window in replay["idle_windows"])
        assert replay["restored"] is True
        assert replay["selector"].startswith("0x")
        assert replay["table_target"].startswith("0x")
        assert replay["a6"].startswith("0x")
        assert len(case["source_observation"]["source_log_sha256"]) == 64
        assert len(case["actions"]) if "actions" in case else True
    assert data["cases"][0]["replay"]["actions"][0]["raw_read"] == "0x0B"
    assert data["cases"][0]["replay"]["actions"][1]["raw_read"] == "0x0A"
    assert data["cases"][0]["replay"]["actions"][2]["raw_read"] == "0x0B"
    primary = data["cases"][1]["replay"]["actions"][0]["target_commits"]
    assert [commit["changed"] for commit in primary] == [True, False]
    bus = data["cases"][2]["replay"]["actions"][0]["target_commits"]
    assert [(commit["dispatch"], commit["reg"], commit["changed"]) for commit in bus] == [
        (610, "0x7C", True),
        (610, "0x7D", False),
        (621, "0x7C", False),
        (621, "0x7D", False),
    ]
    limits = data["limitations"]
    assert "Not captured" in limits["direct_initial_raw_snapshot"]
    assert "Excluded" in limits["flat_ram_dump"]
    assert "does not prove" in limits["causality"]
    assert "Three representative observations only" in limits["coverage"]


def test_replay_log_hashes_match_preserved_private_logs():
    data = json.loads(ARTIFACT.read_text())
    for case in data["cases"]:
        replay = case["replay"]
        path = Path(replay["log"])
        assert path.is_file(), path
        actual = hashlib.sha256(path.read_bytes()).hexdigest()
        assert actual == replay["sha256"]
