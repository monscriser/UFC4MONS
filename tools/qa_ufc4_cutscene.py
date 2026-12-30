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
import _winapi, argparse, csv, json, msvcrt, os, re, subprocess, sys, time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import qa_ufc4_windows as q

ALLY = dict(BB_WRITE_STEP='1', BB_WRITE_WINDOW='1', BB_WRITE_WINDOW_MAX_BYTES='256', BB_READBACK_LINEAR_ONLY='s',
            BB_DEFERRED_READBACK='1', BB_PREUPLOAD='0', BB_PREP_WORKERS='2', BB_COPY_THREADS='4', BB_TIMER_SLEEP='1',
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

def windows(pid):
    import ctypes as c, ctypes.wintypes as w
    user, found = c.windll.user32, []
    @c.WINFUNCTYPE(c.c_bool, w.HWND, w.LPARAM)
    def each(h, _):
        owner = w.DWORD(); user.GetWindowThreadProcessId(h, c.byref(owner))
        if owner.value == pid and user.IsWindowVisible(h): found.append(h)
        return True
    user.EnumWindows(each, 0)
    return found

def behind(pid):
    """Keeps the window under every other one, without the focus."""
    import ctypes as c, ctypes.wintypes as w
    found = windows(pid)
    for h in found: c.windll.user32.SetWindowPos(w.HWND(h), w.HWND(1), 0, 0, 0, 0, 0x13)
    return bool(found)

def picture(pid, path):
    """The window's own content (PrintWindow), whatever covers it."""
    import ctypes as c, ctypes.wintypes as w, struct, zlib
    user, gdi = c.windll.user32, c.windll.gdi32
    for f in (user.GetDC, gdi.CreateCompatibleDC, gdi.CreateCompatibleBitmap, gdi.SelectObject): f.restype = c.c_void_p
    for h in windows(pid)[:1]:
        r = w.RECT(); user.GetClientRect(w.HWND(h), c.byref(r)); W, H = r.right, r.bottom
        dc = c.c_void_p(user.GetDC(None)); mem = c.c_void_p(gdi.CreateCompatibleDC(dc))
        bmp = c.c_void_p(gdi.CreateCompatibleBitmap(dc, W, H)); old = c.c_void_p(gdi.SelectObject(mem, bmp))
        user.PrintWindow(w.HWND(h), mem, 3)  # client area, composed content
        head = c.create_string_buffer(struct.pack('<IiiHHIIiiII', 40, W, -H, 1, 32, 0, 0, 0, 0, 0, 0))
        data = c.create_string_buffer(W*H*4); gdi.GetDIBits(mem, bmp, 0, H, data, head, 0)
        gdi.SelectObject(mem, old); gdi.DeleteObject(bmp); gdi.DeleteDC(mem); user.ReleaseDC(None, dc)
        rgb = bytearray(W*H*3); raw = data.raw
        rgb[0::3], rgb[1::3], rgb[2::3] = raw[2::4], raw[1::4], raw[0::4]
        rows = b''.join(b'\0'+bytes(rgb[y*W*3:(y+1)*W*3]) for y in range(H))
        part = lambda t, d: struct.pack('>I', len(d))+t+d+struct.pack('>I', zlib.crc32(t+d))
        path.write_bytes(b'\x89PNG\r\n\x1a\n'+part(b'IHDR', struct.pack('>IIBBBBB', W, H, 8, 2, 0, 0, 0))+
                         part(b'IDAT', zlib.compress(rows, 1))+part(b'IEND', b''))

TRACE = re.compile(r'\[(\d+):([\d.]+)\] UFC4MONS menu: trace-(queue|request|complete)-(\S+)')

def fighter_times(text):
    """The selection's trace (UFC4_UI_TRACE=1): per fighter shown, from the choice and from the load to its end."""
    chosen, asked, out = {}, {}, []
    for m, s, what, who in TRACE.findall(text):
        t = (int(m)*60+float(s))*1000
        if what == 'queue': chosen[who] = t; asked.pop(who, None)
        elif what == 'request': asked[who] = t
        elif who in chosen:
            out.append(dict(id=who, wait=t-chosen[who], load=t-asked.get(who, chosen[who])))
            del chosen[who]
    return out

class Fighters:
    """Moves on once the fighter chosen has appeared (or after 8 s; 20 s when each is photographed)."""
    SETTLE = 3 # seconds between a fighter's appearance and its capture
    ROUTE = ['down', 'down', 'right', 'up', 'up', 'right', 'down', 'down', 'down', 'left', 'down', 'left', 'up', 'right', 'right']
    def __init__(self, count, log, fast=False, route='', snap=None):
        self.count, self.log, self.fast, self.snap = count, log, fast, snap
        if route: self.ROUTE = route.split(',')
        self.shot = False
        self.started = self.finished = False
        self.moves, self.done, self.at = 0, 0, 0.0
    def step(self, t):
        text = self.log.read_text(encoding='utf8', errors='replace') if self.log.exists() else ''
        events = TRACE.findall(text)
        if not self.started:
            if any(e[2] == 'complete' for e in events):
                self.started, self.at = True, t+2 # the first fighter and the screen's entrance
                self.done = len(fighter_times(text))
            return None
        if self.fast:
            if t < self.at: return None
            self.moves += 1
            self.finished = self.moves > self.count
            self.at = t+(4 if self.moves == self.count else .25)
            return None if self.finished else self.ROUTE[(self.moves-1) % len(self.ROUTE)]
        shown = len(fighter_times(text))
        if t < self.at or (shown <= self.done and self.moves and t < self.at+(20 if self.snap else 8)): return None
        if self.moves >= self.count:
            self.finished = True
            return None
        if self.snap: # the fighter as shown, well after it appeared and before leaving
            if self.shot is False:
                self.shot, self.at = None, t+self.SETTLE
                return None
            if self.shot is None:
                self.snap.touch(); self.shot, self.at = True, t+.5
                return None
            self.shot = False
        self.done, self.at = shown, t+1
        self.moves += 1
        return self.ROUTE[(self.moves-1) % len(self.ROUTE)]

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
    p.add_argument('--menu', action='store_true', help='Cross until the main menu opens; --press, --first-shot and '
                   '--seconds then count from there (--seconds keeps 60 s for the start)')
    p.add_argument('--visible', action='store_true', help='window behind the others, never focused, instead of '
                   'minimised: also saves what the runtime draws over the game (window-N.png)')
    p.add_argument('--fighters', type=int, default=0, metavar='N', help='Cross until the fighter selection, go through N '
                   'fighters there, each once the one before has appeared, print the times and end')
    p.add_argument('--fast', action='store_true', help='with --fighters: one every 0.25 s without waiting; the last one must appear')
    p.add_argument('--route', default='', help='with --fighters: moves to repeat, e.g. right,left (default: a tour)')
    p.add_argument('--snap-each', action='store_true', help='with --fighters: one capture of each fighter shown')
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
    if a.fighters: # the trace is in the menu's Lua files
        env_over = {'UFC4_UI_DIR': str(Path(__file__).resolve().parents[1]/'scripts/ufc4_ui'), 'UFC4_UI_TRACE': '1', **env_over}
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
        info.wShowWindow = 4 if a.visible else 7  # SW_SHOWNOACTIVATE, SW_SHOWMINNOACTIVE
        # Python's pipe holds 4 KB: the runtime's reports would wait for the reader, inside a frame.
        read, write = (msvcrt.open_osfhandle(h, 0) for h in _winapi.CreatePipe(None, 1 << 20))
        os.set_inheritable(write, True)
        kw['stdout'] = write
        text = kw.get('text') or kw.get('universal_newlines') or kw.get('encoding')
        proc = real([str(a.runtime.resolve()), *args[1:]], startupinfo=info, **kw)
        os.close(write)
        proc.stdout = os.fdopen(read, 'r', encoding=kw.get('encoding') or 'utf8', errors='replace') if text else os.fdopen(read, 'rb')
        wait = proc.wait
        def supervise(timeout=None):
            menu, log = None, run/'runtime.log'
            after = a.seconds
            if a.menu: a.stop, a.seconds = 1e9, a.seconds+210
            walk = Fighters(a.fighters, log, a.fast, a.route, snap if a.snap_each else None) if a.fighters else None
            press, shot, seen = 28.0, a.stop+a.shots if a.first_shot is None else a.first_shot, False
            extra = sorted((float(t), n, b) for t, n, b in (x.split(':') for x in a.press))
            while proc.poll() is None:
                t = time.monotonic()-start
                ok = behind(proc.pid) if a.visible else q.watch(proc.pid)
                seen |= ok
                if a.menu and menu is None:
                    if b'main/vvms/mainmenu/mainmenuconsumer' in log.read_bytes():
                        menu = t+3 # the menu's entrance
                        a.stop, shot = 0, menu+(a.first_shot or 0)
                        extra = [(x+menu, n, b) for x, n, b in extra]
                        a.seconds = menu+after
                        run.joinpath('menu.txt').write_text(str(menu))
                    elif t > 200:
                        proc.kill()
                        return wait()
                if menu and t > a.seconds:
                    proc.kill()
                    return wait()
                if seen and not ok and t < a.seconds: lost.append(round(t, 2))
                if t > a.seconds+20 or (t > 15 and not seen):
                    proc.kill()
                    return wait()
                if a.two is not None and t >= a.two and not pad2.exists(): pad2.write_bytes(b'')
                if extra and (menu or not a.menu) and t >= extra[0][0]:
                    _, n, button = extra.pop(0)
                    f = pad2 if n == '2' else pad
                    f.write_bytes(button.encode()); time.sleep(.19); f.write_bytes(b'')
                if walk:
                    button = walk.step(t)
                    if walk.started: a.stop = 0
                    if button:
                        pad.write_bytes(button.encode()); time.sleep(.08); pad.write_bytes(b'')
                    if walk.finished:
                        proc.kill()
                        return wait()
                if a.quiet[0] <= press < a.quiet[1]: press = a.quiet[1]
                if press <= t and press <= a.stop:
                    pads = [pad, pad2] if pad2.exists() else [pad]
                    for f in pads: f.write_bytes(b'cross')
                    time.sleep(.19)
                    for f in pads: f.write_bytes(b'')
                    press += a.every
                if a.shots and (menu or not a.menu) and t >= shot and t < a.seconds-(1 if menu else 5):
                    snap.touch(); shot += a.shots
                    if a.visible: picture(proc.pid, run/f'window-{int(t*10):05d}.png')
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
                                   prepare_only=False, addons='', timeout=a.seconds+210 if a.menu else a.seconds, no_dialog=True))
        finally:
            sys.stdout, sys.stderr = saved
    if a.fighters:
        text = (run/'runtime.log').read_text(encoding='utf8', errors='replace')
        times = fighter_times(text)
        if a.fast:
            events = TRACE.findall(text)
            chosen, loaded = ([e[3] for e in events if e[2] == what] for what in ('queue', 'complete'))
            good = bool(chosen) and loaded[-1:] == chosen[-1:]
            print(f'fast: {len(chosen)} choices, {len(loaded)} loads, last chosen {chosen[-1:]}, last shown {loaded[-1:]}: {"OK" if good else "FAILED"}')
            return 0 if good else 3
        (run/'fighters.json').write_text(json.dumps(times, indent=1))
        for x in times: print('fighter {id:>6}: {wait:6.0f} ms after the choice, {load:6.0f} ms of them loading'.format(**x))
        ordered = sorted(x['wait'] for x in times)
        if len(times) < a.fighters:
            print(f'INCOMPLETE: {len(times)} of {a.fighters} fighters')
            return 3
        print(f'fighters: {len(times)}, median {ordered[len(ordered)//2]:.0f} ms, worst {ordered[-1]:.0f} ms')
        return 0
    result = dict(tag=a.tag, code=code, runtime=q.digest(a.runtime), env=env_over, lost=lost, draws=summary(run))
    (run/'cutscene.json').write_text(json.dumps(result, indent=1))
    print(json.dumps(dict(code=code, lost=lost[:1]+lost[-1:]), indent=1))
    return 0 if code in (0, 142) else 2

if __name__ == '__main__':
    sys.exit(main())
