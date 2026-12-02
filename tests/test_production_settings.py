import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts'))
from production_settings import DEFAULT_FILE, settings


class ProductionSettings(unittest.TestCase):
    def test_defaults_and_independent_preview(self):
        prod = settings(DEFAULT_FILE, 'production', False)
        preview = settings(DEFAULT_FILE, 'preview', True)
        self.assertEqual((prod['mainPort'], prod['roomsPort']), (8001, 8074))
        self.assertEqual((preview['mainPort'], preview['roomsPort']), (8016, 8081))
        self.assertFalse(prod['diagnostics'])
        self.assertTrue(preview['diagnostics'])

    def test_custom_and_duplicate_ports(self):
        config = json.loads(DEFAULT_FILE.read_text())
        with tempfile.TemporaryDirectory() as work:
            file = Path(work) / 'ports.json'
            config['preview']['roomsPort'] = 8118
            file.write_text(json.dumps(config))
            self.assertEqual(settings(file, 'preview', False)['roomsPort'], 8118)
            config['preview']['roomsPort'] = config['production']['roomsPort']
            file.write_text(json.dumps(config))
            with self.assertRaisesRegex(ValueError, 'separate ports'):
                settings(file, 'preview', False)

    def test_invalid_boolean_port_and_turn_overlap(self):
        config = json.loads(DEFAULT_FILE.read_text())
        with tempfile.TemporaryDirectory() as work:
            file = Path(work) / 'ports.json'
            config['preview']['roomsPort'] = True
            file.write_text(json.dumps(config))
            with self.assertRaisesRegex(ValueError, 'integers'):
                settings(file, 'preview', False)
            config['preview']['roomsPort'] = 8118
            config['lanVoice']['httpsPort'] = config['lanVoice']['relayStart']
            file.write_text(json.dumps(config))
            with self.assertRaisesRegex(ValueError, 'TURN range'):
                settings(file, 'preview', False)


if __name__ == '__main__':
    unittest.main()
