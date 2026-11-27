import importlib.util
import json
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SPEC = importlib.util.spec_from_file_location(
    "compile_os_reference_trace",
    ROOT / "tools/original_os_reference/compile_os_reference_trace.py",
)
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


def writes(*rows):
    return {
        "host_write_count": len(rows),
        "writes": [
            {"cycles": cycle, "frame": frame, "pc": "0xfff10000",
             "gpr": register, "value24": value}
            for cycle, frame, register, value in rows
        ],
    }


class ReferenceTraceCompilerTests(unittest.TestCase):
    def report(self):
        return {
            "selection_verified": True,
            "expected_slot": 1,
            "candidate": "DECAY TIME",
            "variation": "VAR=1",
            "probes": [{
                "id": "p0",
                "candidate_display_before": "DECAY TIME=40",
                "baseline_window": writes((1, 1, "0x7c", "0x010000")),
                "trials": [
                    {"iteration": 0, "up_before": "DECAY TIME=40",
                     "up_after": "DECAY TIME=41", "down_after": "DECAY TIME=40",
                     "restored_exactly": True,
                     "up_host_writes": writes((10, 2, "0x6e", "0x290000")),
                     "down_host_writes": writes((20, 3, "0x6e", "0x280000"))},
                    {"iteration": 1, "up_before": "DECAY TIME=40",
                     "up_after": "DECAY TIME=41", "down_after": "DECAY TIME=40",
                     "restored_exactly": True,
                     "up_host_writes": writes((30, 4, "0x6e", "0x290000")),
                     "down_host_writes": writes((40, 5, "0x6e", "0x280000"))},
                ],
            }],
        }

    def test_preserves_exact_repeated_order_and_baseline_separately(self):
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / "source.json"
            source.write_text("{}\n")
            result = MODULE.compile_report(self.report(), source)
        self.assertEqual(len(result["idle_baselines"]), 1)
        self.assertEqual(result["idle_baselines"][0]["classification"],
                         "idle_baseline; do not attribute to parameter")
        self.assertEqual(len(result["transitions"]), 2)
        upward = next(x for x in result["transitions"] if x["direction"] == "up")
        self.assertEqual(upward["candidate_status"], "repeatable exact ordered sequence candidate")
        self.assertEqual(upward["candidate_ordered_writes"][0]["value24"], "0x290000")
        self.assertEqual(upward["observations"][0]["ordered_writes"][0]["sequence_index"], 0)
        self.assertFalse(result["mapping_verified"])

    def test_broad_burst_is_retained_but_never_promoted(self):
        report = self.report()
        trial = report["probes"][0]["trials"][0]
        trial["up_host_writes"] = writes(*[
            (i + 10, i, "0x6e", f"0x{i:06x}") for i in range(70)
        ])
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / "source.json"
            source.write_text("{}\n")
            result = MODULE.compile_report(report, source, broad_write_threshold=64)
        upward = next(x for x in result["transitions"] if x["direction"] == "up")
        self.assertEqual(upward["observations"][0]["classification"],
                         "broad edit window; retained but not assigned")
        self.assertEqual(len(upward["observations"][0]["ordered_writes"]), 70)
        self.assertEqual(upward["clean_sample_count"], 1)
        self.assertEqual(upward["candidate_status"], "single clean-sized observation; unverified candidate")

    def test_common_subsequence_is_a_candidate_and_full_traces_remain(self):
        report = self.report()
        trials = report["probes"][0]["trials"]
        trials[0]["up_host_writes"] = writes(
            (10, 2, "0x6e", "0x290000"),
            (11, 2, "0x04", "0xCC0000"),
            (12, 3, "0x7c", "0x100000"),
        )
        trials[1]["up_host_writes"] = writes(
            (30, 4, "0x6e", "0x290000"),
            (31, 4, "0x04", "0xCC0000"),
        )
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / "source.json"
            source.write_text("{}\n")
            result = MODULE.compile_report(report, source)
        upward = next(x for x in result["transitions"] if x["direction"] == "up")
        overlap = upward["cross_sample_common_subsequences"][0]
        self.assertEqual(overlap["length"], 2)
        self.assertEqual([x["write"]["register"] for x in overlap["matches"]], ["0x6e", "0x04"])
        self.assertEqual(len(upward["observations"][0]["ordered_writes"]), 3)
        self.assertEqual(len(upward["observations"][1]["ordered_writes"]), 2)
        self.assertFalse(result["mapping_verified"])

    def test_rejects_unverified_selection_and_bad_order(self):
        report = self.report()
        report["selection_verified"] = False
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / "source.json"
            source.write_text("{}\n")
            with self.assertRaisesRegex(ValueError, "does not verify"):
                MODULE.compile_report(report, source)
            report = self.report()
            report["probes"][0]["trials"][0]["up_host_writes"] = writes((10, 2, "0x6e", "0x290000"), (11, 2, "0x04", "0xCC0000"))
            report["probes"][0]["trials"][0]["up_host_writes"]["writes"][0]["cycles"] = 50
            with self.assertRaisesRegex(ValueError, "not monotonic"):
                MODULE.compile_report(report, source)


if __name__ == "__main__":
    unittest.main()
