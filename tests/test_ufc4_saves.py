# SPDX-License-Identifier: GPL-2.0-or-later
"""The player's saves: copies, restoring, taking them elsewhere, bringing them from shadPS4 and UFC4 Native."""
import json
import os
import struct
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import ufc4_saves as s
from ufc4_career_cheats import ea_crc64

T = "CUSA14209"


def slot(folder, name="CAREERSAVE0", first="Ana", last="Teste", salt=b""):
    payload = bytes(5) + first.encode().ljust(64, b"\0") + last.encode().ljust(64, b"\0") + b"x" * 20 + salt
    raw = struct.pack("<QQQ", len(payload) + 8, 1, ea_crc64(payload)) + payload
    d = folder / name
    d.mkdir(parents=True, exist_ok=True)
    (d / "DATA").write_bytes(raw)
    (d / "INDEX").write_bytes(b"meta_data".ljust(32, b"\0") + struct.pack("<QQQQQQ", 1, len(raw), 0, len(raw), 0, 0))


def sfo(**values):
    keys, data, rows = b"", b"", b""
    for k, v in values.items():
        rows += struct.pack("<HHIII", len(keys), 0x204, len(v), len(v), len(data))
        keys, data = keys + k.encode() + b"\0", data + v
    head = 20 + len(rows)
    return b"\0PSF" + struct.pack("<IIII", 0x101, head, head + len(keys), len(values)) + rows + keys + data


class Saves(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.saves = s.Saves(self.root / "user", T)

    def name(self):
        return s.check(self.saves.dir)

    def test_copies_only_changes_and_keeps_five(self):
        self.assertIsNone(self.saves.backup())
        slot(self.saves.dir)
        self.assertIsNotNone(self.saves.backup())
        self.assertIsNone(self.saves.backup())
        for i in range(8):
            slot(self.saves.dir, first=f"N{i}")
            self.assertIsNotNone(self.saves.backup())
        self.assertEqual([s.zip_info(p)["fighter"] for p in self.saves.list()], [f"N{i} Teste" for i in (7, 6, 5, 4, 3)])

    def test_damaged_saves_never_push_out_the_last_good_career(self):
        slot(self.saves.dir, first="Boa")
        self.saves.backup()
        for i in range(7):
            (self.saves.dir / "CAREERSAVE0/DATA").write_bytes(b"broken" + bytes([i]))
            self.saves.backup()
        self.assertIn("Boa Teste", [s.zip_info(p)["fighter"] for p in self.saves.list()])
        good = next(p.name for p in self.saves.list() if s.zip_info(p)["good"])
        self.assertEqual(self.saves.restore(good), "Boa Teste")
        bad = next(p.name for p in self.saves.list() if not s.zip_info(p)["good"])
        with self.assertRaises(s.SaveError):  # refused, and the current one stays
            self.saves.restore(bad)
        self.assertEqual(self.name(), "Boa Teste")

    def test_restore_brings_everything_back_and_copies_the_current_first(self):
        slot(self.saves.dir, first="Velha")
        slot(self.saves.dir, "PROFILE")
        before = s.read_folder(self.saves.dir, True)
        first = self.saves.backup().name
        slot(self.saves.dir, first="Nova")
        self.assertEqual(self.saves.restore(first), "Velha Teste")
        self.assertEqual({k: v for k, v in s.read_folder(self.saves.dir, True).items()}, before)
        self.assertEqual(s.zip_info(self.saves.list()[0])["fighter"], "Nova Teste")

    def test_export_and_import_on_another_computer(self):
        slot(self.saves.dir)
        self.saves.add_trophies('{"unlocked": [{"id":3,"user":1,"at":"2026-01-01T00:00:00Z"}]}')
        made = self.saves.export([self.root / "missing", self.root])
        other = s.Saves(self.root / "other", "CUSA14204")
        slot(other.dir, first="Antiga")
        slot(other.dir, "PROFILE")
        slot(other.dir, "CAREERSAVE0.bak", first="Antiga")
        other.add_trophies('{"unlocked": [{"id":5,"user":1,"at":"2026-02-01T00:00:00Z"}]}')
        self.assertEqual(other.bring(made), "Ana Teste")
        self.assertTrue((other.dir / "PROFILE/DATA").is_file())  # not in the file: stays
        self.assertFalse((other.dir / "CAREERSAVE0.bak").exists())  # undoing a cheat must not bring the old career
        self.assertEqual([r["id"] for r in json.loads(other.trophies.read_text())["unlocked"]], [3, 5])
        self.assertEqual(s.zip_info(other.list()[0])["fighter"], "Antiga Teste")
        self.assertEqual([r[0] for r in s.sources(other, [self.root], 1, [])][:1], ["file"])

    def test_shadps4(self):
        for layout in ("home/1000/savedata", "savedata/1", "user/home/1000/savedata"):
            with self.subTest(layout):
                place = self.root / layout.replace("/", "_") / "shadPS4"
                theirs = place / layout / "CUSA14204"
                slot(theirs, first="Sombra")
                (theirs / "CAREERSAVE0/NAME").write_bytes(b"CAREERSAVE0")
                (theirs / "CAREERSAVE0/sce_sys").mkdir()
                (theirs / "CAREERSAVE0/sce_sys/param.sfo").write_bytes(sfo(MAINTITLE=b"Carreira\0", DETAIL=b"abc\0", SAVEDATA_LIST_PARAM=b"\7\0\0\0"))
                (theirs / "CAREERSAVE0/sce_sys/icon0.png").write_bytes(b"png")
                before = s.read_folder(theirs, True)
                found = s.sources(self.saves, [], 2, [(place.parent, 2)])
                self.assertIn(("shadPS4", theirs, "Sombra Teste"), [r[:3] for r in found])
                self.assertEqual(self.saves.bring(theirs), "Sombra Teste")
                param = (self.saves.dir / "CAREERSAVE0.sce_sys/param.bin").read_bytes()
                self.assertEqual((len(param), param[:9], param[256:260], param[1280]), (1328, b"Carreira\0", b"abc\0", 7))
                self.assertFalse((self.saves.dir / "CAREERSAVE0/sce_sys").exists())
                self.assertEqual((self.saves.dir / "CAREERSAVE0.sce_sys/icon0.png").read_bytes(), b"png")
                self.assertEqual(s.read_folder(theirs, True), before)  # theirs is only read

    def test_ufc4_native_and_a_chosen_folder(self):
        program = self.root / "UFC4-Native-Plus-v1.4.1--Linux"
        slot(program / "user/savedata/1" / T, first="Nativo")
        self.assertEqual([r[0] for r in s.sources(self.saves, [], 2, [(self.root, 1)]) if program in r[1].parents], ["UFC4 Native"])
        self.assertEqual(self.saves.bring(program), "Nativo Teste")
        with self.assertRaises(s.SaveError):
            self.saves.bring(self.root / "nada")

    def test_a_replacement_that_fails_leaves_the_current(self):
        slot(self.saves.dir, first="Atual")
        good = s.read_folder(self.saves.dir, True)
        real = Path.rename

        def fail(self, target):
            if self.name.endswith(".new"):
                raise OSError("full")
            return real(self, target)
        with mock.patch.object(Path, "rename", fail), self.assertRaises(OSError):
            self.saves.replace(good)
        self.assertEqual(self.name(), "Atual Teste")
        self.saves.dir.rename(self.saves.dir.with_name(f".{T}.old"))  # switched off between the two renames
        s.Saves(self.root / "user", T)
        self.assertEqual(self.name(), "Atual Teste")

    def test_a_hostile_file_writes_nothing(self):
        slot(self.saves.dir, first="Atual")
        for name in ("save/../../x", "save//etc/x", "save/C:/x", "save/CAREERSAVE0/../../x"):
            path = self.root / f"{s.EXPORT}1.zip"
            with zipfile.ZipFile(path, "w") as z:
                z.writestr("ufc4mons-save.json", "{}")
                z.writestr(name, "x")
            with self.assertRaises(s.SaveError):
                self.saves.bring(path)
        self.assertEqual(self.name(), "Atual Teste")
        self.assertFalse((self.root / "x").exists())

    @unittest.skipUnless(os.environ.get("UFC4_REAL_SAVE"), "UFC4_REAL_SAVE: a title's folder, only read")
    def test_real_save(self):
        self.assertTrue(self.saves.bring(Path(os.environ["UFC4_REAL_SAVE"])))
        self.assertEqual(len(self.saves.list()), 0)
        self.assertIsNotNone(self.saves.backup())
        self.assertIsNotNone(self.saves.export([self.root]))


if __name__ == "__main__":
    unittest.main()
