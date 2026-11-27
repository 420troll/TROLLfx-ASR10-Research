import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[2]
ARTIFACT = ROOT / 'docs/firmware_parameter_engine/HALL_SELECTOR_07_0B_0C_ROUTINE_STATUS_V1.json'


class HallSelectorRoutineStatusTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = json.loads(ARTIFACT.read_text())

    def test_selector07_instruction_chain_and_observed_values(self):
        s = self.data['selector_07_predelay']
        self.assertEqual(s['handler_entry'], 'fff979cc')
        startup = s['startup_raw_observation']
        self.assertEqual(startup['direct_operand_read']['value'], '0000001e')
        self.assertEqual(startup['direct_operand_read']['interpretation'].split('raw word ')[1].split()[0], '30')
        self.assertEqual([x['pc'] for x in s['instructions']], [
            'fff979cc', 'fff979ce', 'fff979d2', 'fff979d4',
            'fff979d6', 'fff979d8', 'fff979da', 'fff979de'])
        self.assertEqual(sum(x['mnemonic'].startswith('JSR') for x in s['instructions']), 1)
        checks = {x['effect']: x for x in s['checks']}
        self.assertTrue(checks['ROM-03 ROOM REVERB']['matches'])
        self.assertEqual(checks['ROM-03 ROOM REVERB']['observed_gpr01'], '164300')
        self.assertTrue(checks['ROM-01 HALL REVERB']['matches'])
        self.assertEqual(checks['ROM-01 HALL REVERB']['observed_gpr01'], '4e0a00')
        self.assertEqual(checks['ROM-01 HALL REVERB']['operand_raw']['value'], 31)
        self.assertEqual(checks['ROM-01 HALL REVERB']['operand_raw']['evidence_status'],
                         'inferred from displayed 30→31 transition and the matched GPR01 result; the edit-window memory trace was capped before this A6 operand read')
        self.assertIn('16-bit wrap, upper word preserved', s['observed_formula'])
        self.assertIn('domain 0..500', s['observed_formula'])

    def test_gpr08_and_detune_limits_are_explicit(self):
        self.assertEqual(self.data['selector_07_predelay']['gpr08_attribution']['status'], 'unresolved attribution')
        self.assertIsNone(self.data['selector_0b_detune_rate']['transformation'])
        self.assertIsNone(self.data['selector_0c_detune_amount']['transformation'])
        self.assertEqual(self.data['selector_0b_detune_rate']['observed_gpr'], '6a')
        self.assertEqual(self.data['selector_0c_detune_amount']['observed_gpr'], '68')
        self.assertFalse(self.data['private_firmware_embedded'])


if __name__ == '__main__':
    unittest.main()
