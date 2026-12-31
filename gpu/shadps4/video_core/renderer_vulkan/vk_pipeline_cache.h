// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <vector>
#include <mutex>
#include <unordered_set>
#include <memory>
#include <future>
#include <functional>
#include <deque>
#include <filesystem>
#include <unordered_map>
#include <shared_mutex>
#include <variant>
#include <boost/container/static_vector.hpp>
#include <tsl/robin_map.h>
#include "shader_recompiler/profile.h"
#include "shader_recompiler/recompiler.h"
#include "shader_recompiler/specialization.h"
#include "video_core/renderer_vulkan/vk_compute_pipeline.h"
#include "video_core/renderer_vulkan/vk_graphics_pipeline.h"
#include "video_core/renderer_vulkan/vk_resource_pool.h"

template <>
struct std::hash<vk::ShaderModule> {
    std::size_t operator()(const vk::ShaderModule& module) const noexcept {
        return std::hash<size_t>{}(reinterpret_cast<size_t>((VkShaderModule)module));
    }
};

namespace AmdGpu {
class Liverpool;
}

namespace Serialization {
struct Archive;
}

namespace Shader {
struct Info;
}

namespace Vulkan {

class Instance;
class Scheduler;
class ShaderCache;

struct Program {
    struct Module {
        vk::ShaderModule module;
        Shader::StageSpecialization spec;
    };
    static constexpr size_t MaxPermutations = 8;
    using ModuleList = boost::container::small_vector<Module, MaxPermutations>;

    Shader::Info info;
    ModuleList modules{};
    size_t last_used = 0; ///< bbport: permutation of the previous lookup, compared first
    /// bbport: `info` as translated, for draw-preparation workers (they must not read `info`,
    /// whose user data the GPU thread rewrites every draw). Guarded by programs_mutex.
    std::unique_ptr<Shader::Info> info_template;

    Program() = default;
    Program(Shader::HwStage stage, Shader::SwStage l_stage, Shader::ShaderParams params)
        : info{stage, l_stage, params} {}

    void AddPermut(vk::ShaderModule module, Shader::StageSpecialization&& spec) {
        modules.emplace_back(module, std::move(spec));
    }

    void InsertPermut(vk::ShaderModule module, Shader::StageSpecialization&& spec,
                      size_t perm_idx) {
        modules.resize(std::max(modules.size(), perm_idx + 1)); // <-- beware of realloc
        modules[perm_idx] = {module, std::move(spec)};
    }
};

struct DrawIndirectParams {
    u16 vertex_sgpr_offset;
    u32 instance_sgpr_offset;
};

} // namespace Vulkan

namespace AmdGpu {
union Regs;
}

namespace Vulkan {

/// bbport: state of one graphics/compute pipeline selection. The GPU thread owns one
/// (PipelineCache::sel); draw-preparation workers use their own with their register copies.
struct PipelineSelection {
    const AmdGpu::Regs* regs{};
    std::array<Shader::RuntimeInfo, MaxShaderStages> runtime_infos{};
    std::array<const Shader::Info*, MaxShaderStages> infos{};
    std::array<vk::ShaderModule, MaxShaderStages> modules{};
    std::optional<Shader::Gcn::FetchShaderData> fetch_shader{};
    GraphicsPipelineKey graphics_key{};
    bool motion = false;
    /// bbport: DB_ALPHA_TO_MASK emulated in the fragment shader (dither discard), else 0.
    u32 alpha_to_mask = 0;
    DrawIndirectParams draw_indirect_params{};
    struct PrepWorker* worker{}; ///< set: read-only selection for a draw-preparation worker
};

/// bbport: a draw-preparation worker's own program state (see vk_draw_prep.h).
struct PrepWorker {
    struct Stage {
        const Program* program;
        u64 hash;
        Shader::HwStage hw_stage;
        VAddr pgm_base;
        const std::vector<u32>* flat;
    };
    // Node-based: stages keep pointers to these Infos while later stages are inserted.
    std::unordered_map<const Program*, Shader::Info> infos;
    boost::container::static_vector<Stage, MaxShaderStages> stages;
    bool failed = false;
    /// ufc4mons: a program was not translated yet (PipelineCache::TranslateAhead).
    bool missing = false;
    /// ufc4mons: set in a translation job: missing programs are translated, not reported.
    Shader::Pools* pools = nullptr;
    const AmdGpu::ComputeProgram* cs = nullptr; ///< the job is this compute program
    std::deque<Shader::Info> early_infos;
    std::deque<Shader::StageSpecialization> early_specs;
};

struct PreparedDraw;

class PipelineCompiler;
namespace Recipes {
struct Recipe;
class Watcher;
} // namespace Recipes

/// Window-close checkpoint: the native host terminates without C++ destructors.
void SaveDriverPipelineCaches();

class PipelineCache {
    friend void SaveDriverPipelineCaches();
public:
    explicit PipelineCache(const Instance& instance, Scheduler& scheduler,
                           AmdGpu::Liverpool* liverpool, u32 sparse_page_shift);
    ~PipelineCache();

    void WarmUp();
    void Sync();

    bool LoadComputePipeline(Serialization::Archive& ar);
    bool LoadGraphicsPipeline(Serialization::Archive& ar);
    bool LoadPipelineStage(Serialization::Archive& ar, size_t stage);

    /// `indirect`: the draw's arguments are in memory (bbport: never skipped while compiling).
    const GraphicsPipeline* GetGraphicsPipeline(const DrawIndirectParams params = {},
                                                const PreparedDraw* prepared = nullptr,
                                                bool indirect = false);

    /// bbport: worker side of draw preparation: selects the pipeline key for `sel.regs` without
    /// creating anything. False when a program or permutation does not exist yet.
    bool PrepareGraphicsPipeline(PipelineSelection& sel);
    /// ufc4mons: a dispatch the GPU thread has yet to reach, seen by the draw-preparation scanner.
    void TranslateComputeAhead(const AmdGpu::ComputeProgram& program);
    void TranslateDrawAhead(const AmdGpu::Regs& regs);

    /// bbport: GPU-thread side: the pipeline for a prepared draw after checking that registers
    /// and flattened user data match; null to take the regular path.
    const GraphicsPipeline* TryPreparedPipeline(const PreparedDraw& prepared);

    /// bbport: the prepared draw the last GetGraphicsPipeline used, or null (regular path).
    [[nodiscard]] const PreparedDraw* UsedPrepared() const noexcept {
        return used_prepared;
    }

    const ComputePipeline* GetComputePipeline();

    using Result = std::tuple<const Shader::Info*, vk::ShaderModule,
                              std::optional<Shader::Gcn::FetchShaderData>, u64>;
    Result GetProgram(PipelineSelection& sel, Shader::HwStage stage, Shader::SwStage l_stage,
                      const Shader::ShaderParams& params, Shader::Backend::Bindings& binding);

    std::optional<vk::ShaderModule> ReplaceShader(vk::ShaderModule module,
                                                  std::span<const u32> spv_code);

    static std::string GetShaderName(Shader::HwStage stage, u64 hash,
                                     std::optional<size_t> perm = {});

    auto& GetProfile() const {
        return profile;
    }

    /// ufc4mons: builds what is left of the recipes with the programs in the files of `game`, which does not
    /// run (BB_SHADERS_ONLY=1), and saves the driver's cache. False: the files have no shaders.
    bool PrepareShaders(const std::filesystem::path& game);

    /// D1.2: incrementally persist the driver VkPipelineCache blob as new arenas compile pipelines.
    void MaybeSaveDriverCache();

private:
    void StartWarmup();
    void CreateDriverCache();
    void SaveDriverCache();
    void SubmitWarmup(std::function<std::unique_ptr<Pipeline>()> build,
                      const GraphicsPipelineKey& graphics, const ComputePipelineKey& compute,
                      bool is_compute);
    void PumpWarmup(bool wait = false);
    bool RefreshGraphicsKey(PipelineSelection& sel);
    bool RefreshGraphicsStages(PipelineSelection& sel);
    bool RefreshComputeKey();

    void DumpShader(std::span<const u32> code, u64 hash, Shader::HwStage stage, size_t perm_idx,
                    std::string_view ext);
    std::optional<std::vector<u32>> GetShaderPatch(u64 hash, Shader::HwStage stage, size_t perm_idx,
                                                   std::string_view ext);
    vk::ShaderModule CompileModule(Shader::Info& info, Shader::RuntimeInfo& runtime_info,
                                   const std::span<const u32>& code, size_t perm_idx,
                                   Shader::Backend::Bindings& binding);
    const Shader::RuntimeInfo& BuildRuntimeInfo(PipelineSelection& sel, Shader::HwStage stage,
                                                Shader::SwStage l_stage);

    [[nodiscard]] bool IsPipelineCacheDirty() const {
        return num_new_pipelines > 0;
    }

private:
    /// ufc4mons: a shader translated ahead of the GPU thread by a job of `translators`. Written by its
    /// job until `state` leaves Busy, constant after it; the GPU thread adopts it (GetProgram)
    /// only when its specialization is the one the draw needs. BB_TRANSLATE_AHEAD=0: off.
    struct EarlyModule;
    std::shared_ptr<EarlyModule> FindEarly(const Shader::ShaderParams& params,
                                           const Shader::RuntimeInfo& runtime_info,
                                           const Shader::Backend::Bindings& start,
                                           Shader::Info& info, Shader::StageSpecialization& spec,
                                           std::shared_ptr<EarlyModule>* create);
    void AdoptEarly(const std::shared_ptr<EarlyModule>& early, u64 hash, size_t perm_idx,
                    Shader::Backend::Bindings& binding);
    Result TranslateEarly(PrepWorker& worker, Shader::HwStage hw_stage, Shader::SwStage sw_stage,
                          const Shader::ShaderParams& params, const Shader::RuntimeInfo& runtime_info,
                          Shader::Backend::Bindings& binding);
    void TranslateAhead(const PipelineSelection& worker_sel);
    static bool TranslatesAhead();
    PipelineCompiler& Translators();
    void SubmitAhead(const AmdGpu::Regs& regs);
    /// ufc4mons: pipelines built from recipes before their first draw (vk_recipes.h).
    void StartRecipes();
    void BuildRecipe(const Recipes::Recipe& recipe);
    void SaveRecipesDone();
    std::atomic<u32> recipes_built{0}, recipes_failed{0};
    std::atomic<u64> recipes_ns{0};
    std::atomic<u32> recipes_given{0};
    u32 recipes_total = 0; ///< shown on the screen; 0 once that is over
    std::mutex recipes_mutex;
    std::unordered_set<u64> recipes_before; ///< in that file when the session started
    std::vector<u64> recipes_done; ///< not in the file beside the driver's cache yet
    struct AheadJob;
    std::unordered_set<u64> early_compute, early_draws; ///< scanner thread only
    std::mutex early_mutex; ///< early, early_requested, translators
    std::unordered_map<u64, std::vector<std::shared_ptr<EarlyModule>>> early;
    std::unordered_map<u64, u32> early_requested;
    u64 early_used = 0, early_missed = 0, early_missed_compute = 0, early_missed_ns = 0;
    u64 early_waits = 0, early_wait_ns = 0;

    const Instance& instance;
    Scheduler& scheduler;
    AmdGpu::Liverpool* liverpool;
    DescriptorHeap desc_heap;
    vk::UniquePipelineCache pipeline_cache;
    vk::UniquePipelineLayout pipeline_layout;
    Shader::Profile profile{};
    Shader::Pools pools;
    tsl::robin_map<size_t, std::unique_ptr<Program>> program_cache;
    /// bbport: exclusive for program/permutation insertions, shared for worker lookups.
    std::shared_mutex programs_mutex;
    u64 prepared_hits = 0, prepared_misses = 0;
    const PreparedDraw* used_prepared = nullptr;
    tsl::robin_map<ComputePipelineKey, std::unique_ptr<ComputePipeline>> compute_pipelines;
    tsl::robin_map<GraphicsPipelineKey, std::unique_ptr<GraphicsPipeline>> graphics_pipelines;
    PipelineSelection sel{}; ///< GPU thread selection state
    ComputePipelineKey compute_key{};
    u32 num_new_pipelines{}; // new pipelines added to the cache since the game start

    std::mutex driver_save_mutex;
    std::filesystem::path driver_cache_path;
    u64 warmup_loaded = 0, warmup_failed = 0;
    struct WarmupJob {
        GraphicsPipelineKey graphics{};
        ComputePipelineKey compute{};
        bool is_compute = false;
        std::array<const Shader::Info*, MaxShaderStages> originals{};
        std::future<std::unique_ptr<Pipeline>> result;
    };
    std::deque<WarmupJob> warmup_jobs;
    std::unique_ptr<PipelineCompiler> warmup_compiler;

    // Only if Config::collectShadersForDebug()
    tsl::robin_map<vk::ShaderModule,
                   std::vector<std::variant<GraphicsPipelineKey, ComputePipelineKey>>>
        module_related_pipelines;

    /// bbport BB_ASYNC_PIPELINES: a new graphics pipeline of a pass drawn every frame is compiled
    /// on worker threads (PipelineCompiler) while its draws go without it for a frame or two,
    /// instead of the game standing still for the driver (18 ms a pipeline on a GTX 1060, 1-4 s
    /// hitches on a first session). Other passes (one-time renders) compile at once, as before.
    struct PendingPipeline;
    bool AsyncSkippable(const PipelineSelection& sel, bool indirect);
    const GraphicsPipeline* FinishPipeline(const GraphicsPipelineKey& key, PendingPipeline& job);
    tsl::robin_map<GraphicsPipelineKey, std::shared_ptr<PendingPipeline>> pending_graphics;
    u64 async_started = 0, async_skipped = 0, async_waited = 0; ///< statistics
    /// ufc4mons: the driver's compile of a pipeline needed now runs on a worker; whoever records the first
    /// command that binds it waits (Pipeline::Handle). Many new ones in one frame (a scene's first
    /// frames) then compile side by side. BB_DEFERRED_PIPELINES=0: one after the other, as before.
    bool DeferPipelines() const;
    PipelineCompiler& Compiler();
    template <typename Build>
    void CompileDeferred(Pipeline& target, Build build);
    std::unique_ptr<PipelineCompiler> compiler; ///< last: its threads are joined first
    std::unique_ptr<PipelineCompiler> translators;
    std::unique_ptr<PipelineCompiler> recipe_builders;
    std::unique_ptr<Recipes::Watcher> recipe_watcher; ///< after the builders: stops first
};

} // namespace Vulkan
