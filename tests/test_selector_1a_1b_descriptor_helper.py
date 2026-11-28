import hashlib
import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
ARTIFACT = ROOT / "docs/hall_interaction_recovery/SELECTOR_1A_1B_DESCRIPTOR_HELPER_TRIAGE_V1.json"


def test_selectors_share_descriptor_helper_and_runtime_entry_is_distinguished():
    data = json.loads(ARTIFACT.read_text())
    assert data["code"]["selector_1a"]["entry"] == "0xFFFB78BE"
    assert data["code"]["selector_1b"]["entry"] == "0xFFFB78C4"
    assert data["code"]["selector_1a"]["instructions"] == ["BSR 0xFFFB78CA", "RTS"]
    assert data["code"]["selector_1b"]["instructions"] == ["BSR 0xFFFB78CA", "RTS"]
    assert "CMPI.B #$FF" in " ".join(data["code"]["shared_helper"]["relevant_instructions"])
    assert "MOVE.B D0,(A0)" in data["code"]["shared_helper"]["copy_helper"]["instructions"]
    assert data["classification"]["best_supported"] == "descriptor/state comparison and conditional byte synchronization helper"
    for sample, selector, entry, a6 in zip(data["runtime_trace"]["samples"], ("0x1A", "0x1B"), ("0xFFFB78BE", "0xFFFB78C4"), ("0xFA1D32", "0xFA1D3C")):
        assert sample["selector"] == selector
        assert sample["resolved_target"] == entry
        assert sample["a6"] == a6
        assert sample["instruction_pc_low24_sequence"][0].lower().endswith(entry[-6:].lower())
        assert sample["instruction_pc_low24_sequence"][1] == "0xFB78CA"
        assert sample["host_requests_with_dispatch_id"] == 0
        assert sample["direct_ram_context"]["sentinel_at_a6_plus_7"] == "0xFF"
        assert sample["direct_ram_context"]["destination_is_outside_helper_writable_range"] is True


def test_static_bytes_and_trace_hash_match_private_evidence():
    data = json.loads(ARTIFACT.read_text())
    image = Path(data["static_provenance"]["bootrom_interleaved_path"]).read_bytes()
    assert hashlib.sha256(image).hexdigest() == data["static_provenance"]["bootrom_interleaved_sha256"]
    for key in ("selector_1a", "selector_1b"):
        entry = int(data["code"][key]["entry"], 16)
        offset = entry - int(data["static_provenance"]["bootrom_base"], 16)
        actual = image[offset : offset + len(data["code"][key]["bytes"]) // 2].hex().upper()
        assert actual == data["code"][key]["bytes"]
    trace = Path(data["runtime_trace"]["path"]).read_bytes()
    assert hashlib.sha256(trace).hexdigest() == data["runtime_trace"]["sha256"]
