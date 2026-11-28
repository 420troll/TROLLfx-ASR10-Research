import json
from pathlib import Path
import unittest

from tools.original_os_reference.recovered_calculations import fff97998


ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / "docs/firmware_parameter_engine/HALL_SELECTOR03_BOUNDED_RUNTIME_TRACE_V1.json"


class HallSelector03BoundedRuntimeTraceTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_capture_binds_exact_observed_call_and_ordered_writes(self):
        path = self.data["executed_path"]
        call = path["fff97998_entry"]
        self.assertEqual(call["registers"]["d2"], "00003400")
        self.assertEqual(call["registers"]["d3"], "00007fff")
        writes = path["ordered_host_writes"]
        self.assertEqual([w["register"] for w in writes], ["6e", "5b", "03", "04", "05"])
        self.assertEqual([w["value"] for w in writes[2:]], ["340000", "cc0000", "6adfff"])
        self.assertTrue(all(w["value_match"] for w in writes))

    def test_executable_calculation_matches_only_the_captured_input(self):
        expected = ["340000", "cc0000", "6adfff"]
        self.assertEqual([f"{x:06x}" for x in fff97998(0x3400)], expected)
        self.assertIn("for this HALL state", self.data["executed_path"]["interpretation"])
        self.assertIn("other input values", " ".join(self.data["limits"]))

    def test_predelay_second_destination_is_explained_by_second_operation(self):
        evidence = self.data["selector07_second_operation_evidence"]
        self.assertEqual(evidence["entries"], [
            {"selector": "07", "destination": "01", "offset_word": "4a67"},
            {"selector": "07", "destination": "08", "offset_word": "8501"},
        ])
        runtime = evidence["bounded_runtime_confirmation"]
        self.assertEqual(runtime["observed_second_output"], "888600")
        self.assertTrue(runtime["limitation"].startswith("The instrumentation's 128 memory-event cap"))


if __name__ == "__main__":
    unittest.main()
