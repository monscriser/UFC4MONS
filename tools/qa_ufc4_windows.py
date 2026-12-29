"""Windows QA for Native Plus 1.3.2. Run with its embedded Python from its dedicated QA directory."""
import ctypes as c
from ctypes import wintypes as wt
import hashlib, json, shutil, subprocess, sys, time
from pathlib import Path

root = Path.cwd()
qa = root.parents[1]
user = c.windll.user32
enum = c.WINFUNCTYPE(wt.BOOL, wt.HWND, wt.LPARAM)
user.IsIconic.argtypes = [wt.HWND]
user.IsWindowVisible.argtypes = [wt.HWND]
user.ShowWindowAsync.argtypes = [wt.HWND, c.c_int]
user.GetWindowThreadProcessId.argtypes = [wt.HWND, c.POINTER(wt.DWORD)]
user.GetWindowTextW.argtypes = [wt.HWND, wt.LPWSTR, c.c_int]

def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()

def watch(pid):
    seen = []
    @enum
    def visit(hwnd, _):
        owner = wt.DWORD()
        user.GetWindowThreadProcessId(hwnd, c.byref(owner))
        if owner.value == pid and user.IsWindowVisible(hwnd):
            name = c.create_unicode_buffer(256)
            user.GetWindowTextW(hwnd, name, 256)
            if 'UFC' in name.value.upper():
                minimized = bool(user.IsIconic(hwnd))
                if not minimized:
                    user.ShowWindowAsync(hwnd, 7)
                seen.append(minimized)
        return True
    user.EnumWindows(visit, 0)
    return bool(seen) and all(seen)

def run(game, duration, wait_trace=False, readback_trace=False, write_step=False, write_window=False,
        runtime_override=None, window_max_bytes=None, timer_sleep=False,
        readback_linear_only=None, readback_linear_log=False, prep_workers=None, fps_limit=None):
    if qa.name != 'qa' or root.parent.name != 'ref132' or game in root.parents or root in game.parents:
        raise RuntimeError('Use isolated qa/ref132/<release> and external game')
    if shutil.disk_usage(qa).free < 2**30 or not 245 <= duration <= 300:
        raise RuntimeError('Space or duration')
    if digest(root/'launcher.py') != 'a0d6076202dac03aa5f6ba1cefd8a9fbe31952a02da388b427a2d2744d5c625a':
        raise RuntimeError('Unexpected launcher')
    if runtime_override is not None:
        runtime = Path(runtime_override).resolve()
        if not runtime.is_file():
            raise RuntimeError('Missing custom runtime: ' + str(runtime))
        sha = digest(runtime)
    else:
        runtime = root/'bin/ufc4-runtime.exe'
        sha = digest(runtime)
        if sha != 'dc80e2ef31d2a2b7ec6e96aef047ed674a581c98354f6ab00a34f8831791a867':
            raise RuntimeError('Unexpected runtime')
    sys.path.insert(0, str(root))
    import launcher, game_check
    issue = game_check.problem(game)
    if issue or game_check.data_status(game)[0]:
        raise RuntimeError(str(issue or 'Game data'))
    profile = qa/'uncapped.json'
    if digest(profile) != '00fd1bfce3f19a6e866616b6ae3af98240fab9275ce03fe75e4d43da390d67eb':
        raise RuntimeError('Profile drift')
    run_dir = qa/time.strftime('min-%Y%m%d-%H%M%S')
    run_dir.mkdir()
    print(run_dir, flush=True)
    pad = run_dir/'pad.txt'
    pad.write_bytes(b'')
    trigger = run_dir/'snap'
    frames = run_dir/'frames.csv'
    trace = run_dir/'events.txt'
    def event(s):
        with trace.open('a') as f:
            print(f'{time.monotonic()-start:.3f} {s}', file=f)
    # Leave original archives, icon art, and memory budgets untouched.
    launcher.ensure_videoheap_config = launcher.apply_button_icon_style = launcher.restore_clean_dodads_if_modified = lambda *a, **kw: None
    launcher.load_tuning = lambda _: dict(frame_stats=True, runtime_env={
        'BB_PAD_FILE':str(pad), 'BB_FRAME_LOG':str(frames),
        'BB_DUMP_DIR':str(run_dir), 'BB_PRESENT_DUMP_TRIGGER':str(trigger)})
    scenario = 'uncapped-cross3-round1'
    if runtime_override is not None:
        scenario += '-custom-rt'
    if write_window:
        scenario += f'-write-window-{window_max_bytes}' if window_max_bytes else '-write-window'
    elif write_step:
        scenario += '-write-step'
    if timer_sleep:
        scenario += '-timer-sleep'
    if readback_linear_only:
        scenario += f'-rblin-{readback_linear_only}'
    if prep_workers is not None:
        scenario += f'-prep{prep_workers}'
    if fps_limit is not None:
        scenario += f'-fps{fps_limit}'
    if wait_trace:
        scenario += '-wait-trace'
    if readback_trace:
        if wait_trace:
            raise ValueError('Separate diagnostics')
        scenario += '-readbacks'
    original = subprocess.Popen
    child = None
    def start_child(args, **kwargs):
        nonlocal child
        if runtime_override is not None:
            args = [str(runtime), *args[1:]]
        if Path(args[0]).resolve() != runtime or child is not None:
            raise RuntimeError('Unplanned child or retry')
        env = kwargs['env']
        required = dict(BB_FPS_LIMIT='0', BB_PRESENT_MODE='Mailbox', BB_FULLSCREEN='0', BB_INTERNAL_WIDTH='1920',
                        BB_INTERNAL_HEIGHT='1080', UFC4_DLC_UNLOCK='0', UFC4_VANITY_UNLOCK='0')
        if any(env.get(k) != v for k,v in required.items()):
            raise RuntimeError('Effective settings mismatch')
        if write_window:
            env['BB_WRITE_STEP']='1'
            env['BB_WRITE_WINDOW']='1'
            if window_max_bytes:
                env['BB_WRITE_WINDOW_MAX_BYTES']=str(window_max_bytes)
            else:
                env.pop('BB_WRITE_WINDOW_MAX_BYTES',None)
        elif write_step:
            env['BB_WRITE_STEP']='1'
            env.pop('BB_WRITE_WINDOW_MAX_BYTES',None)
            if env.get('BB_WRITE_WINDOW') != '0':
                raise RuntimeError('Unexpected BB_WRITE_WINDOW in write-step')
        elif env.get('BB_WRITE_STEP') != '0' or env.get('BB_WRITE_WINDOW') != '0':
            raise RuntimeError('Unexpected write step/window in control')
        if timer_sleep:
            env['BB_TIMER_SLEEP']='1'
            env['BB_TIMER_SPIN_US']='200'
        else:
            env.pop('BB_TIMER_SLEEP',None)
        if readback_linear_only:
            env['BB_READBACK_LINEAR_ONLY']=str(readback_linear_only)
        else:
            env.pop('BB_READBACK_LINEAR_ONLY',None)
        if readback_linear_log:
            env['BB_READBACK_LINEAR_LOG']='1'
        else:
            env.pop('BB_READBACK_LINEAR_LOG',None)
        if prep_workers is not None:
            env['BB_PREP_WORKERS']=str(prep_workers)
        else:
            env.pop('BB_PREP_WORKERS',None)
        if fps_limit is not None:
            env['BB_FPS_LIMIT']=str(fps_limit)
        if wait_trace:
            env['BB_WAIT_TRACE']='1'
        else:
            env.pop('BB_WAIT_TRACE',None)
        if readback_trace:
            env['BB_READBACK_LOG']=str(run_dir/'readbacks.csv')
        else:
            env.pop('BB_READBACK_LOG',None)
        info = subprocess.STARTUPINFO()
        info.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        info.wShowWindow = 7  # SW_SHOWMINNOACTIVE
        child = original(args, startupinfo=info, **kwargs)
        event(f'pid {child.pid} runtime {sha}')
        return child
    launcher.subprocess.Popen = start_child
    start = time.monotonic()
    def supervise(proc, timeout=None):
        mini = False
        misses = presses = shots = 0
        next_press = 28
        next_snap = None
        scene_at = None
        latest = ''
        last_read = 0
        while proc.poll() is None:
            elapsed = time.monotonic()-start
            if elapsed > duration+15 or (elapsed > 12 and not mini):
                event('abort timeout or not minimized')
                proc.kill()
                proc.wait()
                return 124
            ok = watch(proc.pid)
            if not ok:
                if mini:
                    misses += 1
                    if misses <= 101:
                        event('window unconfirmed')
                time.sleep(.02)
                continue
            if not mini:
                event('minimized confirmed')
                mini = True
            if elapsed-last_read >= .4:
                sys.stdout.flush()
                latest = Path(sys.stdout.name).read_text(encoding='utf8', errors='replace')
                last_read = elapsed
            if len(latest)>50000000 or misses>100:
                event('abort visibility or log limit')
                proc.kill()
                proc.wait()
                return 125
            loaded = 'groundgamehud' in latest or 'package_PTM_Database_UFC_strikes' in latest
            if loaded and scene_at is None:
                scene_at = elapsed
                event('combat assets')
                event(scenario+': continue cross')

                next_snap = elapsed + 4.5
            if shots<2 and (loaded or presses<42) and elapsed>=next_press and 'Frame stats:' in latest and 'pad file:' in latest:
                event('cross')
                try:
                    pad.write_bytes(b'cross')
                    time.sleep(.19)
                finally:
                    pad.write_bytes(b'')
                presses += 1
                next_press = (elapsed if presses == 1 or elapsed-next_press > .25 else next_press) + 3.0
            if next_snap is not None and elapsed>=next_snap and shots<2 and not trigger.exists():
                trigger.touch()
                event('capture requested')
                shots += 1
                next_snap = elapsed+125.25
            time.sleep(max(.005,min(.1,next_press-(time.monotonic()-start))) if shots<2 and (loaded or presses<42) and next_press>elapsed else .1)
        event(f'exit {proc.returncode} visibility misses {misses}')
        return proc.returncode
    # The release's pump drains the child's stdout. Replace only its wait call.
    def managed(args, **kwargs):
        proc = start_child(args, **kwargs)
        wait = proc.wait
        def monitored(timeout=None):
            proc.wait = wait
            return supervise(proc, timeout)
        proc.wait = monitored
        return proc
    launcher.subprocess.Popen = managed
    import argparse
    saved = sys.stdout,sys.stderr
    log = run_dir/'runtime.log'
    try:
        with log.open('w', encoding='utf8', buffering=1) as f:
            sys.stdout = sys.stderr = f
            code = launcher.launch(argparse.Namespace(game=game, settings=profile, prepare_only=False,
                                   addons='', timeout=duration, no_dialog=True))
    finally:
        sys.stdout,sys.stderr = saved
        launcher.subprocess.Popen = original
        if child and child.poll() is None:
            child.kill()
            child.wait()
        pad.write_bytes(b'')
    text = log.read_text(encoding='utf8')
    captures = sorted(run_dir.glob('*_present_1920x1080_*.raw'))
    checks = {'captures':len(captures)==2 and all(p.stat().st_size == 8294400 for p in captures),'install':True,'exit_expected':code in (0,142), 'minimized':'minimized confirmed' in trace.read_text(),
              'cross':'pad file: buttons 0x4000' in text, 'selection':'fighterloadmanager' in text,
              'combat_assets':'groundgamehud' in text, 'frames':frames.exists() and frames.stat().st_size>2000}
    result = dict(scenario=scenario, checks=checks,code=code,profile=digest(profile),runtime=sha,log=digest(log))
    (run_dir/'result.json').write_text(json.dumps(result,indent=2))
    print(result)
    # Ranges remain provisional until both HUD images and clock progression are reviewed.
    if all(checks.values()):
        sys.path.insert(0,str(Path(__file__).resolve().parent))
        from qa_ufc4_review import review
        from qa_ufc4_counters import validate_runtime, profile as counters
        try:
            validate_runtime(text)
            print(review(run_dir))
            (run_dir/'counters.json').write_text(json.dumps(counters(run_dir),indent=2))
            result['window']='pending visual confirmation'
        except ValueError as exc:
            result['window']='rejected: '+str(exc)
            print('Rejected:',exc)
            return 3
        finally:
            (run_dir/'result.json').write_text(json.dumps(result,indent=2))
    return 0 if all(checks.values()) else 2

if __name__ == '__main__':
    extra = sys.argv[3:]
    def opt_val(flag):
        return extra[extra.index(flag)+1] if flag in extra else None
    rt_ovr = opt_val('--runtime')
    wmax = opt_val('--window-max-bytes')
    rblin = opt_val('--readback-linear-only')
    pworkers = opt_val('--prep-workers')
    fpslim = opt_val('--fps-limit')
    sys.exit(run(Path(sys.argv[1]).resolve(), int(sys.argv[2]),
                 '--wait-trace' in extra, '--readback-trace' in extra,
                 '--write-step' in extra, '--write-window' in extra,
                 rt_ovr, int(wmax) if wmax is not None else None,
                 '--timer-sleep' in extra, rblin,
                 '--readback-linear-log' in extra,
                 int(pworkers) if pworkers is not None else None,
                 int(fpslim) if fpslim is not None else None))
