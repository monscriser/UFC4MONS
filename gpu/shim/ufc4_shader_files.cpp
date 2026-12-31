// SPDX-License-Identifier: GPL-2.0-or-later
// ufc4mons: see ufc4_shader_files.h. Every number in these files is big-endian.
//
// Package (.big), version 3:
//   0  "EB", u16 version, u32 files, u16 flags, u8 shift of the offsets, u8
//  12  u32 names at, u32 size of the names, u8 bytes of a name's record, u8 of a folder's, u16 folders
//  48  a record of 20 bytes for each file: u32 offset, u32, u32 size, u64 hash of the path
//   names: for each file, in the same order, u16 folder and the name
// Compressed file: "chunzstd", u32 2, u32 size, u32 size of a chunk, u32 chunks, u32 alignment; then the
//   chunks, each at a multiple of 16 after its u32 size and u32 kind (8 Zstandard, 4 stored).

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <optional>
#include <string_view>
#include <vector>
#include <zstd.h>

#include "common/io_file.h"
#include "ufc4_shader_files.h"

namespace Ufc4 {

namespace {

constexpr u64 MaxFile = 256u << 20; ///< larger than any file with shaders: a damaged size

u32 Get(std::span<const u8> data, size_t at, u32 bytes) {
    u32 value = 0;
    for (u32 i = 0; i < bytes; ++i) {
        value = value << 8 | data[at + i];
    }
    return value;
}

std::optional<std::vector<u8>> ReadAt(const Common::FS::IOFile& file, u64 at, u64 size) {
    const u64 all = file.GetSize();
    if (size > MaxFile || at > all || size > all - at || !file.Seek(s64(at))) {
        return std::nullopt;
    }
    std::vector<u8> data(size);
    if (file.Read(data) != data.size()) {
        return std::nullopt;
    }
    return data;
}

std::optional<std::vector<u8>> Decompress(std::vector<u8> data) {
    constexpr std::string_view Magic = "chunzstd";
    if (data.size() < 28 || std::memcmp(data.data(), Magic.data(), Magic.size()) != 0) {
        return data; // stored as it is
    }
    const u32 size = Get(data, 12, 4), chunks = Get(data, 20, 4);
    if (Get(data, 8, 4) != 2 || size > MaxFile) {
        return std::nullopt;
    }
    std::vector<u8> out(size);
    size_t at = 28, done = 0;
    for (u32 i = 0; i < chunks; ++i) {
        at = (at + 8 + 15) / 16 * 16;
        if (at > data.size()) {
            return std::nullopt;
        }
        const u32 packed = Get(data, at - 8, 4), kind = Get(data, at - 4, 4);
        if (packed > data.size() - at) {
            return std::nullopt;
        }
        if (kind == 8) {
            const size_t got = ZSTD_decompress(out.data() + done, out.size() - done, data.data() + at, packed);
            if (ZSTD_isError(got)) {
                return std::nullopt;
            }
            done += got;
        } else if (kind == 4 && packed <= out.size() - done) {
            std::memcpy(out.data() + done, data.data() + at, packed);
            done += packed;
        } else {
            return std::nullopt;
        }
        at += packed;
    }
    if (done != out.size()) {
        return std::nullopt;
    }
    return out;
}

u32 Package(const std::filesystem::path& path, const std::function<void(std::span<const u8>)>& use) {
    const Common::FS::IOFile file{path, Common::FS::FileAccessMode::Read};
    const auto head = file.IsOpen() ? ReadAt(file, 0, 48) : std::nullopt;
    if (!head || Get(*head, 0, 2) != 0x4542 || Get(*head, 2, 2) != 3) {
        return 0;
    }
    const u64 files = Get(*head, 4, 4), record = (*head)[20];
    const u32 shift = (*head)[10];
    const auto index = ReadAt(file, 48, files * 20);
    const auto names = ReadAt(file, Get(*head, 12, 4), files * record);
    if (!index || !names || record < 3 || shift > 31) {
        return 0;
    }
    u32 count = 0;
    for (u64 i = 0; i < files; ++i) {
        const auto* first = reinterpret_cast<const char*>(names->data() + i * record + 2);
        const std::string_view name{first, size_t(std::find(first, first + record - 2, '\0') - first)};
        if (!name.ends_with(".rsf")) {
            continue;
        }
        auto packed = ReadAt(file, u64(Get(*index, i * 20, 4)) << shift, Get(*index, i * 20 + 8, 4));
        const auto data = packed ? Decompress(std::move(*packed)) : std::nullopt;
        if (!data) {
            std::printf("GPU: shader file %.*s is damaged\n", int(name.size()), name.data());
            continue;
        }
        use(*data);
        ++count;
    }
    return count;
}

} // namespace

u32 ForEachShaderFile(const std::filesystem::path& game, const std::function<void(std::span<const u8>)>& use) {
    u32 count = 0;
    {
        const Common::FS::IOFile file{game / "eboot.bin", Common::FS::FileAccessMode::Read};
        if (const auto data = file.IsOpen() ? ReadAt(file, 0, file.GetSize()) : std::nullopt) {
            use(*data);
            ++count;
        }
    }
    std::error_code ec;
    for (std::filesystem::directory_iterator it{game / "databigs", ec}, end; !ec && it != end; it.increment(ec)) {
        if (it->path().extension() == ".big") {
            count += Package(it->path(), use);
        }
    }
    return count;
}

} // namespace Ufc4
