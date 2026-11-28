import importlib.util
import json
import struct
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / "tools/original_os_reference/extract_loaded_dispatch_table.py"
spec = importlib.util.spec_from_file_location("loaded_dispatch", SCRIPT)
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


class LoadedDispatchTableTests(unittest.TestCase):
    def test_extracts_big_endian_pointers_and_matches_runtime_targets(self):
        with tempfile.TemporaryDirectory() as td:
            base = Path(td)
            table = [0xFFF97000 + i * 4 for i in range(module.SELECTOR_COUNT)]
            ram_a = base / "a.ram"
            ram_b = base / "b.ram"
            for path in (ram_a, ram_b):
                data = bytearray(module.RAM_SIZE)
                for i, target in enumerate(table):
                    struct.pack_into(">I", data, module.TABLE_ADDRESS + i * 4, target)
                path.write_bytes(data)
            fingerprints = base / "fingerprints.json"
            fingerprints.write_text(json.dumps({"selector_groups": [
                {"selector_fxparmtype": "00", "observed_targets": ["fff97000"], "dispatch_occurrences": 3},
                {"selector_fxparmtype": "01", "observed_targets": ["0xfff97004"], "dispatch_occurrences": 1},
                {"selector_fxparmtype": "02", "observed_targets": ["fff9ffff"], "dispatch_occurrences": 2},
            ]}))
            result = module.build([ram_a, ram_b], fingerprints)
            self.assertEqual(result["summary"]["table_entries"], 30)
            self.assertTrue(result["summary"]["stable_across_checkpoints"])
            self.assertEqual(result["summary"]["runtime_target_matches"], 2)
            self.assertEqual(result["summary"]["runtime_target_mismatches"], 1)
            self.assertEqual(result["entries"][2]["runtime_target_status"], "runtime_target_mismatch")

    def test_rejects_unstable_snapshots(self):
        with tempfile.TemporaryDirectory() as td:
            base = Path(td)
            a, b = base / "a.ram", base / "b.ram"
            data = bytearray(module.RAM_SIZE)
            a.write_bytes(data)
            data[module.TABLE_ADDRESS + 3] = 1
            b.write_bytes(data)
            fingerprints = base / "fingerprints.json"
            fingerprints.write_text('{"selector_groups": []}')
            with self.assertRaisesRegex(ValueError, "differs between"):
                module.build([a, b], fingerprints)

    def test_rejects_wrong_ram_size(self):
        with tempfile.TemporaryDirectory() as td:
            path = Path(td) / "short.ram"
            path.write_bytes(b"short")
            with self.assertRaisesRegex(ValueError, "expected 16777216"):
                module.read_table(path)


if __name__ == "__main__":
    unittest.main()
