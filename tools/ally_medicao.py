#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Session measurements: one .zip per played session, in the Downloads folder, with a summary.

The launcher starts `wait` with the game: it packs when the game ends, also when Steam closes the game and
the launcher together. `pack` runs when the launcher opens and at the next start, for a session that ended with
the console switched off. No video, game file, save or shader goes in.

usage: ally_medicao.py pack MEASUREMENTS_DIR OUT_DIR     every session not packed yet
       ally_medicao.py wait MEASUREMENTS_DIR OUT_DIR PID RUN_DIR   the same once the process PID ends
       ally_medicao.py report RUN_DIR                    write resumo.txt and report.json again
"""
import bisect
import collections
import csv
import json
import os
import re
import select
import shutil
import signal
import struct
import sys
import time
import zipfile
from pathlib import Path

try:
    import fcntl
except ImportError:  # Windows: the launcher packs once the game ended
    fcntl = None

KEEP = (".csv", ".txt", ".log", ".json", ".bin")
FIGHT_DRAWS = 500
WAITS = ("tick_wait_ms", "stage_a_cpu_ms", "protect_ms", "write_fault_ms", "kernel_ms", "create_ms", "idle_ms", "queue_ms")


def rows(path):
    """The complete lines of a CSV as numbers where they are numbers (the last may be cut short)."""
    if not path.is_file():
        return []
    out = []
    with open(path, encoding="utf-8", errors="replace", newline="") as f:
        for r in csv.DictReader(f):
            if None in r or None in r.values():
                continue
            for k, v in r.items():
                try:
                    r[k] = float(v)
                except ValueError:
                    pass
            out.append(r)
    return out


def text(path):
    return path.read_text(encoding="utf-8", errors="replace") if path.is_file() else ""


def mean(values):
    values = [v for v in values if isinstance(v, float)]
    return round(sum(values) / len(values), 2) if values else None


def stats(frames):
    ms = sorted(r["frame_ms"] for r in frames)
    if len(ms) < 100:
        return None
    worst = ms[-max(1, len(ms) // 100):]
    return {"frames": len(ms), "seconds": round(sum(ms) / 1000, 1), "fps": round(1000 * len(ms) / sum(ms), 1),
            "low1_fps": round(1000 * len(worst) / sum(worst), 1), "p50_ms": ms[len(ms) // 2],
            "p99_ms": ms[int(len(ms) * .99)], "worst_ms": ms[-1], "over_16_7_pct": round(100 * sum(m > 16.7 for m in ms) / len(ms), 1),
            "draws": mean(r["draws"] for r in frames), **{k: mean(r.get(k) for r in frames) for k in WAITS}}


def cause(r):
    if r["compiles"]:
        return "compilou shaders"
    if r["image_mb"] >= 8 or r["alloc_mb"] >= 16:
        return "carregou texturas"
    if r["buffer_mb"] >= 8:
        return "enviou dados à placa"
    if r["write_fault_ms"] >= r["frame_ms"]:
        return "proteção de memória"
    if r["tick_wait_ms"] >= r["frame_ms"] / 2:
        return "esperou a placa"
    return "outra"


def modules(run):
    """Address -> 'module+offset' from maps.txt."""
    table = []
    for line in text(run / "maps.txt").splitlines():
        p = line.split(None, 5)
        if len(p) >= 5 and "x" in p[1]:
            a, b = (int(x, 16) for x in p[0].split("-"))
            table.append((a, b, int(p[2], 16), p[5].rsplit("/", 1)[-1] if len(p) > 5 else "(jogo)"))
    table.sort()
    starts = [t[0] for t in table]

    def name(ip):
        i = bisect.bisect_right(starts, ip) - 1
        if i < 0 or ip >= table[i][1]:
            return f"?+{ip:x}"
        a, _, offset, module = table[i]
        return f"{module}+{ip - a + offset:x}"
    return name


def gpu_passes(log):
    """Mean GPU time per label of the fight's profiler windows."""
    total, frames = collections.Counter(), 0
    for m in re.finditer(r"GPU profile: ([\d.]+) ms/frame over (\d+) frames, (\d+) labels\n((?: +[\d.]+ ms/frame.*\n)*)", log):
        if int(m[3]) < 40 or int(m[2]) < 60 or "1024x1024 [- ]" not in m[4]:
            continue
        frames += int(m[2])
        for ms, label in re.findall(r"^ +([\d.]+) ms/frame +[\d.]+/frame  (.*)$", m[4], re.M):
            total[label] += float(ms) * int(m[2])
    return [{"ms": round(v / frames, 3), "what": k} for k, v in total.most_common(40)] if frames else []


def report(run):
    log, info = text(run / "runtime.log"), text(run / "info.txt")
    frames = [r for r in rows(run / "frames.csv") if isinstance(r["frame_ms"], float) and r["frame_ms"] > 0]
    fight = [r for r in frames if r["draws"] >= FIGHT_DRAWS]
    # Both clocks count from CLOCK_MONOTONIC: frames.csv + shift = the recorder's time.
    origin, started = re.search(r"Frame log: t_s 0 at monotonic ([\d.]+)", log), re.search(r"^monotonic: ([\d.]+)", info, re.M)
    shift = float(origin[1]) - float(started[1]) if origin and started else 0.0
    seconds = {int(r["t_s"] + shift) for r in fight}
    system = [r for r in rows(run / "system.csv") if int(r["t_s"]) in seconds]
    machine = {k: {"avg": mean(r[k] for r in system), "min": min(v), "max": max(v)}
               for k in (system[0] if system else {}) if k != "t_s" and (v := [r[k] for r in system if isinstance(r[k], float)])}
    cpu = collections.defaultdict(lambda: [0.0, 0.0, 0.0, 0])
    windows = {int(r["t_s"]) for r in rows(run / "threads.csv") if int(r["t_s"]) in seconds}
    for r in rows(run / "threads.csv"):
        if int(r["t_s"]) in seconds:
            c = cpu[str(r["name"])]
            c[0] += r["user_pct"]; c[1] += r["kernel_pct"]; c[2] += r["core_wait_pct"]
    threads = sorted(({"name": k, "user_pct": round(a / len(windows), 1), "kernel_pct": round(b / len(windows), 1),
                       "core_wait_pct": round(w / len(windows), 1)} for k, (a, b, w, _) in cpu.items()),
                     key=lambda t: -t["user_pct"] - t["kernel_pct"])
    # Long frames: over twice the median around them (and 25 ms), with what ran meanwhile.
    name = modules(run)
    samples = list(struct.iter_unpack("<fIQ", (b := (run / "samples.bin").read_bytes())[:len(b) // 16 * 16])) if (run / "samples.bin").is_file() else []
    samples.sort()
    at = [s[0] for s in samples]
    hitches, middle = [], sorted(r["frame_ms"] for r in fight)[len(fight) // 2] if fight else 16.7
    for r in frames:
        if r["draws"] >= 200 and r["frame_ms"] > max(25.0, 2 * middle):
            end = r["t_s"] + shift
            ran = collections.Counter(name(s[2]) for s in samples[bisect.bisect_left(at, end - r["frame_ms"] / 1000):bisect.bisect_right(at, end)])
            hitches.append({"t_s": round(r["t_s"], 2), "ms": r["frame_ms"], "cause": cause(r), "draws": r["draws"],
                            **{k: r.get(k) for k in WAITS + ("image_mb", "buffer_mb", "compiles")}, "ran": ran.most_common(6)})
    hot = collections.Counter(name(s[2]) for s in samples if int(s[0]) in seconds)
    minutes = [{"minute": m, **s} for m in range(int(frames[-1]["t_s"] // 60) + 1 if frames else 0)
               if (s := stats([r for r in fight if r["t_s"] // 60 == m]))]
    data = {"run": run.name, "version": text(run / "version.txt").strip(), "fight": stats(fight), "all": stats(frames), "minutes": minutes,
            "machine": machine, "threads": threads[:40], "hitches": sorted(hitches, key=lambda h: -h["ms"])[:200],
            "hitch_causes": collections.Counter(h["cause"] for h in hitches), "hot": hot.most_common(60), "gpu": gpu_passes(log),
            "errors": {k: n for k in ("STOP:", "DEVICE_LOST", "SIGSEGV", "Guest fault", "Host fault", "out of memory") if (n := log.count(k))}}
    (run / "report.json").write_text(json.dumps(data, indent=1, ensure_ascii=False), encoding="utf-8")

    out = [f"UFC4MONS - medição {run.name} ({data['version'] or 'versão desconhecida'})", ""]
    for title, s in (("Luta", data["fight"]), ("Sessão inteira", data["all"])):
        if s:
            out.append(f"{title}: {s['fps']} FPS, 1% piores {s['low1_fps']} FPS, pior quadro {s['worst_ms']:.0f} ms, {s['seconds']:.0f} s medidos")
    if not data["fight"]:
        out.append("Nenhuma luta gravada: jogue pelo menos uma para a medição servir.")
    label = {"power_w": "Consumo (W)", "limit_w": "Limite (W)", "gpu_mhz": "Clock da placa (MHz)", "gpu_busy_pct": "Uso da placa (%)",
             "gpu_c": "Placa (°C)", "cpu_c": "Processador (°C)", "cpu_mhz_avg": "Clock do processador (MHz)", "fclk_mhz": "Barramento (MHz)",
             "ram_free_mb": "RAM livre (MB)", "rss_mb": "RAM do jogo (MB)", "vram_mb": "Memória de vídeo (MB)", "gtt_mb": "Memória compartilhada (MB)",
             "game_user_pct": "CPU do jogo (% de um núcleo)", "game_kernel_pct": "CPU do sistema (% de um núcleo)", "battery_w": "Bateria (W)"}
    out += ["", "Durante a luta (média, mínimo, máximo)"] + [f"  {v}: {m['avg']} ({m['min']:g} a {m['max']:g})" for k, v in label.items() if (m := machine.get(k))]
    out += ["", f"Travadas: {len(hitches)}"] + [f"  {k}: {n}" for k, n in data["hitch_causes"].most_common()]
    out += ["", "Partes que mais usam o processador"] + [f"  {t['name']}: {t['user_pct']} + {t['kernel_pct']} no sistema" for t in threads[:12]]
    if data["errors"]:
        out += ["", f"Erros no registro: {data['errors']}"]
    missing = [k for k in ("frames.csv", "runtime.log", "system.csv", "threads.csv", "samples.bin", "maps.txt", "gpu_metrics.csv")
               if not (run / k).is_file() or not (run / k).stat().st_size]
    out += ["", "Registros: " + ("todos gravados" if not missing else "faltou " + ", ".join(missing))]
    (run / "resumo.txt").write_text("\n".join(out) + "\n", encoding="utf-8")
    return data


def lock(run):
    """The session's lock, held while it is recorded or packed (the system drops it with the process); None: taken."""
    f = open(run / "em_uso", "w")
    try:
        if fcntl:
            fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB)
        return f
    except OSError:
        f.close()
        return None


def wait(pid, run):
    """Returns once the game ended and the launcher, unless it was closed too, wrote its last file."""
    for s in (signal.SIGTERM, signal.SIGINT, signal.SIGHUP):  # Steam ends everything it started with the game
        signal.signal(s, signal.SIG_IGN)
    held = lock(run)
    try:
        select.select([os.pidfd_open(pid)], [], [])
    except ProcessLookupError:
        pass
    until = time.time() + 3
    while time.time() < until and not (run / "summary.json").is_file():
        time.sleep(0.1)
    if held:
        held.close()


def remove(run, held):
    """The session's folder: only its .zip stays. Not when a file in it is still open (Windows)."""
    held.close()
    shutil.rmtree(run, ignore_errors=True)


def pack(folder, out):
    """Packs each session, however short, and removes its folder; one without a single measured stretch or error
    leaves no .zip. A session packed by an earlier version has the mark and stays as it is."""
    made = []
    for run in sorted(p for p in folder.glob("*_*") if p.is_dir() and (p / "frames.csv").is_file()):
        mark = run / "empacotado"
        if mark.exists() or not (held := lock(run)):
            continue
        try:
            r = report(run)
            if not r["errors"] and not r["all"]:
                mark.touch()
                remove(run, held)
                continue
        except Exception as e:  # the raw files still go: they are what the analysis needs
            (run / "resumo.txt").write_text(f"O resumo falhou ({type(e).__name__}: {e}); os registros estão completos.\n", encoding="utf-8")
        target = out / f"UFC4MONS-medicao-{run.name.split('_')[0]}.zip"
        partial = target.with_suffix(".parcial")
        try:
            with zipfile.ZipFile(partial, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as z:
                for f in sorted(run.iterdir()):
                    if f.suffix in KEEP:
                        z.write(f, f"{run.name}/{f.name}")
            with zipfile.ZipFile(partial) as z:
                if z.testzip():
                    raise OSError("the .zip reads back wrong")
            partial.replace(target)
            mark.touch()  # only now: one interrupted before is packed at the next start
            made.append(target)
            remove(run, held)
        except OSError as e:
            partial.unlink(missing_ok=True)
            print(f"medição: {target}: {e}", file=sys.stderr)
        finally:
            held.close()
    try:
        folder.rmdir()  # empty: nothing is left of the recording but the .zip files
    except OSError:
        pass
    return made


def main():
    if len(sys.argv) == 6 and sys.argv[1] == "wait":
        wait(int(sys.argv[4]), Path(sys.argv[5]))
        pack(Path(sys.argv[2]), Path(sys.argv[3]))
    elif len(sys.argv) == 4 and sys.argv[1] == "pack":
        started = time.time()
        for p in pack(Path(sys.argv[2]), Path(sys.argv[3])):
            print(f"medição: {p} ({p.stat().st_size / 1e6:.1f} MB, {time.time() - started:.1f} s)")
    elif len(sys.argv) == 3 and sys.argv[1] == "report":
        report(Path(sys.argv[2]))
        print(text(Path(sys.argv[2]) / "resumo.txt"))
    else:
        raise SystemExit(__doc__)


if __name__ == "__main__":
    main()
