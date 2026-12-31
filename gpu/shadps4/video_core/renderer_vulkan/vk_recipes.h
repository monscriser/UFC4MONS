// SPDX-License-Identifier: GPL-2.0-or-later
// ufc4mons: pipelines built before their first draw, on a first session too.
//
// A recipe is the state a pipeline was made from: the GPU registers of its draw and, for each
// program, the constants its translation read, the hash of the program and one of its code. It holds
// no code: that is the game's, and is taken from its memory once the game has loaded it (a fight's
// shaders arrive during the loading screen). The normal path then runs with the recipe in place of the
// draw, on this computer and for its GPU: the translated shaders wait in PipelineCache::early, and the
// driver's work in its pipeline cache. A recipe that no draw matches only cost its time.
//
//   BB_RECIPES_OUT=FILE  write the recipe of each pipeline the session uses, and first the hashes of the
//                        programs in this computer's shader cache (what the packaged list may still lack)
//   BB_RECIPES=FILE      build from these

#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "shader_recompiler/frontend/fetch_shader.h"
#include "shader_recompiler/info.h"
#include "video_core/amdgpu/regs.h"

namespace Vulkan::Recipes {

struct Stage {
    u64 hash = 0;
    Shader::Replay replay;
    std::shared_ptr<u8> code; ///< aligned as a program
};

struct Recipe {
    u64 id = 0;
    u32 index = 0; ///< in the file
    bool compute = false;
    std::vector<Stage> stages;
    std::vector<std::pair<u32, std::vector<u32>>> regs; ///< graphics: first register, values
    std::vector<u8> program;                            ///< compute: its registers
};

bool Recording();
void RecordGraphics(const AmdGpu::Regs& regs, std::span<const Shader::Info* const> infos,
                    const std::optional<Shader::Gcn::FetchShaderData>& fetch);
void RecordCompute(const AmdGpu::ComputeProgram& program, const Shader::Info& info);

void RecordKnown(const std::unordered_set<u64>& programs);

/// Looks for the recipes' programs in the game's memory; `ready` gets each complete recipe once, on
/// the watcher's thread; `total` how many there are, before that. Left out: recipes of `known` programs only (the shader cache's) and those
/// `built` in an earlier session (the driver's cache has them).
class Watcher {
public:
    /// `known`: the programs in this computer's shader cache. `built`: recipes whose pipelines are in the
    /// driver's cache; they are translated again all the same, or their first use in play would do it.
    /// `total` gets how many there are to build, and how many of those the driver's cache lacks.
    /// `watch`: false leaves the game's memory alone (the game does not run): only Look finds programs, and
    /// only for recipes not in `built`.
    Watcher(const std::unordered_set<u64>& known, const std::unordered_set<u64>& built,
            std::function<void(u32, u32)> total, std::function<void(std::shared_ptr<const Recipe>)> ready,
            bool watch = true);
    ~Watcher();

    /// Takes the programs in a file of the game; `ready` runs on this thread. Not while watching.
    void Look(std::span<const u8> file);
    /// Recipes whose programs were not all found.
    u32 Left() const;

private:
    struct State;
    void Run(std::stop_token stop);
    /// `read` copies the program, its footer `offset` bytes after its start; false: it is not there.
    void Found(u64 hash, const std::function<bool(u32 offset, u8* out, size_t size)>& read);
    std::unique_ptr<State> state;
    std::jthread thread;
};

} // namespace Vulkan::Recipes
