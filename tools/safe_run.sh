#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
# safe_run.sh <command...>: runs a heavy command (a build) so that it cannot take the computer down.
#
# The ROG Ally shares about 11 GB between the CPU, the GPU and /tmp (a tmpfs). A link-time optimized
# build on every core once used all of it, and the kernel closed Steam and other programs. Here:
#   - it does not start while the game is open, or with too little free memory;
#   - it gets a memory ceiling of its own (a systemd scope), below what is free;
#   - it uses as many cores as that ceiling can feed (ninja and GCC's LTO follow the CPU set);
#   - if memory still runs out, this command is the one the kernel stops, not the user's programs.
# BB_SAFE_RUN=0 turns it off. BB_SAFE_MIN_MB: free memory needed to start (3000).
set -euo pipefail
[[ $# -gt 0 ]] || { echo "usage: $0 <command...>" >&2; exit 2; }
if [[ ${BB_SAFE_RUN:-1} == 0 || -n ${BB_IN_SAFE_RUN:-} ]]; then exec "$@"; fi
export BB_IN_SAFE_RUN=1

if pgrep -x sacredfire >/dev/null || pgrep -x sacredfire-game >/dev/null; then
    echo 'safe_run: the game is open; close it before building (memory is shared with the GPU).' >&2
    exit 75
fi

available=$(awk '/^MemAvailable:/ {print int($2 / 1024)}' /proc/meminfo)
minimum=${BB_SAFE_MIN_MB:-3000}
if (( available < minimum )); then
    echo "safe_run: only ${available} MB free, ${minimum} MB needed. Close programs or empty /tmp:" >&2
    df -h /tmp | tail -1 >&2
    exit 75
fi

# 1 GB always stays for the desktop. Measured: about 1 GB per core at the peak (LTO).
ceiling=$(( available - 1024 ))
cores=$(( ceiling / 1000 ))
online=$(nproc)
(( cores < 1 )) && cores=1
(( cores > online )) && cores=$online
echo "safe_run: ${available} MB free, ceiling ${ceiling} MB, ${cores} of ${online} cores"

# The first `cores` CPUs of the ones this process may use.
cpus=$(python3 -c 'import os, sys; print(",".join(map(str, sorted(os.sched_getaffinity(0))[:int(sys.argv[1])])))' "$cores")
echo 900 2>/dev/null > /proc/self/oom_score_adj || true
if command -v systemd-run >/dev/null && systemctl --user show-environment >/dev/null 2>&1; then
    exec systemd-run --user --scope --quiet -p MemoryMax="${ceiling}M" -p MemorySwapMax=2G \
        taskset -c "$cpus" nice -n 5 "$@"
fi
exec taskset -c "$cpus" nice -n 5 "$@"
