#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Automated Career Mode QA for UFC4MONS on ROG Ally (CachyOS).

Drives UFC 4 in an isolated QA profile (preserving user's personal save),
skips bootflow/FTUE/career intro movies via VP8+Vorbis skip_movie.mkv,
navigates into Career Mode, creates a fighter, skips cutscenes, reaches the
first Career fight, captures periodic frames to detect black screens, and
records full 1 Hz hardware + frame telemetry.
"""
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
from PIL import Image

BASE_DIR = Path.home() / ".local/share/UFC4MONS"
CACHE_DIR = BASE_DIR / "cache/CUSA14209"
GAME_DIR = Path(os.environ.get("UFC4_GAME", Path.home() / "Games/CUSA14209"))
MAIN_USER_DIR = BASE_DIR / "user"
QA_CAREER_USER = BASE_DIR / "user_qa_career"
MEAS_DIR = BASE_DIR / "measurements"
SKIP_MKV = Path(__file__).resolve().parents[1] / "share/skip_movie.mkv"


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


def check_raw_bgra_and_save_png(raw_path: Path):
    """Converts 1920x1080 BGRA raw capture to PNG and returns (png_name, mean_luma, non_black_ratio)."""
    try:
        data = raw_path.read_bytes()
        im = Image.frombytes("RGBA", (1920, 1080), data, "raw", "BGRA").convert("RGB")
        g = im.convert("L").resize((160, 90))
        px = list(g.getdata())
        mean_l = sum(px) / len(px)
        non_blk = sum(1 for v in px if v > 8) / len(px)
        out = raw_path.with_suffix(".png")
        im.resize((960, 540)).save(out)
        raw_path.unlink(missing_ok=True)
        return out.name, round(mean_l, 2), round(non_blk, 4)
    except Exception:
        return raw_path.name, -1.0, -1.0


def press(pad_file: Path, tokens: str, hold: float = 0.16, pause: float = 0.6):
    pad_file.write_bytes(tokens.encode("ascii"))
    time.sleep(hold)
    pad_file.write_bytes(b"")
    if pause > 0:
        time.sleep(pause)


def ensure_career_qa_profile(fresh_save: bool = False):
    QA_CAREER_USER.mkdir(parents=True, exist_ok=True)
    qa_cache = QA_CAREER_USER / "cache"
    main_cache = MAIN_USER_DIR / "cache"
    if main_cache.exists() and not qa_cache.exists():
        qa_cache.symlink_to(main_cache)
    qa_save = QA_CAREER_USER / "savedata"
    if fresh_save and qa_save.exists():
        shutil.rmtree(qa_save)
    if not qa_save.exists() and (MAIN_USER_DIR / "savedata").exists():
        shutil.copytree(MAIN_USER_DIR / "savedata", qa_save)


def run_career_qa(binary: Path, rblin: str = "a", deferred: bool = True,
                  fight_seconds: int = 30, max_wall: int = 240, fresh_save: bool = False):
    ensure_career_qa_profile(fresh_save=fresh_save)
    stamp = time.strftime("%Y%m%d-%H%M%S")
    run_dir = MEAS_DIR / f"qa_career_rblin_{rblin}_def{int(deferred)}_{stamp}"
    run_dir.mkdir(parents=True, exist_ok=True)
    pad_file = run_dir / "pad.txt"
    pad_file.write_bytes(b"")
    frames_csv = run_dir / "frames.csv"
    snap_trigger = run_dir / "snap"

    env = os.environ.copy()
    env.update({
        "BB_DMEM_MB": "8192",
        "BB_GAME_PROFILE": "ufc4",
        "BB_GAME_VARIANT": "ufc4-known",
        "BB_CONFIG": str(BASE_DIR / "ufc4.ini"),
        "BB_USER_DIR": str(QA_CAREER_USER),
        "BB_GPU_USER_DIR": str(QA_CAREER_USER),
        "BB_NEO": os.environ.get("BB_NEO", "0"),
        "BB_HEAP_HOOKS": "0", "BB_HEAP_SITES": "0", "BB_FREE_CHECK": "0",
        "BB_DISCARD_HOOK": "0", "BB_GNM_OBSERVE": "0", "BB_PATCH_SHADERS": "0",
        "BB_READBACKS": "2", "BB_READBACK_LINEAR": "1",
        "BB_READBACK_LINEAR_ONLY": rblin,
        "BB_DEFERRED_READBACK": "1" if deferred else "0",
        "BB_GPU_WRITE_TWINS": "0", "BB_HONEST_LABELS": "1", "BB_COPY_GPU_BUFFERS": "1",
        "BB_WRITE_WINDOW": "1", "BB_WRITE_WINDOW_MAX_BYTES": "256", "BB_WRITE_STEP": "1",
        "BB_PREUPLOAD": "1", "BB_Z16S8_AS_D16": "1", "BB_ALPHA_TO_MASK": "1",
        "SHADPS4_BC_MODE": "3", "BB_TIMER_SLEEP": "1", "BB_TIMER_SPIN_US": "200",
        "BB_GUEST_MXCSR": "1", "BB_BP5240": "1", "BB_BP5264": "0",
        "BB_GC_STALE_SECONDS": "60", "BB_PREP_WORKERS": "4",
        "BB_VBLANK_HZ": "480", "BB_FLIP_RATE": "0", "BB_FPS_LIMIT": "0",
        "BB_PRESENT_MODE": "Mailbox",
        "BB_INTERNAL_WIDTH": "1920", "BB_INTERNAL_HEIGHT": "1080",
        "BB_WINDOW_SIZE": "1920x1080", "BB_FULLSCREEN": "0",
        "BB_SKIP_MOVIES": "1",
        "BB_SKIP_MOVIE_FILE": str(SKIP_MKV),
        "BB_SKIP_MOVIES_MATCH": "/movie/bootflow/,/movie/ftue/,/movie/career/",
        "BB_FRAME_STATS": "1",
        "BB_FRAME_LOG": str(frames_csv),
        "BB_PAD_FILE": str(pad_file),
        "BB_DUMP_DIR": str(run_dir),
        "BB_PRESENT_DUMP_TRIGGER": str(snap_trigger),
        "BB_IME_TEXT": "Mons",
        "BB_USER_NAME": "Player 1", "BB_LANGUAGE": "17",
    })

    info = json.loads((CACHE_DIR / "link.json").read_text())
    cmd = [
        str(binary),
        str(CACHE_DIR / "boot-linked.bin"),
        "--app0", str(GAME_DIR),
        "--user", str(QA_CAREER_USER),
        "--import-names", str(CACHE_DIR / "import_names.txt"),
        "--content-profile", str(CACHE_DIR / "content.bin"),
        "--tls-loads", str(info["fs_loads_patched"]),
        "--timeout", "0",
    ]

    stage = "BOOT"
    stage_log = []
    def set_stage(s, dt):
        nonlocal stage
        if s != stage:
            stage = s
            stage_log.append((round(dt, 1), s))
            print(f"[CAREER-QA {dt:5.1f}s] STAGE -> {s}", flush=True)

    t0 = time.monotonic()
    last_tel = 0.0
    last_snap = 0.0
    next_input = 20.0
    career_entered = False
    fighter_created = False
    first_fight_start = None
    step_idx = 0
    # Scripted Career navigation sequence once main menu is reached:
    # 1) Dismiss splash/offline dialogs (cross)
    # 2) Move to Career tile on main menu (right, cross)
    # 3) Confirm New Career / Weightclass / Fighter style / Appearance / Accept (cross / options)
    # 4) Skip Coach Davis / Career intro cutscenes (options / cross)
    # 5) Reach first backyard/amateur Career fight and throw strikes (cross)

    with open(run_dir / "runtime.log", "w") as logf, open(run_dir / "telemetry.csv", "w", newline="") as tf:
        tw = csv.writer(tf)
        tw.writerow(["t_s", "stage", "gpu_busy_pct", "vram_mib", "gtt_mib", "power_w"])
        require_free_memory()
        p = subprocess.Popen(cmd, env=env, stdout=logf, stderr=subprocess.STDOUT)
        try:
            while p.poll() is None:
                now = time.monotonic()
                dt = now - t0

                # 1 Hz telemetry + log milestone detection
                if dt - last_tel >= 1.0:
                    last_tel = dt
                    gpu = read_int("/sys/class/drm/card1/device/gpu_busy_percent")
                    vram = read_int("/sys/class/drm/card1/device/mem_info_vram_used") / (1024 * 1024)
                    gtt = read_int("/sys/class/drm/card1/device/mem_info_gtt_used") / (1024 * 1024)
                    pw = read_int("/sys/class/hwmon/hwmon4/power1_average") / 1e6
                    tw.writerow([f"{dt:.1f}", stage, gpu, f"{vram:.1f}", f"{gtt:.1f}", f"{pw:.2f}"])
                    tf.flush()

                    log_txt = (run_dir / "runtime.log").read_text(encoding="utf-8", errors="ignore")
                    log_low = log_txt.lower()
                    if step_idx >= 4 and not career_entered:
                        career_entered = True
                        set_stage("CAREER_CREATE_FIGHTER", dt)
                    if career_entered and not fighter_created and ("ufc4_opex_career_intro" in log_low or "ufc4_opex_coach_davis" in log_low or "package_fighter_createplayer" in log_low):
                        fighter_created = True
                        set_stage("CAREER_INTRO_OR_CREATE", dt)

                    # Detect active 3D fight via sustained draws >= 650
                    if first_fight_start is None and dt > 35.0 and frames_csv.exists():
                        try:
                            tail = frames_csv.read_bytes()[-8192:].decode("utf-8", "ignore").splitlines()
                            high = 0
                            for line in reversed(tail[:-1]):
                                parts = line.split(",")
                                if len(parts) >= 25 and parts[15].isdigit() and int(parts[15]) >= 650:
                                    high += 1
                            if high >= 8 and (career_entered or dt > 70.0):
                                first_fight_start = dt
                                set_stage("CAREER_FIRST_FIGHT", dt)
                        except Exception:
                            pass

                # Periodic screenshot capture (every 10s after menu) for black-screen check
                if dt >= 30.0 and (dt - last_snap) >= 10.0 and not snap_trigger.exists():
                    last_snap = dt
                    snap_trigger.touch()

                # Deterministic Career Mode navigation
                if dt >= next_input:
                    if stage == "BOOT":
                        set_stage("MENU_NAV", dt)
                    if stage == "MENU_NAV":
                        # Exact verified sequence from f000/f001/f002:
                        # 0: Pulsa cualquier boton (t=20s)
                        # 1: Aceptar offline notice (t=24s)
                        # 2: down -> highlight CARRERA (t=29s)
                        # 3: cross -> enter CARRERA (t=31.5s)
                        # 4+: cross -> confirm New Career / Fighter creation
                        menu_steps = [
                            ("cross", 4.0),
                            ("cross", 5.5),
                            ("down", 2.0),
                            ("cross", 4.0),
                            ("cross", 3.0),
                        ]
                        tok, wait_s = menu_steps[min(step_idx, len(menu_steps) - 1)]
                        step_idx += 1
                        press(pad_file, tok, hold=0.18, pause=0.0)
                        next_input = dt + wait_s
                    elif stage in ("CAREER_CREATE_FIGHTER", "CAREER_INTRO_OR_CREATE"):
                        # Confirm Quick Creation + Basic Info (BB_IME_TEXT fills Nombre automatically),
                        # press options/cross/down to accept fighter & skip Coach Davis / Career intro cutscenes
                        seq = ["cross", "options", "cross", "down", "cross", "options", "cross", "triangle", "cross"]
                        tok = seq[step_idx % len(seq)]
                        step_idx += 1
                        press(pad_file, tok, hold=0.25 if tok == "options" else 0.18, pause=0.0)
                        next_input = dt + 2.0
                    elif stage == "CAREER_FIRST_FIGHT":
                        # Active combat: press cross every 3s
                        press(pad_file, "cross", hold=0.18, pause=0.0)
                        next_input = dt + 3.0

                if first_fight_start is not None and (dt - first_fight_start) >= fight_seconds:
                    print(f"[CAREER-QA] Collected {fight_seconds}s of Career first fight, stopping cleanly...", flush=True)
                    p.send_signal(signal.SIGTERM)
                    break
                if dt >= max_wall:
                    print(f"[CAREER-QA] Max wall {max_wall}s reached (stage={stage}), stopping...", flush=True)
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

    # Analyze screenshots for black-screen detection
    raws = sorted(run_dir.glob("f*_present_1920x1080_bgra.raw"))
    snap_report = []
    black_count = 0
    for rp in raws:
        pname, mean_l, non_blk = check_raw_bgra_and_save_png(rp)
        is_blk = (mean_l >= 0 and non_blk < 0.02)
        if is_blk:
            black_count += 1
        snap_report.append({"file": pname, "mean_luma": mean_l, "non_black": non_blk, "black": is_blk})

    # Analyze 3D frames
    frames_3d = []
    if frames_csv.exists():
        with open(frames_csv) as f:
            for r in csv.DictReader(f):
                if r.get("flip_eop") is None:
                    continue
                try:
                    if int(r["draws"]) >= 650:
                        frames_3d.append(float(r["frame_ms"]))
                except Exception:
                    pass
    avg_fps = round(1000.0 / (sum(frames_3d) / len(frames_3d)), 2) if frames_3d else 0.0
    log_txt = (run_dir / "runtime.log").read_text(encoding="utf-8", errors="ignore")
    skipped_videos = [line.strip() for line in log_txt.splitlines() if "Runtime: video " in line]

    summary = {
        "run_dir": str(run_dir),
        "rblin": rblin,
        "deferred_readback": deferred,
        "final_stage": stage,
        "stages": stage_log,
        "career_entered": career_entered,
        "fighter_created": fighter_created,
        "reached_first_fight": first_fight_start is not None,
        "frames_3d": len(frames_3d),
        "avg_fps_3d": avg_fps,
        "skipped_videos_count": len(skipped_videos),
        "skipped_videos_sample": skipped_videos[:10],
        "screenshots_total": len(snap_report),
        "black_screenshots": black_count,
        "screenshots": snap_report,
    }
    (run_dir / "career_qa_summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    print(json.dumps(summary, indent=2), flush=True)
    return summary


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--binary", type=Path, default=Path(__file__).resolve().parents[1] / "out/sacredfire")
    ap.add_argument("--rblin", choices=["a", "s"], default="a")
    ap.add_argument("--no-deferred", action="store_true")
    ap.add_argument("--fight-seconds", type=int, default=30)
    ap.add_argument("--max-wall", type=int, default=180)
    ap.add_argument("--fresh-save", action="store_true")
    args = ap.parse_args()
    run_career_qa(args.binary, rblin=args.rblin, deferred=not args.no_deferred,
                  fight_seconds=args.fight_seconds, max_wall=args.max_wall, fresh_save=args.fresh_save)


if __name__ == "__main__":
    main()
