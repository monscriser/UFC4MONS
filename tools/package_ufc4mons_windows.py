# SPDX-License-Identifier: GPL-2.0-or-later
"""UFC4MONS Windows package, run on Windows after the build:

    UFC4MONS/launcher.exe    the launcher
    UFC4MONS/ufc4.exe        the runtime
    UFC4MONS/recomplauncher.json  how RecompLauncher installs and starts it (docs/RECOMPLAUNCHER.md)
    UFC4MONS/data/           everything else: DLLs, Python, preparation scripts, art, licences

The DLLs live in data/ as a private side-by-side assembly named "data": the manifests of the two
programs depend on it, so Windows loads them from there before the program starts.
Never packs game files, saves, caches or generated images.

    python tools/package_ufc4mons_windows.py [--out DIR] [--zip] [--strip]
"""
import argparse
import ctypes
from ctypes import wintypes
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import zipfile

ROOT = Path(__file__).resolve().parents[1]
WIN = ROOT / 'out/windows'
ASSEMBLY = ('<assemblyIdentity type="win32" name="data" version="1.0.0.0" processorArchitecture="amd64"/>')
SCRIPTS = ('content_profile.py', 'game_check.py', 'link_libc.py', 'link_modules.py', 'prepare.py', 'patches.py',
           'mods.py', 'ufc4_profiles.json')
TOOLS = ('ally_medicao.py', 'gen_import_names.py', 'ufc4_career_cheats.py', 'ufc4_error_report.py',
         'ufc4_saves.py', 'ufc4_update.py')
FORBIDDEN = ('eboot.bin', '*.prx', '*.sprx', '*.pkg', '*.sav', 'boot*.bin', '*.spv', 'param.sfo')


def set_manifest(exe, text):
    """Replaces the program's RT_MANIFEST resource."""
    k = ctypes.WinDLL('kernel32', use_last_error=True)
    k.BeginUpdateResourceW.restype = wintypes.HANDLE
    k.BeginUpdateResourceW.argtypes = [wintypes.LPCWSTR, wintypes.BOOL]
    k.UpdateResourceW.argtypes = [wintypes.HANDLE, ctypes.c_void_p, ctypes.c_void_p, wintypes.WORD,
                                  ctypes.c_char_p, wintypes.DWORD]
    k.EndUpdateResourceW.argtypes = [wintypes.HANDLE, wintypes.BOOL]
    data = text.encode('utf-8')
    handle = k.BeginUpdateResourceW(str(exe), False)
    # Resource type 24 (RT_MANIFEST), id 1, US English: the language windres gives the built one.
    if (not handle or not k.UpdateResourceW(handle, 24, 1, 0x409, data, len(data))
            or not k.EndUpdateResourceW(handle, False)):
        raise ctypes.WinError(ctypes.get_last_error())


def sha256(path):
    with open(path, 'rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def release(platform, files):
    """What the updater reads (tools/ufc4_update.py): `files` is {installed name: path}."""
    git = lambda *a: subprocess.run(['git', *a], cwd=ROOT, capture_output=True, text=True, check=True).stdout.strip()
    return json.dumps({'name': 'UFC4MONS', 'platform': platform, 'build': int(git('rev-list', '--count', 'HEAD')),
                       'revision': git('rev-parse', '--short', 'HEAD'), 'files': {n: sha256(p) for n, p in sorted(files.items())}}, indent=1)


def shared_data(data):
    """What both packages carry: scripts, menus, art, licences and the revision."""
    for folder, names in (('scripts', SCRIPTS), ('tools', TOOLS)):
        (data / folder).mkdir(exist_ok=True)
        for name in names:
            shutil.copyfile(ROOT / folder / name, data / folder / name)
    shutil.copytree(ROOT / 'scripts/ufc4_ui', data / 'scripts/ufc4_ui')
    (data / 'share').mkdir(exist_ok=True)
    aerolib = ROOT / 'share/aerolib.inl'
    shutil.copyfile(aerolib if aerolib.is_file() else WIN / 'downloads/aerolib.inl', data / 'share/aerolib.inl')
    shutil.copyfile(ROOT / 'share/skip_movie.mkv', data / 'share/skip_movie.mkv')  # a black clip of this project
    shutil.copytree(ROOT / 'launcher/ufc4mons/assets', data / 'assets')
    shutil.copyfile(ROOT / 'launcher/ufc4mons/recipes.bin', data / 'recipes.bin') # tools/ufc4_recipes.py

    licences = data / 'licenses'
    licences.mkdir()
    deps = WIN / 'deps/src'
    for source, name in ((ROOT / 'LICENSE', 'UFC4MONS-GPL-2.0.txt'), (ROOT / 'THIRD_PARTY_NOTICES.md', 'THIRD_PARTY_NOTICES.md'),
                         (ROOT / 'packaging/windows/THIRD-PARTY.md', 'THIRD-PARTY.md'),
                         (ROOT / 'gpu/third_party/imgui/LICENSE.txt', 'Dear-ImGui.txt'),
                         (ROOT / 'gpu/third_party/sirit/LICENSE.txt', 'sirit.txt'),
                         (ROOT / 'third_party/LibAtrac9/LICENSE', 'LibAtrac9.txt'),
                         (deps / 'SDL/LICENSE.txt', 'SDL3.txt'), (deps / 'fmt/LICENSE', 'fmt.txt'),
                         (deps / 'xxHash/LICENSE', 'xxHash.txt'), (deps / 'zydis/LICENSE', 'Zydis.txt'),
                         (deps / 'miniz/LICENSE', 'miniz.txt'), (deps / 'zstd/LICENSE', 'zstd.txt'), (deps / 'magic_enum/LICENSE', 'magic_enum.txt'),
                         (deps / 'VulkanMemoryAllocator/LICENSE.txt', 'VulkanMemoryAllocator.txt'),
                         (deps / 'boost-1.92.0/LICENSE_1_0.txt', 'Boost.txt'),
                         (ROOT / 'gpu/third_party/half/LICENSE.txt', 'half.txt'),
                         (ROOT / 'gpu/third_party/fsr-vulkan/LICENSE.txt', 'FSR-Vulkan.txt'),
                         (ROOT / 'gpu/third_party/fsr-vulkan/NOTICE.md', 'FSR-Vulkan-NOTICE.md'),
                         (ROOT / 'third_party/minimp3/LICENSE', 'minimp3.txt'),
                         (deps / 'zydis/dependencies/zycore/LICENSE', 'Zycore.txt'),
                         (deps / 'xbyak/COPYRIGHT', 'xbyak.txt'), (deps / 'robin-map/LICENSE', 'robin-map.txt'),
                         (deps / 'Vulkan-Headers/LICENSE.md', 'Vulkan-Headers.md'),
                         (deps / 'Vulkan-Headers/LICENSES/Apache-2.0.txt', 'Apache-2.0.txt'),
                         *((path, 'llvm-mingw.txt') for path in sorted((WIN / 'toolchain').glob('llvm-mingw*/LICENSE.txt'))),
                         (data / 'python/LICENSE.txt', 'Python.txt')):
        if source.is_file():
            shutil.copyfile(source, licences / name)
        else:
            print('no licence file', source)
    revision = subprocess.run(['git', 'rev-parse', '--short', 'HEAD'], cwd=ROOT, capture_output=True, text=True).stdout.strip()
    # The build applies its patch inside a submodule: that is no change of this tree.
    if subprocess.run(['git', 'diff', '--quiet', '--ignore-submodules=dirty', 'HEAD', '--'], cwd=ROOT).returncode:
        revision += '-dirty'
    (data / 'VERSION').write_text(revision + '\n')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--out', type=Path, default=ROOT / 'dist/UFC4MONS')
    ap.add_argument('--strip', action='store_true', help='drop debug information (through WSL)')
    ap.add_argument('--zip', action='store_true')
    ap.add_argument('--linux-zip', type=Path, help='only the update package of this AppImage, beside it')
    ap.add_argument('--data', type=Path, help='only the shared files, into this folder (scripts/build-appimage-ufc4mons.sh)')
    a = ap.parse_args()
    if a.data:
        return shared_data(a.data.resolve())
    if a.linux_zip:
        with zipfile.ZipFile(a.linux_zip.with_name('UFC4MONS-Linux.zip'), 'w') as z:  # already compressed inside
            z.writestr('release.json', release('linux', {'UFC4MONS.AppImage': a.linux_zip}))
            z.write(a.linux_zip, 'UFC4MONS.AppImage')
        return
    out, data = a.out.resolve(), a.out.resolve() / 'data'
    if out.exists():
        if not (out / 'launcher.exe').is_file() or not (data / 'data.manifest').is_file():
            raise SystemExit(f'{out} exists and is not a UFC4MONS package')
        shutil.rmtree(out)
    data.mkdir(parents=True)

    shutil.copyfile(WIN / 'bin/ufc4mons-launcher.exe', out / 'launcher.exe')
    shutil.copyfile(WIN / 'bin/sacredfire-game.exe', out / 'ufc4.exe')
    if a.strip:
        def wsl(p):
            p = Path(p).resolve()
            return f'/mnt/{p.drive[0].lower()}{p.as_posix()[2:]}'
        strip = next((WIN / 'toolchain').glob('llvm-mingw-*/bin/x86_64-w64-mingw32-strip'))
        subprocess.run(['wsl', '-d', 'Ubuntu-24.04', '--cd', '/', '--', wsl(strip.parent) + '/' + strip.name,
                        '--strip-debug', wsl(out / 'ufc4.exe'), wsl(out / 'launcher.exe')], check=True)

    dlls = ('SDL3.dll', 'libc++.dll', 'libunwind.dll', 'libwinpthread-1.dll')
    for name in dlls:
        shutil.copyfile(WIN / 'bin' / name, data / name)
    files = ''.join(f'\n  <file name="{n}"/>' for n in dlls)
    (data / 'data.manifest').write_text(
        '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>\n'
        f'<assembly xmlns="urn:schemas-microsoft-com:asm.v1" manifestVersion="1.0">\n  {ASSEMBLY}{files}\n</assembly>\n',
        encoding='utf-8', newline='\n')
    manifest = (ROOT / 'packaging/windows/sacredfire-game.manifest').read_text(encoding='utf-8')
    dependency = f'  <dependency><dependentAssembly>{ASSEMBLY}</dependentAssembly></dependency>\n</assembly>'
    manifest = manifest.replace('</assembly>', dependency)
    for exe in ('launcher.exe', 'ufc4.exe'):
        set_manifest(out / exe, manifest)

    # Python (embeddable, no pip) with the preparation scripts and tools in its import path.
    archive = next((WIN / 'downloads').glob('python-*-embed-amd64.zip'))
    with zipfile.ZipFile(archive) as z:
        for member in z.namelist():
            if '..' in member or member.startswith('/'):
                raise SystemExit('unsafe zip member ' + member)
        z.extractall(data / 'python')
    pth = next((data / 'python').glob('python*._pth'))
    pth.write_text(f'{pth.stem}.zip\n.\n..\\scripts\n..\\tools\n')
    shared_data(data)

    shutil.copyfile(ROOT / 'recomplauncher.json', out / 'recomplauncher.json')
    for pattern in FORBIDDEN:
        if found := list(out.rglob(pattern)):
            raise SystemExit(f'{found[0]} must not be packed')
    if {p.name for p in out.iterdir()} != {'launcher.exe', 'ufc4.exe', 'recomplauncher.json', 'data'}:
        raise SystemExit('unexpected files beside the programs')
    (data / 'release.json').write_text(release('windows', {p.relative_to(out).as_posix(): p for p in out.rglob('*') if p.is_file()}), encoding='utf-8')
    if a.zip:
        archive = out.with_name(out.name + '-Windows-x64.zip')
        with zipfile.ZipFile(archive, 'w', zipfile.ZIP_DEFLATED) as z:
            for p in sorted(out.rglob('*')):
                if p.is_file():
                    z.write(p, Path(out.name) / p.relative_to(out))
        print(archive, archive.stat().st_size, sha256(archive))
    for exe in ('launcher.exe', 'ufc4.exe'):
        print(exe, (out / exe).stat().st_size, sha256(out / exe))


if __name__ == '__main__':
    main()
