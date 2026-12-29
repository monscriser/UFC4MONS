#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""In-fight A/B on the ROG Ally: one game process, conditions alternated every few seconds.

Separate runs are not comparable by average FPS: replays and round breaks (500-700 draws) run at
80-95 FPS and fill 12 to 43% of a run depending on how the fight goes. Here every condition sees
the same fight, in rotating order, and only frames of --draws are counted.

Conditions are CPU sets of the game's own threads (taskset syntax), e.g. all=0-15 half=0-7, or
masks for BB_TOGGLE_FILE (bbport_toggles.h: a set bit switches that feature off), e.g.
aniso16=toggle:0 game=toggle:0x2000000000000000.
Nothing system-wide is changed.
"""
import argparse
import importlib.util
import os
import statistics
import threading
import time
from pathlib import Path

spec = importlib.util.spec_from_file_location("bench", Path(__file__).with_name("bench_ally_20w.py"))
bench = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bench)


def cpus(text):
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


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawTextHelpFormatter)
    ap.add_argument("conditions", nargs="+", help="name=cpulist")
    ap.add_argument("--preset", default="H1_radv_dcc")
    ap.add_argument("--slot", type=float, default=5.0)
    ap.add_argument("--rounds", type=int, default=3)
    ap.add_argument("--settle", type=float, default=1.0, help="seconds dropped after each switch")
    ap.add_argument("--draws", default="700-1000")
    ap.add_argument("--binary", type=Path, default=Path(__file__).parents[1] / "out/sacredfire")
    a = ap.parse_args()
    conds = [(c.split("=")[0], cpus(c.split("=")[1])) for c in a.conditions]
    lo, hi = map(float, a.draws.split("-"))
    toggles = bench.MEAS_DIR / "liveab_toggles.txt"
    toggles.write_text("0 0\n")
    os.environ["BB_TOGGLE_FILE"] = str(toggles)
    before = set(bench.MEAS_DIR.glob("ally20w_liveab_*"))
    seconds = a.slot * a.rounds * len(conds) + 4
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
                except OSError:
                    pass
    run = (set(bench.MEAS_DIR.glob("ally20w_liveab_*")) - before).pop()
    csv = run / "frames.csv"
    # The fight: the same rule as bench (650+ draws, ten frames in a row at the tail).
    while t.is_alive():
        time.sleep(0.5)
        if csv.exists():
            tail = rows(csv)[-12:]
            if len(tail) == 12 and all(d >= 650 for _, d in tail[:-1]):
                break
    marks = []
    freq = Path("/sys/class/hwmon/hwmon4/freq1_input")
    for r in range(a.rounds):
        for name, mask in conds[r % len(conds):] + conds[:r % len(conds)]:
            if not t.is_alive():
                break
            if isinstance(mask, int):
                toggles.write_text(f"{mask} 0\n")
            for tid in [] if isinstance(mask, int) else os.listdir(f"/proc/{pid}/task"):
                try:
                    os.sched_setaffinity(int(tid), mask)
                except OSError:
                    pass
            time.sleep(a.settle)
            begin, mhz, end_at = len(rows(csv)), [], time.monotonic() + a.slot - a.settle
            while time.monotonic() < end_at:
                mhz.append(int(freq.read_text()) / 1e6)
                time.sleep(0.2)
            marks.append((name, begin, len(rows(csv)) - 1, statistics.mean(mhz)))
    t.join()
    data = rows(csv)
    print(f"{'condition':12s} {'FPS':>6s} {'P50':>6s} {'P99':>6s} {'draws':>6s} {'GPU MHz':>7s} {'frames':>6s}  FPS per slot")
    for name, _ in conds:
        slots = [([f for f in data[b:e] if lo <= f[1] < hi], m) for n, b, e, m in marks if n == name]
        slots = [(f, m) for f, m in slots if len(f) >= 60]
        if not slots:
            print(name, "no frames in range")
            continue
        fr = [x for f, _ in slots for x in f]
        ms = sorted(x[0] for x in fr)
        print(f"{name:12s} {1000 * len(ms) / sum(ms):6.2f} {ms[len(ms) // 2]:6.2f} {ms[int(len(ms) * .99)]:6.2f} "
              f"{sum(x[1] for x in fr) / len(fr):6.0f} {statistics.mean(m for _, m in slots):7.0f} {len(ms):6d}  "
              + " ".join(f"{1000 * len(f) / sum(x[0] for x in f):.1f}" for f, _ in slots))
    print("run:", run)


if __name__ == "__main__":
    main()
