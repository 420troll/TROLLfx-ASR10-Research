import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / 'docs/firmware_parameter_engine/PASS_A_ALL50_HANDLER_FINGERPRINT_INDEX_V1.json'


class PassAAll50HandlerFingerprintIndexTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_complete_slot_and_transaction_index_counts(self):
        summary = self.data['summary']
        self.assertEqual(summary['factory_slots'], 50)
        self.assertEqual(summary['field_observations'], 1047)
        self.assertEqual(summary['transactions'], 1612)
        self.assertEqual(summary['dispatch_occurrences'], 2303)
        self.assertEqual(summary['selectors_observed'], 26)
        self.assertEqual(summary['distinct_exact_fingerprints'], 497)
        self.assertEqual(len(self.data['per_slot']), 50)
        self.assertEqual(len(self.data['exact_invocation_fingerprints']), 497)

    def test_signatures_preserve_ordered_targets_and_bound_claims(self):
        fingerprints = self.data['exact_invocation_fingerprints']
        self.assertTrue(all(g['fingerprint_id'] for g in fingerprints))
        hall_decay = [g for g in fingerprints
                      if g['selector_fxparmtype'] == '03'
                      and g['handler_target'] == 'fff9792c']
        self.assertTrue(hall_decay)
        self.assertTrue(any(g['effects'] == ['ROM-03 ROOM REVERB'] and
                            g['ordered_gpr_targets'] == ['6e', '03', '04', '05']
                            for g in hall_decay))
        semantics = self.data['evidence_semantics']
        self.assertIn('not a unique parameter formula', semantics['association'])
        self.assertEqual(self.data['summary']['dispatches_without_host_write'], 525)
        self.assertEqual(set(self.data['summary']['selectors_with_no_host_write_occurrences']),
                         {'00', '09', '1a', '1b', '1c', '1d'})
        self.assertIn('not audio/fidelity claims', semantics['dsp'])
        self.assertFalse(any(k in self.data for k in ('raw_events', 'raw_traces', 'rom_payload')))

    def test_unresolved_no_display_fields_and_hall_scope_are_explicit(self):
        self.assertEqual(sum(x['field_observations'] for x in self.data['per_slot']), 1047)
        self.assertIn('HALL slot 1', ' '.join(self.data['limits']))
        self.assertEqual(self.data['provenance']['dataset_sha256'],
                         '30e09a6773d6b5fef9969db63f96e8c1c3e4aae2b7e793938a519637d6e55484')


if __name__ == '__main__':
    unittest.main()
