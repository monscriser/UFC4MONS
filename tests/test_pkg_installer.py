# SPDX-License-Identifier: GPL-2.0-or-later
"""Unit tests for UFC4MONS Module 13 (safe PKG installer, docs/13_PKG_INSTALLER.md)."""
from pathlib import Path
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import ufc4_pkg_installer as pkg  # noqa: E402


def _make_fake_pkg(path: Path, content_id: str, content_type: int, size: int = 512) -> Path:
    buf = bytearray(size)
    buf[0:4] = b"\x7fCNT"
    cid_b = content_id.encode("ascii")[:36]
    buf[0x40 : 0x40 + len(cid_b)] = cid_b
    buf[0x74:0x78] = struct.pack(">I", content_type)
    path.write_bytes(buf)
    return path


class TestPkgInstaller(unittest.TestCase):
    def test_valid_base_update_dlc_ordering(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            p_dlc = _make_fake_pkg(root / "dlc.pkg", "EP0006-CUSA14209_00-DLC0000000000001", 0x1B, 512)
            p_upd = _make_fake_pkg(root / "upd.pkg", "EP0006-CUSA14209_00-UFC4000000000000", 0x1E, 1024)
            p_base = _make_fake_pkg(root / "base.pkg", "EP0006-CUSA14209_00-UFC4000000000000", 0x1A, 2048)
            plan = pkg.plan_installation([p_dlc, p_upd, p_base], root / "install", free_bytes_override=10**7)
            self.assertEqual(plan.title_id, "CUSA14209")
            self.assertEqual([i.role for i in plan.packages], ["base", "update", "dlc"])

    def test_invalid_magic_rejected(self):
        with tempfile.TemporaryDirectory() as td:
            bad = Path(td) / "bad.pkg"
            bad.write_bytes(b"NOPE" + b"\x00" * 512)
            with self.assertRaises(pkg.PkgInstallerError):
                pkg.parse_pkg_header(bad)

    def test_wrong_title_id_and_mixed_regions_rejected(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            other = _make_fake_pkg(root / "other.pkg", "EP0006-CUSA99999_00-OTHERGAME0000000", 0x1A)
            with self.assertRaises(pkg.PkgInstallerError):
                pkg.plan_installation([other], root / "install", free_bytes_override=10**7)

            eu = _make_fake_pkg(root / "eu.pkg", "EP0006-CUSA14209_00-UFC4000000000000", 0x1A)
            us = _make_fake_pkg(root / "us.pkg", "UP0006-CUSA14204_00-UFC4000000000000", 0x1E)
            with self.assertRaises(pkg.PkgInstallerError):
                pkg.plan_installation([eu, us], root / "install", free_bytes_override=10**7)

    def test_insufficient_space_rejected(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            p_base = _make_fake_pkg(root / "base.pkg", "EP0006-CUSA14209_00-UFC4000000000000", 0x1A, 4096)
            with self.assertRaises(pkg.PkgInstallerError):
                pkg.plan_installation([p_base], root / "install", free_bytes_override=100)

    def test_path_traversal_blocked(self):
        with tempfile.TemporaryDirectory() as td:
            dst = Path(td) / "target"
            dst.mkdir()
            for bad in ("../escape.bin", "a/../../escape.bin", "/etc/passwd", "C:\\Windows\\win.ini"):
                with self.assertRaises(pkg.PkgInstallerError):
                    pkg.validate_relative_member(bad, dst)

    def test_transactional_rollback_and_pkg_preservation(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            staging = root / "staging"
            target = root / "target"
            staging.mkdir()
            target.mkdir()
            (target / "existing.bin").write_bytes(b"ORIGINAL")
            (staging / "existing.bin").write_bytes(b"UPDATED")
            (staging / "new_file.bin").write_bytes(b"NEW")
            fake_pkg = _make_fake_pkg(root / "keep.pkg", "EP0006-CUSA14209_00-UFC4000000000000", 0x1A)

            with self.assertRaises(RuntimeError):
                pkg.apply_staged_directory(
                    staging,
                    target,
                    pkg_files_to_delete=[fake_pkg],
                    delete_after_success=True,
                    fail_after_n_files=1,
                )
            # Rollback restored existing.bin, removed partial state, and NEVER deleted fake_pkg
            self.assertEqual((target / "existing.bin").read_bytes(), b"ORIGINAL")
            self.assertFalse((target / "new_file.bin").exists())
            self.assertTrue(fake_pkg.exists())

    def test_commit_with_delete_toggle_off_and_on(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            staging = root / "staging"
            target = root / "target"
            staging.mkdir()
            (staging / "a.bin").write_bytes(b"DATA_A")
            p1 = _make_fake_pkg(root / "p1.pkg", "EP0006-CUSA14209_00-UFC4000000000000", 0x1A)

            res_keep = pkg.apply_staged_directory(
                staging, target, pkg_files_to_delete=[p1], delete_after_success=False
            )
            self.assertEqual(res_keep["committed_files"], 1)
            self.assertTrue(p1.exists())

            res_del = pkg.apply_staged_directory(
                staging, target, pkg_files_to_delete=[p1], delete_after_success=True
            )
            self.assertEqual(len(res_del["deleted_pkgs"]), 1)
            self.assertFalse(p1.exists())

    def test_import_extracted_folder_without_copy(self):
        with tempfile.TemporaryDirectory() as td:
            gdir = Path(td) / "CUSA14209"
            (gdir / "sce_sys").mkdir(parents=True)
            (gdir / "eboot.bin").write_bytes(b"ELF_DATA")
            (gdir / "sce_sys" / "param.sfo").write_bytes(b"SFO_DATA")
            info = pkg.import_extracted_folder(gdir)
            self.assertEqual(info["mode"], "in_place_import")
            self.assertEqual(info["copied_files"], 0)
            self.assertEqual(info["title_id"], "CUSA14209")


if __name__ == "__main__":
    unittest.main()
