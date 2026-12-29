#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Unit tests for UFC4MONS Module 15 (Career cheats CRC-64 editor) and Module 23 (Release scanner)."""
from pathlib import Path
import struct
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

import release_scanner  # noqa: E402
import ufc4_career_cheats  # noqa: E402


class TestCareerCheatsEditor(unittest.TestCase):
    def _make_fake_career_slot(self, base: Path, title: str = "CUSA14209") -> Path:
        slot = base / title / "CAREERSAVE0"
        slot.mkdir(parents=True)
        # Build career_fighter_data with valid inner header + EA CRC-64/WE
        jbytes = b'{"AvailableRatingCash":2850,"Rating_PunchPower":80,"Wins":3,"Losses":0}\n'
        tail = b"TAILBLOB"
        inner_hdr = bytearray(80)
        struct.pack_into("<Q", inner_hdr, 0, 2)
        struct.pack_into("<Q", inner_hdr, 8, len(jbytes) + 8)
        struct.pack_into("<Q", inner_hdr, 24, len(tail))
        struct.pack_into("<Q", inner_hdr, 72, len(jbytes))
        payload = bytes(inner_hdr) + jbytes + tail
        crc = ufc4_career_cheats.ea_crc64(payload)
        cfd_raw = struct.pack("<QQQ", len(payload) + 8, 0x18F49F286035BE00, crc) + payload

        # Build __ContainerVersion (4 bytes = 13 -> known CRC 0xc4c5a6e8fa7c386f)
        cv_payload = struct.pack("<I", 13)
        cv_crc = ufc4_career_cheats.ea_crc64(cv_payload)
        self.assertEqual(cv_crc, 0xC4C5A6E8FA7C386F)
        cv_raw = struct.pack("<QQQ", len(cv_payload) + 8, 0x18F49F286035BE00, cv_crc) + cv_payload

        db = bytearray(b"FrTk" + bytes(60))
        for field, value in (("evo", 5 | 3 << 14), ("money", 189800)):
            name, words, fields, index = ufc4_career_cheats.DB_FIELDS[field]
            db += name.ljust(188, b"\0")
            size = 32 + 4 * fields + 4 * words
            db += struct.pack(">8I", 0x42534654, size, size, words, 1, fields, fields + 8, 1)
            db += bytes(4 * fields)
            record = [0] * words
            record[index] = value
            db += struct.pack(f">{words}I", *record)
        db_raw = ufc4_career_cheats._pack_database(
            bytes(4) + struct.pack("<I", 8) + bytes(16) + struct.pack("<II", 2, 0x5E), bytes(db))

        entries = [
            ufc4_career_cheats.IndexEntry("fran_tk_active_data", b"fran_tk_active_data".ljust(32, b"\x00"), [], db_raw),
            ufc4_career_cheats.IndexEntry("__ContainerVersion", b"__ContainerVersion".ljust(32, b"\x00"), [], cv_raw),
            ufc4_career_cheats.IndexEntry("career_fighter_data", b"career_fighter_data".ljust(32, b"\x00"), [], cfd_raw),
        ]
        ufc4_career_cheats._write_index_and_data_atomic(slot, entries)
        return slot

    def test_crc64_known_vector(self):
        self.assertEqual(ufc4_career_cheats.ea_crc64(b"\x0d\x00\x00\x00"), 0xC4C5A6E8FA7C386F)

    def test_edit_evo_and_restore(self):
        with tempfile.TemporaryDirectory() as td:
            slot = self._make_fake_career_slot(Path(td))
            info = ufc4_career_cheats.inspect_slot(slot)
            self.assertEqual(info.evo_points, 5)
            self.assertEqual(info.money, 189800)
            self.assertTrue(info.write_supported)

            res = ufc4_career_cheats.apply_career_cheat(
                slot, offline_confirmed=True, set_evo_points=9000, max_ratings=True
            )
            self.assertEqual(res["new_evo_points"], 9000)
            self.assertEqual(res["crc_verified"], "3/3")

            after = ufc4_career_cheats.inspect_slot(slot)
            self.assertEqual(after.evo_points, 9000)

            # A second cheat must not replace the backup of the save without cheats.
            ufc4_career_cheats.apply_career_cheat(slot, offline_confirmed=True, set_money=50_000_000)
            both = ufc4_career_cheats.inspect_slot(slot)
            self.assertEqual((both.evo_points, both.money), (9000, 50_000_000))
            db = next(ufc4_career_cheats._open_database(e.raw_bytes)
                      for e in ufc4_career_cheats._parse_index_and_data(slot) if e.name == "fran_tk_active_data")
            word = struct.unpack_from(">I", db, ufc4_career_cheats._field_offset(db, "evo"))[0]
            self.assertEqual(word >> 14, 3)  # the field beside it is untouched

            ufc4_career_cheats.restore_slot(slot)
            restored = ufc4_career_cheats.inspect_slot(slot)
            self.assertEqual(restored.evo_points, 5)
            self.assertEqual(restored.money, 189800)

    def test_blocks_online_and_bounds(self):
        with tempfile.TemporaryDirectory() as td:
            slot = self._make_fake_career_slot(Path(td))
            with self.assertRaises(ufc4_career_cheats.CareerSaveError):
                ufc4_career_cheats.apply_career_cheat(slot, offline_confirmed=False, set_evo_points=5000)
            with self.assertRaises(ufc4_career_cheats.CareerSaveError):
                ufc4_career_cheats.apply_career_cheat(slot, offline_confirmed=True, set_evo_points=500000)
            with self.assertRaises(ufc4_career_cheats.CareerSaveError):
                ufc4_career_cheats.apply_career_cheat(slot, offline_confirmed=True, set_money=-1)

    def test_blocks_unknown_title(self):
        with tempfile.TemporaryDirectory() as td:
            slot = self._make_fake_career_slot(Path(td), title="CUSA99999")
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
