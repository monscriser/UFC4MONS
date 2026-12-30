"""The EU and the US disc of UFC 4 28.00: one executable, two libc.prx (no game files needed)."""
import hashlib
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts'))
import game_check


class Regions(unittest.TestCase):
    def check(self, title, libc, version='28.00', image=game_check.SUPPORTED_IMAGE):
        with tempfile.TemporaryDirectory() as folder:
            modules = Path(folder) / 'sce_module'
            modules.mkdir()
            (modules / 'libc.prx').write_bytes(libc)
            (modules / 'libSceFios2.prx').write_bytes(b'fios')
            expected = {'libc.prx': hashlib.sha256(b'eu').hexdigest(), 'libSceFios2.prx': hashlib.sha256(b'fios').hexdigest()}
            with mock.patch.dict(game_check.SUPPORTED[game_check.SUPPORTED_IMAGE], module_sha256=expected), \
                 mock.patch.dict(game_check.KNOWN_MODULES, {'libc.prx': {'CUSA14204': hashlib.sha256(b'us').hexdigest()}}), \
                 mock.patch.object(game_check, 'sfo_info', return_value={'TITLE_ID': title, 'APP_VER': version}):
                return game_check.problem(folder, image), game_check.profile(folder, image)

    def test_both_regions(self):
        for title, libc, region in (('CUSA14209', b'eu', 'EU'), ('CUSA14204', b'us', 'US'), ('CUSA14204', b'eu', 'US')):
            problem, profile = self.check(title, libc)
            self.assertIsNone(problem)
            self.assertEqual((profile['title'], profile['region']), (title, region))

    def test_refused(self):
        self.assertEqual(self.check('CUSA14209', b'us')[0][0], 'wrong_modules')
        self.assertEqual(self.check('CUSA14204', b'other')[0][0], 'wrong_modules')
        self.assertEqual(self.check('CUSA00001', b'eu')[0][0], 'other_title')
        self.assertEqual(self.check('CUSA14204', b'us', version='01.00')[0][0], 'wrong_eboot')


if __name__ == '__main__':
    unittest.main()
