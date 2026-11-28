import hashlib
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
ARTIFACT = ROOT / "docs/hall_interaction_recovery/SELECTOR_00_HANDLER_TRIAGE_V1.json"


def test_selector_zero_static_and_runtime_evidence_stay_separate():
    data = json.loads(ARTIFACT.read_text())
    assert data["target"]["selector"] == "0x00"
    assert data["target"]["runtime_table_target"] == "0xFFF97A84"
    static = data["static_evidence"]
    assert static["bytes"] == "4E75"
    assert static["disassembly"] == "RTS"
    assert len(data["runtime_samples"]) == 2
    for sample in data["runtime_samples"]:
        assert "not separately logged" in sample["reach_status"]
        assert "not proof" in sample["causality_status"] or "not a sufficient causal join" in sample["causality_status"]
    s1 = data["runtime_samples"][0]
    assert s1["dispatches"][0]["same_dispatch_host_requests"] == 0
    assert s1["dispatches"][1]["selector"] == "0x02"
    assert [w["reg"] for w in s1["dispatches"][1]["host_requests"]] == ["0x7C", "0x7D"]
    s2 = data["runtime_samples"][1]
    assert s2["dispatch"]["selector"] == "0x00"
    assert s2["later_host_activity"]["delta_cycles"] == 141597348
    assert data["interpretation"]["remaining_gap"].startswith("Current instrumentation")


def test_private_trace_hashes_match_artifact():
    data = json.loads(ARTIFACT.read_text())
    static = data["static_evidence"]
    image = Path(static["source_path"]).read_bytes()
    assert hashlib.sha256(image).hexdigest() == static["source_sha256"]
    offset = int(static["address"], 16) - 0xFFF80000
    assert image[offset : offset + 2].hex().upper() == static["bytes"]
    for sample in data["runtime_samples"]:
        actual = hashlib.sha256(Path(sample["trace_path"]).read_bytes()).hexdigest()
        assert actual == sample["trace_sha256"]
