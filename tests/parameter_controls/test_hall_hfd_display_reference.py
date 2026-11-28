import importlib.util
import hashlib
import json
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
SPEC = importlib.util.spec_from_file_location(
    "hall_hfd_display_reference", ROOT / "tools/hall_hfd_display_reference.py")
REF = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(REF)
TRACE_REPORT = ROOT / "docs/hall_interaction_recovery/HALL_HFD_DISPLAY_CONVERSION_RUNTIME_TRACE_V1.json"


class HallHfdDisplayReferenceTests(unittest.TestCase):
    def test_local_rom_and_all_captured_directional_arrivals(self):
        REF.validate_input_hashes()
        table = REF.load_table()
        result = REF.validate_evidence(table)
        self.assertEqual(result, {
            "directional_arrivals": 198,
            "distinct_states": 128,
            "display_values": 100,
            "anchor": {"raw_0x28_display": 31, "raw_0x29_display": 32},
        })

    def test_duplicate_display_states_remain_distinct(self):
        table = REF.load_table()
        self.assertEqual(REF.display_for_raw(1, table), 1)
        self.assertEqual(REF.display_for_raw(2, table), 1)
        self.assertNotEqual(1, 2)

    def test_rejects_out_of_domain_state(self):
        table = REF.load_table()
        for raw in (-1, 128, 255):
            with self.subTest(raw=raw), self.assertRaises(ValueError):
                REF.display_for_raw(raw, table)

    def test_hash_bound_runtime_formatter_trace(self):
        report = json.loads(TRACE_REPORT.read_text())
        candidate = json.loads((ROOT / "docs/hall_interaction_recovery/HALL_HFD_ROM_DISPLAY_LOOKUP_CANDIDATE_V1.json").read_text())
        self.assertEqual(hashlib.sha256(TRACE_REPORT.read_bytes()).hexdigest(),
                         candidate["runtime_formatter_trace"]["artifact_sha256"])
        provenance = report["provenance"]
        run_dir = Path(provenance["run_directory_private"])
        log = (run_dir / "trace.log").read_bytes()
        ram = (run_dir / "final.ram").read_bytes()
        self.assertEqual(hashlib.sha256(log).hexdigest(), provenance["trace_log_sha256"])
        self.assertEqual(hashlib.sha256(ram).hexdigest(), provenance["final_ram_sha256"])
        self.assertEqual(ram[0x02A6F0], 0x28, "Down action must restore startup raw state")
        text = log.decode(errors="replace")
        for evidence in (
            "HFD_RAM_WRITE pc=00dbba cycles=482315120 address=02a6f0 size=1 before=00000028 after=00000029",
            "HFD_RAM_READ pc=004a3e cycles=482321136 address=02a6f0 size=1 value=00000029",
            "HFD_ROM_READ pc=004a50 cycles=482321170 address=f825d2 size=1 value=20",
            "HFD_RAM_WRITE pc=fff8a750 cycles=482321944 address=ff80c0 size=1 before=00000020 after=00000033",
            "HFD_RAM_WRITE pc=fff8a750 cycles=482321984 address=ff80c1 size=1 before=00000020 after=00000032",
            "PANEL_TAP_DONE id=hfd31_to32 button=10 before=\"HI FREQ DAMPING=31    \" after=\"HI FREQ DAMPING=32    \"",
            "PANEL_TAP_DONE id=hfd32_restore button=11 before=\"HI FREQ DAMPING=32    \" after=\"HI FREQ DAMPING=31    \"",
        ):
            with self.subTest(evidence=evidence):
                self.assertIn(evidence, text)
        break_block = text[text.index("[BREAK] 004a4a"):]
        self.assertIn("A3=0002a4f6", break_block)
        self.assertIn("A6=0002a6f0", break_block)


if __name__ == "__main__":
    unittest.main()
