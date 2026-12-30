#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""On the Ally: what each GPU/CPU cut is worth, in one command (about 5 minutes per run).

Runs measure_all.py for the default settings and for each variant, forwards and then backwards so
that heat does not favour one of them, and prints one table. Every run keeps its full report.

usage: tools/ally_cuts.py                 the exact buffer fills: on (default) and off, 2 runs each
       tools/ally_cuts.py --all           also the options that are still off
       tools/ally_cuts.py --rounds 4 NAME ...   chosen variants (see VARIANTS)
"""
import argparse
import json
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
VARIANTS = {
    "padrao": [],
    "sem-copia-exata": ["UFC4_EXACT_BUFFERS=0"],     # the version before
    "relaxed-fp": ["BB_RELAXED_FP=1"],               # rebuilds the shader cache: first run is slower
    "envio-adiantado": ["BB_SUBMIT_AHEAD=8"],
    "vma-16": ["BB_VMA_BLOCK_MB=16"],
    "nivel-medio": ["UFC4_MOTION_BLUR=0", "UFC4_FILM_GRAIN=0", "UFC4_VIGNETTE=0"],
}


def order(names, rounds):
    """ABC CBA ABC ...: every variant sees the same mix of early and late runs."""
    return [n for r in range(rounds) for n in (names if r % 2 == 0 else names[::-1])]


def row(name, data):
    f, gpu = data.get("frames_without_profiler") or {}, (data.get("gpu") or {}).get("passes") or {}
    idle = sum(l["ms"] for l in gpu.get("labels", []) if "GPU idle" in l["what"])
    system = data.get("system") or {}
    cell = lambda v: "-" if v in (None, "") else str(v)
    return "| " + " | ".join(map(cell, (
        name, f.get("fps"), f.get("low1_fps"), f.get("p99_ms"), f.get("draws"), f.get("submissions"),
        gpu.get("gpu_ms"), round(idle, 2) if gpu else None, (system.get("ram_free_mb") or {}).get("min"),
        sum((data.get("errors") or {}).values())))) + " |"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("names", nargs="*", metavar="NAME")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--rounds", type=int, default=2)
    ap.add_argument("--seconds", type=int, default=120)
    a = ap.parse_args()
    names = list(VARIANTS) if a.all else a.names or ["padrao", "sem-copia-exata"]
    if unknown := [n for n in names if n not in VARIANTS]:
        ap.error(f"unknown variant {unknown}; choose from {list(VARIANTS)}")
    sys.path.insert(0, str(HERE))
    import bench_ally_20w
    folder = bench_ally_20w.MEAS_DIR
    folder.mkdir(parents=True, exist_ok=True)
    table = ["| variante | FPS | 1% low | P99 ms | draws | envios | GPU ms | GPU parada ms | RAM livre mín | erros |",
             "|---|---|---|---|---|---|---|---|---|---|"]
    for i, name in enumerate(order(names, a.rounds)):
        before = set(folder.glob("*/report.json"))
        code = subprocess.call([sys.executable, str(HERE / "measure_all.py"), "--seconds", str(a.seconds),
                                "--tag", f"corte{i}_{name}", *(["--env", *VARIANTS[name]] if VARIANTS[name] else [])])
        new = set(folder.glob("*/report.json")) - before
        table.append(row(name, json.loads(new.pop().read_text())) if new else f"| {name} | falhou (código {code}) |")
        (folder / "cortes.md").write_text("\n".join(table) + "\n")   # kept if a later run stops
    print("\n".join(table))


if __name__ == "__main__":
    main()
