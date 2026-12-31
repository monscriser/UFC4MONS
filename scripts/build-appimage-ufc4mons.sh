#!/usr/bin/env bash
# UFC4MONS for Linux (ROG Ally, CachyOS): out/linux/UFC4MONS.AppImage (and, with MEASURE=1,
# UFC4MONS-medicao.AppImage, which records the sessions), from the sources
# scripts/windows/fetch-deps.sh left in out/windows/deps/src (nothing is downloaded, no Nix).
#   APPIMAGE_RUNTIME  an AppImage whose start program (type2-runtime, MIT) is reused; needed once,
#                     then kept in out/linux/appimage-runtime
#   BB_MARCH          x86-64-v3 (Z1 Extreme and every CPU with AVX2); empty for any x86-64
#   BB_PGO=use        with pgo/ from the SAME compiler version (the Ally's is GCC 16): see build-appimage-pgo.sh
#   CC, CXX           default gcc-14/g++-14, else gcc/g++; BB_JOBS: default all the threads
# Stages: --deps, --build, --package; none: the three.
set -euo pipefail
cd -- "$(dirname -- "$0")/.."
out=$PWD/out/linux sources=$PWD/out/windows/deps/src
# Sources on a Windows disk (WSL): thousands of small files there take minutes, so the libraries and
# the objects are built in memory; only the results are kept in out/linux.
work=${BB_LINUX_BUILD:-$out}
[[ -z ${BB_LINUX_BUILD:-} && $PWD == /mnt/* ]] && work=/dev/shm/ufc4mons
prefix=$work/prefix builds=$work/deps
stage=${1:-all} jobs=${BB_JOBS:-$(nproc)}
renice -n 10 $$ > /dev/null # the computer stays usable meanwhile
if [[ -z ${CC:-} ]] && command -v gcc-14 >/dev/null; then export CC=gcc-14 CXX=g++-14; fi
export CC=${CC:-gcc} CXX=${CXX:-g++}
export PKG_CONFIG_PATH=$prefix/lib/pkgconfig CMAKE_PREFIX_PATH=$prefix
mkdir -p "$prefix/lib/pkgconfig" "$out/deps" "$builds"

quiet() { # LOG command...: the end of the log only when it fails
    local log=$1; shift
    "$@" > "$log" 2>&1 || { grep -E 'error|Error' "$log" | head -20 >&2; tail -15 "$log" >&2; echo "failed: $log" >&2; exit 1; }
}
dep() { # NAME FOLDER MARKER options...
    local name=$1 folder=$2 marker=$3; shift 3
    [[ -e $prefix/$marker ]] && return
    quiet "$out/deps/$name.configure.log" cmake -S "$sources/$folder" -B "$builds/build-$name" -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX="$prefix" -DCMAKE_INSTALL_LIBDIR=lib -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DBUILD_SHARED_LIBS=OFF -DBUILD_TESTING=OFF "$@"
    quiet "$out/deps/$name.build.log" cmake --build "$builds/build-$name" --parallel "$jobs"
    quiet "$out/deps/$name.install.log" cmake --install "$builds/build-$name"
    [[ -e $prefix/$marker ]] || { echo "deps: $name installed nothing at $marker" >&2; exit 1; }
    echo "deps: $name"
}

if [[ $stage == all || $stage == --deps ]]; then
    dep vulkan-headers Vulkan-Headers include/vulkan/vulkan.h
    printf 'Name: Vulkan-Loader\nDescription: Vulkan\nVersion: 1.4\nCflags: -I%s/include\nLibs: -lvulkan\n' "$prefix" > "$prefix/lib/pkgconfig/vulkan.pc"
    dep sdl SDL lib/pkgconfig/sdl3.pc -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST_LIBRARY=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DSDL_INSTALL_DOCS=OFF -DSDL_X11_XSCRNSAVER=OFF
    dep fmt fmt lib/cmake/fmt/fmt-config.cmake -DFMT_TEST=OFF -DFMT_DOC=OFF
    dep xxhash xxHash/build/cmake lib/pkgconfig/libxxhash.pc -DXXHASH_BUILD_XXHSUM=OFF
    dep zycore zydis/dependencies/zycore lib/cmake/zycore/zycore-config.cmake -DZYAN_DEV_MODE=OFF -DZYCORE_BUILD_EXAMPLES=OFF -DZYCORE_BUILD_TESTS=OFF
    dep zydis zydis lib/cmake/zydis/zydis-config.cmake -DZYDIS_BUILD_EXAMPLES=OFF -DZYDIS_BUILD_TOOLS=OFF -DZYDIS_BUILD_DOXYGEN=OFF -DZYAN_SYSTEM_ZYCORE=ON "-DCMAKE_C_FLAGS=-I$prefix/include"
    dep miniz miniz lib/cmake/miniz/minizConfig.cmake -DBUILD_EXAMPLES=OFF -DBUILD_FUZZERS=OFF -DBUILD_TESTS=OFF
    dep zstd zstd/build/cmake lib/cmake/zstd/zstdConfig.cmake -DZSTD_BUILD_PROGRAMS=OFF -DZSTD_BUILD_TESTS=OFF -DZSTD_BUILD_SHARED=OFF -DZSTD_BUILD_COMPRESSION=OFF -DZSTD_BUILD_DICTBUILDER=OFF -DZSTD_LEGACY_SUPPORT=OFF -DZSTD_MULTITHREAD_SUPPORT=OFF
    dep vma VulkanMemoryAllocator include/vk_mem_alloc.h
    dep magic_enum magic_enum include/magic_enum/magic_enum.hpp -DMAGIC_ENUM_OPT_BUILD_EXAMPLES=OFF -DMAGIC_ENUM_OPT_BUILD_TESTS=OFF -DMAGIC_ENUM_OPT_INSTALL=ON
    dep xbyak xbyak include/xbyak/xbyak.h
    dep robin-map robin-map share/cmake/tsl-robin-map/tsl-robin-mapConfig.cmake
    if [[ ! -e $prefix/include/boost/version.hpp ]]; then # its archive: 15,000 headers in one read
        archive=$(ls out/windows/downloads/boost-*-cmake.tar.xz)
        tar -C "$builds" -xJf "$archive"
        sources=$builds dep boost "$(basename "$archive" -cmake.tar.xz)" include/boost/version.hpp \
            '-DBOOST_INCLUDE_LIBRARIES=container;icl;intrusive;pool;preprocessor;asio' -DBOOST_ENABLE_CMAKE=ON -DBOOST_INSTALL_LAYOUT=system -DBOOST_SKIP_INSTALL_RULES=OFF
    fi
fi

if [[ $stage == all || $stage == --build ]]; then
    march=${BB_MARCH-x86-64-v3}
    quiet "$out/configure.log" cmake -S gpu -B "$work/gpu" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DBB_PGO="${BB_PGO:-off}" -DBB_PGO_DIR="${BB_PGO_DIR:-$PWD/pgo}" \
        -DBB_LTO="${BB_LTO:-ON}" -DBB_MARCH="$march" -DVulkan_INCLUDE_DIR="$prefix/include" -DCMAKE_SHARED_LINKER_FLAGS="-L$prefix/lib"
    quiet "$out/build.log" ninja -C "$work/gpu" -j "$jobs" bbgpu ufc4mons-launcher
    mkdir -p "$out/atrac9"
    if [[ ! -f $out/libatrac9.a ]]; then
        for f in third_party/LibAtrac9/C/src/*.c; do "$CC" -std=c99 -O2 -w -c "$f" -o "$out/atrac9/$(basename "${f%.c}").o" & done; wait
        ar rcs "$out/libatrac9.a" "$out"/atrac9/*.o
    fi
    # shellcheck disable=SC2046
    quiet "$out/game.log" "$CC" -std=c11 -O2 ${march:+-march=$march} -g -Wall -Wextra -Werror -pthread -no-pie -I. -Isrc $(pkg-config --cflags vulkan sdl3) \
        src/probe.c src/runtime*.c src/platform/platform_posix.c src/vulkan_smoke.c "$out/libatrac9.a" -L"$work/gpu" -lbbgpu -Wl,-rpath,'$ORIGIN/gpu:$ORIGIN/../lib' -rdynamic \
        -L"$prefix/lib" -lZydis -lZycore $(pkg-config --libs vulkan sdl3) -lm -Wl,-rpath-link,"$(dirname "$("$CXX" -print-file-name=libstdc++.so.6)")" -o "$out/sacredfire-game"
    if [[ $work != "$out" ]]; then mkdir -p "$out/gpu"; cp "$work"/gpu/{libbbgpu.so,ufc4mons-launcher} "$out/gpu/"; cp -L "$prefix/lib/libSDL3.so.0" "$out/"; fi
    echo "build: $out/sacredfire-game, gpu/libbbgpu.so, gpu/ufc4mons-launcher ($("$CXX" -dumpfullversion), ${march:-x86-64})"
fi

if [[ $stage == all || $stage == --package ]]; then
    runtime=$out/appimage-runtime
    if [[ ! -s $runtime ]]; then
        [[ -f ${APPIMAGE_RUNTIME:-} ]] || { echo 'package: set APPIMAGE_RUNTIME to an AppImage' >&2; exit 1; }
        python3 - "$APPIMAGE_RUNTIME" "$runtime" <<'P'
import struct, sys
data = open(sys.argv[1], 'rb').read()
size = struct.unpack('<Q', data[40:48])[0] + struct.unpack('<H', data[58:60])[0] * struct.unpack('<H', data[60:62])[0]
assert data[8:11] == b'AI\x02' and data[size:size+4] == b'hsqs', 'not a type 2 AppImage'
open(sys.argv[2], 'wb').write(data[:size])
P
    fi
    app=$out/AppDir data=$out/AppDir/usr/share/ufc4mons
    rm -rf "$app"; mkdir -p "$app/usr/bin/gpu" "$app/usr/lib" "$data/scripts" "$data/tools" "$data/share"
    install -m755 "$out/sacredfire-game" "$out/gpu/ufc4mons-launcher" "$app/usr/bin/"
    install -m755 "$out/gpu/libbbgpu.so" "$app/usr/bin/gpu/"
    # The programs with their symbols stay here: a player's samples.bin and crash traces only have offsets.
    symbols=$out/symbols/$(git rev-parse --short HEAD); mkdir -p "$symbols"; cp "$app"/usr/bin/{sacredfire-game,gpu/libbbgpu.so} "$symbols/"
    strip --strip-debug "$app"/usr/bin/{sacredfire-game,ufc4mons-launcher,gpu/libbbgpu.so}
    cp -L "$([[ -e $out/libSDL3.so.0 ]] && echo "$out" || echo "$prefix/lib")/libSDL3.so.0" "$app/usr/lib/"
    # The compiler's C++ library, for systems whose own is older. A newer system's is never replaced: its
    # graphics driver needs it.
    install -Dm644 "$(readlink -f "$("$CXX" -print-file-name=libstdc++.so.6)")" "$app/usr/lib/c++/libstdc++.so.6"
    strip --strip-debug "$app/usr/lib/c++/libstdc++.so.6"
    needs=$(objdump -T "$app"/usr/bin/{sacredfire-game,ufc4mons-launcher,gpu/libbbgpu.so} | grep -oE 'GLIBCXX_[0-9.]+' | sort -uV | tail -1)
    # The launcher's data: the same files as the Windows package's.
    python3 tools/package_ufc4mons_windows.py --data "$data"
    for f in /usr/share/doc/gcc-*-base/copyright /usr/share/common-licenses/GPL-3 /usr/share/licenses/gcc-libs/RUNTIME.LIBRARY.EXCEPTION; do # Debian's; Arch's
        [[ -f $f ]] && cp "$f" "$data/licenses/libstdc++-$(basename "$f").txt"
    done
    find "$app" -name '__pycache__' -prune -exec rm -rf {} +
    cp launcher/ufc4mons/assets/cover_icon.png "$app/ufc4mons.png"; ln -s ufc4mons.png "$app/.DirIcon"
    cat > "$app/AppRun" <<'R'
#!/usr/bin/env bash
set -euo pipefail
HERE="$(dirname "$(readlink -f "$0")")"
own=$(PATH=$PATH:/usr/sbin:/sbin ldconfig -p 2>/dev/null | awk '/libstdc\+\+\.so\.6 .*x86-64/ && !n++ {print $NF}') || true
[[ -n $own ]] && grep -aqwF @NEEDS@ "$own" || LD_LIBRARY_PATH="$HERE/usr/lib/c++${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export LD_LIBRARY_PATH="$HERE/usr/lib:$HERE/usr/bin/gpu${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
exec "$HERE/usr/bin/ufc4mons-launcher" "$@"
R
    sed -i "s/@NEEDS@/$needs/" "$app/AppRun"; chmod 755 "$app/AppRun"
    cp recomplauncher.json "$app/" # RecompLauncher reads it there
    printf '[Desktop Entry]\nType=Application\nName=UFC4MONS\nComment=EA SPORTS UFC 4 Native Linux Runtime & Launcher\nExec=ufc4mons-launcher\nIcon=ufc4mons\nCategories=Game;\nTerminal=false\n' > "$app/UFC4MONS.desktop"
    git rev-parse --short HEAD > "$data/VERSION"
    printf '{"name": "UFC4MONS", "platform": "linux", "build": %s, "files": {}}\n' "$(git rev-list --count HEAD)" > "$data/release.json"
    # Nothing of the game, of a save or of this computer goes in.
    if find "$app" -iname '*.pkg' -o -iname '*.fself' -o -iname 'eboot*' -o -iname '*.prx' -o -iname 'param.sfo' -o -iname '*.elf' | grep -q .; then echo 'package: game files in the package' >&2; exit 1; fi
    image() { # NAME: $out/NAME.AppImage and its sum
        rm -f "$out/data.squashfs"
        quiet "$out/squashfs.log" mksquashfs "$app" "$out/data.squashfs" -root-owned -noappend -comp zstd -Xcompression-level 19 -mkfs-time 0
        cat "$runtime" "$out/data.squashfs" > "$out/$1.AppImage"; chmod 755 "$out/$1.AppImage"; rm "$out/data.squashfs"
        (cd "$out" && sha256sum "$1.AppImage" | tee "$1.AppImage.sha256")
        ls -lh "$out/$1.AppImage"
    }
    rm -f "$data/measurement-build"
    image UFC4MONS
    python3 tools/package_ufc4mons_windows.py --linux-zip "$out/UFC4MONS.AppImage" # to update an installed one
    # MEASURE=1: also the same package to measure with, which records the sessions unless the player turns it off.
    if [[ ${MEASURE:-0} == 1 ]]; then : > "$data/measurement-build"; image UFC4MONS-medicao; fi
fi
