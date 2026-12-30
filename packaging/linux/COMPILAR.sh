#!/usr/bin/env bash
# Compila o UFC4MONS neste aparelho com o perfil (PGO) das lutas medidas no Ally.
# Uso: bash COMPILAR.sh       O resultado fica ao lado deste arquivo: UFC4MONS.AppImage
# Não baixa nada, não pede senha e não mexe no jogo, nos saves nem em outra cópia do código.
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
# GCC finds a profile by the folder of the code it was measured with. This copy is shown at that path to this
# script alone (a private mount, gone when it ends): what is really there is neither seen nor changed.
home=/home/monscriser/UFC4MONS_WORK/source
if [[ ${1:-} == --at-home ]]; then
    here=$2; mount --bind "$here/source" "$home"; cd "$home"
elif [[ -z ${1:-} ]] && mkdir -p "$home" 2>/dev/null && unshare -Urm true 2>/dev/null; then
    exec unshare -Urm bash "$here/${BASH_SOURCE[0]##*/}" --at-home "$here"
else
    echo 'Aviso: sem a pasta original do perfil; ele será usado só em parte.'; cd "$here/source"
fi
missing=()
for tool in gcc g++ cmake ninja pkg-config python3 mksquashfs git ar strip; do command -v "$tool" >/dev/null || missing+=("$tool"); done
if ((${#missing[@]})); then
    echo "Faltam programas: ${missing[*]}"
    echo "No CachyOS/Arch: sudo pacman -S --needed base-devel cmake ninja python squashfs-tools git"
    exit 1
fi
export CC=${CC:-gcc} CXX=${CXX:-g++} BB_LINUX_BUILD=$PWD/out/linux
export TAR_OPTIONS=--no-same-owner # root of the private mount alone: it cannot give files to others
export GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=safe.directory GIT_CONFIG_VALUE_0='*'
major=$("$CXX" -dumpversion | cut -d. -f1)
if [[ $major == 16 && ${BB_PGO:-use} == use ]]; then
    rm -rf pgo; mkdir pgo # the build folder's name changed since: out/gpu, now out/linux/gpu
    old="${home//\//#}#out#gpu#" new="${BB_LINUX_BUILD//\//#}#gpu#"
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
APPIMAGE_EXTRACT_AND_RUN=1 "$here/UFC4MONS.AppImage" --self-test | tail -1
echo "Pronto: $here/UFC4MONS.AppImage (perfil: $BB_PGO)"
