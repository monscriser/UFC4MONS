#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Installs a UFC4MONS package over the installed one and can go back to the version before it.

A package is UFC4MONS-Windows*.zip or UFC4MONS-Linux*.zip: the programs plus release.json (platform, build
number, revision and the SHA-256 of every file). Only the files it lists are touched: the game, saves,
trophies, settings and caches live elsewhere. The replaced files stay in .ufc4mons-update/old.

    ufc4_update.py find ROOT DIR...       the newest package newer than the installed one, as JSON
    ufc4_update.py install PACKAGE ROOT [--wait PID] [--start PROGRAM] [--appimage NAME]
    ufc4_update.py rollback ROOT [--wait PID] [--start PROGRAM] [--appimage NAME]
    ufc4_update.py recover ROOT           undoes an installation that was cut short
"""
import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import time
import zipfile
from pathlib import Path, PurePosixPath

PLATFORM = 'windows' if os.name == 'nt' else 'linux'
WORK = '.ufc4mons-update'
APPIMAGE = 'UFC4MONS.AppImage'
LISTED = 'release.json'


class Refused(Exception):
    """The package is not installed; nothing was changed. The text is for the player."""


def sha256(path):
    with open(path, 'rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def release_of(package):
    try:
        with zipfile.ZipFile(package) as z:
            # The Windows zip holds the UFC4MONS folder as it is installed; the Linux one the AppImage.
            folder = LISTED not in z.namelist()
            own = z.read(f'UFC4MONS/data/{LISTED}' if folder else LISTED)
            r = json.loads(own)
            r['prefix'] = 'UFC4MONS/' if folder else ''
            if folder:
                r['files'][f'data/{LISTED}'] = hashlib.sha256(own).hexdigest()
        if r['name'] != 'UFC4MONS' or not isinstance(r['build'], int) or not r['files']:
            raise ValueError('not a UFC4MONS package')
        return r
    except (OSError, KeyError, ValueError, TypeError, zipfile.BadZipFile) as e:
        raise Refused(f'Pacote inválido: {e}') from e


def installed(root):
    for path in (root / 'data/release.json', Path(__file__).resolve().parents[1] / 'release.json'):  # Windows; inside the AppImage
        try:
            return json.loads(path.read_text(encoding='utf-8'))
        except (OSError, ValueError):
            pass
    return {'build': 0, 'files': {}}


def find(root, folders):
    best = None
    for folder in folders:
        for package in Path(folder).glob(f'UFC4MONS-{PLATFORM.capitalize()}*.zip') if Path(folder).is_dir() else ():
            try:
                r = release_of(package)
            except Refused:
                continue
            if r['platform'] == PLATFORM and r['build'] > max(installed(root)['build'], best['build'] if best else 0):
                best = {'package': str(package), 'build': r['build'], 'revision': r.get('revision', '')}
    return best


def target(root, name, appimage):
    return root / (appimage if name == APPIMAGE else name)


def wait_for(pid, seconds=60):
    """Until the launcher has closed: its programs are about to be replaced."""
    end = time.monotonic() + seconds
    if os.name == 'nt':
        import ctypes
        k = ctypes.WinDLL('kernel32')
        k.OpenProcess.restype = ctypes.c_void_p
        handle = k.OpenProcess(0x100000, False, pid)  # SYNCHRONIZE
        if handle:
            waited = k.WaitForSingleObject(ctypes.c_void_p(handle), seconds * 1000)
            k.CloseHandle(ctypes.c_void_p(handle))
            if waited != 0:
                raise Refused('O launcher não fechou; nada foi alterado.')
        return
    while time.monotonic() < end:
        try:
            os.kill(pid, 0)
        except OSError:
            return
        time.sleep(.1)
    raise Refused('O launcher não fechou; nada foi alterado.')


def undo(root):
    """Puts the files in old/ back, following the journal; safe to repeat."""
    work = root / WORK
    journal = json.loads((work / 'journal.json').read_text(encoding='utf-8'))
    for name in journal['added']:
        if not (work / 'old' / name).exists():
            (root / name).unlink(missing_ok=True)
    for name in journal['replaced']:
        saved = work / 'old' / name
        if saved.exists():
            (root / name).parent.mkdir(parents=True, exist_ok=True)
            if (root / name).exists():  # a program in use can be renamed, not overwritten
                aside = work / 'discard' / name
                aside.parent.mkdir(parents=True, exist_ok=True)
                aside.unlink(missing_ok=True)
                os.replace(root / name, aside)
            os.replace(saved, root / name)
    (work / 'journal.json').unlink()
    clean(work, 'new', 'discard', 'old')


def clean(work, *names):
    for name in names:
        shutil.rmtree(work / name, ignore_errors=True)


def runs(root, program):
    """The new launcher starts at all: libraries present, right processor."""
    if not program:
        return True
    try:
        return subprocess.run([str(root / program), '--version'], cwd=root, timeout=60, stdout=subprocess.DEVNULL,
                              stderr=subprocess.DEVNULL, creationflags=0x08000000 if os.name == 'nt' else 0).returncode == 0
    except (OSError, subprocess.TimeoutExpired):
        return False


def install(package, root, program=None, appimage=APPIMAGE):
    release, before = release_of(package), installed(root)
    if release['platform'] != PLATFORM:
        raise Refused('Este pacote é de outro sistema.')
    if release['build'] <= before['build']:
        raise Refused('Este pacote não é mais novo que a versão instalada.')
    work = root / WORK
    if (work / 'journal.json').exists() and not json.loads((work / 'journal.json').read_text(encoding='utf-8'))['done']:
        undo(root)
    with zipfile.ZipFile(package) as z:
        sizes = {i.filename: i.file_size for i in z.infolist()}
        for name in release['files']:
            parts = PurePosixPath(name)
            if parts.is_absolute() or '..' in parts.parts or '\\' in name or ':' in name or parts.parts[0] == WORK:
                raise Refused(f'Pacote inválido: caminho {name}')
            if release['prefix'] + name not in sizes:
                raise Refused(f'Pacote incompleto: falta {name}')
        if shutil.disk_usage(root).free < sum(sizes.values()) + 64 * 1024 * 1024:
            raise Refused('Falta espaço no disco para atualizar.')
        # Everything is checked beside the installed files before any of them changes.
        clean(work, 'new', 'discard')
        changed = []
        for name, digest in release['files'].items():
            here = target(root, name, appimage)
            if here.is_file() and sha256(here) == digest:
                continue
            staged = work / 'new' / name
            staged.parent.mkdir(parents=True, exist_ok=True)
            with z.open(release['prefix'] + name) as source, open(staged, 'wb') as out:
                shutil.copyfileobj(source, out, 1 << 20)
            if sha256(staged) != digest:
                clean(work, 'new')
                raise Refused(f'Pacote corrompido: {name}')
            changed.append(name)
    names = {n: target(root, n, appimage).relative_to(root).as_posix() for n in changed}
    gone = [n for n in before['files'] if n not in release['files'] and (root / n).is_file()]
    clean(work, 'old')
    journal = {'done': False, 'from': before['build'], 'to': release['build'],
               'replaced': [n for n in names.values() if (root / n).exists()] + gone,
               'added': [n for n in names.values() if not (root / n).exists()]}
    (work / 'journal.json').write_text(json.dumps(journal), encoding='utf-8')
    try:
        for name in journal['replaced']:
            saved = work / 'old' / name
            saved.parent.mkdir(parents=True, exist_ok=True)
            os.replace(root / name, saved)
            for source, place in names.items():
                if place == name:
                    put(work / 'new' / source, root / place)
        for source, place in names.items():
            if place in journal['added']:
                put(work / 'new' / source, root / place)
        if not runs(root, program):
            raise Refused('A versão nova não abriu.')
    except BaseException:
        undo(root)
        raise
    journal['done'] = True
    (work / 'journal.json').write_text(json.dumps(journal), encoding='utf-8')
    clean(work, 'new', 'discard')
    return release


def put(staged, place):
    place.parent.mkdir(parents=True, exist_ok=True)
    if place.suffix == '.AppImage':
        staged.chmod(0o755)
    os.replace(staged, place)


def rollback(root):
    work = root / WORK
    if not (work / 'journal.json').is_file() or not (work / 'old').is_dir():
        raise Refused('Não há versão anterior guardada.')
    undo(root)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('action', choices=('find', 'install', 'rollback', 'recover'))
    ap.add_argument('paths', nargs='+', type=Path)
    ap.add_argument('--wait', type=int)
    ap.add_argument('--start')
    ap.add_argument('--appimage', default=APPIMAGE)
    a = ap.parse_args()
    if a.action == 'find':
        print(json.dumps(find(a.paths[0], a.paths[1:]) or {}))
        return
    root = a.paths[-1].resolve()
    message = ''
    try:
        if a.wait:
            wait_for(a.wait)
        if a.action == 'install':
            r = install(a.paths[0], root, a.start, a.appimage)
            message = f"Atualizado para {r.get('revision') or r['build']}."
        elif a.action == 'rollback':
            rollback(root)
            message = 'A versão anterior voltou.'
        elif (journal := root / WORK / 'journal.json').is_file() and not json.loads(journal.read_text(encoding='utf-8'))['done']:
            undo(root)
            message = 'Uma atualização interrompida foi desfeita.'
    except Exception as e:  # shown by the launcher at its next start
        message = str(e) if isinstance(e, Refused) else f'A atualização falhou e foi desfeita: {e}'
    if message:
        (root / WORK).mkdir(exist_ok=True)
        (root / WORK / 'message.txt').write_text(message + '\n', encoding='utf-8')
        print(message)
    if a.start:
        subprocess.Popen([str(root / a.start)], cwd=root, start_new_session=True)


if __name__ == '__main__':
    sys.exit(main())
