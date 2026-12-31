#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Automated 20W TDP A/B benchmark runner for UFC4MONS on ROG Ally (CachyOS)."""
import argparse
import csv
import json
import os
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path

BASE_DIR = Path.home() / ".local/share/UFC4MONS"
CACHE_DIR = BASE_DIR / "cache/CUSA14209"
GAME_DIR = Path(os.environ.get("UFC4_GAME", Path.home() / "Games/CUSA14209"))
# BB_QA_USER: another profile, for a shader cache of its own ("user_qa" shares the player's).
QA_USER_DIR = BASE_DIR / os.environ.get("BB_QA_USER", "user_qa")
MAIN_USER_DIR = BASE_DIR / "user"
MEAS_DIR = BASE_DIR / "measurements"

PRESETS = {
    "A_control": {
        "BB_WRITE_WINDOW": "0", "BB_WRITE_STEP": "0",
        "BB_READBACK_LINEAR_ONLY": "a", "BB_PREP_WORKERS": "8",
        "BB_TIMER_SLEEP": "0", "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
    "B1_opt": {
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_READBACK_LINEAR_ONLY": "s", "BB_PREP_WORKERS": "4",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "200", "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
    "B3_earlyz": {
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_READBACK_LINEAR_ONLY": "s", "BB_PREP_WORKERS": "4",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "200", "BB_BP5264": "1",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
    "B2_prep0": {
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_READBACK_LINEAR_ONLY": "s", "BB_PREP_WORKERS": "0",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "200", "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
    "D720_diag": {
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_READBACK_LINEAR_ONLY": "s", "BB_PREP_WORKERS": "4",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "200", "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1280", "BB_INTERNAL_HEIGHT": "720",
    },
    "B1_step4k": {
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_WRITE_STEP_MAX_BYTES": "4096",
        "BB_READBACK_LINEAR_ONLY": "s", "BB_PREP_WORKERS": "4",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "200", "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
    "B1_defer": {
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_READBACK_LINEAR_ONLY": "s", "BB_DEFERRED_READBACK": "1",
        "BB_PREP_WORKERS": "4",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "200", "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
    "B1_defer_stale": {
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_READBACK_LINEAR_ONLY": "s", "BB_DEFERRED_READBACK": "1", "BB_STALE_READBACK": "1",
        "BB_PREP_WORKERS": "4",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "200", "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
    "B1_defer_all": {
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_READBACK_LINEAR_ONLY": "a", "BB_DEFERRED_READBACK": "1",
        "BB_PREP_WORKERS": "4",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "200", "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
    "E1_nohonest": {
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_READBACK_LINEAR_ONLY": "s", "BB_DEFERRED_READBACK": "1",
        "BB_HONEST_LABELS": "0",
        "BB_PREP_WORKERS": "4",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "200", "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
    "E2_tdp_lean": {
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_READBACK_LINEAR_ONLY": "s", "BB_DEFERRED_READBACK": "1",
        "BB_HONEST_LABELS": "0", "BB_FRAMES_AHEAD": "3",
        "BB_PREP_WORKERS": "2",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "50", "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
    "E3_honest_fa3": {
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_READBACK_LINEAR_ONLY": "s", "BB_DEFERRED_READBACK": "1",
        "BB_HONEST_LABELS": "1", "BB_FRAMES_AHEAD": "3",
        "BB_PREP_WORKERS": "2",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "50", "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
    "E4_zero_spin": {
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_READBACK_LINEAR_ONLY": "s", "BB_DEFERRED_READBACK": "1",
        "BB_HONEST_LABELS": "1",
        "BB_PREP_WORKERS": "4",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "0",
        "BB_PIPE_SPIN_US": "0", "BB_GPU_SPIN_US": "0", "BB_RECORD_SPIN_US": "0",
        "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
    "E5_zero_spin_p2": {
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_READBACK_LINEAR_ONLY": "s", "BB_DEFERRED_READBACK": "1",
        "BB_HONEST_LABELS": "1",
        "BB_PREP_WORKERS": "2",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "0",
        "BB_PIPE_SPIN_US": "0", "BB_GPU_SPIN_US": "0", "BB_RECORD_SPIN_US": "0",
        "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
    "E6_uma_lean": {
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_READBACK_LINEAR_ONLY": "s", "BB_DEFERRED_READBACK": "1",
        "BB_HONEST_LABELS": "1",
        "BB_PREUPLOAD": "0", "BB_COPY_THREADS": "1",
        "BB_PREP_WORKERS": "2",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "0",
        "BB_PIPE_SPIN_US": "0", "BB_GPU_SPIN_US": "0", "BB_RECORD_SPIN_US": "0",
        "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
    "F1_wave32_gfx": {
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_READBACK_LINEAR_ONLY": "s", "BB_DEFERRED_READBACK": "1",
        "BB_HONEST_LABELS": "1",
        "BB_PREUPLOAD": "0", "BB_COPY_THREADS": "1",
        "BB_PREP_WORKERS": "2",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "0",
        "BB_PIPE_SPIN_US": "0", "BB_GPU_SPIN_US": "0", "BB_RECORD_SPIN_US": "0",
        "BB_WAVE32_GFX": "1", "BB_WAVE32_CS": "0",
        "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
    "F2_wave32_all_nggc": {
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_READBACK_LINEAR_ONLY": "s", "BB_DEFERRED_READBACK": "1",
        "BB_HONEST_LABELS": "1",
        "BB_PREUPLOAD": "0", "BB_COPY_THREADS": "1",
        "BB_PREP_WORKERS": "2",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "0",
        "BB_PIPE_SPIN_US": "0", "BB_GPU_SPIN_US": "0", "BB_RECORD_SPIN_US": "0",
        "BB_WAVE32_GFX": "1", "BB_WAVE32_CS": "1",
        "RADV_PERFTEST": "nggc",
        "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
    "G1_full_stack": {
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_READBACK_LINEAR_ONLY": "s", "BB_DEFERRED_READBACK": "1",
        "BB_DRIVER_PIPELINE_CACHE": "1", "BB_PARALLEL_WARMUP": "1", "BB_BACKGROUND_WARMUP": "0",
        "BB_HONEST_LABELS": "1",
        "BB_PREUPLOAD": "0", "BB_COPY_THREADS": "1",
        "BB_PREP_WORKERS": "2",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "0",
        "BB_PIPE_SPIN_US": "0", "BB_GPU_SPIN_US": "0", "BB_RECORD_SPIN_US": "0",
        "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
    "H1_radv_dcc": {
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_READBACK_LINEAR_ONLY": "s", "BB_DEFERRED_READBACK": "1",
        "BB_DRIVER_PIPELINE_CACHE": "1", "BB_PARALLEL_WARMUP": "1", "BB_BACKGROUND_WARMUP": "0",
        "BB_HONEST_LABELS": "1",
        "BB_PREUPLOAD": "0", "BB_COPY_THREADS": "1",
        "BB_PREP_WORKERS": "2",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "0",
        "BB_PIPE_SPIN_US": "0", "BB_GPU_SPIN_US": "0", "BB_RECORD_SPIN_US": "0",
        "BB_RADV_DCC_OPT": "1", "RADV_PERFTEST": "dccmsaa",
        "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
    # PS4 Pro mode. With BB_NEO=0 UFC 4 renders its 3D scene at 1600x900 whatever
    # BB_INTERNAL_WIDTH/HEIGHT say (BB_GPU_PROFILE, 2026-12-29).
    "N1_neo": {
        "BB_NEO": "1",
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_READBACK_LINEAR_ONLY": "s", "BB_DEFERRED_READBACK": "1",
        "BB_DRIVER_PIPELINE_CACHE": "1", "BB_PARALLEL_WARMUP": "1", "BB_BACKGROUND_WARMUP": "0",
        "BB_HONEST_LABELS": "1",
        "BB_PREUPLOAD": "0", "BB_COPY_THREADS": "1",
        "BB_PREP_WORKERS": "2",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "0",
        "BB_PIPE_SPIN_US": "0", "BB_GPU_SPIN_US": "0", "BB_RECORD_SPIN_US": "0",
        "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
    # What the launcher starts by default: real 1080p, fused mads, the game's texture filter, DCC.
    "N2_release": {
        "BB_NEO": "1", "BB_FUSED_MAD": "1",
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_READBACK_LINEAR_ONLY": "s", "BB_DEFERRED_READBACK": "1",
        "BB_DRIVER_PIPELINE_CACHE": "1", "BB_PARALLEL_WARMUP": "1", "BB_BACKGROUND_WARMUP": "0",
        "BB_HONEST_LABELS": "1",
        "BB_PREUPLOAD": "0", "BB_COPY_THREADS": "1",
        "BB_PREP_WORKERS": "2",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "0",
        "BB_PIPE_SPIN_US": "0", "BB_GPU_SPIN_US": "0", "BB_RECORD_SPIN_US": "0",
        "BB_RADV_DCC_OPT": "1", "RADV_PERFTEST": "dccmsaa",
        "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
    "C_inplace": {
        "BB_GUEST_IN_PLACE": "1", "BB_GUEST_GPU_MEMORY": "1",
        "BB_WRITE_WINDOW": "0", "BB_WRITE_STEP": "0",
        "BB_READBACK_LINEAR_ONLY": "s", "BB_PREP_WORKERS": "4",
        "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "200", "BB_BP5264": "0",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
    },
}


def require_free_memory(need_mb: int = 4000) -> None:
    """The game shares ~11 GB with the GPU: not next to a build, nor when little is free."""
    build = any(subprocess.run(["pgrep", "-x", name], capture_output=True).returncode == 0
                for name in ("ninja", "cc1plus", "lto1"))
    with open("/proc/meminfo") as f:
        free = next(int(l.split()[1]) // 1024 for l in f if l.startswith("MemAvailable:"))
    if build:
        raise SystemExit("A build is running: wait for it (the memory is shared with the GPU).")
    if free < need_mb:
        raise SystemExit(f"Only {free} MB free, {need_mb} MB needed: close programs or empty /tmp.")


def read_int(path):
    try:
        return int(Path(path).read_text().strip())
    except Exception:
        return -1


def ensure_qa_user():
    QA_USER_DIR.mkdir(parents=True, exist_ok=True)
    # Share shader cache via symlink so warm VkPipelineCache is used
    qa_cache = QA_USER_DIR / "cache"
    main_cache = MAIN_USER_DIR / "cache"
    if main_cache.exists() and not qa_cache.exists():
        qa_cache.symlink_to(main_cache)
    # Copy user's savedata into QA profile (never modifying user's original save)
    main_save = MAIN_USER_DIR / "savedata"
    qa_save = QA_USER_DIR / "savedata"
    if main_save.exists() and not qa_save.exists():
        shutil.copytree(main_save, qa_save)


def analyze_run(run_dir: Path, min_draws: int = 500):
    frames = []
    with open(run_dir / "frames.csv") as f:
        for r in csv.DictReader(f):
            if r.get("flip_eop") is None:
                continue
            try:
                frames.append({k: float(v) for k, v in r.items()})
            except Exception:
                pass
    tel = []
    with open(run_dir / "telemetry.csv") as f:
        for r in csv.DictReader(f):
            try:
                tel.append({k: float(v) for k, v in r.items()})
            except Exception:
                pass
    c3d = [x for x in frames if x["draws"] >= min_draws and x["compiles"] == 0]
    if len(c3d) < 100:
        c3d = [x for x in frames if x["draws"] >= min_draws]
    if not c3d:
        return {"error": "no 3D frames", "total_frames": len(frames)}
    ms = sorted(x["frame_ms"] for x in c3d)
    mean_ms = sum(ms) / len(ms)
    n1 = max(1, len(ms) // 100)
    low1 = 1000.0 / (sum(ms[-n1:]) / n1)
    avg_sa = sum(x["stage_a_cpu_ms"] for x in c3d) / len(c3d)
    avg_pr = sum(x["protect_ms"] for x in c3d) / len(c3d)
    avg_wf = sum(x["write_fault_ms"] for x in c3d) / len(c3d)
    avg_tw = sum(x["tick_wait_ms"] for x in c3d) / len(c3d)
    avg_dr = sum(x["draws"] for x in c3d) / len(c3d)
    t_set = set(int(x["t_s"]) for x in c3d)
    ctel = [x for x in tel if int(x["t_s"]) in t_set]
    res = {
        "frames_3d": len(c3d),
        "avg_fps": round(1000.0 / mean_ms, 2),
        "low1_fps": round(low1, 2),
        "p50_ms": round(ms[len(ms) // 2], 2),
        "p95_ms": round(ms[int(len(ms) * 0.95)], 2),
        "p99_ms": round(ms[int(len(ms) * 0.99)], 2),
        "pct_over_16_67": round(sum(1 for v in ms if v > 16.67) * 100.0 / len(ms), 1),
        "stage_a_ms": round(avg_sa, 2),
        "us_per_draw": round(avg_sa * 1000.0 / avg_dr, 2) if avg_dr > 0 else 0,
        "protect_ms": round(avg_pr, 2),
        "write_fault_ms": round(avg_wf, 2),
        "tick_wait_ms": round(avg_tw, 2),
        "avg_draws": round(avg_dr, 1),
        "gpu_busy_pct": round(sum(x["gpu_busy_pct"] for x in ctel) / len(ctel), 1) if ctel else -1,
        "gpu_mhz": round(sum(x.get("gpu_mhz", 0) for x in ctel) / len(ctel), 0) if ctel else -1,
        "vram_max_mib": round(max(x["vram_mib"] for x in ctel), 0) if ctel else -1,
        "gtt_max_mib": round(max(x["gtt_mib"] for x in ctel), 0) if ctel else -1,
        "power_w": round(sum(x["power_w"] for x in ctel) / len(ctel), 2) if ctel else -1,
    }
    (run_dir / "summary.json").write_text(json.dumps(res, indent=2) + "\n")
    return res


def run_one(name: str, binary: Path, extra_env: dict, combat_seconds: int = 40, max_wall: int = 180):
    ensure_qa_user()
    stamp = time.strftime("%Y%m%d-%H%M%S")
    run_dir = MEAS_DIR / f"ally20w_{name}_{stamp}"
    run_dir.mkdir(parents=True, exist_ok=True)
    pad_file = run_dir / "pad.txt"
    pad_file.write_bytes(b"")
    frames_csv = run_dir / "frames.csv"

    env = os.environ.copy()
    env.update({
        "BB_DMEM_MB": "8192",
        "BB_GAME_PROFILE": "ufc4",
        "BB_GAME_VARIANT": "ufc4-known",
        "BB_CONFIG": str(BASE_DIR / "ufc4.ini"),
        "BB_USER_DIR": str(QA_USER_DIR),
        "BB_GPU_USER_DIR": str(QA_USER_DIR),
        "BB_NEO": "0",
        "BB_HEAP_HOOKS": "0", "BB_HEAP_SITES": "0", "BB_FREE_CHECK": "0",
        "BB_DISCARD_HOOK": "0", "BB_GNM_OBSERVE": "0", "BB_PATCH_SHADERS": "0",
        "BB_READBACKS": "2", "BB_READBACK_LINEAR": "1",
        "BB_GPU_WRITE_TWINS": "0", "BB_HONEST_LABELS": "1", "BB_COPY_GPU_BUFFERS": "1",
        "BB_PREUPLOAD": "1", "BB_Z16S8_AS_D16": "1", "BB_ALPHA_TO_MASK": "1",
        "SHADPS4_BC_MODE": "3", "BB_GUEST_MXCSR": "1", "BB_BP5240": "1",
        "BB_GC_STALE_SECONDS": "60",
        "BB_VBLANK_HZ": "480", "BB_FLIP_RATE": "0", "BB_FPS_LIMIT": "0",
        "BB_PRESENT_MODE": "Mailbox",
        "BB_WINDOW_SIZE": "1920x1080", "BB_FULLSCREEN": "0",
        "BB_FRAME_STATS": "1",
        "BB_FRAME_LOG": str(frames_csv),
        "BB_PAD_FILE": str(pad_file),
        "BB_USER_NAME": "Player 1", "BB_LANGUAGE": "17",
    })
    env.update(extra_env)

    info = json.loads((CACHE_DIR / "link.json").read_text())
    cmd = [
        str(binary),
        str(CACHE_DIR / "boot-linked.bin"),
        "--app0", str(GAME_DIR),
        "--user", str(QA_USER_DIR),
        "--import-names", str(CACHE_DIR / "import_names.txt"),
        "--content-profile", str(CACHE_DIR / "content.bin"),
        "--tls-loads", str(info["fs_loads_patched"]),
        "--timeout", "0",
    ]
    with open(run_dir / "effective_env.txt", "w") as ef:
        for k in sorted(env):
            if k.startswith(("BB_", "SHADPS4_", "UFC4_")):
                ef.write(f"{k}={env[k]}\n")

    t0 = time.monotonic()
    combat_start = None
    last_tel = 0.0
    last_press = 15.0  # start pressing cross after initial boot

    with open(run_dir / "runtime.log", "w") as logf, open(run_dir / "telemetry.csv", "w", newline="") as tf:
        tw = csv.writer(tf)
        tw.writerow(["t_s", "gpu_busy_pct", "gpu_mhz", "vram_mib", "gtt_mib", "power_w"])
        require_free_memory()
        over_limit = 0
        p = subprocess.Popen(cmd, env=env, stdout=logf, stderr=subprocess.STDOUT)
        try:
            while p.poll() is None:
                now = time.monotonic()
                dt = now - t0
                if dt - last_tel >= 1.0:
                    last_tel = dt
                    gpu = read_int("/sys/class/drm/card1/device/gpu_busy_percent")
                    gmhz = read_int("/sys/class/hwmon/hwmon4/freq1_input") / 1e6
                    vram = read_int("/sys/class/drm/card1/device/mem_info_vram_used") / (1024 * 1024)
                    gtt = read_int("/sys/class/drm/card1/device/mem_info_gtt_used") / (1024 * 1024)
                    pw = read_int("/sys/class/hwmon/hwmon4/power1_average") / 1e6
                    tw.writerow([f"{dt:.1f}", gpu, f"{gmhz:.0f}", f"{vram:.1f}", f"{gtt:.1f}", f"{pw:.2f}"])
                    tf.flush()
                    # The firmware may drop the limit (a change of platform profile) and still report it.
                    limit = read_int("/sys/class/firmware-attributes/asus-armoury/attributes/ppt_pl1_spl/current_value")
                    over_limit = over_limit + 1 if limit > 0 and pw > limit + 3 else 0
                    if over_limit >= 10:
                        p.send_signal(signal.SIGTERM)
                        raise SystemExit(f"[{name}] INVALID: {pw:.0f} W with a {limit} W limit. "
                                         "Apply the TDP again (SimpleDeckyTDP needs Steam open).")
                    # Check if we entered real 3D fight (combat assets in log OR sustained draws >= 650)
                    if combat_start is None and frames_csv.exists():
                        try:
                            log_txt = (run_dir / "runtime.log").read_text(encoding="utf-8", errors="ignore")
                            combat_loaded = ("groundgamehud" in log_txt or "package_PTM_Database_UFC_strikes" in log_txt)
                            tail = frames_csv.read_bytes()[-8192:].decode("utf-8", "ignore").splitlines()
                            high_draw_frames = 0
                            for line in reversed(tail[:-1]):
                                parts = line.split(",")
                                if len(parts) >= 25 and parts[15].isdigit() and int(parts[15]) >= 650:
                                    high_draw_frames += 1
                                    if high_draw_frames >= 10:
                                        break
                            if high_draw_frames >= 10 and (combat_loaded or dt > 30.0):
                                combat_start = dt
                                print(f"[{name}] Real 3D fight detected at {dt:.1f}s (combat_loaded={combat_loaded})", flush=True)
                        except Exception:
                            pass
                if dt >= last_press:
                    pad_file.write_bytes(b"cross")
                    time.sleep(0.18)
                    pad_file.write_bytes(b"")
                    last_press = dt + 3.0
                if combat_start is not None and (dt - combat_start) >= combat_seconds:
                    print(f"[{name}] Collected {combat_seconds}s of 3D combat, stopping cleanly...", flush=True)
                    p.send_signal(signal.SIGTERM)
                    break
                if dt >= max_wall:
                    print(f"[{name}] Max wall {max_wall}s reached, stopping...", flush=True)
                    p.send_signal(signal.SIGTERM)
                    break
                time.sleep(0.1)
            try:
                p.wait(timeout=8)
            except subprocess.TimeoutExpired:
                p.kill()
                p.wait()
        finally:
            if p.poll() is None:
                p.kill()
                p.wait()

    summary = analyze_run(run_dir)
    print(f"[{name}] RESULT: {json.dumps(summary)}", flush=True)
    return summary


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--binary", type=Path, default=Path(__file__).resolve().parents[1] / "out/sacredfire")
    ap.add_argument("--presets", nargs="+", default=["B1_opt", "B3_earlyz", "A_control", "B2_prep0", "D720_diag"])
    ap.add_argument("--combat-seconds", type=int, default=240)
    ap.add_argument("--max-wall", type=int, default=420)
    ap.add_argument("--tag", default="")
    args = ap.parse_args()

    results = {}
    for p in args.presets:
        label = f"{p}_{args.tag}" if args.tag else p
        results[label] = run_one(label, args.binary, PRESETS[p], combat_seconds=args.combat_seconds, max_wall=args.max_wall)
        time.sleep(2.0)

    print("\n=== SUMMARY TABLE ===")
    print(f"{'Preset':18s} | {'FPS':>6s} | {'1%low':>6s} | {'P50':>6s} | {'P99':>6s} | {'StgA':>5s} | {'us/dr':>5s} | {'Prot':>5s} | {'WrFlt':>5s} | {'GPU%':>4s} | {'VRAM':>5s} | {'W':>5s}")
    for k, v in results.items():
        if "error" in v:
            print(f"{k:18s} | ERROR: {v}")
            continue
        print(f"{k:18s} | {v['avg_fps']:6.2f} | {v['low1_fps']:6.2f} | {v['p50_ms']:6.2f} | {v['p99_ms']:6.2f} | {v['stage_a_ms']:5.2f} | {v['us_per_draw']:5.2f} | {v['protect_ms']:5.2f} | {v['write_fault_ms']:5.2f} | {v['gpu_busy_pct']:4.0f} | {v['vram_max_mib']:5.0f} | {v['power_w']:5.1f}")


if __name__ == "__main__":
    main()
