#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""In-fight A/B on the ROG Ally: one game process, conditions alternated every few seconds.

Separate runs are not comparable by average FPS: replays and round breaks (500-700 draws) run at
80-95 FPS and fill 12 to 43% of a run depending on how the fight goes. Here every condition sees
the same fight, in rotating order, and only frames of --draws are counted.

Conditions are CPU sets of the game's own threads (taskset syntax), e.g. all=0-15 half=0-7, or
masks for BB_TOGGLE_FILE (bbport_toggles.h: a set bit switches that feature off), e.g.
aniso16=toggle:0 game=toggle:0x2000000000000000 (with BB_ANISO=16).
tdp:25 sets the three firmware power limits to 25 W through SimpleDeckyTDP: that one is system-wide,
so the value found at the start is put back on every way out (end, error, Ctrl+C, SIGTERM).
"""
import argparse
import importlib.util
import json
import os
import signal
import statistics
import sys
import threading
import time
from pathlib import Path

spec = importlib.util.spec_from_file_location("bench", Path(__file__).with_name("bench_ally_20w.py"))
bench = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bench)


PPT = ("ppt_pl1_spl", "ppt_pl2_sppt", "ppt_pl3_fppt")
PPT_DIR = Path("/sys/class/firmware-attributes/asus-armoury/attributes")


def read_ppt():
    return [int((PPT_DIR / n / "current_value").read_text()) for n in PPT]


DECKY = Path.home() / "homebrew/settings/SimpleDeckyTDP/settings.json"


DECKY_PROFILE = "default"
GPU_DEV = next(Path("/sys/class/drm").glob("card?/device/pp_dpm_fclk")).parent


def decky(changes=None):
    """SimpleDeckyTDP's own profile: the plugin reads the file again every 5 s and applies it."""
    data = json.loads(DECKY.read_text())
    if changes is not None:
        data["tdpProfiles"][DECKY_PROFILE].update(changes)
        tmp = DECKY.with_name("settings.json.live_ab")
        tmp.write_text(json.dumps(data, indent=4))
        tmp.chmod(DECKY.stat().st_mode & 0o777)
        os.replace(tmp, DECKY)
    return data["tdpProfiles"][DECKY_PROFILE]


def gpu_level():
    return (GPU_DEV / "power_dpm_force_performance_level").read_text().strip()


def set_ppt(watts):
    decky({"tdp": watts[0]})
    for _ in range(60):
        if read_ppt() == list(watts):
            return
        time.sleep(0.25)
    raise RuntimeError(f"power limits are {read_ppt()}, wanted {list(watts)}")


def set_gpu(mhz):
    """0: the driver's choice (BALANCE), else the plugin's FIXED mode."""
    decky({"gpuMode": "FIXED", "fixedGpuFrequency": mhz} if mhz else {"gpuMode": "BALANCE"})
    time.sleep(5.5)
    if gpu_level() != ("manual" if mhz else "auto"):
        raise RuntimeError(f"GPU level is {gpu_level()}")


def fclk():
    for line in (GPU_DEV / "pp_dpm_fclk").read_text().splitlines():
        if "*" in line:
            return int(line.split()[1].removesuffix("Mhz"))
    return 0


GAME = []  # the process this script started


def stop_game():
    for pid, exe in GAME:
        try:
            if os.readlink(f"/proc/{pid}/exe") == exe:
                os.kill(pid, signal.SIGTERM)
        except OSError:
            pass


def cpus(text):
    if text.startswith("gpu:"):
        return ("gpu", int(text[4:]))
    if text.startswith("exp:"):
        return "0 " + str(int(text[4:], 0))
    if text.startswith("tdp:"):
        watts = int(text[4:])
        if not 15 <= watts <= 30:
            raise SystemExit("tdp: 15 to 30 W")
        return [watts] * 3
    if text.startswith("toggle:"):
        return int(text[7:], 0)
    out = set()
    for part in text.split(","):
        a, _, b = part.partition("-")
        out.update(range(int(a), int(b or a) + 1))
    return out


def rows(path):
    lines = path.read_text(errors="ignore").splitlines()
    if not lines:
        return []
    head = lines[0].split(",")
    ms, draws = head.index("frame_ms"), head.index("draws")
    out = []
    for line in lines[1:]:
        p = line.split(",")
        try:
            out.append((float(p[ms]), float(p[draws])))
        except (ValueError, IndexError):
            out.append((0.0, 0.0))
    return out


def run():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawTextHelpFormatter)
    ap.add_argument("conditions", nargs="+", help="name=cpulist")
    ap.add_argument("--preset", default="N1_neo", help="N1_neo: the scene at a real 1920x1080")
    ap.add_argument("--slot", type=float, default=5.0)
    ap.add_argument("--rounds", type=int, default=3)
    ap.add_argument("--settle", type=float, default=1.0, help="seconds dropped after each switch")
    ap.add_argument("--draws", default="700-1000")
    ap.add_argument("--binary", type=Path, default=Path(__file__).parents[1] / "out/sacredfire")
    a = ap.parse_args()
    conds = [(c.split("=")[0], [cpus(p) for p in c.split("=")[1].split("+")]) for c in a.conditions]
    lo, hi = map(float, a.draws.split("-"))
    toggles = bench.MEAS_DIR / "liveab_toggles.txt"
    toggles.write_text("0 0\n")
    os.environ["BB_TOGGLE_FILE"] = str(toggles)
    before = set(bench.MEAS_DIR.glob("ally20w_liveab_*"))
    seconds = (a.slot + (7 if any(isinstance(p, (list, tuple)) for _, m in conds for p in m) else 0)) * a.rounds * len(conds) + 4
    t = threading.Thread(target=bench.run_one, args=("liveab", a.binary, bench.PRESETS[a.preset]),
                         kwargs={"combat_seconds": seconds, "max_wall": int(seconds + 130)}, daemon=True)
    t.start()
    pid = None
    while t.is_alive() and pid is None:
        time.sleep(0.5)
        for p in Path("/proc").iterdir():
            if p.name.isdigit():
                try:
                    if os.readlink(p / "exe") == str(a.binary.resolve()):
                        pid = int(p.name)
                        GAME.append((pid, str(a.binary.resolve())))
                except OSError:
                    pass
    run_dir = (set(bench.MEAS_DIR.glob("ally20w_liveab_*")) - before).pop()
    csv = run_dir / "frames.csv"
    # The fight: the same rule as bench (650+ draws, ten frames in a row at the tail).
    while t.is_alive():
        time.sleep(0.5)
        if csv.exists():
            tail = rows(csv)[-12:]
            if len(tail) == 12 and all(d >= 650 for _, d in tail[:-1]):
                break
    marks = []
    freq = Path("/sys/class/hwmon/hwmon4/freq1_input")
    power = Path("/sys/class/hwmon/hwmon4/power1_average")
    for r in range(a.rounds):
        for name, mask in conds[r % len(conds):] + conds[:r % len(conds)]:
            if not t.is_alive():
                break
            for part in mask:
                if isinstance(part, int):
                    toggles.write_text(f"{part} 0\n")
                elif isinstance(part, str):
                    toggles.write_text(part + "\n")
                elif isinstance(part, list):
                    set_ppt(part)
                elif isinstance(part, tuple):
                    set_gpu(part[1])
                else:
                    for tid in os.listdir(f"/proc/{pid}/task"):
                        try:
                            os.sched_setaffinity(int(tid), part)
                        except OSError:
                            pass
            time.sleep(a.settle)
            begin, mhz, watts, fabric, end_at = len(rows(csv)), [], [], [], time.monotonic() + a.slot - a.settle
            while time.monotonic() < end_at:
                mhz.append(int(freq.read_text()) / 1e6)
                watts.append(int(power.read_text()) / 1e6)
                fabric.append(fclk())
                time.sleep(0.2)
            marks.append((name, begin, len(rows(csv)) - 1,
                          (statistics.mean(mhz), statistics.mean(watts), statistics.mean(fabric))))
    t.join()
    data = rows(csv)
    print(f"{'condition':12s} {'FPS':>6s} {'P50':>6s} {'P99':>6s} {'draws':>6s} {'GPU MHz':>7s} {'FCLK':>5s} {'W':>5s} {'frames':>6s}  FPS per slot")
    for name, _ in conds:
        slots = [([f for f in data[b:e] if lo <= f[1] < hi], m) for n, b, e, m in marks if n == name]
        slots = [(f, m) for f, m in slots if len(f) >= 60]
        if not slots:
            print(name, "no frames in range")
            continue
        fr = [x for f, _ in slots for x in f]
        ms = sorted(x[0] for x in fr)
        print(f"{name:12s} {1000 * len(ms) / sum(ms):6.2f} {ms[len(ms) // 2]:6.2f} {ms[int(len(ms) * .99)]:6.2f} "
              f"{sum(x[1] for x in fr) / len(fr):6.0f} {statistics.mean(m[0] for _, m in slots):7.0f} "
              f"{statistics.mean(m[2] for _, m in slots):5.0f} {statistics.mean(m[1] for _, m in slots):5.1f} {len(ms):6d}  "
              + " ".join(f"{1000 * len(f) / sum(x[0] for x in f):.1f}" for f, _ in slots))
    print("run:", run_dir)


def main():
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(143))
    original, profile, level = read_ppt(), decky(), gpu_level()
    try:
        run()
    finally:
        stop_game()
        if decky() != profile:
            decky(profile)
            for _ in range(60):
                if read_ppt() == original and gpu_level() == level:
                    break
                time.sleep(0.25)
        print("power limits:", read_ppt(), "GPU", gpu_level(), "(at the start:", original, level, ")")


if __name__ == "__main__":
    main()
