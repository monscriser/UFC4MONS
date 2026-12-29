#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
# make_kit.sh [--with-save] [DEST_DIR]: everything needed to go on with UFC4MONS on another computer, in one zip.
# No game file, shader cache or key goes in, and no save either (checked at the end) unless the
# player asks for a copy of the save with --with-save: such a kit is private, never publish it.
set -euo pipefail
cd -- "$(dirname -- "$0")/.."
src=$PWD
with_save=0; [[ ${1:-} == --with-save ]] && { with_save=1; shift; }
work=$(dirname "$src")
dest=${1:-$HOME/Projetos}
name=UFC4MONS_kit_PC
data=${XDG_DATA_HOME:-$HOME/.local/share}/UFC4MONS
if [[ -n $(git status --porcelain --untracked-files=no) ]]; then
    echo 'make_kit: commit the changes first.' >&2; exit 1
fi
tmp=$(mktemp -d "$work/kit.XXXXXX")
trap 'rm -rf -- "${tmp:?}"' EXIT
kit=$tmp/$name
mkdir -p "$kit"/{app,medicoes,launcher_referencia} "$tmp/source"

# 1. The source with its Git history. The history here starts at a commit whose parent was never
#    copied; the copy says so in .git/shallow, which makes it a valid repository.
cp -a .git "$tmp/source/.git"
rm -f "$tmp/source/.git/shallow"
while broken=$(git -C "$tmp/source" rev-list ufc4mons/auditoria 2>&1 >/dev/null |
               sed -n 's/.*parents of commit \([0-9a-f]\{40\}\).*/\1/p' | head -1); [[ -n $broken ]]; do
    echo "$broken" >> "$tmp/source/.git/shallow"
done
git -C "$tmp/source" remote remove origin 2>/dev/null || true
git -C "$tmp/source" reset -q --hard HEAD
git -C "$tmp/source" branch -q -D main 2>/dev/null || true
git -C "$tmp/source" rev-list --objects ufc4mons/auditoria >/dev/null 2>&1 || { echo 'make_kit: the Git copy is broken' >&2; exit 1; }
for d in gpu/third_party/fsr-vulkan gpu/third_party/imgui third_party/LibAtrac9; do
    mkdir -p "$tmp/source/$d"
    tar -C "$src/$d" --exclude=.git -cf - . | tar -C "$tmp/source/$d" -xf -
done
cp share/aerolib.inl "$tmp/source/share/"
[[ -f launcher/ufc4mons/assets/fight.png ]] && cp launcher/ufc4mons/assets/fight.png "$tmp/source/launcher/ufc4mons/assets/"
tar -C "$tmp" -czf "$kit/source.tar.gz" source
tar -czf "$kit/pgo_ally_gcc.tar.gz" pgo
# For a computer that already has the repository (it stopped at 28d14e6).
git bundle create "$kit/ufc4mons_novos_commits.bundle" 28d14e6..ufc4mons/auditoria 2>/dev/null ||
    { rm -f "$kit/ufc4mons_novos_commits.bundle"; echo 'make_kit: no incremental bundle (28d14e6 not here)'; }

# 2. Documents, reference images, the Linux build and the latest measurements.
cp "$work/STATUS.md" "$kit/"
handoff=$HOME/Projetos/UFC4MONS_handoff
[[ -d $handoff/docs_e_status ]] && cp -r "$handoff/docs_e_status" "$kit/docs" && cp "$work/STATUS.md" "$kit/docs/STATUS.md"
[[ -d $handoff/launcher_referencia ]] && cp -r "$handoff/launcher_referencia/." "$kit/launcher_referencia/"
cp "$work/release/UFC4MONS.AppImage" "$kit/app/"
for d in $(ls -dt "$data"/measurements/ally20w_all_*/ 2>/dev/null | head -4); do cp "${d%/}.tar.gz" "$kit/medicoes/"; done
# The player's latest session and the latest 30 minute fight.
for d in $(ls -dt "$data"/measurements/*_jogo/ 2>/dev/null | head -1) $(ls -dt "$data"/measurements/ally20w_long30_*/ 2>/dev/null | head -1); do
    tar -C "$data/measurements" -czf "$kit/medicoes/$(basename "$d").tar.gz" "$(basename "$d")"
done

commit=$(git rev-parse --short HEAD)
sed "s/@COMMIT@/$commit/g; s/@DATA@/$(date +%d\\/%m\\/%Y)/g" docs/KIT_PC.md > "$kit/LEIA_PRIMEIRO_NO_PC.md"

# 3. Nothing of the game, no save, no key.
bad=$( { find "$kit" -type f; for t in "$kit"/*.tar.gz; do tar -tzf "$t"; done; } |
       grep -iE 'eboot\.bin|CAREERSAVE|/savedata/|\.pkg$|\.self$|\.sprx$|\.prx$|boot-linked|/\.env$|\.toc$|\.cas$' || true)
if [[ -n $bad ]]; then echo "make_kit: forbidden files, no kit made:" >&2; echo "$bad" >&2; exit 1; fi
if (( with_save )); then
    save=$data/user/savedata/1/CUSA14209
    mkdir -p "$kit/save_PRIVADO"
    cp -a "$save" "$kit/save_PRIVADO/"
    diff -r "$save" "$kit/save_PRIVADO/CUSA14209" >/dev/null || { echo 'make_kit: the save copy differs' >&2; exit 1; }
    cp docs/KIT_CHEATS.md "$kit/save_PRIVADO/LEIA_CHEATS.md"
    chmod -R a-w "$kit/save_PRIVADO/CUSA14209"
    trap 'chmod -R u+w -- "${tmp:?}"; rm -rf -- "${tmp:?}"' EXIT
fi
(cd "$kit" && find . -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS)
mkdir -p "$dest"
rm -f "$dest/$name.zip"
(cd "$tmp" && python3 -m zipfile -c "$dest/$name.zip" "$name")
ls -la "$dest/$name.zip"; du -ah --max-depth=1 "$kit" | sort -rh
