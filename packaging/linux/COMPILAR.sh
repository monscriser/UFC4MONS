#!/usr/bin/env bash
# Compila o UFC4MONS neste aparelho com o perfil (PGO) das lutas medidas no Ally.
# Uso: bash COMPILAR.sh       O resultado fica ao lado deste arquivo: UFC4MONS.AppImage
# Não baixa nada, não pede senha e não mexe no jogo nem nos saves.
set -euo pipefail
here=$(cd -- "$(dirname -- "$0")" && pwd); cd "$here/source"
missing=()
for tool in gcc g++ cmake ninja pkg-config python3 mksquashfs git ar strip; do command -v "$tool" >/dev/null || missing+=("$tool"); done
if ((${#missing[@]})); then
    echo "Faltam programas: ${missing[*]}"
    echo "No CachyOS/Arch: sudo pacman -S --needed base-devel cmake ninja python squashfs-tools git"
    exit 1
fi
export CC=${CC:-gcc} CXX=${CXX:-g++} BB_LINUX_BUILD=$PWD/out/linux
major=$("$CXX" -dumpversion | cut -d. -f1)
if [[ $major == 16 && ${BB_PGO:-use} == use ]]; then
    # The profile's files are named after the folder it was made in: here, after this one.
    rm -rf pgo; mkdir pgo
    old='#home#monscriser#UFC4MONS_WORK#source#out#gpu#' new="${BB_LINUX_BUILD//\//#}#gpu#"
    for f in "$here"/pgo/*.gcda; do n=${f##*/}; cp "$f" "pgo/${n/"$old"/"$new"}"; done
    export BB_PGO=use
    echo "GCC $major: compilando com o perfil do Ally ($(ls pgo | wc -l) arquivos)."
else
    export BB_PGO=off
    echo "GCC $major: o perfil é do GCC 16, então esta versão sai sem ele (igual à pronta)."
fi
echo 'Leva alguns minutos. Deixe o aparelho na tomada.'
bash scripts/build-appimage-ufc4mons.sh
cp out/linux/UFC4MONS.AppImage "$here/UFC4MONS.AppImage"
"$here/UFC4MONS.AppImage" --self-test | tail -1
echo "Pronto: $here/UFC4MONS.AppImage (perfil: $BB_PGO)"
