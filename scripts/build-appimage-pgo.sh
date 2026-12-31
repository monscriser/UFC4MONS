#!/usr/bin/env bash
# The AppImage with the profile of the fights measured on the Ally (PGO), built on this computer (WSL, root).
#   build-appimage-pgo.sh [--deps|--build|--package]
#   GCC16        the same compiler version as the profile's, GCC 16.2: default /opt/gcc-16.2 (scripts/build-gcc16.sh)
#   PGO_ARCHIVE  default packaging/linux/pgo_ally_gcc.tar.gz
set -euo pipefail
cd -- "$(dirname -- "$0")/.."
# GCC finds a function's profile by the path of its source: the tree is shown at the profile's own path to
# this script alone (a private mount, gone when it ends).
home=/home/monscriser/UFC4MONS_WORK/source
if [[ $PWD != "$home" ]]; then
    mkdir -p "$home"
    exec unshare -m bash -c 'mount --bind "$1" "$2" && cd "$2" && shift 2 && exec bash scripts/build-appimage-pgo.sh "$@"' - "$PWD" "$home" "$@"
fi
gcc=${GCC16:-/opt/gcc-16.2} archive=${PGO_ARCHIVE:-packaging/linux/pgo_ally_gcc.tar.gz}
export CC=$gcc/bin/gcc CXX=$gcc/bin/g++ PATH=$gcc/bin:$PATH BB_PGO=use BB_LINUX_BUILD=${BB_LINUX_BUILD:-/dev/shm/ufc4mons-pgo}
export GIT_CONFIG_COUNT=1 GIT_CONFIG_KEY_0=safe.directory GIT_CONFIG_VALUE_0='*'
export BB_PGO_DIR=$BB_LINUX_BUILD/pgo
rm -rf "$BB_PGO_DIR"; mkdir -p "$BB_PGO_DIR"
tar -C "$BB_PGO_DIR" --strip-components=1 --no-same-owner -xzf "$archive"
[[ $(cat "$BB_PGO_DIR"/*.gcda | head -c 8 | tail -c 4 | rev) == B62* && $("$CXX" -dumpfullversion) == 16.2.* ]] ||
    { echo 'the profile and the compiler are not both GCC 16.2' >&2; exit 1; }
# The files are named after the build folder.
old="${home//\//#}#out#gpu#" new="${BB_LINUX_BUILD//\//#}#gpu#"
for f in "$BB_PGO_DIR"/*.gcda; do n=${f##*/}; mv "$f" "$BB_PGO_DIR/${n/"$old"/"$new"}"; done
exec bash scripts/build-appimage-ufc4mons.sh "$@"
