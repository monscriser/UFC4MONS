"""Windows QA of the fight's opening cutscenes: Cross up to the loading screen, then hands off.

Run with the embedded Python from qa/ref132/<release> (the game stays minimized):
  python -B qa_ufc4_cutscene.py GAME RUNTIME TAG [--seconds N] [--stop N] [--shots N]
      [--two T] [--every N] [NAME=VALUE ...]
Uses the QA save and the options the launcher uses on the Ally; NAME=VALUE overrides them. Writes
runtime.log, frames.csv, captures and cutscene.json (averages by draws per frame) to qa/cut-*.
--two T connects a scripted second controller T seconds after the start. --stop past the loading
screen keeps both pressing Cross every --every seconds (a fight instead of the cutscenes).
Counts per frame (write faults, protect calls) carry over to the Ally; times do not.
"""
import argparse, csv, json, subprocess, sys, time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import qa_ufc4_windows as q

ALLY = dict(BB_WRITE_STEP='1', BB_WRITE_WINDOW='1', BB_WRITE_WINDOW_MAX_BYTES='256', BB_READBACK_LINEAR_ONLY='s',
            BB_DEFERRED_READBACK='1', BB_PREUPLOAD='0', BB_PREP_WORKERS='2', BB_COPY_THREADS='1', BB_TIMER_SLEEP='1',
            BB_TIMER_SPIN_US='0', BB_PIPE_SPIN_US='0', BB_GPU_SPIN_US='0', BB_RECORD_SPIN_US='0', BB_NEO='1',
            BB_FUSED_MAD='1', BB_BP5240='1', BB_GUEST_MXCSR='1', BB_GC_STALE_SECONDS='60', BB_AA='smaa')
COLS = ['frame_ms', 'stage_a_cpu_ms', 'protect_ms', 'write_fault_ms', 'kernel_ms', 'tick_wait_ms', 'buffer_mb']

def summary(folder, skip=0.0):
    out = {}
    rows = [r for r in csv.DictReader((folder/'frames.csv').open()) if r.get('flip_eop')]
    for lo, hi in ((600, 1000), (1000, 1400), (1400, 1800), (1800, 3000)):
        s = [r for r in rows if lo <= int(r['draws']) < hi and r['compiles'] == '0' and float(r['t_s']) >= skip]
        if len(s) >= 30:
            ms = sorted(float(r['frame_ms']) for r in s)
            out[f'{lo}-{hi}'] = dict(frames=len(s), draws=round(sum(int(r['draws']) for r in s)/len(s)),
                p50=ms[len(ms)//2], p99=ms[int(len(ms)*.99)],
                **{c: round(sum(float(r[c]) for r in s)/len(s), 3) for c in COLS})
    return out

def main():
    p = argparse.ArgumentParser()
    p.add_argument('game', type=Path); p.add_argument('runtime', type=Path); p.add_argument('tag')
    p.add_argument('--seconds', type=int, default=150)
    p.add_argument('--stop', type=float, default=77, help='last Cross, seconds after the start')
    p.add_argument('--shots', type=float, default=8, help='seconds between captures after --stop')
    p.add_argument('--two', type=float, help='connect controller 2 at this time (seconds)')
    p.add_argument('--every', type=float, default=3, help='seconds between Cross presses')
    p.add_argument('--first-shot', type=float, help='first capture (default: after --stop)')
    p.add_argument('--press', action='append', default=[], metavar='T:PAD:BUTTON',
                   help='extra press, e.g. 48:1:options (repeatable)')
    p.add_argument('--quiet', type=float, nargs=2, default=(0, 0), help='no Cross between these seconds')
    p.add_argument('env', nargs='*')
    a = p.parse_args()
    if q.qa.name != 'qa' or q.root.parent.name != 'ref132' or not a.runtime.is_file():
        raise SystemExit('Run from qa/ref132/<release> with an existing runtime')
    sys.path.insert(0, str(q.root))
    import launcher
    run = q.qa/time.strftime(f'cut-%Y%m%d-%H%M%S-{a.tag}'); run.mkdir()
    print(run, flush=True)
    pad, snap = run/'pad.txt', run/'snap'
    pad.write_bytes(b'')
    pad2 = run/'pad2.txt'
    env_over = dict(ALLY, **({'BB_PAD_FILE2': str(pad2)} if a.two is not None else {}), **dict(e.split('=', 1) for e in a.env))
    launcher.ensure_videoheap_config = launcher.apply_button_icon_style = launcher.restore_clean_dodads_if_modified = lambda *x, **k: None
    launcher.load_tuning = lambda _: dict(frame_stats=True, runtime_env={
        'BB_PAD_FILE': str(pad), 'BB_FRAME_LOG': str(run/'frames.csv'), 'BB_DUMP_DIR': str(run),
        'BB_PRESENT_DUMP_TRIGGER': str(snap)})
    real, start = subprocess.Popen, time.monotonic()
    lost = []
    def popen(args, **kw):
        if kw.get('env') is None or 'ufc4-runtime' not in str(args[0]):
            return real(args, **kw)
        kw['env'].update(env_over)
        info = subprocess.STARTUPINFO()
        info.dwFlags |= subprocess.STARTF_USESHOWWINDOW
        info.wShowWindow = 7  # SW_SHOWMINNOACTIVE
        proc = real([str(a.runtime.resolve()), *args[1:]], startupinfo=info, **kw)
        wait = proc.wait
        def supervise(timeout=None):
            press, shot, seen = 28.0, a.stop+a.shots if a.first_shot is None else a.first_shot, False
            extra = sorted((float(t), n, b) for t, n, b in (x.split(':') for x in a.press))
            while proc.poll() is None:
                t = time.monotonic()-start
                ok = q.watch(proc.pid)
                seen |= ok
                if seen and not ok and t < a.seconds: lost.append(round(t, 2))
                if t > a.seconds+20 or (t > 15 and not seen):
                    proc.kill()
                    return wait()
                if a.two is not None and t >= a.two and not pad2.exists(): pad2.write_bytes(b'')
                if extra and t >= extra[0][0]:
                    _, n, button = extra.pop(0)
                    f = pad2 if n == '2' else pad
                    f.write_bytes(button.encode()); time.sleep(.19); f.write_bytes(b'')
                if a.quiet[0] <= press < a.quiet[1]: press = a.quiet[1]
                if press <= t and press <= a.stop:
                    pads = [pad, pad2] if pad2.exists() else [pad]
                    for f in pads: f.write_bytes(b'cross')
                    time.sleep(.19)
                    for f in pads: f.write_bytes(b'')
                    press += a.every
                if a.shots and t >= shot and t < a.seconds-5:
                    snap.touch(); shot += a.shots
                time.sleep(.05)
            return wait()
        proc.wait = supervise
        return proc
    launcher.subprocess.Popen = popen
    saved = sys.stdout, sys.stderr
    with (run/'runtime.log').open('w', encoding='utf8', buffering=1) as f:
        sys.stdout = sys.stderr = f
        try:
            code = launcher.launch(argparse.Namespace(game=a.game.resolve(), settings=q.qa/'uncapped.json',
                                   prepare_only=False, addons='', timeout=a.seconds, no_dialog=True))
        finally:
            sys.stdout, sys.stderr = saved
    result = dict(tag=a.tag, code=code, runtime=q.digest(a.runtime), env=env_over, lost=lost, draws=summary(run))
    (run/'cutscene.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(dict(code=code, lost=lost[:1]+lost[-1:]), indent=1))
    return 0 if code in (0, 142) else 2

if __name__ == '__main__':
    sys.exit(main())
