import json
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def test_no_display_classifier_only_emits_observation_level_labels():
    data = json.loads((ROOT / "docs/hall_interaction_recovery/NO_DISPLAY_CLASSIFIER_LIMITS_V1.json").read_text())
    assert data["decision"] == "observation_only_classifier_supported; causal_or_raw_state_classifier_blocked"
    assert sum(data["audit_observation_classes"].values()) == 233
    coverage = data["audit_field_coverage"]
    assert coverage["field_selected"] == coverage["up_trace_available"] == 233
    assert coverage["down_trace_available"] == 0
    assert coverage["raw_state_fields_present"] == 0
    assert coverage["dispatcher_or_handler_identity_fields_present"] == 0
    assert coverage["cursor_or_underline_state_fields_present"] == 0
    assert len(data["bounded_replays"]["cases"]) == 3
    assert all(case["limits"] for case in data["bounded_replays"]["cases"])
    assert "raw_state_saturation" in data["prohibited_inferences_from_current_evidence"]
    assert len(data["minimum_additional_capture_for_causal_triage"]) >= 5
