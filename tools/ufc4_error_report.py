#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""One .zip about a game that ended with an error, for the player to send if they want: nothing is sent from here.

usage: ufc4_error_report.py LOG EXIT_CODE VERSION CONFIG DIR...     into the first folder that can be written

It has the log, the program's options and the computer's parts. The player's name, user name, computer name and
home folder are taken out; no save, trophy or game file goes in.
"""
import datetime
import os
import platform
import re
import sys
import zipfile
from pathlib import Path

HEAD, TAIL = 1 << 20, 4 << 20  # of a long log: how it started and how it ended


def private():
    """(text, replacement), the longest first."""
    words = {str(Path.home()): "~", Path.home().as_posix(): "~"}
    for name in (Path.home().name, os.environ.get("USERNAME", ""), os.environ.get("USER", ""), platform.node()):
        if len(name) > 2 and name.lower() not in ("root", "user", "deck", "home", "ufc4mons"):
            words[name] = "***"
    return sorted(words.items(), key=lambda w: -len(w[0]))


def clean(text):
    for word, other in private():
        # A short name inside another word stays: "ana" is also in "banana".
        inside = other == "~"
        text = re.sub(re.escape(word) if inside else rf"(?<![A-Za-z0-9]){re.escape(word)}(?![A-Za-z0-9])", lambda _: other, text, flags=re.I)
    text = re.sub(r"(?m)^(player_name\s*=).*$", r"\1***", text)
    text = re.sub(r"(?i)([a-z]:[\\/]+users[\\/]+|/home/)[^\\/\s\"']+", r"\1***", text)
    return re.sub(r"[\w.+-]+@[\w-]+\.[\w.-]+", "***", text)


def read(path):
    if not path.is_file():
        return ""
    with open(path, "rb") as f:
        size = f.seek(0, 2)
        f.seek(0)
        data = f.read(HEAD + TAIL)
        if size > HEAD + TAIL:
            f.seek(size - TAIL)
            data = data[:HEAD] + b"\n[...]\n" + f.read()
    return data.decode("utf-8", "replace")


def computer():
    rows = [f"system: {platform.system()} {platform.release()} {platform.version()}", f"machine: {platform.machine()}"]
    for path, keys in (("/etc/os-release", ("PRETTY_NAME",)), ("/proc/cpuinfo", ("model name",)), ("/proc/meminfo", ("MemTotal", "MemAvailable", "SwapTotal"))):
        seen = set()
        try:
            text = Path(path).read_text("utf-8", "replace")  # /proc has no size and /proc/meminfo no seek to the end
        except OSError:
            continue
        for line in text.splitlines():
            key = re.split(r"[=:\t]", line)[0].strip()
            if key in keys and key not in seen:
                seen.add(key)
                rows.append(line)
    if platform.system() == "Windows":
        rows.append(f"processor: {platform.processor()}")
    return "\n".join(rows)


def main(argv):
    if len(argv) < 5:
        raise SystemExit(__doc__)
    sys.stdout.reconfigure(encoding="utf-8")
    log, code, version, config, folders = Path(argv[0]), argv[1], argv[2], Path(argv[3]), argv[4:]
    now = datetime.datetime.now()
    files = {"info.txt": f"UFC4MONS {version}\ndate: {now:%Y-%m-%d %H:%M:%S}\nexit code: {code}\n{computer()}\n",
             "log.txt": read(log), "options.txt": read(config)}
    error = ""
    for folder in folders:
        path = Path(folder) / f"UFC4MONS-erro-{now:%Y%m%d-%H%M%S}.zip"
        partial = path.with_suffix(".part")
        try:
            with zipfile.ZipFile(partial, "w", zipfile.ZIP_DEFLATED) as z:
                for name, text in files.items():
                    z.writestr(name, clean(text))
            os.replace(partial, path)
            print(f"REPORT\t{path}")
            return 0
        except OSError as e:
            partial.unlink(missing_ok=True)
            error = e
    print(f"ERROR\twrite\t{error}")
    return 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
