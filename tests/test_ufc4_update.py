# SPDX-License-Identifier: GPL-2.0-or-later
"""The updater: a good package, damaged ones, one cut short, no space, and going back."""
import hashlib
import json
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import ufc4_update as u


def package(path, build, files, platform=u.PLATFORM, damage=None, extra=None):
    listed = {n: hashlib.sha256(b).hexdigest() for n, b in files.items()}
    release = {'name': 'UFC4MONS', 'platform': platform, 'build': build, 'revision': f'r{build}', 'files': listed}
    with zipfile.ZipFile(path, 'w') as z:
        z.writestr('UFC4MONS/data/release.json', json.dumps(release))
        for n, b in files.items():
            z.writestr('UFC4MONS/' + n, b'damaged' if n == damage else b)
        for n, b in (extra or {}).items():
            z.writestr(n, b)
    return release


class Update(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name) / 'UFC4MONS'
        (self.root / 'data').mkdir(parents=True)
        self.old = {'launcher.exe': b'launcher 1', 'data/a.txt': b'a 1', 'data/gone.txt': b'gone'}
        for n, b in self.old.items():
            (self.root / n).write_bytes(b)
        (self.root / 'data/release.json').write_text(json.dumps(
            {'name': 'UFC4MONS', 'build': 1, 'files': {n: hashlib.sha256(b).hexdigest() for n, b in self.old.items()}}))
        (self.root / 'save.dat').write_bytes(b'the player\'s own')
        self.zip = Path(self.temp.name) / f'UFC4MONS-{u.PLATFORM.capitalize()}.zip'
        self.new = {'launcher.exe': b'launcher 2', 'data/a.txt': b'a 1', 'data/new/b.txt': b'b'}

    def tearDown(self):
        self.temp.cleanup()

    def state(self):
        return {p.relative_to(self.root).as_posix(): p.read_bytes() for p in self.root.rglob('*')
                if p.is_file() and u.WORK not in p.parts}

    def test_install_and_back(self):
        before = self.state()
        release = package(self.zip, 2, self.new)
        self.assertEqual(u.find(self.root, [self.zip.parent])['build'], 2)
        u.install(self.zip, self.root)
        self.assertEqual(self.state(), {**self.new, 'data/release.json': json.dumps(release).encode(), 'save.dat': b'the player\'s own'})
        self.assertIsNone(u.find(self.root, [self.zip.parent]))
        with self.assertRaises(u.Refused):  # the same one again
            u.install(self.zip, self.root)
        u.rollback(self.root)
        self.assertEqual(self.state(), before)
        with self.assertRaises(u.Refused):
            u.rollback(self.root)

    def refused(self, **how):
        before = self.state()
        with self.assertRaises(u.Refused):
            u.install(self.zip, self.root, **how)
        self.assertEqual(self.state(), before)

    def test_bad_packages_change_nothing(self):
        package(self.zip, 2, self.new, damage='data/new/b.txt')
        self.refused()
        package(self.zip, 1, self.new)
        self.refused()
        package(self.zip, 2, self.new, platform='other')
        self.refused()
        package(self.zip, 2, {**self.new, '../out.txt': b'x'})
        self.refused()
        self.zip.write_bytes(b'not a zip')
        self.refused()
        self.assertFalse((self.root.parent / 'out.txt').exists())

    def test_no_space(self):
        package(self.zip, 2, self.new)
        with mock.patch.object(u.shutil, 'disk_usage', return_value=mock.Mock(free=10)):
            self.refused()

    def test_new_version_that_does_not_start(self):
        package(self.zip, 2, self.new)
        self.refused(program='launcher.exe')

    def test_failure_and_power_loss_midway(self):
        package(self.zip, 2, self.new)
        before, real, calls = self.state(), u.put, []

        def fail(staged, place):
            calls.append(place)
            if len(calls) == 2:
                raise OSError('disk')
            real(staged, place)
        with mock.patch.object(u, 'put', fail), self.assertRaises(OSError):
            u.install(self.zip, self.root)
        self.assertEqual(self.state(), before)
        calls.clear()
        with mock.patch.object(u, 'put', fail), mock.patch.object(u, 'undo'), self.assertRaises(OSError):
            u.install(self.zip, self.root)  # nothing undone: as when the computer goes off
        self.assertNotEqual(self.state(), before)
        with mock.patch.object(sys, 'argv', ['u', 'recover', str(self.root)]):
            u.main()
        self.assertEqual(self.state(), before)
        self.assertIn('desfeita', (self.root / u.WORK / 'message.txt').read_text(encoding='utf-8'))


if __name__ == '__main__':
    unittest.main()
