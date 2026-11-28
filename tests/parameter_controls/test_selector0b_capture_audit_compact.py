import unittest

from tools.original_os_reference.audit_selector0b_captured_transactions import compact_report


class Selector0BCaptureAuditCompactTests(unittest.TestCase):
    def test_compact_summary_drops_transaction_rows_and_local_file_paths(self):
        report = {
            "schema": "internal",
            "status": "audited-retained-captures-no-new-sweeps",
            "scope": {"selector": "0x0B", "display_labels_used_as_raw": False},
            "source_manifest": {
                "summary_catalog_sha256": "catalog-hash",
                "transaction_files_scanned": 2,
                "unique_transaction_file_contents": 1,
                "identical_copy_file_count": 1,
                "manifest_sha256": "manifest-hash",
                "files": [{"path": "/private/run.json", "sha256": "private-hash"}],
            },
            "rom_table": {"cpu_address": "0xFFF856D6", "slice_sha256": "table-hash"},
            "totals": {"gpr6a_exact_rom_matches": 1},
            "effect_summaries": [{
                "slot": 3,
                "effect": "ROOM",
                "variation": 1,
                "selector0b_gpr6a_transactions": 2,
                "raw_and_output_comparable": 2,
                "matches": 2,
                "mismatches": 0,
                "missing_raw_or_output": 0,
                "observed_raw_indices": [26, 27],
                "missing_indices_from_0_to_99": list(range(100)),
                "non_6a_selector0b_transactions_for_same_effect": 0,
            }],
            "transactions": [{"source_file": "/private/run.json", "raw_index": 26}],
            "limitations": ["display/raw identity unproven"],
        }
        compact = compact_report(report)
        self.assertNotIn("transactions", compact)
        self.assertNotIn("files", compact["source_manifest"])
        self.assertNotIn("missing_indices_from_0_to_99", compact["effect_summaries"][0])
        self.assertEqual(compact["effect_summaries"][0]["observed_raw_indices"], [26, 27])
        self.assertEqual(compact["effect_summaries"][0]["rom_matches"], 2)
        self.assertEqual(compact["source_manifest"]["manifest_sha256"], "manifest-hash")


if __name__ == "__main__":
    unittest.main()
