# SPDX-License-Identifier: GPL-2.0-or-later
"""The error report: complete, and without the player's name, folders or address."""
import contextlib
import io
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import ufc4_error_report as r


class Report(unittest.TestCase):
    def test_nothing_personal(self):
        with tempfile.TemporaryDirectory() as d, mock.patch.dict("os.environ", {"USERNAME": "Fulano", "USER": "fulano"}), \
                mock.patch.object(r.platform, "node", lambda: "PC-DO-FULANO"):
            root = Path(d)
            log = root / "runtime.log"
            log.write_text(f"start {Path.home()}/x PC-DO-FULANO\nC:\\Users\\Outra Pessoa\\a /home/beltrano/b fulano a@b.com\nfulanowski\nSTOP: x\n", encoding="utf-8")
            (root / "c.ini").write_text("fps_limit=60\nplayer_name=Fulano da Silva\n", encoding="utf-8")
            with contextlib.redirect_stdout(io.TextIOWrapper(io.BytesIO())):
                self.assertEqual(r.main([str(log), "139", "abc", str(root / "c.ini"), str(root / "missing"), d]), 0)
            with zipfile.ZipFile(next(root.glob("UFC4MONS-erro-*.zip"))) as z:
                text = {n: z.read(n).decode() for n in z.namelist()}
            everything = "\n".join(text.values())
            for word in ("Outra", "beltrano", "Silva", "a@b.com", "PC-DO", str(Path.home()), " fulano"):
                self.assertNotIn(word, everything)
            self.assertIn("STOP: x", text["log.txt"])
            self.assertIn("fulanowski", text["log.txt"])
            self.assertIn("fps_limit=60", text["options.txt"])
            self.assertIn("exit code: 139", text["info.txt"])
            if sys.platform == "linux":
                self.assertIn("MemTotal", text["info.txt"])

    def test_a_long_log_keeps_both_ends(self):
        with tempfile.TemporaryDirectory() as d:
            log = Path(d) / "l"
            log.write_bytes(b"FIRST\n" + b"x\n" * 4_000_000 + b"LAST\n")
            text = r.read(log)
            self.assertTrue(text.startswith("FIRST") and text.endswith("LAST\n") and len(text) < 6 << 20)


if __name__ == "__main__":
    unittest.main()
