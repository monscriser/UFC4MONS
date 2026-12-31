#!/usr/bin/env bash
# GCC 16.2.0 from the GNU source into /opt/gcc-16.2 (root): the compiler of the Ally's profile, which
# scripts/build-appimage-pgo.sh needs. Skipped when it is already there.
# Debian/Ubuntu needs: build-essential flex libgmp-dev libmpfr-dev libmpc-dev libisl-dev zlib1g-dev
set -euo pipefail
prefix=${1:-/opt/gcc-16.2} version=16.2.0 sum=e6738e29597f733270731aa90600f37ffdc045079dfc27ec7e8192cc81085c3e
[[ $("$prefix/bin/gcc" -dumpfullversion 2>/dev/null) == "$version" ]] && exit 0
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT; cd "$work"
curl -fsSL --retry 3 -o gcc.tar.xz "https://ftp.gnu.org/gnu/gcc/gcc-$version/gcc-$version.tar.xz"
echo "$sum  gcc.tar.xz" | sha256sum -c -
tar -xJf gcc.tar.xz; mkdir build; cd build
"../gcc-$version/configure" --prefix="$prefix" --enable-languages=c,c++,lto --disable-multilib --disable-bootstrap \
    --disable-libsanitizer --disable-nls --enable-checking=release --with-system-zlib CFLAGS=-O2 CXXFLAGS=-O2 > configure.log 2>&1 || { tail -20 configure.log >&2; exit 1; }
make -j"${BB_JOBS:-$(nproc)}" > make.log 2>&1 || { grep -m5 'error:' make.log >&2; tail -20 make.log >&2; exit 1; }
make install-strip > install.log 2>&1 || { tail -20 install.log >&2; exit 1; }
"$prefix/bin/gcc" -dumpfullversion
