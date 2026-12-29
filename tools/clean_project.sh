#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
# clean_project.sh [--dry-run]: deletes what UFC4MONS's builds and tests leave behind.
#
# Only the paths below, never the game, the player's data (user/), saves, builds or measurements'
# numbers:
#   - AppImages unpacked to /tmp (memory, not disk) that no program uses;
#   - replay buffers of the test profiles (user_qa*), up to 800 MB each, rewritten at every start;
#   - raw frame captures of the measurements (the PNG and the CSV files stay);
#   - Python caches of this repository.
set -euo pipefail
cd -- "$(dirname -- "$0")/.."
dry=0; [[ ${1:-} == --dry-run ]] && dry=1
if pgrep -x sacredfire >/dev/null || pgrep -x sacredfire-game >/dev/null; then
    echo 'clean_project: the game is open; close it first.' >&2
    exit 75
fi
data=${XDG_DATA_HOME:-$HOME/.local/share}/UFC4MONS
total=0
drop() {
    [[ -e $1 && ! -L $1 ]] || return 0
    local kb; kb=$(du -sk -- "$1" | cut -f1)
    total=$(( total + kb ))
    printf '%8d KB  %s\n' "$kb" "$1"
    (( dry )) || rm -rf -- "$1"
}

shopt -s nullglob
for d in /tmp/appimage_extracted_*; do
    [[ -O $d && ( -e $d/UFC4MONS.desktop || -e $d/appimagetool.desktop ) ]] || continue
    # Still in use when a running program was started from it.
    if readlink /proc/[0-9]*/exe 2>/dev/null | grep -qF "$d/"; then continue; fi
    drop "$d"
done
for d in "$data"/user_qa*/temp0/replayPS4; do drop "$d"; done
for f in "$data"/measurements/*/*.raw; do drop "$f"; done
for d in scripts/__pycache__ tests/__pycache__ tools/__pycache__; do drop "$d"; done
if (( dry )); then echo "Would free $(( total / 1024 )) MB"; else echo "Freed $(( total / 1024 )) MB"; fi
