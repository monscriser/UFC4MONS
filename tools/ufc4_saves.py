#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""The player's saves: automatic copies, one file to take to another computer, and saves of other programs.

usage: ufc4_saves.py USER_DIR TITLE backup            copy the saves if they changed since the last copy
                                    list              the copies, newest first (a changed save is copied first)
                                    restore NAME      go back to a copy
                                    export DIR...     one .zip in the first folder that can be written
                                    sources DIR...    saves found in shadPS4, UFC4 Native and exported files
                                    import PATH       one of the sources, or a folder chosen by the player

What is replaced is copied first. Nothing outside USER_DIR changes, except the file `export` makes. The answers
are lines of fields separated by tabs, for the launcher; an error is ERROR, a code and the detail.
"""
import datetime
import hashlib
import io
import json
import os
import re
import shutil
import struct
import sys
import time
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from ufc4_career_cheats import CareerSaveError, _parse_index_and_data, ea_crc64  # noqa: E402

KEEP = 5
TITLES = ("CUSA14209", "CUSA14204")
SLOT = re.compile(r"[A-Z][A-Z0-9_]{0,30}")
CAREER = "CAREERSAVE0"
COPY = re.compile(r"save-(\d{8}-\d{6})-(\d{3})\.zip")
EXPORT = "UFC4MONS-save-"
LIMIT = 256 << 20  # no real save comes near; a damaged .zip must not fill the disk
SKIP = {"node_modules", "windows", "program files", "program files (x86)", "$recycle.bin", "system volume information",
        "steamapps", "proc", "sys", "dev", "cache", "shader", "app0", "image0"}


class SaveError(Exception):
    def __init__(self, code, detail=""):
        super().__init__(code)
        self.code, self.detail = code, str(detail)


def say(*fields):
    print("\t".join(str(f).replace("\t", " ").replace("\n", " ") for f in fields))


# --- a set of saves in memory: {"CAREERSAVE0/DATA": bytes, "CAREERSAVE0.sce_sys/param.bin": bytes, ...} ---

def slots_of(files):
    names = {n.split("/")[0] for n in files}
    return sorted(s for s in names if SLOT.fullmatch(s) and {f"{s}/DATA", f"{s}/INDEX"} <= files.keys())


def param_from_sfo(sfo):
    """shadPS4 keeps the console's param.sfo; this runtime keeps the same fields as OrbisSaveDataParam."""
    values = {}
    if sfo[:4] == b"\0PSF":
        keys, data, count = struct.unpack_from("<III", sfo, 8)
        for i in range(min(count, 64)):
            key, _, size, _, at = struct.unpack_from("<HHIII", sfo, 20 + 16 * i)
            name = sfo[keys + key:sfo.index(b"\0", keys + key)].decode("ascii", "replace")
            values[name] = sfo[data + at:data + at + size]
    text = lambda name, size: values.get(name, b"")[:size - 1].ljust(size, b"\0")
    return (text("MAINTITLE", 128) + text("SUBTITLE", 128) + text("DETAIL", 1024)
            + values.get("SAVEDATA_LIST_PARAM", b"")[:4].ljust(4, b"\0") + bytes(4)
            + struct.pack("<q", int(time.time())) + bytes(32))


def read_folder(title_dir, everything=False):
    """The saves of a title's folder, of this runtime, UFC4 Native or shadPS4. `everything`: as they are, for a copy."""
    files, size = {}, 0
    for path in sorted(title_dir.rglob("*")):
        name = path.relative_to(title_dir).as_posix()
        top = name.split("/")[0]
        if path.is_symlink() or not path.is_file() or name.endswith((".tmp", ".bbtmp")):
            continue
        if not everything and not SLOT.fullmatch(top.removesuffix(".sce_sys")):
            continue
        size += path.stat().st_size
        if size > LIMIT:
            raise SaveError("bad", title_dir)
        files[name] = path.read_bytes()
    if everything:
        return files
    kept = {}
    for slot in slots_of(files):
        for name, data in files.items():
            if name.startswith(f"{slot}/sce_sys/"):
                if name.endswith("/param.sfo"):
                    kept[f"{slot}.sce_sys/param.bin"] = param_from_sfo(data)
                elif name.endswith("/icon0.png"):
                    kept[f"{slot}.sce_sys/icon0.png"] = data
            elif name.startswith((f"{slot}/", f"{slot}.sce_sys/")) and "/sce_" not in name.removeprefix(f"{slot}/"):
                kept[name] = data
    return kept


def write_folder(files, folder):
    for name, data in files.items():
        path = folder / name
        path.parent.mkdir(parents=True, exist_ok=True)
        with open(path, "wb") as f:
            f.write(data)
            f.flush()
            os.fsync(f.fileno())
    for slot in slots_of(files):
        (folder / f"{slot}.sce_sys").mkdir(exist_ok=True)


def career_name(slot):
    """The fighter's name, after the checksum of every part; needs none of what only the cheats read."""
    name = ""
    for part in _parse_index_and_data(slot):
        raw = part.raw_bytes
        if part.name != "__SaveloadVer" and len(raw) >= 24 and struct.unpack_from("<Q", raw, 16)[0] != ea_crc64(raw[24:]):
            raise CareerSaveError(f"{part.name}: CRC")
        if part.name == "meta_data" and len(raw) >= 24 + 133:
            words = (raw[24 + at:24 + at + 64].split(b"\0", 1)[0].decode("utf-8", "ignore").strip() for at in (5, 69))
            name = " ".join(w for w in words if w)
    return name


def check(folder):
    """The fighter's name; an error when a save there is damaged: the game must never get one."""
    fighter = ""
    try:
        for slot in slots_of({p.relative_to(folder).as_posix(): 0 for p in folder.rglob("*") if p.is_file()}):
            if slot == CAREER:
                fighter = career_name(folder / slot)
            else:
                _parse_index_and_data(folder / slot)
    except (CareerSaveError, OSError, ValueError, struct.error, KeyError) as e:
        raise SaveError("bad", e) from e
    return fighter


def digest(files):
    h = hashlib.sha256()
    for name in sorted(files):
        h.update(name.encode() + b"\0" + hashlib.sha256(files[name]).digest())
    return h.hexdigest()


def make_zip(path, files, trophies, info):
    partial = path.with_name(path.name + ".part")
    try:
        with zipfile.ZipFile(partial, "w", zipfile.ZIP_DEFLATED, compresslevel=1) as z:
            z.writestr("ufc4mons-save.json", json.dumps(info, ensure_ascii=False, indent=1))
            if trophies:
                z.writestr("trophies.json", trophies)
            for name, data in files.items():
                z.writestr("save/" + name, data)
        with open(partial, "rb+") as f:
            os.fsync(f.fileno())
        os.replace(partial, path)
    finally:
        partial.unlink(missing_ok=True)


def zip_info(path):
    try:
        with zipfile.ZipFile(path) as z:
            info = json.loads(z.read("ufc4mons-save.json"))
        return info if isinstance(info, dict) else None
    except (OSError, ValueError, KeyError, zipfile.BadZipFile):
        return None


def read_zip(path):
    """(saves, trophies) of a file made here; its names are checked, as it may come from anywhere."""
    files, trophies, size = {}, "", 0
    try:
        with zipfile.ZipFile(path) as z:
            z.read("ufc4mons-save.json")
            for item in z.infolist():
                size += item.file_size
                if size > LIMIT:
                    raise SaveError("bad", path)
                if item.filename == "trophies.json":
                    trophies = z.read(item).decode("utf-8", "replace")
                elif item.filename.startswith("save/") and not item.is_dir():
                    name = item.filename[5:]
                    if not re.fullmatch(r"\.?[A-Za-z0-9_][A-Za-z0-9_.]*(/[A-Za-z0-9_][A-Za-z0-9_.]*){0,2}", name) or ".." in name:
                        raise SaveError("bad", name)
                    files[name] = z.read(item)
    except (OSError, KeyError, zipfile.BadZipFile, RuntimeError) as e:
        raise SaveError("bad", e) from e
    return files, trophies


class Saves:
    def __init__(self, user, title):
        self.user, self.title = user, title
        self.dir = user / "savedata/1" / title
        self.copies = user / "save_backups" / title
        self.trophies = user / "trophies" / f"{title}.json"
        old = self.dir.with_name(f".{title}.old")
        if old.is_dir() and not self.dir.exists():  # cut short between the two renames
            old.rename(self.dir)

    def list(self):
        if not self.copies.is_dir():
            return []
        return sorted((p for p in self.copies.iterdir() if COPY.fullmatch(p.name)), key=lambda p: p.name, reverse=True)

    def backup(self):
        """The new copy's path; None when there is no save or the last copy is the same."""
        files = read_folder(self.dir, everything=True) if self.dir.is_dir() else {}
        if not slots_of(files):
            return None
        mark, old = digest(files), self.list()
        if old and (zip_info(old[0]) or {}).get("sha256") == mark:
            return None
        try:
            fighter, good = check(self.dir), True
        except SaveError:
            fighter, good = "", False  # still copied, but it never pushes out the good ones
        self.copies.mkdir(parents=True, exist_ok=True)
        now = datetime.datetime.now()
        # The names give the order, also for two in one second or after the clock went back.
        stamp, last = f"{now:%Y%m%d-%H%M%S}", COPY.fullmatch(old[0].name) if old else None
        after = last is not None and last[1] >= stamp
        path = self.copies / f"save-{last[1] if after else stamp}-{int(last[2]) + 1 if after else 1:03}.zip"
        make_zip(path, files, self.trophy_text(), self.info(files, fighter, now, good))
        copies = self.list()
        career = [p for p in copies if (i := zip_info(p)) and i.get("good") and i.get("career")]
        for p in copies[KEEP:]:
            if p not in career[:1]:
                p.unlink()
        return path

    def info(self, files, fighter, now, good=True):
        return {"schema": 1, "title": self.title, "created": f"{now:%Y-%m-%d %H:%M:%S}", "fighter": fighter, "good": good,
                "career": CAREER in slots_of(files), "sha256": digest(files)}

    def trophy_text(self):
        return self.trophies.read_text(encoding="utf-8", errors="replace") if self.trophies.is_file() else ""

    def replace(self, files):
        """The title's folder becomes `files`, checked first, in one step."""
        new, old = self.dir.with_name(f".{self.title}.new"), self.dir.with_name(f".{self.title}.old")
        for left in (new, old):  # of a run cut short; the current saves are in self.dir
            if left.exists():
                shutil.rmtree(left)
        try:
            write_folder(files, new)
            fighter = check(new)
            if self.dir.exists():
                self.dir.rename(old)
            try:
                new.rename(self.dir)
            except OSError:
                if old.exists():
                    old.rename(self.dir)
                raise
        finally:
            if new.exists():
                shutil.rmtree(new, ignore_errors=True)
        shutil.rmtree(old, ignore_errors=True)
        return fighter

    def add_trophies(self, text):
        """What was earned in either place stays earned."""
        def unlocked(source):
            try:
                rows = json.loads(source)["unlocked"]
                return {r["id"]: (r["id"], int(r.get("user", 1)), str(r.get("at", ""))) for r in rows
                        if isinstance(r["id"], int) and 0 <= r["id"] < 256 and re.fullmatch(r"[0-9TZ:.+-]{0,31}", str(r.get("at", "")))}
            except (ValueError, KeyError, TypeError):
                return {}
        now, more = unlocked(self.trophy_text()), unlocked(text)
        if not more.keys() - now.keys():
            return
        rows = ",\n".join('    {"id":%d,"user":%d,"at":"%s"}' % r for _, r in sorted((more | now).items()))
        self.trophies.parent.mkdir(parents=True, exist_ok=True)
        temp = self.trophies.with_name(self.trophies.name + ".tmp")
        temp.write_text('{\n  "schema_version": 2,\n  "title_id": "%s",\n  "metadata_encrypted": true,\n  "unlocked": [\n%s\n  ]\n}\n'
                        % (self.title, rows), encoding="utf-8", newline="\n")  # as src/ufc4_trophies.c writes it
        os.replace(temp, self.trophies)

    def restore(self, name):
        path = self.copies / name
        if not COPY.fullmatch(name) or not path.is_file():
            raise SaveError("missing", name)
        files, trophies = read_zip(path)  # before the copy below, which may remove the oldest
        self.backup()
        fighter = self.replace(files)
        self.add_trophies(trophies)
        return fighter

    def bring(self, path):
        """The slots of the source replace the same ones here; the others stay."""
        trophies = ""
        if path.is_file():
            files, trophies = read_zip(path)
            files = {n: d for n, d in files.items() if SLOT.fullmatch(n.split("/")[0].removesuffix(".sce_sys"))}
        else:
            found = title_folders(path, self.title)
            if not found:
                raise SaveError("missing", path)
            files = read_folder(found[0])
            theirs = found[0].parents[2] / "trophies" / f"{found[0].name}.json"  # UFC4 Native, another UFC4MONS
            trophies = theirs.read_text(encoding="utf-8", errors="replace") if theirs.is_file() else ""
        slots = slots_of(files)
        if not slots:
            raise SaveError("missing", path)
        self.backup()
        mine = read_folder(self.dir, everything=True) if self.dir.is_dir() else {}
        changed = {n for s in slots for n in (s, f"{s}.sce_sys", f"{s}.bak", f".{s}.cheat")}  # a cheat's undo is of the old career
        merged = {n: d for n, d in mine.items() if n.split("/")[0] not in changed} | files
        fighter = self.replace(merged)
        self.add_trophies(trophies)
        return fighter if CAREER in slots else ""

    def export(self, folders):
        files = read_folder(self.dir) if self.dir.is_dir() else {}
        if not slots_of(files):
            raise SaveError("empty")
        now = datetime.datetime.now()
        info, name = self.info(files, check(self.dir), now), f"{EXPORT}{now:%Y%m%d-%H%M%S}.zip"
        error = None
        for folder in folders:
            try:
                make_zip(folder / name, files, self.trophy_text(), info)
                return folder / name
            except OSError as e:
                error = e
        raise SaveError("write", error or "")


# --- where saves of other programs are ---

def title_folders(path, first=TITLES[0]):
    """The title folders with a save at `path`: itself, or below a user folder of shadPS4, UFC4 Native or UFC4MONS."""
    found = [path] if path.name in TITLES else []
    for title in sorted(TITLES, key=lambda t: t != first):
        for pattern in ("", "savedata/", "savedata/*/", "*/", "user/savedata/*/", "home/*/savedata/", "user/home/*/savedata/"):
            try:
                found += [p for p in path.glob(f"{pattern}{title}") if p.is_dir()]
            except OSError:
                pass
    out = []
    for p in found:
        if p not in out and any((s / "DATA").is_file() and (s / "INDEX").is_file() for s in p.iterdir() if SLOT.fullmatch(s.name)):
            out.append(p)
    return out


def known_places():
    home, env = Path.home(), os.environ.get
    data = Path(env("XDG_DATA_HOME") or home / ".local/share")
    places = [data / "shadPS4", home / ".var/app/net.shadps4.shadPS4/data/shadPS4", home / "Library/Application Support/shadPS4"]
    for name in ("APPDATA", "LOCALAPPDATA"):
        if env(name):
            places += [Path(env(name)) / "shadPS4", Path(env(name)) / "UFC4Native"]
    return places


def search_places():
    """Folders where portable programs are usually put, and how deep to look."""
    home = Path.home()
    places = [(home / n, 3) for n in ("Downloads", "Desktop", "Documents", "Games", "Jogos", "Applications", ".local/share", "AppData/Local/Programs")]
    places.append((home, 1))
    if os.name == "nt":
        places += [(Path(f"{d}:\\"), 2) for d in "CDEFGHIJKLMNOPQRSTUVWXYZ" if os.path.isdir(f"{d}:\\")]
    else:
        places += [(p, 3) for root in ("/run/media", "/media", "/mnt") for p in Path(root).glob("*") if p.is_dir()]
    return places


def programs(places, seconds):
    """Folders with a user/savedata, savedata or user/home below `places`, for at most `seconds`."""
    end, seen = time.monotonic() + seconds, set()
    level = [(p, d) for p, d in places]
    while level and time.monotonic() < end:
        following = []
        for folder, depth in level:
            if time.monotonic() > end:
                break
            key = os.path.normcase(str(folder))
            if key in seen:
                continue
            seen.add(key)
            try:
                children = [e for e in os.scandir(folder) if e.is_dir(follow_symlinks=False)]
            except OSError:
                continue
            names = {e.name for e in children}
            if names & {"savedata", "user", "home"}:
                yield folder
            if depth > 0:
                following += [(Path(e.path), depth - 1) for e in children
                              if e.name.lower() not in SKIP and not e.name.upper().startswith("CUSA") and not e.name.startswith(".")]
        level = following


def kind_of(folder):
    """The program's folder decides, not one further up: UFC4 Native may be kept beside shadPS4."""
    for part in reversed(folder.parts):
        low = part.lower()
        if "shadps4" in low:
            return "shadPS4"
        if "ufc4mons" in low:
            return "UFC4MONS"
        if "native" in low:
            return "UFC4 Native"
    return "shadPS4" if "home" in folder.parts[-4:] else "UFC4 Native"


def sources(saves, folders, seconds=6.0, places=None):
    """Every save that can be brought: (kind, path, fighter, date), exported files first, then the newest."""
    out, seen = [], set()
    for folder in folders + [Path.home() / "Downloads"]:
        for path in sorted(folder.glob(f"{EXPORT}*.zip"), reverse=True) if folder.is_dir() else []:
            info = zip_info(path)
            if info and path.resolve() not in seen:
                seen.add(path.resolve())
                out.append(("file", path, info.get("fighter") or "-", str(info.get("created", ""))[:16]))
    found, mine = [], saves.user.resolve()
    where = known_places() + list(programs(search_places() if places is None else places, seconds))
    for place in where:
        for folder in title_folders(place) if place.is_dir() else []:
            real = folder.resolve()
            if real in seen or mine in real.parents:
                continue
            seen.add(real)
            fighter, when = "-", max(p.stat().st_mtime for p in folder.rglob("DATA"))
            if (folder / CAREER / "INDEX").is_file():
                try:
                    fighter = career_name(folder / CAREER) or "-"
                except (CareerSaveError, OSError, ValueError, struct.error, KeyError):
                    continue  # damaged: nothing to offer
            found.append((when, (kind_of(folder), folder, fighter, f"{datetime.datetime.fromtimestamp(when):%Y-%m-%d %H:%M}")))
    return out + [row for _, row in sorted(found, key=lambda r: r[0], reverse=True)]


def main(argv):
    if len(argv) < 3 or argv[1] not in TITLES:
        raise SystemExit(__doc__)
    if isinstance(sys.stdout, io.TextIOWrapper):
        sys.stdout.reconfigure(encoding="utf-8")
    command, args = argv[2], argv[3:]
    try:
        saves = Saves(Path(argv[0]), argv[1])
        if command == "backup":
            path = saves.backup()
            say("COPIED", path.name) if path else say("SAME" if saves.list() else "NONE")
        elif command == "list":
            saves.backup()
            for path in saves.list():
                info = zip_info(path) or {}
                say("COPY", path.name, info.get("fighter") or "-", str(info.get("created", ""))[:16])
        elif command == "restore" and len(args) == 1:
            say("RESTORED", saves.restore(args[0]))
        elif command == "export" and args:
            say("EXPORTED", saves.export([Path(a) for a in args]))
        elif command == "sources":
            for row in sources(saves, [Path(a) for a in args]):
                say("SOURCE", *row)
        elif command == "import" and len(args) == 1:
            say("IMPORTED", saves.bring(Path(args[0])))
        else:
            raise SystemExit(__doc__)
    except SaveError as e:
        say("ERROR", e.code, e.detail)
        return 1
    except OSError as e:
        say("ERROR", "write", e)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
