#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""One run, every measurement: play one fight and pack all that an analysis needs.

BB_GPU_PROFILE=3 takes turns of 5 s: no timestamps (the real frame rate), GPU time per pass, GPU time
per shader. A thread samples the machine once a second (clocks, temperatures, memory, threads).
Result: measurements/<run>/report.md, report.json, the raw CSV files and the
log, and <run>.tar.gz to take to another computer. No game file, save or shader is included.

usage: tools/measure_all.py [--seconds 120] [--tag NAME] [--env BB_AA=msaa4 ...]
       tools/measure_all.py --report RUN_DIR      (analyse an existing run again)
"""
import argparse
import collections
import csv
import importlib.util
import json
import os
import platform
import re
import subprocess
import tarfile
import threading
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("bench", HERE / "bench_ally_20w.py")
bench = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bench)


def hwmon(name):
    for d in Path("/sys/class/hwmon").glob("hwmon*"):
        if (d / "name").read_text().strip() == name:
            return d
    return Path("/nonexistent")


def text(path):
    try:
        return Path(path).read_text().strip()
    except OSError:
        return ""


def number(path, scale=1.0):
    try:
        return round(int(text(path)) / scale, 2)
    except ValueError:
        return ""


def game_pid():
    """The process with the most threads: the runtime also has small helpers of the same name."""
    found = []
    for name in ("sacredfire", "sacredfire-game"):
        for pid in subprocess.run(["pgrep", "-x", name], capture_output=True, text=True).stdout.split():
            found.append((len(list(Path(f"/proc/{pid}/task").glob("*"))), int(pid)))
    return max(found)[1] if found else None


def thread_ticks(pid):
    ticks = {}
    for stat in Path(f"/proc/{pid}/task").glob("*/stat"):
        try:
            head, tail = stat.read_text().rsplit(")", 1)
        except OSError:
            continue
        field = tail.split()
        ticks[f"{head.split('(', 1)[1]}#{stat.parent.name}"] = int(field[11]) + int(field[12])
    return ticks


def sample(run_dir, stop):
    """system.csv once a second and threads.json (CPU share of the game's threads in the fight)."""
    gpu, cpu, fans = hwmon("amdgpu"), hwmon("k10temp"), hwmon("asus")
    card = next(Path("/sys/class/drm").glob("card?/device/pp_dpm_fclk")).parent
    cores = sorted(Path("/sys/devices/system/cpu").glob("cpu[0-9]*/cpufreq/scaling_cur_freq"))
    ppt = Path("/sys/class/firmware-attributes/asus-armoury/attributes")
    active = lambda f: next((l.split(":")[1].strip(" *Mhz") for l in text(card / f).splitlines() if "*" in l), "")
    begin, first, begin_time, pid = time.monotonic(), None, 0.0, None
    with open(run_dir / "system.csv", "w", newline="") as f:
        out = csv.writer(f)
        out.writerow(["t_s", "power_w", "limit_w", "gpu_c", "cpu_c", "fan_rpm", "fclk_mhz", "mclk_mhz", "cpu_mhz_avg",
                      "cpu_mhz_max", "ram_free_mb", "swap_used_mb", "game_rss_mb", "platform_profile", "on_ac"])
        while not stop.wait(1.0):
            pid = pid if pid and Path(f"/proc/{pid}").exists() else game_pid()
            mem = dict(re.findall(r"^(\w+):\s+(\d+)", text("/proc/meminfo"), re.M))
            mhz = [int(v) / 1000 for v in map(text, cores) if v] or [0]
            rss = re.search(r"VmRSS:\s+(\d+)", text(f"/proc/{pid}/status")) if pid else None
            t = time.monotonic() - begin
            out.writerow([round(t, 1), number(gpu / "power1_average", 1e6), number(ppt / "ppt_pl1_spl/current_value"),
                          number(gpu / "temp1_input", 1e3), number(cpu / "temp1_input", 1e3), number(fans / "fan1_input"),
                          active("pp_dpm_fclk"), active("pp_dpm_mclk"), round(sum(mhz) / len(mhz)), round(max(mhz)),
                          int(mem.get("MemAvailable", 0)) // 1024,
                          (int(mem.get("SwapTotal", 0)) - int(mem.get("SwapFree", 0))) // 1024,
                          int(rss[1]) // 1024 if rss else "", text("/sys/firmware/acpi/platform_profile"),
                          text(hwmon("AC0") / "../../online") or text("/sys/class/power_supply/AC0/online")])
            f.flush()
            if pid and t > 95:
                now = thread_ticks(pid)
                if first is None:
                    first, begin_time = now, time.monotonic()
                elif now:
                    span = (time.monotonic() - begin_time) * os.sysconf("SC_CLK_TCK")
                    share = {k: round(100 * (v - first.get(k, v)) / span, 1) for k, v in now.items()}
                    top = dict(sorted(share.items(), key=lambda x: -x[1])[:25])
                    (run_dir / "threads.json").write_text(json.dumps(top, indent=1))


def profile(log):
    """GPU ms per frame by label, for the passes and the shaders of the fight's windows."""
    result = {}
    phase = "passes"
    sums = {p: [0, 0.0, collections.Counter(), collections.Counter()] for p in ("passes", "shaders")}
    phases = []
    for part in re.split(r"(?=GPU profile: (?:phase|[\d.]+ ms))", log):
        if m := re.match(r"GPU profile: phase (\w+) from frame (\d+)", part):
            phase = m[1]
            phases.append((phase, int(m[2])))
            continue
        m = re.match(r"GPU profile: ([\d.]+) ms/frame over (\d+) frames, (\d+) labels", part)
        if not m or phase not in sums:
            continue
        lines = re.findall(r"^ +([\d.]+) ms/frame +([\d.]+)/frame  (.*)$", part, re.M)
        ms, frames = float(m[1]), int(m[2])
        # A fight: shadow maps and a long list of labels, not a menu.
        if frames < 100 or int(m[3]) < 40 or not any("1024x1024 [- ]" in l[2] for l in lines):
            continue
        s = sums[phase]
        s[0] += frames
        s[1] += ms * frames
        for a, n, label in lines:
            s[2][label] += float(a) * frames
            s[3][label] += float(n) * frames
    for name, (frames, total, by_label, segments) in sums.items():
        if frames:
            result[name] = {"frames": frames, "gpu_ms": round(total / frames, 2),
                            "labels": [{"ms": round(v / frames, 3), "per_frame": round(segments[k] / frames, 1), "what": k}
                                       for k, v in by_label.most_common(60)]}
    return result, phases


def frame_stats(rows):
    ms = sorted(r["frame_ms"] for r in rows)
    if len(ms) < 50:
        return None
    worst = ms[-max(1, len(ms) // 100):]
    mean = lambda k: round(sum(r[k] for r in rows) / len(rows), 2)
    return {"frames": len(ms), "fps": round(1000 * len(ms) / sum(ms), 2), "low1_fps": round(1000 * len(worst) / sum(worst), 2),
            "p50_ms": ms[len(ms) // 2], "p95_ms": ms[int(len(ms) * .95)], "p99_ms": ms[int(len(ms) * .99)],
            **{k: mean(k) for k in ("draws", "dispatches", "submissions", "stage_a_cpu_ms", "present_wait_ms",
                                    "tick_wait_ms", "protect_ms", "write_fault_ms", "guest_copy_mb")}}


def report(run_dir):
    log = (run_dir / "runtime.log").read_text(errors="ignore")
    gpu, phases = profile(log)
    rows = []
    with open(run_dir / "frames.csv") as f:
        for i, r in enumerate(csv.DictReader(f)):
            if r.get("flip_eop") is not None:
                rows.append({"row": i, **{k: float(v or 0) for k, v in r.items()}})
    off, start = [], None  # rows of the windows without timestamps
    for name, frame in phases + [("end", 1 << 31)]:
        if start is not None:
            off.append((start, frame))
        start = frame if name == "off" else None
    if phases:
        off.append((0, phases[0][1]))
    clean = [r for r in rows if any(a + 5 <= r["row"] < b for a, b in off)] if phases else rows
    ready = [r for r in clean if r["compiles"] == 0]
    bands = {f"{a}-{b}": frame_stats([r for r in ready if a <= r["draws"] < b])
             for a, b in ((500, 700), (700, 800), (800, 900), (900, 1000), (1000, 1400), (700, 1000))}
    system = {}
    with open(run_dir / "system.csv") as f:
        fight = [r for r in csv.DictReader(f) if float(r["t_s"]) > 95]
    for key in ("power_w", "limit_w", "gpu_c", "cpu_c", "fan_rpm", "fclk_mhz", "mclk_mhz", "cpu_mhz_avg", "ram_free_mb",
                "swap_used_mb", "game_rss_mb"):
        values = [float(r[key]) for r in fight if r[key]]
        if values:
            system[key] = {"avg": round(sum(values) / len(values), 1), "min": min(values), "max": max(values)}
    errors = {k: len(re.findall(k, log)) for k in ("VUID", "DEVICE_LOST", "SIGSEGV", "out of memory")}
    env = dict(l.split("=", 1) for l in text(run_dir / "effective_env.txt").splitlines() if "=" in l)
    data = {"run": run_dir.name, "commit": text(HERE.parent / "out/VERSION"), "kernel": platform.release(),
            "driver": next(iter(re.findall(r"^.*(?:Mesa|driver).*$", log, re.M)), "").strip()[:200],
            "frames_without_profiler": frame_stats([r for r in ready if r["draws"] >= 500]), "by_draws": bands,
            "compiles_in_fight": int(sum(r["compiles"] for r in rows if r["draws"] >= 500)),
            "worst_frames": sorted(({k: r[k] for k in ("t_s", "frame_ms", "draws", "compiles", "stage_a_cpu_ms",
                                                      "write_fault_ms", "tick_wait_ms")} for r in clean if r["draws"] >= 500),
                                   key=lambda r: -r["frame_ms"])[:15],
            "system": system, "threads_cpu_pct": json.loads(text(run_dir / "threads.json") or "{}"),
            "errors": errors, "gpu": gpu, "settings": env}
    (run_dir / "report.json").write_text(json.dumps(data, indent=1))
    out = [f"# Medição completa: {run_dir.name}", f"Commit `{data['commit']}`, kernel `{data['kernel']}`", "",
           "## Quadros (janelas sem o medidor)", "| draws | quadros | FPS | 1% low | P95 | P99 | CPU ms |", "|---|---|---|---|---|---|---|"]
    for name, s in [("todos", data["frames_without_profiler"]), *bands.items()]:
        if s:
            out.append(f"| {name} | {s['frames']} | {s['fps']} | {s['low1_fps']} | {s['p95_ms']} | {s['p99_ms']} | {s['stage_a_cpu_ms']} |")
    out += ["", f"Compilações na luta: {data['compiles_in_fight']}. Erros: {errors}", "", "## Máquina (luta)", "| | média | mín | máx |", "|---|---|---|---|"]
    out += [f"| {k} | {v['avg']} | {v['min']} | {v['max']} |" for k, v in system.items()]
    out += ["", "## CPU por thread (% de um núcleo)"] + [f"- {k}: {v}" for k, v in list(data["threads_cpu_pct"].items())[:15]]
    for name, title in (("passes", "GPU por passada"), ("shaders", "GPU por shader (só para comparar entre si)")):
        if name in gpu:
            out += ["", f"## {title}: {gpu[name]['gpu_ms']} ms/quadro", "| ms | por quadro | o quê |", "|---|---|---|"]
            out += [f"| {l['ms']} | {l['per_frame']} | {l['what']} |" for l in gpu[name]["labels"][:40]]
    (run_dir / "report.md").write_text("\n".join(out) + "\n")
    archive = run_dir.with_suffix(".tar.gz")
    with tarfile.open(archive, "w:gz") as tar:
        for f in sorted(run_dir.iterdir()):
            if f.suffix in (".md", ".json", ".csv", ".txt", ".log"):
                tar.add(f, f"{run_dir.name}/{f.name}")
    print("\n".join(out[:20]))
    print(f"\n{run_dir / 'report.md'}\n{archive}")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--seconds", type=int, default=120)
    ap.add_argument("--tag", default="full")
    ap.add_argument("--env", nargs="*", default=[])
    ap.add_argument("--binary", type=Path, default=HERE.parent / "out/sacredfire")
    ap.add_argument("--report", type=Path)
    a = ap.parse_args()
    if a.report:
        return report(a.report)
    before = set(bench.MEAS_DIR.glob("ally20w_*"))
    env = {**bench.PRESETS["N2_release"], "BB_GPU_PROFILE": "3", **dict(e.split("=", 1) for e in a.env)}
    stop, workers = threading.Event(), []

    def watch():
        while not stop.wait(0.2):
            if new := set(bench.MEAS_DIR.glob("ally20w_*")) - before:
                return sample(new.pop(), stop)

    workers.append(threading.Thread(target=watch, daemon=True))
    workers[0].start()
    try:
        bench.run_one(f"all_{a.tag}", a.binary, env, a.seconds, a.seconds + 140)
    finally:
        stop.set()
        workers[0].join(5)
    report((set(d for d in bench.MEAS_DIR.glob("ally20w_*") if d.is_dir()) - before).pop())


if __name__ == "__main__":
    main()
