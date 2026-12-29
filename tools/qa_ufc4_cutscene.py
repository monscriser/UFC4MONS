"""Windows QA of the fight's opening cutscenes: Cross up to the loading screen, then hands off.

Run with the embedded Python from qa/ref132/<release> (the game stays minimized):
  python -B qa_ufc4_cutscene.py GAME RUNTIME TAG [--seconds N] [--stop N] [--shots N] [NAME=VALUE ...]
Uses the QA save and the options the launcher uses on the Ally; NAME=VALUE overrides them. Writes
runtime.log, frames.csv, captures and cutscene.json (averages by draws per frame) to qa/cut-*.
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
    env_over = dict(ALLY, **dict(e.split('=', 1) for e in a.env))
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
            press, shot, seen = 28.0, a.stop+a.shots, False
            while proc.poll() is None:
                t = time.monotonic()-start
                ok = q.watch(proc.pid)
                seen |= ok
                if seen and not ok: lost.append(round(t, 2))
                if t > a.seconds+20 or (t > 15 and not seen):
                    proc.kill()
                    return wait()
                if press <= t and press <= a.stop:
                    pad.write_bytes(b'cross'); time.sleep(.19); pad.write_bytes(b'')
                    press += 3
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
    result = dict(tag=a.tag, code=code, runtime=q.digest(a.runtime), env=env_over, lost=len(lost), draws=summary(run))
    (run/'cutscene.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(dict(code=code, lost=len(lost), draws=result['draws']), indent=1))
    return 0 if code in (0, 142) else 2

if __name__ == '__main__':
    sys.exit(main())
