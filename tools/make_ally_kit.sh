#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
# make_ally_kit.sh PGO.tar.gz [DEST_DIR]: the source and one script (COMPILAR.sh) to build the AppImage on
# the ROG Ally with the profile of the fights measured there (PGO). Nothing is downloaded on the Ally.
# No game file, shader cache, save or key goes in (checked at the end).
set -euo pipefail
cd -- "$(dirname -- "$0")/.."
src=$PWD pgo=$(realpath "$1") dest=$(realpath "${2:-dist}") name=UFC4MONS_kit_Ally
# autocrlf: the tree checked out on Windows, read from WSL, is not a change.
[[ -z $(git -c core.autocrlf=true status --porcelain --untracked-files=no 2>/dev/null) ]] || { echo 'commit the changes first' >&2; exit 1; }
tmp=$(mktemp -d); trap 'rm -rf -- "${tmp:?}"' EXIT
kit=$tmp/$name; mkdir -p "$kit/source"
# The version number is the count of commits: the history goes too (see make_kit.sh on .git/shallow).
cp -r .git "$kit/source/.git"
git -C "$kit/source" remote remove origin 2>/dev/null || true
git -C "$kit/source" config core.autocrlf false
git -C "$kit/source" config core.fileMode false
git -C "$kit/source" reset -q --hard HEAD
for d in gpu/third_party/fsr-vulkan gpu/third_party/imgui third_party/LibAtrac9; do
    mkdir -p "$kit/source/$d"; tar -C "$src/$d" --exclude=.git -cf - . | tar -C "$kit/source/$d" -xf -
done
mkdir -p "$kit/source/out/windows/deps/src" "$kit/source/out/windows/downloads" "$kit/source/out/linux"
tar -C out/windows/deps/src --exclude=.git --exclude='boost-*' -cf - . | tar -C "$kit/source/out/windows/deps/src" -xf -
cp out/windows/downloads/boost-*-cmake.tar.xz "$kit/source/out/windows/downloads/"
cp out/linux/appimage-runtime "$kit/source/out/linux/"
for f in share/aerolib.inl launcher/ufc4mons/assets/fight.png; do [[ -f $f ]] && cp "$f" "$kit/source/$f"; done
tar -C "$kit" -xzf "$pgo"
cp "$kit/source/packaging/linux/COMPILAR.sh" "$kit/"
bad=$(find "$kit" -type f | grep -iE '/eboot|CAREERSAVE|/savedata/|\.pkg$|\.s?prx$|boot-linked|/\.env$|\.toc$|\.cas$|\.gnf$' || true)
[[ -z $bad ]] || { echo "forbidden files: $bad" >&2; exit 1; }
mkdir -p "$dest"
tar -C "$tmp" --owner=0 --group=0 -cf - "$name" | zstd -q -T0 -10 -o "$dest/$name.tar.zst" -f 2>/dev/null ||
    { rm -f "$dest/$name.tar.zst"; tar -C "$tmp" --owner=0 --group=0 -czf "$dest/$name.tar.gz" "$name"; }
ls -la "$dest/$name".*
