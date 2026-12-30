import contextlib
import io
import struct
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import ufc4_recipes as recipes

PACKAGED = ROOT / 'launcher/ufc4mons/recipes.bin'


def words(*bodies):
    return struct.pack('<I', recipes.MAGIC) + b''.join(struct.pack(f'<{len(b) + 1}I', len(b), *b) for b in bodies)


def merge(*args):
    with contextlib.redirect_stdout(io.StringIO()):
        recipes.main(*args)


class Recipes(unittest.TestCase):
    def test_merge_keeps_each_once_and_drops_a_cut_end(self):
        a, b = (1, 1, 5, 0, 9, 9, 64, 2, 0, 0, 7), (1, 1, 6, 0, 9, 9, 64, 2, 0, 0, 7)
        with tempfile.TemporaryDirectory() as d:
            d = Path(d)
            (d / 'one').write_bytes(words(a))
            (d / 'two').write_bytes(words(a, b) + struct.pack('<2I', 40, 1))
            merge(d / 'out', d / 'one', d / 'two')
            self.assertEqual(list(recipes.recipes(d / 'out')), [a, b])
            merge(d / 'out', d / 'two')
            self.assertEqual(len(list(recipes.recipes(d / 'out'))), 2)

    def test_same_pipeline_and_cache_list(self):
        a, b, c = ((1, 1, h, 0, 9, 9, 64, 2, 0, 0, 7) for h in (5, 6, 7))
        with tempfile.TemporaryDirectory() as d:
            d = Path(d)
            (d / 'one').write_bytes(words((2, 2, 5, 0, 77, 0), a, b, c))
            merge(d / 'out', d / 'one')
            (d / 'log').write_text('x [recipe] 2 00000000000000aa\n[recipe] 1 00000000000000bb\n[recipe] 0 00000000000000aa\n')
            merge('--same', d / 'log', d / 'out')
            self.assertEqual(list(recipes.recipes(d / 'out')), [a, b])

    def test_shader_code_is_refused(self):
        with tempfile.TemporaryDirectory() as d:
            d = Path(d)
            (d / 'one').write_bytes(words(struct.unpack('<3I', b'....OrbShdr.')))
            with self.assertRaises(SystemExit):
                merge(d / 'out', d / 'one')
            self.assertFalse((d / 'out').exists())

    def test_packaged_file(self):
        data = PACKAGED.read_bytes()
        self.assertNotIn(b'OrbShdr', data)
        bodies = list(recipes.recipes(PACKAGED))
        self.assertGreater(len(bodies), 300)
        for body in bodies:
            hashes, at = recipes.programs(body)
            self.assertTrue(all(h for h in hashes))
            if body[0] == 0:  # its registers: runs up to the end
                while at < len(body):
                    self.assertLessEqual((body[at] & 0xFFFF) + (body[at] >> 16), 0xD000)
                    at += 1 + (body[at] >> 16)
                self.assertEqual(at, len(body))


if __name__ == '__main__':
    unittest.main()
