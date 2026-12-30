from paths import ROOT
import hashlib
import struct
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import game_check
from test_prepare import fixture


def param_sfo(entries):
    """A minimal param.sfo with UTF-8 string entries."""
    keys = b''.join(k.encode() + b'\0' for k in entries)
    values = [v.encode() + b'\0' for v in entries.values()]
    count = len(entries)
    key_table = 20 + 16 * count
    data_table = key_table + len(keys)
    data = bytearray(struct.pack('<4sIIII', b'\0PSF', 0x101, key_table, data_table, count))
    key_off = data_off = 0
    for key, value in zip(entries, values):
        data += struct.pack('<HHIII', key_off, 0x204, len(value), len(value), data_off)
        key_off += len(key) + 1
        data_off += len(value)
    return bytes(data + keys + b''.join(values))


class GameCheckTests(unittest.TestCase):
    def game(self, title, version, eboot=None):
        path = Path(self.tmp.name)
        (path / 'sce_sys').mkdir(exist_ok=True)
        (path / 'sce_sys/param.sfo').write_bytes(param_sfo({'APP_VER': version, 'TITLE_ID': title}))
        (path / 'eboot.bin').write_bytes(fixture() if eboot is None else eboot)
        return path

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()

    def tearDown(self):
        self.tmp.cleanup()

    def supported(self, game, modules=()):
        """The small test executable, taken for the game's."""
        profile = dict(game_check.SUPPORTED[game_check.SUPPORTED_IMAGE], module_sha256=dict(modules))
        return mock.patch.object(game_check, 'SUPPORTED', {game_check.image_sha256(game): profile})

    def test_both_regions_pass(self):
        for title, region in (('CUSA14209', 'EU'), ('CUSA14204', 'US')):
            game = self.game(title, '28.00')
            with self.subTest(title=title), self.supported(game):
                self.assertIsNone(game_check.problem(game))
                found = game_check.profile(game)
                self.assertEqual((found['title'], found['region'], found['variant']), (title, region, 'ufc4-known'))

    def test_another_executable(self):
        game = self.game('CUSA14209', '28.00')
        self.assertEqual(game_check.problem(game), ('wrong_eboot', 'CUSA14209', '28.00'))
        self.assertIsNone(game_check.profile(game))

    def test_another_version_in_the_metadata(self):
        game = self.game('CUSA14209', '01.00')
        with self.supported(game):
            self.assertEqual(game_check.problem(game), ('wrong_eboot', 'CUSA14209', '01.00'))

    def test_other_title(self):
        game = self.game('CUSA06534', '28.00')  # UFC 3
        self.assertEqual(game_check.problem(game)[0], 'other_title')
        with self.supported(game):
            self.assertEqual(game_check.problem(game)[0], 'other_title')

    def test_modules(self):
        good, other = b'the measured one', b'another'
        digest = hashlib.sha256(good).hexdigest()
        game = self.game('CUSA14204', '28.00')
        with self.supported(game, {'libc.prx': digest}):
            self.assertEqual(game_check.problem(game)[0], 'wrong_modules')  # missing
            (game / 'sce_module').mkdir()
            for data, title, expected in ((good, 'CUSA14204', None), (other, 'CUSA14204', 'wrong_modules')):
                (game / 'sce_module/libc.prx').write_bytes(data)
                self.assertEqual((game_check.problem(game) or [None])[0], expected)
            known = {'libc.prx': {'CUSA14204': hashlib.sha256(other).hexdigest()}}  # the other region's library
            with mock.patch.object(game_check, 'KNOWN_MODULES', known):
                self.assertIsNone(game_check.problem(game))

    def test_unreadable_executable(self):
        self.assertEqual(game_check.problem(self.game('CUSA14209', '28.00', b'junk'))[0], 'unreadable')

    def test_every_problem_is_explained(self):
        for kind in ('wrong_modules', 'wrong_eboot', 'other_title', 'unreadable'):
            self.assertIn('CUSA14209', game_check.explain(kind, 'CUSA14209', '01.00'))


if __name__ == '__main__':
    unittest.main()
