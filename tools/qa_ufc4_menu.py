"""QA of the UFC4MONS menu, through the real launcher (--play) and a profile of its own.

Changes every option of the menu with the virtual controller, answers "restart now" and compares what the
game shows after the restart, read from its environment, with what was chosen. Also checks the options that
apply at once and the game's own settings (which stay in the save).

    python tools/qa_ufc4_menu.py GAME LAUNCHER SAVE_DIR OUT_DIR
SAVE_DIR (user/savedata/1/CUSAxxxxx) is copied: a second run from the first one's save shows whether the game's
own settings were kept (each one changes from there). The launcher's own profile and saves are not touched.
"""
import argparse, json, os, re, shutil, subprocess, sys, time, zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
STEP = 1.3
# The walk: (key, option it must change). 0: only moves. Down, Up, Down: over the edge between the two halves of Visual.
D, R, X, O, U = 'down', 'right', 'cross', 'circle', 'up'
WALK = [(D, 0)]*3 + [(X, 0), (X, 0)] \
    + [('left', 'scene')]*2 + [(D, 0), (R, 'screen'), (D, 0), (R, 'limit'), (D, 0), (R, 'fps')] \
    + [(D, 0)]*3 + [(R, 'aa'), (D, 0), (R, 'aniso')] \
    + [(D, 0), (U, 0), (D, 0)] \
    + [(R, 'shadows'), (D, 0), (R, 'crowd'), (D, 0), (R, 'bloom'),
       (D, 0), (R, 'set-global_momentary_stun_visual_effects_enabled'), (D, 0), (R, 'brightness'),
       (D, 0), (R, 'blur'), (D, 0), (R, 'grain'), (D, 0), (R, 'vignette'), (D, 0), (D, 0), (O, 0)] \
    + [(D, 0), (X, 0), (D, 0), (R, 'rumble'), (D, 0), (R, 'set-setting_haptic_feedback'), (D, 0), (R, 'xbox'),
       (D, 0), (R, 'mouse'), (O, 0)] \
    + [(D, 0), (X, 0), ('left', 'set-audio_master_volume')] \
    + [(U, 0)]*3 + [(R, 'sound'), (O, 0)] \
    + [(D, 0), (X, 0), (R, 'set-mainmenugameplay_round_length'), (D, 0), (R, 'set-mainmenu_grapple_assist_type'),
       (D, 0), (R, 'set-mainmenu_show_user_recommendations'), (D, 0), (R, 'lang'), (O, 0)] \
    + [(D, 0), (D, 0), (X, 0)] + [(R, 'evo')]*4 + [(D, 0)] + [(R, 'money')]*2 \
    + [(D, 0), (R, 'dlc'), (D, 0), (R, 'skip'), (D, 0), (R, 'entrance'), (O, 0), (O, 0)]
TASKS = ('evo', 'money', 'undo', 'evosaved', 'moneysaved')  # the career's save, changed by the launcher at the restart
CONFIG = dict(measurement_mode=1, measurement_build=0, language=0, fullscreen=0, fps_limit=0, shadows=1, crowd=1,
              bloom=1, motion_blur=1, film_grain=1, vignette=1, scene_1080p=1, dlc_unlock=0, vibration=1,
              xbox_buttons=0, mouse_sticks=0, trophy_sound=1, skip_intro=0, skip_entrance=0, player_name='Nome do QA')

def main():
    from qa_ufc4_cutscene import windows, picture
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('game', type=Path); p.add_argument('launcher', type=Path)
    p.add_argument('save', type=Path); p.add_argument('out', type=Path)
    p.add_argument('--kept', type=Path, help='OUT_DIR of the run SAVE_DIR comes from: its settings of the game must be the start here')
    p.add_argument('--shots', action='store_true', help='a picture after each key of the walk')
    a = p.parse_args()
    base = a.out.resolve()/'UFC4MONS'
    if a.out.exists(): raise SystemExit('OUT_DIR must be new')
    save = base/'user/savedata/1'/a.save.name
    save.parent.mkdir(parents=True); shutil.copytree(a.save, save)
    for f in save.rglob('*'): f.chmod(0o666) if f.is_file() else None
    (base/'ufc4mons_config.ini').write_text(''.join(f'{k}={v}\n' for k, v in dict(CONFIG, game_dir=a.game).items()), encoding='utf8')
    pad = a.out.resolve()/'pad.txt'; pad.write_bytes(b'')
    env = dict(os.environ, LOCALAPPDATA=str(a.out.resolve()), BB_PAD_FILE=str(pad), BB_VOLUME='0',
               PATH=str(Path(sys.executable).parent)+os.pathsep+os.environ['PATH'])  # the launcher's preparation
    def log():
        """The newest session's: the launcher keeps one folder per start of the game."""
        logs = sorted(base.glob('measurements/*/runtime.log'), key=lambda f: f.stat().st_mtime)
        return logs[-1] if logs else None
    proc = subprocess.Popen([str(a.launcher.resolve()), '--play'], env=env, stdout=subprocess.DEVNULL)

    def game():
        """The process that writes runtime.log: the launcher's child."""
        out = subprocess.run(['powershell', '-NoProfile', '-Command',
                              f'(Get-CimInstance Win32_Process -Filter "ParentProcessId={proc.pid} AND (Name LIKE \'sacredfire%\' OR Name=\'ufc4.exe\')").ProcessId'],
                             capture_output=True, text=True).stdout.split()
        return int(out[0]) if out else 0
    def key(name):
        pad.write_bytes(name.encode()); time.sleep(.17); pad.write_bytes(b'')
    def back(pid):
        import ctypes as c, ctypes.wintypes as w
        for h in windows(pid): c.windll.user32.SetWindowPos(w.HWND(h), w.HWND(1), 0, 0, 0, 0, 0x13)
    def text():
        f = log()
        return f.read_bytes().decode('utf8', 'replace') if f else ''
    def menu(limit=90):
        """Cross until the main menu opens."""
        start, pid = time.monotonic(), 0
        while not pid and time.monotonic()-start < 200 and proc.poll() is None: # a new profile is prepared first
            pid = game(); time.sleep(.5)
        if not pid: raise RuntimeError('the launcher did not start the game')
        start = time.monotonic()
        while time.monotonic()-start < limit and proc.poll() is None:
            back(pid)
            if 'main/vvms/mainmenu/mainmenuconsumer' in text(): time.sleep(3); return pid
            if time.monotonic()-start > 27: key('cross')
            time.sleep(2)
        raise RuntimeError('no main menu')
    def state():
        """What the menu read last: the options, as the runtime has them."""
        files = sorted((base/'user').glob('ufc4mons_menu*.json'), key=lambda f: f.stat().st_mtime)
        return json.loads(files[-1].read_text(encoding='utf8')) if files else {}
    began, zips = time.time(), {}
    def packed():
        """The logs of this run's ended sessions: the launcher leaves only their .zip, in Downloads. They go away with the run."""
        for z in (Path.home()/'Downloads').glob('UFC4MONS-medicao-*.zip'):
            if z.stat().st_mtime < began or z in zips: continue
            try:
                with zipfile.ZipFile(z) as f:
                    part = lambda name: ''.join(f.read(n).decode('utf8', 'replace') for n in f.namelist() if n.endswith(name))
                    if a.out.name in part('effective_env.txt'): zips[z] = part('runtime.log')
            except (OSError, zipfile.BadZipFile): pass # still being written
        return ''.join(zips.values())
    result = dict(options={}, problems=[])
    try:
        pid = menu(); before = state()
        picture(pid, a.out/'before.png')
        for step, (name, option) in enumerate(WALK):
            mark = len(text()); key(name)
            time.sleep(STEP-.17)
            if a.shots: picture(pid, a.out/f'walk-{step:02}-{option or name}.png'.replace(':', '-'))
            if option:
                found = re.findall(r'UFC4MONS menu: (\S+)(?: -> (\S+))?', text()[mark:])
                hit = [v or n for n, v in found if n == option or n.startswith(option[:50])]
                result['options'][option] = hit[-1] if hit else None
                if not hit: result['problems'].append(f'{option}: not changed ({found})')
        chosen = state()
        picture(pid, a.out/'question.png')
        first = log()
        if proc.poll() is None: key('cross')
        time.sleep(6)
        if log() == first: result['problems'].append('the game did not restart')
        pid = menu(); after = state()
        picture(pid, a.out/'after.png')
        slot = base/'user/savedata/1'/a.save.name/'CAREERSAVE0'
        if slot.is_dir():
            from ufc4_career_cheats import inspect_slot
            info = inspect_slot(slot); result['career'] = [info.evo_points, info.money]
            if result['career'] != [int(chosen['evo']), int(chosen['money'])]: result['problems'].append(f'career save: {result["career"]}')
            # The save from before the change: the question refused, then accepted.
            for name in [D]*3+[X]+[D]*5+[X]+[D]*5+[X]: key(name); time.sleep(STEP)
            picture(pid, a.out/'undo.png'); first = log(); key(X); time.sleep(STEP)
            if 'undo -> 1' in text(): result['problems'].append('refusing the old save restored it')
            for name in (X, D, X): key(name); time.sleep(STEP)
            time.sleep(6)
            if log() == first: result['problems'].append('the old save did not restart the game')
            pid = menu(); info = inspect_slot(slot); result['restored'] = [info.evo_points, info.money]
            info = inspect_slot(a.save/'CAREERSAVE0')
            if result['restored'] != [info.evo_points, info.money]: result['problems'].append(f'restored save: {result["restored"]}')
            picture(pid, a.out/'restored.png')
        # Quit game: the last line of the main menu, then "quit" in the game's own question.
        for name in (U, X, X): key(name); time.sleep(STEP)
        time.sleep(3)
        end = time.monotonic()+40
        while 'UFC4MONS menu: quit' not in packed() and time.monotonic() < end: time.sleep(1)
        ended = packed()
        if 'UFC4MONS menu: quit' not in ended or game(): result['problems'].append('Quit game did not close it')
        if 'online-popup-true-false' not in ended: result['problems'].append('the online message of the career is not off')
        if 'login-false' not in ended: result['problems'].append('the online message was not looked for')
        done = base/'user/on_restart.log'
        result['tasks'] = done.read_text(encoding='utf8', errors='replace') if done.exists() else ''
        skip = {*TASKS, 'pending', 'step', 'text', 'trace', 'selectdelay'}
        for k in chosen:
            if k in skip: continue
            if chosen[k] != after.get(k): result['problems'].append(f'{k}: chosen {chosen[k]}, after the restart {after.get(k)}')
        result.update(before=before, chosen=chosen, after=after,
                      same=[k for k in chosen if k not in skip and chosen[k] == before.get(k)])
    except Exception as e:
        result['problems'].append(repr(e))
    finally:
        pid = game()
        if pid: subprocess.run(['taskkill', '/F', '/PID', str(pid)], capture_output=True)
        time.sleep(1); proc.poll() is None and proc.kill()
        packed()
        for z in zips: z.unlink(missing_ok=True)
    if a.kept: # the same key from another start gives another value
        first = json.loads((a.kept/'menu.json').read_text(encoding='utf8'))['options']
        result['problems'] += [f'{k}: the game did not keep {v}' for k, v in first.items()
                               if k.startswith('set-') and result['options'].get(k) == v]
    (a.out/'menu.json').write_text(json.dumps(result, indent=1, ensure_ascii=False), encoding='utf8')
    print(json.dumps(result, indent=1, ensure_ascii=False))
    return 1 if result['problems'] else 0

if __name__ == '__main__':
    sys.exit(main())
