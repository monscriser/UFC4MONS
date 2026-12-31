# SPDX-License-Identifier: GPL-2.0-or-later
"""recomplauncher.json against the code, and the launcher run the way RecompLauncher runs it.

    python tests/test_recomplauncher.py [LAUNCHER GAME_FOLDER]    with both: the setup step too (Windows or Linux)
"""
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
LAUNCHER, GAME = (sys.argv.pop(1), sys.argv.pop(1)) if len(sys.argv) > 2 and Path(sys.argv[1]).is_file() else (None, None)


class Manifest(unittest.TestCase):
    def setUp(self):
        self.m = json.loads((ROOT / 'recomplauncher.json').read_text(encoding='utf-8'))
        self.launcher = (ROOT / 'launcher/ufc4mons/ufc4mons_config.h').read_text(encoding='utf-8')
        self.game = (ROOT / 'gpu/shim/bbport_settings.cpp').read_text(encoding='utf-8')

    def test_every_setting_is_read_by_the_program(self):
        for s in self.m['settings']:
            for choice in s['choices']:
                self.assertEqual(set(choice['set']), set(s['defaults']), s['id'])
                for key in choice['set']:
                    if s.get('in') == 'game':
                        self.assertTrue(f'key == "{key}"' in self.game or f'ReadGameSetting("{key}"' in self.launcher + (ROOT / 'launcher/ufc4mons/ufc4mons_launcher.cpp').read_text(encoding='utf-8'), key)
                    else:
                        self.assertIn(f'k == "{key}"', self.launcher)
            self.assertIn(s['defaults'], [c['set'] for c in s['choices']], s['id'])

    def test_defaults_are_the_programs(self):
        for s in self.m['settings']:
            for key, value in s['defaults'].items():
                if s.get('in') == 'game':
                    continue
                found = re.search(rf'\b(?:bool|int) {key} = (\w+);', self.launcher).group(1)
                self.assertEqual(value, {'true': '1', 'false': '0', 'kLangAuto': '-1'}.get(found, found), key)

    def test_exit_codes(self):
        for name, code in re.findall(r'(kExit\w+) = (\d{2,})', self.launcher):
            self.assertIn(code, self.m['exit_codes'], name)

    def test_only_its_own_folder(self):
        self.assertFalse(re.search(r'\{(documents|local|config|appdata|home)\}|\.\.', json.dumps(self.m)))

    def test_achievements_list(self):
        listed = json.loads((ROOT / 'packaging/recomplauncher/achievements.json').read_text(encoding='utf-8'))['achievements']
        self.assertEqual([a['event'] for a in listed], [f'trophy_{i:02d}' for i in range(1, 26)])
        self.assertTrue(all(a['points'] in (5, 10, 25, 50) for a in listed))


@unittest.skipUnless(LAUNCHER, 'no launcher given')
class SetupStep(unittest.TestCase):
    def run_step(self, data, game):
        env = {**os.environ, 'RECOMPLAUNCHER': '1', 'RECOMPLAUNCHER_DATA': data}
        r = subprocess.run([LAUNCHER, '--prepare', '--game', game], env=env, cwd=Path(LAUNCHER).parent, stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, encoding='utf-8', timeout=170)
        return r.returncode, r.stdout.strip().splitlines()

    def test_setup(self):
        with tempfile.TemporaryDirectory(dir=os.environ.get('RL_TEST_DIR')) as data:
            code, out = self.run_step(data, GAME)
            self.assertEqual((code, out[-1]), (0, 'progress 1 Ready to play'), out)
            self.assertTrue((Path(data) / 'prepared.ok').is_file())
            code, out = self.run_step(data, GAME)  # after each update
            self.assertEqual((code, out), (0, ['progress 0.01 Checking your copy', 'progress 1 Already built']))

    def test_wrong_folders(self):
        with tempfile.TemporaryDirectory() as data, tempfile.TemporaryDirectory() as other:
            for _ in range(2):  # empty; then another game's
                code, out = self.run_step(data, other)
                self.assertNotEqual(code, 0)
                self.assertTrue(out[-1].startswith('wrong-input game '), out)
                (Path(other) / 'eboot.bin').write_bytes(b'x')
            self.assertFalse((Path(data) / 'prepared.ok').exists())


if __name__ == '__main__':
    unittest.main()
