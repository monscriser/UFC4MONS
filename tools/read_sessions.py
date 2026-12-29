#!/usr/bin/env python3
"""Reads the sessions the launcher recorded while the player played.

    tools/read_sessions.py [--last N] [DIR]      (default: ~/.local/share/UFC4MONS/measurements)
"""
import argparse
import csv
import re
from collections import Counter
from pathlib import Path


def num(v):
    try:
        return float(v)
    except (TypeError, ValueError):
        return None


def pct(values, p):
    values = sorted(values)
    return values[min(len(values) - 1, int(len(values) * p))] if values else 0.0


def report(run: Path):
    print(f"\n=== {run.name}")
    env = dict(l.split("=", 1) for l in (run / "effective_env.txt").read_text().splitlines() if "=" in l)
    print("   " + ", ".join(f"{k[3:]}={env.get(k, '-')}" for k in
                            ("BB_FPS_LIMIT", "BB_NEO", "BB_INTERNAL_WIDTH", "BB_FULLSCREEN", "BB_PREP_WORKERS")))
    with open(run / "frames.csv", newline="") as f:
        rows = [r for r in csv.DictReader(f) if num(r.get("frame_ms")) and num(r.get("draws")) is not None]
    if not rows:
        print("   no frames")
        return
    print(f"   {num(rows[-1]['t_s']) / 60:.1f} min, {len(rows)} frames")
    bands = (("menus/loading <500", 0, 500), ("light 500-700", 500, 700), ("fight 700-1000", 700, 1000),
             ("heavy >1000", 1000, 1e9))
    for name, lo, hi in bands:
        ms = [num(r["frame_ms"]) for r in rows if lo <= num(r["draws"]) < hi]
        if len(ms) > 60:
            print(f"   {name:20} {1000 * len(ms) / sum(ms):6.1f} FPS  1% low {1000 / pct(ms, .99):5.1f}  "
                  f">33 ms: {sum(m > 33.4 for m in ms):4}  >100 ms: {sum(m > 100 for m in ms):3}  {len(ms)} frames")
    print("   worst frames in a fight (what happened in them):")
    worst = sorted((r for r in rows if num(r["draws"]) >= 500), key=lambda r: -num(r["frame_ms"]))[:10]
    for r in sorted(worst, key=lambda r: num(r["t_s"])):
        print(f"     {num(r['t_s']):7.1f}s {num(r['frame_ms']):6.0f} ms  draws {r['draws']:>5}  shaders {r['compiles']:>3}  "
              f"textures {num(r['image_mb']):6.1f} MB  new memory {num(r['alloc_mb']):6.1f} MB  "
              f"GPU wait {num(r['tick_wait_ms']):5.1f} ms")
    fight, minute = Counter(), Counter()
    for r in rows:
        if num(r["draws"]) >= 700:
            m = int(num(r["t_s"]) // 300)
            fight[m] += num(r["frame_ms"])
            minute[m] += 1
    if len(minute) > 1:
        print("   fight FPS every 5 min: " + ", ".join(
            f"{m * 5}m {1000 * minute[m] / fight[m]:.0f}" for m in sorted(minute) if minute[m] > 300))
    telemetry = run / "telemetry.csv"
    if telemetry.exists():
        with open(telemetry, newline="") as f:
            tel = list(csv.DictReader(f))
        for key, label, scale in (("power_uW", "power W", 1e6), ("gpu_hz", "GPU MHz", 1e6),
                                  ("fclk_mhz", "FCLK MHz", 1), ("temp_mC", "GPU C", 1e3), ("cpu_mC", "CPU C", 1e3),
                                  ("ram_free_MB", "RAM free MB", 1), ("swap_free_MB", "swap free MB", 1),
                                  ("gpu_busy_pct", "GPU %", 1), ("battery_pct", "battery %", 1)):
            v = [x / scale for x in (num(r.get(key)) for r in tel) if x is not None]
            if v:
                print(f"   {label:13} mean {sum(v) / len(v):7.1f}  min {min(v):7.1f}  max {max(v):7.1f}  "
                      f"start {v[0]:7.1f}  end {v[-1]:7.1f}")
    log = (run / "runtime.log").read_text(errors="ignore") if (run / "runtime.log").exists() else ""
    bad = Counter(re.sub(r"0x[0-9a-fA-F]+|\d+", "#", l.strip())[:150] for l in log.splitlines()
                  if re.search(r"(?i)\berror|fail|assert|unhandled|device lost|crash|signal", l))
    for line, n in bad.most_common(12):
        print(f"   log x{n}: {line}")
    print("   log ends with: " + " | ".join(l[:110] for l in log.splitlines()[-2:]))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("dir", nargs="?", type=Path, default=Path.home() / ".local/share/UFC4MONS/measurements")
    ap.add_argument("--last", type=int, default=20)
    a = ap.parse_args()
    runs = sorted(p for p in a.dir.glob("*_jogo") if (p / "frames.csv").exists())
    if not runs:
        raise SystemExit(f"No recorded sessions in {a.dir}")
    for run in runs[-a.last:]:
        report(run)


if __name__ == "__main__":
    main()
