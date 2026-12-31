// SPDX-License-Identifier: GPL-2.0-or-later
// ufc4mons: see vk_recipes.h.

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <unordered_set>
#include <xxhash.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif

#include "video_core/renderer_vulkan/vk_recipes.h"

extern "C" uint64_t runtime_memory_scan(uintptr_t* address, void* data, uint64_t size);
extern "C" uint64_t runtime_file_bytes_read(void);

namespace Vulkan::Recipes {

namespace {

constexpr u32 Magic = 0x31504352; // "RCP1"
constexpr u32 MaxCode = 1u << 20;
constexpr u32 Footer = 28; // AmdGpu::BinaryInfo without its padding

struct Out {
    std::vector<u32> words;
    void Put(u32 v) { words.push_back(v); }
    void Put64(u64 v) { Put(u32(v)), Put(u32(v >> 32)); }
    void Put(const void* data, size_t bytes) {
        const size_t at = words.size();
        words.resize(at + (bytes + 3) / 4);
        std::memcpy(&words[at], data, bytes);
    }
};

struct In {
    const u32* at;
    const u32* end;
    bool bad = false;
    u32 Get() { return at < end ? *at++ : (bad = true, 0u); }
    u64 Get64() { const u64 low = Get(); return low | u64(Get()) << 32; }
    bool Get(void* data, size_t bytes) {
        const size_t n = (bytes + 3) / 4;
        if (bad || size_t(end - at) < n) {
            bad = true;
            return false;
        }
        std::memcpy(data, at, bytes);
        at += n;
        return true;
    }
};

std::mutex record_mutex;
std::FILE* record_file;

bool PutStage(Out& out, const Shader::Info& info, const u32* code,
              const std::optional<Shader::Gcn::FetchShaderData>& fetch) {
    const auto* footer = reinterpret_cast<const u8*>(&AmdGpu::SearchBinaryInfo(code));
    const size_t offset = size_t(footer - reinterpret_cast<const u8*>(code));
    if (offset + Footer > MaxCode) {
        return false;
    }
    out.Put64(info.pgm_hash);
    out.Put64(XXH3_64bits(code, offset + Footer));
    out.Put(u32(offset));
    out.Put(u32(info.hw_stage));
    out.Put(u32(info.flattened_ud_buf.size()));
    out.Put(info.flattened_ud_buf.data(), info.flattened_ud_buf.size() * sizeof(u32));
    out.Put(fetch ? 1u : 0u);
    if (fetch) {
        out.Put(fetch->size);
        out.Put(u32(s32(fetch->vertex_offset_sgpr)));
        out.Put(u32(s32(fetch->instance_offset_sgpr)));
        out.Put(u32(fetch->attributes.size()));
        for (const auto& a : fetch->attributes) {
            out.Put(&a, sizeof(a));
            const auto sharp = info.ReadUdReg<AmdGpu::Buffer>(a.sgpr_base, a.dword_offset);
            out.Put(&sharp, sizeof(sharp));
        }
    }
    return true;
}

void Append(const Out& out) {
    const u32 size = u32(out.words.size());
    std::scoped_lock lk{record_mutex};
    std::fwrite(&size, 4, 1, record_file);
    std::fwrite(out.words.data(), 4, size, record_file);
    std::fflush(record_file);
}

/// A recipe whose programs are all in memory is handed out once.
struct Pending {
    Recipe recipe;
    u32 missing = 0;
};

struct Wanted {
    u64 code_hash;
    u32 offset;
    std::vector<Pending*> users;
};

} // namespace

bool Recording() {
    static const bool on = [] {
        const char* path = std::getenv("BB_RECIPES_OUT");
        if (!path || !*path || !(record_file = std::fopen(path, "wb"))) {
            return false;
        }
        std::fwrite(&Magic, 4, 1, record_file);
        std::printf("GPU: writing the recipe of each pipeline used (BB_RECIPES_OUT)\n");
        return true;
    }();
    return on;
}

void RecordGraphics(const AmdGpu::Regs& regs, std::span<const Shader::Info* const> infos,
                    const std::optional<Shader::Gcn::FetchShaderData>& fetch) {
    if (regs.stage_enable.raw != AmdGpu::ShaderStageEnable::VgtStages::Vs) {
        return;
    }
    Out out;
    out.Put(0u);
    const size_t count_at = out.words.size();
    out.Put(0u);
    for (const auto* info : infos) {
        if (!info) {
            continue;
        }
        const auto* program = regs.ProgramForStage(u32(info->hw_stage));
        if (!program || !PutStage(out, *info, program->Address<const u32*>(),
                                  info->hw_stage == Shader::HwStage::Vertex ? fetch : std::nullopt)) {
            return;
        }
        ++out.words[count_at];
    }
    // The registers, without their zeros.
    const auto& r = regs.reg_array;
    for (u32 i = 0; i < r.size();) {
        if (!r[i]) {
            ++i;
            continue;
        }
        u32 end = i;
        while (end < r.size() && r[end]) {
            ++end;
        }
        out.Put(i | (end - i) << 16);
        out.Put(&r[i], (end - i) * sizeof(u32));
        i = end;
    }
    Append(out);
}

void RecordCompute(const AmdGpu::ComputeProgram& program, const Shader::Info& info) {
    Out out;
    out.Put(1u);
    out.Put(1u);
    if (PutStage(out, info, program.Address<const u32*>(), std::nullopt)) {
        out.Put(&program, sizeof(program));
        Append(out);
    }
}

void RecordKnown(const std::unordered_set<u64>& programs) {
    if (Recording() && !programs.empty()) {
        Out out;
        out.Put(2u);
        out.Put(u32(programs.size()));
        for (const u64 hash : programs) {
            out.Put64(hash);
        }
        Append(out);
    }
}

struct Watcher::State {
    std::vector<std::unique_ptr<Pending>> recipes;
    std::unordered_map<u64, std::vector<Wanted>> wanted; ///< by the hash in the program's footer
    std::function<void(std::shared_ptr<const Recipe>)> ready;
    u32 left = 0, given = 0;
};

Watcher::Watcher(const std::unordered_set<u64>& known, const std::unordered_set<u64>& built,
                 std::function<void(u32, u32)> total,
                 std::function<void(std::shared_ptr<const Recipe>)> ready, bool watch)
    : state{std::make_unique<State>()} {
    const char* path = std::getenv("BB_RECIPES");
    std::FILE* file = path && *path ? std::fopen(path, "rb") : nullptr;
    if (!file) {
        return;
    }
    std::vector<u32> data;
    std::fseek(file, 0, SEEK_END);
    data.resize(size_t(std::max(std::ftell(file), 0l)) / 4);
    std::fseek(file, 0, SEEK_SET);
    const size_t got = std::fread(data.data(), 4, data.size(), file);
    std::fclose(file);
    u32 found = 0, damaged = 0, fresh = 0;
    In all{data.data(), data.data() + got};
    if (all.Get() != Magic) {
        return;
    }
    state->ready = std::move(ready);
    while (all.at < all.end) {
        const u32 size = all.Get();
        if (size > size_t(all.end - all.at)) {
            break; // cut short while it was written
        }
        In in{all.at, all.at + size};
        all.at += size;
        if (size == 0 || in.at[0] > 1) {
            continue; // a session's list of its cache
        }
        auto pending = std::make_unique<Pending>();
        auto& recipe = pending->recipe;
        recipe.index = found++;
        recipe.id = XXH3_64bits(in.at, size * sizeof(u32));
        recipe.compute = in.Get() == 1;
        const u32 stages = in.Get();
        std::vector<Wanted> needs;
        bool all_known = true;
        for (u32 s = 0; s < stages && s < 4 && !in.bad; ++s) {
            auto& stage = recipe.stages.emplace_back();
            stage.hash = in.Get64();
            const u64 code_hash = in.Get64();
            const u32 offset = in.Get();
            stage.replay.hw_stage = Shader::HwStage(in.Get());
            const u32 flat = in.Get();
            if (flat > 65536 || offset + Footer > MaxCode || offset % 4) {
                in.bad = true;
                break;
            }
            stage.replay.flat.resize(flat);
            in.Get(stage.replay.flat.data(), flat * sizeof(u32));
            if (in.Get()) {
                auto& fetch = stage.replay.fetch.emplace();
                fetch.size = in.Get();
                fetch.vertex_offset_sgpr = s8(in.Get());
                fetch.instance_offset_sgpr = s8(in.Get());
                const u32 count = in.Get();
                for (u32 a = 0; a < count && !in.bad; ++a) {
                    in.Get(&fetch.attributes.emplace_back(), sizeof(Shader::Gcn::VertexAttribute));
                    in.Get(&stage.replay.sharps.emplace_back(), sizeof(AmdGpu::Buffer));
                }
            }
            needs.push_back({code_hash, offset, {}});
            all_known &= known.contains(stage.hash);
        }
        if (!recipe.compute) {
            while (in.at < in.end && !in.bad) {
                const u32 run = in.Get(), start = run & 0xFFFF, count = run >> 16;
                if (start + count > AmdGpu::Regs::NumRegs) {
                    in.bad = true;
                    break;
                }
                auto& words = recipe.regs.emplace_back(start, std::vector<u32>(count)).second;
                in.Get(words.data(), count * sizeof(u32));
            }
        } else {
            recipe.program.resize(sizeof(AmdGpu::ComputeProgram));
            in.Get(recipe.program.data(), recipe.program.size());
        }
        if (in.bad || recipe.stages.empty()) {
            ++damaged;
            continue;
        }
        const bool quick = built.contains(recipe.id);
        if (all_known || (quick && !watch)) {
            continue; // the caches already have it
        }
        fresh += !quick;
        pending->missing = u32(recipe.stages.size());
        for (size_t s = 0; s < needs.size(); ++s) {
            auto& versions = state->wanted[recipe.stages[s].hash];
            auto it = std::ranges::find_if(versions, [&](const Wanted& w) {
                return w.code_hash == needs[s].code_hash && w.offset == needs[s].offset;
            });
            if (it == versions.end()) {
                versions.push_back(needs[s]);
                it = std::prev(versions.end());
            }
            it->users.push_back(pending.get());
        }
        ++state->left;
        state->recipes.push_back(std::move(pending));
    }
    std::printf("GPU: %u pipeline recipes, %u to build when the game loads their shaders (%u new to the driver), "
                "%u damaged (BB_RECIPES)\n", found, state->left, fresh, damaged);
    total(state->left, fresh);
    if (state->left && watch) {
        thread = std::jthread([this](std::stop_token stop) { Run(stop); });
    }
}

Watcher::~Watcher() = default;

u32 Watcher::Left() const {
    return state->left;
}

void Watcher::Look(std::span<const u8> file) {
    for (size_t at = 0; at + Footer <= file.size() && state->left; at += 4) { // programs are aligned in the files
        if (std::memcmp(&file[at], "OrbShdr", 7) != 0) {
            continue;
        }
        AmdGpu::BinaryInfo info;
        std::memcpy(&info, &file[at], Footer);
        Found(info.shader_hash, [&](u32 offset, u8* out, size_t size) {
            if (offset > at) {
                return false;
            }
            std::memcpy(out, &file[at - offset], size);
            return true;
        });
    }
}

void Watcher::Found(u64 hash, const std::function<bool(u32 offset, u8* out, size_t size)>& read) {
    const auto it = state->wanted.find(hash);
    if (it == state->wanted.end()) {
        return;
    }
    std::erase_if(it->second, [&](Wanted& want) {
        // A copy of its own (the game may free its memory at any time), checked after it was made.
        const size_t size = want.offset + Footer;
        const auto code = std::shared_ptr<u8>(
            static_cast<u8*>(::operator new(size, std::align_val_t{256})),
            [](u8* p) { ::operator delete(p, std::align_val_t{256}); });
        if (!read(want.offset, code.get(), size) || XXH3_64bits(code.get(), size) != want.code_hash) {
            return false;
        }
        for (Pending* user : want.users) {
            for (auto& stage : user->recipe.stages) {
                if (stage.hash == hash && !stage.code) {
                    stage.code = code;
                    --user->missing;
                }
            }
            if (user->missing == 0) {
                --state->left;
                ++state->given;
                state->ready(std::make_shared<const Recipe>(std::move(user->recipe)));
            }
        }
        return true;
    });
    if (it->second.empty()) {
        state->wanted.erase(it);
    }
}

void Watcher::Run(std::stop_token stop) {
#ifdef _WIN32
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
#else
    setpriority(PRIO_PROCESS, id_t(syscall(SYS_gettid)), 15);
#endif
    using namespace std::chrono;
    constexpr size_t Piece = 512 * 1024, Tail = 32;
    std::vector<u32> buffer((Piece + Tail) / 4);
    // Bytes read before the next search: more after each one that finds nothing (a fight streams files too).
    constexpr u64 First = 8u << 20, Most = 1u << 30;
    u64 seen = 0, scanned = 0, wait = First;
    auto changed = steady_clock::now();
    u64 last = 0;
    while (!stop.stop_requested() && state->left) {
        std::this_thread::sleep_for(milliseconds(200));
        // New shaders only come with files the game reads: while it reads, and once more after.
        const u64 bytes = runtime_file_bytes_read();
        if (bytes != last) {
            last = bytes;
            changed = steady_clock::now();
        }
        if (bytes - scanned < wait && (wait > First || bytes == scanned || steady_clock::now() - changed < seconds(1))) {
            continue;
        }
        scanned = bytes;
        const auto start = steady_clock::now();
        const u32 before = state->given;
        seen = 0;
        for (uintptr_t at = 0; !stop.stop_requested();) {
            const u64 got = runtime_memory_scan(&at, buffer.data(), Piece + Tail);
            if (!got) {
                break;
            }
            const size_t words = std::min<u64>(got, Piece) / 4, valid = got / 4;
            for (size_t i = 0; i < words; ++i) {
                if (buffer[i] == 0x5362724F && i + Footer / 4 <= valid && (buffer[i + 1] & 0xFFFFFF) == 0x726468) {
                    AmdGpu::BinaryInfo info;
                    std::memcpy(&info, &buffer[i], Footer);
                    Found(info.shader_hash, [footer = at + i * 4](u32 offset, u8* out, size_t size) {
                        const uintptr_t start = footer - offset;
                        uintptr_t from = start;
                        return !(start & 0xFF) && runtime_memory_scan(&from, out, size) == size && from == start;
                    });
                }
            }
            seen += words * 4;
            if (seen % (16u << 20) < Piece) {
                std::this_thread::sleep_for(milliseconds(1)); // memory is shared with the GPU on a handheld
            }
            at += std::max<size_t>(words * 4, 4);
        }
        wait = state->given != before ? First : std::min(wait * 4, Most);
        if (state->given != before) {
            std::printf("GPU: recipes: %u pipelines ready to build, %u left (%.1f GB looked at in %.0f ms)\n",
                        state->given - before, state->left, double(seen) / 1e9,
                        duration<double, std::milli>(steady_clock::now() - start).count());
        }
        std::this_thread::sleep_for(milliseconds(500));
    }
}

} // namespace Vulkan::Recipes
