import unittest

from tools.original_os_reference.rank_selector_coverage import rank


class SelectorCoverageTriageTest(unittest.TestCase):
    def test_rank_uses_observed_effect_and_field_reach_without_claiming_causality(self):
        index = {
            "schema": "fixture",
            "exact_invocation_fingerprints": [
                {"selector_fxparmtype": "01", "effects": ["A", "B"], "field_names": ["P", "Q"],
                 "ordered_gpr_targets": ["01"], "handler_target": "fff1", "dispatch_caller_return_pcs": ["0001"],
                 "occurrences": 3, "transactions_with_writes": 2, "transactions_without_writes": 1},
                {"selector_fxparmtype": "02", "effects": ["A"], "field_names": ["R"],
                 "ordered_gpr_targets": [], "handler_target": "fff2", "dispatch_caller_return_pcs": [],
                 "occurrences": 9, "transactions_with_writes": 0, "transactions_without_writes": 9},
            ],
        }
        result = rank(index)
        self.assertEqual(["01", "02"], [row["selector_fxparmtype"] for row in result["selectors"]])
        self.assertEqual(2, result["selectors"][0]["observed_factory_effect_count"])
        self.assertEqual(0, result["selectors"][1]["transactions_with_host_write"])
        self.assertIn("not proof", result["selectors"][0]["interpretation"])
        self.assertEqual(2, result["summary"]["effects_with_any_selector_observation"])


if __name__ == "__main__":
    unittest.main()
