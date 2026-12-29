#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Unit tests for UFC4MONS Module 15 (Career cheats guard) and Module 23 (Release scanner)."""
from pathlib import Path
import struct
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import release_scanner  # noqa: E402
import ufc4_career_cheats  # noqa: E402


class TestCareerCheatsGuard(unittest.TestCase):
    def _make_fake_slot(self, base: Path, title: str = "CUSA14209") -> Path:
        slot = base / title / "EXTRADATA0"
        slot.mkdir(parents=True)
        (slot / "INDEX").write_bytes(b"__SaveloadVer\x00" + b"\x00" * 66 + b"ExtData_1\x00" + b"\x00" * 70)
        hdr = struct.pack("<IIQQ", 32, 8, 0x18F5A695B78ED800, 0x96E60A0760E09530)
        (slot / "DATA").write_bytes(hdr + b"chunklz4\x00\x00\x00\x02" + b"\x00" * 20)
        return slot

    def test_inspect_and_backup_restore(self):
        with tempfile.TemporaryDirectory() as td:
            slot = self._make_fake_slot(Path(td))
            info = ufc4_career_cheats.inspect_slot(slot)
            self.assertEqual(info.title_id, "CUSA14209")
            self.assertTrue(info.has_chunklz4)
            self.assertTrue(info.has_integrity_hash)
            self.assertFalse(info.write_supported)
            bak = ufc4_career_cheats.backup_slot(slot)
            self.assertTrue((bak / "DATA").is_file())
            (slot / "DATA").write_bytes(b"corrupted")
            ufc4_career_cheats.restore_slot(slot)
            self.assertIn(b"chunklz4", (slot / "DATA").read_bytes())

    def test_blocks_online_and_unverified_write(self):
        with tempfile.TemporaryDirectory() as td:
            slot = self._make_fake_slot(Path(td))
            with self.assertRaises(ufc4_career_cheats.CareerSaveError):
                ufc4_career_cheats.apply_career_cheat(slot, offline_confirmed=False, evo_points=100)
            with self.assertRaises(ufc4_career_cheats.CareerSaveError):
                ufc4_career_cheats.apply_career_cheat(slot, offline_confirmed=True, evo_points=100)

    def test_blocks_unknown_title(self):
        with tempfile.TemporaryDirectory() as td:
            slot = self._make_fake_slot(Path(td), title="CUSA99999")
            with self.assertRaises(ufc4_career_cheats.CareerSaveError):
                ufc4_career_cheats.inspect_slot(slot)


class TestReleaseScanner(unittest.TestCase):
    def test_clean_and_dirty_dirs(self):
        with tempfile.TemporaryDirectory() as td:
            p = Path(td)
            (p / "readme.txt").write_text("UFC4MONS clean release\n", encoding="utf-8")
            self.assertEqual(release_scanner.scan_tree(p), [])
            (p / "eboot.bin").write_bytes(b"ELF")
            (p / "leak.ini").write_text("path=/home/someone/secret\n", encoding="utf-8")
            v = release_scanner.scan_tree(p)
            self.assertEqual(len(v), 2)


if __name__ == "__main__":
    unittest.main()
