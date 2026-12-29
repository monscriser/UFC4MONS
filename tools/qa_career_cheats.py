#!/usr/bin/env python3
"""Checks career-save cheats in the real game: copies the player's save, edits the copy, opens the
career by recognising each screen (no fixed timings) and saves what the game shows.

    tools/qa_career_cheats.py --money 5000000 --evo 500 --keys r3 cross
    tools/qa_career_cheats.py --patch 17fe28d=004c4b40        # raw bytes in the career database

The real save is only read. Results (screen.png, hud.png) go to teste_app/qa/<tag>/, never to Git.
"""
import argparse
import io
import os
import shutil
import signal
import struct
import subprocess
import sys
import time
import zlib
from dataclasses import replace
from pathlib import Path

from PIL import Image

HERE = Path(__file__).resolve().parent
WORK = HERE.parent.parent
sys.path.insert(0, str(HERE))
import ufc4_career_cheats as cheats  # noqa: E402

REAL = Path.home() / ".local/share/UFC4MONS/user/savedata/1/CUSA14209"
HOME = WORK / "teste_app"  # XDG_DATA_HOME of the tests


def near(im, x, y, rgb, tol=45, r=3):
    """Whether a pixel around (x, y) of the 960x540 screen has this colour."""
    return any(all(abs(a - b) <= tol for a, b in zip(im.getpixel((x + dx, y + dy)), rgb))
               for dx in range(-r, r + 1) for dy in range(-r, r + 1))


LIME = (225, 245, 30)


def ocr(im, box, digits=False):
    """Text in a box of the 1920x1080 screen (light letters on dark)."""
    part = im.crop(box).convert("L").point(lambda v: 0 if v > 130 else 255).resize(
        ((box[2] - box[0]) * 2, (box[3] - box[1]) * 2))
    cmd = ["tesseract", "-", "-", "--psm", "7"]
    if digits:
        cmd += ["-c", "tessedit_char_whitelist=0123456789.,M"]
    data = io.BytesIO()
    part.save(data, "PNG")
    done = subprocess.run(cmd, input=data.getvalue(), capture_output=True)
    return done.stdout.decode("utf-8", "ignore").strip().upper()


def screen_of(full):
    im = full.resize((960, 540))
    if near(im, 400, 430, LIME) and near(im, 555, 430, LIME):
        return "notice"
    label = ocr(full, (1500, 995, 1756, 1040)).replace(" ", "")
    if "CARREIRA" in label:
        return "slots"
    if "CENTRAL" in label:
        return "career"
    if "INICIAL" in label:
        lit = sum(near(im, x, 172, LIME, 60, 1) for x in range(120, 236, 8))
        return "menu_fight" if lit >= 3 else "menu_other"
    if "CORNER" in label or "AGORA" in label:
        return "wrong"
    if "QUALQUER" in ocr(full, (1280, 635, 1760, 690)).replace(" ", ""):
        return "title"
    return "?"


#: The numbers at the top of the career screens.
HUD = {"evo": (1395, 45, 1470, 85), "money": (1530, 45, 1595, 85), "weeks": (1652, 45, 1692, 85),
       "fans": (1750, 45, 1812, 85)}

#: What to press on each screen on the way to the career.
NEXT = {"title": "cross", "notice": "cross", "wrong": "circle", "menu_fight": "down",
        "menu_other": "cross", "slots": "cross"}


class Game:
    def __init__(self, out: Path):
        self.out = out
        self.pad = out / "pad.txt"
        self.pad.write_bytes(b"")
        env = dict(os.environ, XDG_DATA_HOME=str(HOME), BB_PAD_FILE=str(self.pad),
                   BB_DUMP_DIR=str(out), BB_PRESENT_DUMP_TRIGGER=str(out / "snap"))
        self.proc = subprocess.Popen([os.environ.get("UFC4MONS_APP", str(WORK / "release/UFC4MONS.AppImage")), "--play"], env=env,
                                     stdout=open(out / "launcher.log", "w"),
                                     stderr=subprocess.STDOUT, start_new_session=True)

    def shot(self):
        for old in self.out.glob("f*_present_*"):
            old.unlink()
        (self.out / "snap").touch()
        end = time.time() + 6
        while time.time() < end and self.proc.poll() is None:
            for raw in self.out.glob("f*_present_*_bgra.raw"):
                w, h = map(int, raw.name.split("_present_")[1].split("_")[0].split("x"))
                if raw.stat().st_size >= w * h * 4:
                    data = raw.read_bytes()[:w * h * 4]
                    raw.unlink()
                    return Image.frombytes("RGBA", (w, h), data, "raw", "BGRA").convert("RGB")
            time.sleep(0.1)
        return None

    def press(self, token):
        self.pad.write_bytes(token.encode())
        time.sleep(0.18)
        self.pad.write_bytes(b"")

    def close(self):
        if self.proc.poll() is not None:
            return
        os.killpg(self.proc.pid, signal.SIGTERM)
        try:
            self.proc.wait(10)
        except subprocess.TimeoutExpired:
            os.killpg(self.proc.pid, signal.SIGKILL)


def patch_database(slot: Path, patches):
    entries = cheats._parse_index_and_data(slot)
    for i, entry in enumerate(entries):
        if entry.name != "fran_tk_active_data":
            continue
        raw = entry.raw_bytes
        db = bytearray(zlib.decompress(raw[32:]))
        for offset, new in patches:
            print(f"{offset:#x}: {db[offset:offset + len(new)].hex()} -> {new.hex()}")
            db[offset:offset + len(new)] = new
        payload = raw[24:32] + zlib.compress(bytes(db), 6)
        entries[i] = replace(entry, raw_bytes=struct.pack("<I", len(payload) + 8) + raw[4:16] +
                             struct.pack("<Q", cheats.ea_crc64(payload)) + payload)
    cheats._write_index_and_data_atomic(slot, entries)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--tag", default="run")
    ap.add_argument("--money", type=int)
    ap.add_argument("--evo", type=int)
    ap.add_argument("--max-ratings", action="store_true")
    ap.add_argument("--patch", nargs="*", default=[], metavar="OFFSET=HEX")
    ap.add_argument("--keys", nargs="*", default=[], help="buttons to press once in the career")
    ap.add_argument("--max-wall", type=int, default=100)
    a = ap.parse_args()
    if subprocess.run(["pgrep", "-f", "sacredfire-game .*boot-linked"], capture_output=True).returncode == 0:
        raise SystemExit("The game is already open.")

    base = HOME / "UFC4MONS"
    dst = base / "user/savedata/1/CUSA14209"
    if dst.exists():
        shutil.rmtree(dst)
    shutil.copytree(REAL, dst)
    if not (base / "ufc4mons_config.ini").exists():
        text = (Path.home() / ".local/share/UFC4MONS/ufc4mons_config.ini").read_text()
        (base / "ufc4mons_config.ini").write_text(text.replace("fullscreen=1", "fullscreen=0"))
    slot = dst / "CAREERSAVE0"
    if a.patch:
        patch_database(slot, [(int(p.split("=")[0], 16), bytes.fromhex(p.split("=")[1])) for p in a.patch])
    edits = {k: v for k, v in (("set_money", a.money), ("set_evo_points", a.evo)) if v is not None}
    if a.max_ratings:
        edits["max_ratings"] = True
    if edits:
        cheats.apply_career_cheat(slot, offline_confirmed=True, **edits)

    out = HOME / "qa" / a.tag
    shutil.rmtree(out, ignore_errors=True)
    out.mkdir(parents=True)
    game, t0, last, seen = Game(out), time.time(), None, []
    try:
        im = None
        while time.time() - t0 < a.max_wall:
            if game.proc.poll() is not None:
                raise SystemExit(f"The game closed; screens: {seen}")
            time.sleep(0.7)
            im = game.shot() or im
            if im is None:
                continue
            now = screen_of(im)
            if now == last and now != "?":  # stable: seen twice in a row
                seen.append(f"{time.time() - t0:.0f}s {now}")
                if now == "career":
                    break
                game.press(NEXT[now])
                last = None
                time.sleep(0.8)
            else:
                last = now
        for key in a.keys:
            game.press(key)
            time.sleep(1.8)
        im = game.shot() or im
        if im is None:
            raise SystemExit("No picture from the game.")
        im.save(out / "full.png")
        im.resize((960, 540)).save(out / "screen.png")
        im.crop((1380, 40, 1840, 105)).save(out / "hud.png")
        hud = {k: ocr(im, box, True) for k, box in HUD.items()}
        print("shown:", hud)
        print("screens:", ", ".join(seen))
        print("PASS" if last == "career" else "FAIL: the career did not open", out)
        return 0 if last == "career" else 1
    finally:
        game.close()


if __name__ == "__main__":
    sys.exit(main())
