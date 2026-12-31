// SPDX-FileCopyrightText: Copyright 2024-2026 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include <atomic>
#include <bit>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <mutex>
#include <ranges>
#include <xxhash.h>
#include <string>
#include <thread>
#include <unordered_set>
#ifdef _WIN32
#include <windows.h>
#endif

#include "common/scope_exit.h"
#include "common/hash.h"
#include "common/io_file.h"
#include "common/path_util.h"
#include "core/debug_state.h"
#include "core/emulator_settings.h"
#include "shader_recompiler/backend/spirv/emit_spirv.h"
#include "shader_recompiler/info.h"
#include "shader_recompiler/recompiler.h"
#include "shader_recompiler/runtime_info.h"
#include "video_core/amdgpu/liverpool.h"
#include "video_core/cache_storage.h"
#include "video_core/renderer_vulkan/liverpool_to_vk.h"
#include "video_core/renderer_vulkan/motion_history.h"
#include "video_core/renderer_vulkan/vk_draw_prep.h"
#include "video_core/renderer_vulkan/vk_driver_cache_blob.h"
#include "video_core/renderer_vulkan/vk_instance.h"
#include "video_core/renderer_vulkan/vk_pipeline_serialization.h"
#include "video_core/renderer_vulkan/vk_recipes.h"
#include "video_core/renderer_vulkan/vk_scheduler.h"
#include "video_core/renderer_vulkan/vk_shader_util.h"
#include "bbport_overlay.h"
#include "bbport_toggles.h"
#include "ufc4_shader_files.h"

extern thread_local bool bb_assert_recovers; // shim/common/assert.cpp

namespace Vulkan {

using Shader::HwStage;
using Shader::Output;
using Shader::SwStage;

constexpr static auto SpirvVersion1_6 = 0x00010600U;

constexpr static std::array DescriptorHeapSizes = {
    vk::DescriptorPoolSize{vk::DescriptorType::eUniformBuffer, 512},
    vk::DescriptorPoolSize{vk::DescriptorType::eStorageBuffer, 8192},
    vk::DescriptorPoolSize{vk::DescriptorType::eSampledImage, 8192},
    vk::DescriptorPoolSize{vk::DescriptorType::eStorageImage, 1024},
    vk::DescriptorPoolSize{vk::DescriptorType::eSampler, 1024},
};

static u32 MapOutputs(std::span<Shader::OutputMap, 3> outputs, const AmdGpu::VsOutputControl& ctl) {
    u32 num_outputs = 0;

    if (ctl.vs_out_misc_enable) {
        auto& misc_vec = outputs[num_outputs++];
        misc_vec[0] = ctl.use_vtx_point_size ? Output::PointSize : Output::None;
        misc_vec[1] = ctl.use_vtx_edge_flag
                          ? Output::EdgeFlag
                          : (ctl.use_vtx_gs_cut_flag ? Output::GsCutFlag : Output::None);
        misc_vec[2] =
            ctl.use_vtx_kill_flag
                ? Output::KillFlag
                : (ctl.use_vtx_render_target_idx ? Output::RenderTargetIndex : Output::None);
        misc_vec[3] = ctl.use_vtx_viewport_idx ? Output::ViewportIndex : Output::None;
    }

    if (ctl.vs_out_ccdist0_enable) {
        auto& ccdist0 = outputs[num_outputs++];
        ccdist0[0] = ctl.IsClipDistEnabled(0)
                         ? Output::ClipDist0
                         : (ctl.IsCullDistEnabled(0) ? Output::CullDist0 : Output::None);
        ccdist0[1] = ctl.IsClipDistEnabled(1)
                         ? Output::ClipDist1
                         : (ctl.IsCullDistEnabled(1) ? Output::CullDist1 : Output::None);
        ccdist0[2] = ctl.IsClipDistEnabled(2)
                         ? Output::ClipDist2
                         : (ctl.IsCullDistEnabled(2) ? Output::CullDist2 : Output::None);
        ccdist0[3] = ctl.IsClipDistEnabled(3)
                         ? Output::ClipDist3
                         : (ctl.IsCullDistEnabled(3) ? Output::CullDist3 : Output::None);
    }

    if (ctl.vs_out_ccdist1_enable) {
        auto& ccdist1 = outputs[num_outputs++];
        ccdist1[0] = ctl.IsClipDistEnabled(4)
                         ? Output::ClipDist4
                         : (ctl.IsCullDistEnabled(4) ? Output::CullDist4 : Output::None);
        ccdist1[1] = ctl.IsClipDistEnabled(5)
                         ? Output::ClipDist5
                         : (ctl.IsCullDistEnabled(5) ? Output::CullDist5 : Output::None);
        ccdist1[2] = ctl.IsClipDistEnabled(6)
                         ? Output::ClipDist6
                         : (ctl.IsCullDistEnabled(6) ? Output::CullDist6 : Output::None);
        ccdist1[3] = ctl.IsClipDistEnabled(7)
                         ? Output::ClipDist7
                         : (ctl.IsCullDistEnabled(7) ? Output::CullDist7 : Output::None);
    }

    return num_outputs;
}

const Shader::RuntimeInfo& PipelineCache::BuildRuntimeInfo(PipelineSelection& sel, HwStage stage,
                                                             SwStage l_stage) {
    auto& info = sel.runtime_infos[u32(l_stage)];
    const auto& regs = (*sel.regs);
    const auto BuildCommon = [&](const auto& program) {
        info.props.fp_denorm_mode32 = program.settings.fp_denorm_mode32;
        info.props.fp_denorm_mode16_64 = program.settings.fp_denorm_mode64;
        info.props.fp_round_mode32 = program.settings.fp_round_mode32;
        info.props.fp_round_mode16_64 = program.settings.fp_round_mode64;
        info.props.num_allocated_vgprs = program.NumVgprs();
        info.props.num_user_data = program.settings.num_user_regs;
        info.props.num_input_vgprs = program.settings.vgpr_comp_cnt;
        info.props.dx10_clamp = program.settings.dx10_clamp;
    };
    info.Initialize(stage, l_stage);
    switch (stage) {
    case HwStage::Local: {
        BuildCommon(regs.ls_program);
        Shader::TessellationDataConstantBuffer tess_constants{};
        const auto* hull_info = sel.infos[u32(SwStage::TessellationControl)];
        hull_info->ReadTessConstantBuffer(tess_constants);
        info.hw.ls.ls_stride = tess_constants.ls_stride;
        break;
    }
    case HwStage::Hull:
        BuildCommon(regs.hs_program);
        break;
    case HwStage::Export:
        BuildCommon(regs.es_program);
        info.hw.es.vertex_data_size = regs.vgt_esgs_ring_itemsize;
        break;
    case HwStage::Geometry: {
        BuildCommon(regs.gs_program);
        info.hw.gs.num_outputs = MapOutputs(info.hw.gs.outputs, regs.vs_output_control);
        info.hw.gs.output_vertices = regs.vgt_gs_max_vert_out;
        info.hw.gs.num_invocations =
            regs.vgt_gs_instance_cnt.IsEnabled() ? regs.vgt_gs_instance_cnt.count : 1;
        if (regs.stage_enable.raw == AmdGpu::ShaderStageEnable::LsHsEsGs) {
            info.hw.gs.in_primitive = [&]() {
                switch (regs.tess_config.topology) {
                case AmdGpu::TessellationTopology::Point:
                    return AmdGpu::PrimitiveType::PointList;
                case AmdGpu::TessellationTopology::Line:
                    return AmdGpu::PrimitiveType::LineList;
                case AmdGpu::TessellationTopology::TriangleCw:
                case AmdGpu::TessellationTopology::TriangleCcw:
                    return AmdGpu::PrimitiveType::TriangleList;
                default:
                    UNREACHABLE();
                }
            }();
        } else {
            info.hw.gs.in_primitive = regs.primitive_type;
        }
        for (u32 stream_id = 0; stream_id < Shader::GsMaxOutputStreams; ++stream_id) {
            info.hw.gs.out_primitive[stream_id] =
                regs.vgt_gs_out_prim_type.GetPrimitiveType(stream_id);
        }
        info.hw.gs.in_vertex_data_size = regs.vgt_esgs_ring_itemsize;
        info.hw.gs.out_vertex_data_size = regs.vgt_gs_vert_itemsize[0];
        info.hw.gs.mode = regs.vgt_gs_mode.mode;
        const auto params_vc = AmdGpu::GetParams(regs.vs_program);
        info.hw.gs.vs_copy = params_vc.code;
        info.hw.gs.vs_copy_hash = params_vc.hash;
        DumpShader(info.hw.gs.vs_copy, info.hw.gs.vs_copy_hash, Shader::HwStage::Vertex, 0,
                   "copy.bin");
        break;
    }
    case HwStage::Vertex: {
        BuildCommon(regs.vs_program);
        info.hw.vs.user_clip_plane_mask = regs.clipper_control.user_clip_plane_enable;
        info.hw.vs.num_outputs = MapOutputs(info.hw.vs.outputs, regs.vs_output_control);
        info.hw.vs.emulate_depth_negative_one_to_one =
            !instance.IsDepthClipControlSupported() &&
            regs.clipper_control.clip_space == AmdGpu::ClipSpace::MinusWToW;
        info.hw.vs.clip_disable = regs.IsClipDisabled();
        info.hw.vs.motion_vectors = sel.motion;
        break;
    }
    case HwStage::Fragment: {
        BuildCommon(regs.ps_program);
        info.hw.fs.en_flags = regs.ps_input_ena;
        info.hw.fs.addr_flags = regs.ps_input_addr;
        info.hw.fs.num_inputs = regs.num_interp;
        info.hw.fs.front_face_all_bits = regs.barycentric_control.front_face_all_bits;
        static const bool bp5264 = [] {
            const char* env = std::getenv("BB_BP5264");
            return env && env[0] == '1';
        }();
        info.hw.fs.depth_before_shader = regs.depth_shader_control.depth_before_shader && bp5264;
        info.hw.fs.num_samples =
            regs.ps_input_addr.sample_coverage_ena && regs.ps_input_ena.sample_coverage_ena
                ? regs.aa_config.NumSamples()
                : 1;
        info.hw.fs.z_export_format = regs.z_export_format;
        info.hw.fs.motion_vectors = sel.motion;
        u8 stencil_ref_export_enable = regs.depth_shader_control.stencil_op_val_export_enable |
                                       regs.depth_shader_control.stencil_test_val_export_enable;
        info.hw.fs.mrtz_mask = regs.depth_shader_control.z_export_enable |
                               (stencil_ref_export_enable << 1) |
                               (regs.depth_shader_control.mask_export_enable << 2) |
                               (regs.depth_shader_control.coverage_to_mask_enable << 3);
        const auto& cb0_blend = regs.blend_control[0];
        if (cb0_blend.enable) {
            info.hw.fs.dual_source_blending =
                LiverpoolToVK::IsDualSourceBlendFactor(cb0_blend.color_dst_factor) ||
                LiverpoolToVK::IsDualSourceBlendFactor(cb0_blend.color_src_factor);
            if (cb0_blend.separate_alpha_blend) {
                info.hw.fs.dual_source_blending |=
                    LiverpoolToVK::IsDualSourceBlendFactor(cb0_blend.alpha_dst_factor) ||
                    LiverpoolToVK::IsDualSourceBlendFactor(cb0_blend.alpha_src_factor);
            }
        } else {
            info.hw.fs.dual_source_blending = false;
        }
        const auto& ps_inputs = regs.ps_inputs;
        for (u32 i = 0; i < regs.num_interp; i++) {
            info.hw.fs.inputs[i] = {
                .param_index = u8(ps_inputs[i].input_offset),
                .is_default = bool(ps_inputs[i].use_default),
                .is_flat = bool(ps_inputs[i].flat_shade),
                .default_value = u8(ps_inputs[i].default_value),
            };
        }
        for (u32 i = 0; i < Shader::MaxColorBuffers; i++) {
            info.hw.fs.color_buffers[i] = sel.graphics_key.color_buffers[i];
        }
        // DB_ALPHA_TO_MASK: with one sample the hardware turns MRT0 alpha into a 2x2 dither
        // pattern (games resolve it with TAA, e.g. hair cards). Emulated in the shader.
        info.hw.fs.alpha_to_mask = sel.alpha_to_mask;
        // Lowered user clip planes ride the same emulation path as guest-exported distances, so
        // the fragment side arms whenever the hardware vertex stage lowers them, keeping its input
        // locations in sync with the shifted vertex outputs.
        const bool lowers_user_clip_planes =
            regs.clipper_control.user_clip_plane_enable &&
            !regs.stage_enable.IsStageEnabled(static_cast<u32>(HwStage::Geometry));
        info.hw.fs.clip_distance_emulation =
            ((regs.vs_output_control.clip_distance_enable &&
              !regs.stage_enable.IsStageEnabled(static_cast<u32>(HwStage::Local))) ||
             lowers_user_clip_planes) &&
            profile.needs_clip_distance_emulation;
        break;
    }
    case HwStage::Compute: {
        const auto& cs_pgm = sel.worker ? *sel.worker->cs : liverpool->GetCsRegs();
        info.props.num_user_data = cs_pgm.settings.num_user_regs;
        info.props.num_allocated_vgprs = cs_pgm.settings.num_vgprs * 4;
        info.props.fp_denorm_mode32 = cs_pgm.settings.fp_denorm_mode32;
        info.props.fp_denorm_mode16_64 = cs_pgm.settings.fp_denorm_mode64;
        info.props.fp_round_mode32 = cs_pgm.settings.fp_round_mode32;
        info.props.fp_round_mode16_64 = cs_pgm.settings.fp_round_mode64;
        info.props.dx10_clamp = cs_pgm.settings.dx10_clamp;
        info.hw.cs.workgroup_size = {cs_pgm.num_thread_x.full, cs_pgm.num_thread_y.full,
                                     cs_pgm.num_thread_z.full};
        info.hw.cs.tgid_enable = {cs_pgm.IsTgidEnabled(0), cs_pgm.IsTgidEnabled(1),
                                  cs_pgm.IsTgidEnabled(2)};
        info.hw.cs.shared_memory_size = cs_pgm.SharedMemSize();
        break;
    }
    default:
        break;
    }
    switch (l_stage) {
    case SwStage::Vertex:
        info.sw.vs.step_rate_0 = regs.vgt_instance_step_rate_0;
        info.sw.vs.step_rate_1 = regs.vgt_instance_step_rate_1;
        info.sw.vs.vertex_sgpr_offset = sel.draw_indirect_params.vertex_sgpr_offset;
        info.sw.vs.instance_sgpr_offset = sel.draw_indirect_params.instance_sgpr_offset;
        info.sw.vs.tess_emulated_primitive =
            regs.primitive_type == AmdGpu::PrimitiveType::RectList ||
            regs.primitive_type == AmdGpu::PrimitiveType::QuadList;
        break;
    case SwStage::TessellationControl: {
        info.sw.tcs.num_input_control_points = regs.ls_hs_config.hs_input_control_points;
        info.sw.tcs.num_threads = regs.ls_hs_config.hs_output_control_points;
        info.sw.tcs.tess_type = regs.tess_config.type;
        info.sw.tcs.offchip_lds_enable = regs.hs_program.settings.oc_lds_en;
        break;
    }
    case SwStage::TessellationEval: {
        info.sw.tes.tess_type = regs.tess_config.type;
        info.sw.tes.tess_topology = regs.tess_config.topology;
        info.sw.tes.tess_partitioning = regs.tess_config.partitioning;
        break;
    }
    default:
        break;
    }
    return info;
}


/// bbport BB_ASYNC_PIPELINES: worker threads creating graphics pipelines (the driver's compile,
/// vkCreateGraphicsPipelines, with its own VkPipelineCache synchronization). Jobs run in order.
class PipelineCompiler {
public:
    explicit PipelineCompiler(u32 threads) {
        for (u32 i = 0; i < threads; ++i) {
            workers.emplace_back([this] { Run(); });
        }
    }
    ~PipelineCompiler() {
        {
            std::scoped_lock lk{mutex};
            stop = true;
        }
        cv.notify_all();
        for (auto& worker : workers) {
            worker.join();
        }
    }
    void Submit(std::function<void()> job) {
        {
            std::scoped_lock lk{mutex};
            jobs.push_back(std::move(job));
        }
        cv.notify_one();
    }

private:
    void Run() {
        for (;;) {
            std::function<void()> job;
            {
                std::unique_lock lk{mutex};
                cv.wait(lk, [&] { return stop || !jobs.empty(); });
                if (jobs.empty()) {
                    return; // stopping, every job done
                }
                job = std::move(jobs.front());
                jobs.pop_front();
            }
            job();
        }
    }
    std::mutex mutex;
    std::condition_variable cv;
    std::deque<std::function<void()>> jobs;
    std::vector<std::thread> workers;
    bool stop = false;
};

// UFC-90: independent of the shader store, whose keys and versions stay unchanged.
namespace {
std::mutex driver_caches_mutex;
std::vector<PipelineCache*> driver_caches;
void CacheInfo(const std::string& message) {
    std::printf("GPU: %s\n", message.c_str());
}
} // namespace

void SaveDriverPipelineCaches() {
    std::scoped_lock lock{driver_caches_mutex};
    for (auto* cache : driver_caches) {
        cache->SaveDriverCache();
    }
}

void PipelineCache::CreateDriverCache() {
    using namespace Common::FS;
    std::vector<u8> data;
    if (EmulatorSettings.IsDriverPipelineCacheEnabled()) {
        try {
            std::string uuid;
            for (u8 b : instance.GetPipelineCacheUUID()) {
                uuid += fmt::format("{:02x}", b);
            }
            driver_cache_path = GetUserPath(PathType::CacheDir) / "driver_pipeline_cache" /
                fmt::format("{:04x}-{:04x}-{:08x}-{}{}.bin", instance.GetVendorID(),
                            instance.GetDeviceID(), instance.GetDriverVersion(), uuid,
                            instance.ChipBounds() ? "-cb" : ""); // other binaries: their own file
            std::filesystem::create_directories(driver_cache_path.parent_path());
            const IOFile file{driver_cache_path, FileAccessMode::Read};
            std::string reason;
            if (!file.IsOpen()) {
                CacheInfo(fmt::format("Driver pipeline cache: no blob at {}", driver_cache_path.string()));
            } else {
                const u64 size = file.GetSize();
                if (size < 16 + 32 || size > DriverCacheBlob::MaxBytes + 16) {
                    reason = "invalid file size";
                } else {
                    u64 magic{}, checksum{};
                    if (!file.Read(magic) || !file.Read(checksum)) {
                        reason = "truncated envelope";
                    } else {
                        data.resize(size - 16);
                        if (file.Read(data) != data.size()) {
                            reason = "truncated blob";
                        } else {
                            const auto puuid = instance.GetPipelineCacheUUID();
                            reason = DriverCacheBlob::Validate(magic, checksum, data,
                                instance.GetVendorID(), instance.GetDeviceID(),
                                std::span<const u8, 16>{puuid.data(), 16});
                        }
                    }
                }
                if (!reason.empty()) {
                    data.clear();
                    LOG_WARNING(Render_Vulkan, "Driver pipeline cache: discarded {}: {}",
                                driver_cache_path.string(), reason);
                }
            }
        } catch (const std::exception& e) {
            LOG_WARNING(Render_Vulkan, "Driver pipeline cache: cannot load: {}", e.what());
            data.clear();
            driver_cache_path.clear();
        }
    }
    auto [result, cache] = instance.GetDevice().createPipelineCacheUnique(
        {.initialDataSize = data.size(), .pInitialData = data.empty() ? nullptr : data.data()});
    if (result != vk::Result::eSuccess && !data.empty()) {
        LOG_WARNING(Render_Vulkan, "Driver pipeline cache: discarded, driver rejected blob: {}", vk::to_string(result));
        data.clear();
        auto retry = instance.GetDevice().createPipelineCacheUnique({});
        result = retry.result;
        cache = std::move(retry.value);
    }
    ASSERT_MSG(result == vk::Result::eSuccess, "Failed to create empty pipeline cache: {}", vk::to_string(result));
    pipeline_cache = std::move(cache);
    if (!data.empty()) {
        CacheInfo(fmt::format("Driver pipeline cache: loaded {} bytes from {}", data.size(), driver_cache_path.string()));
    } else if (!driver_cache_path.empty()) {
        std::error_code ec;
        std::filesystem::remove(driver_cache_path, ec);
    }
    if (!driver_cache_path.empty()) {
        std::scoped_lock lock{driver_caches_mutex};
        driver_caches.push_back(this);
    }
}

void PipelineCache::SaveDriverCache() {
    using namespace Common::FS;
    std::scoped_lock lock{driver_save_mutex};
    if (driver_cache_path.empty() || !pipeline_cache) {
        return;
    }
    auto temp = driver_cache_path;
    temp += ".tmp";
    try {
        const auto [result, data] = instance.GetDevice().getPipelineCacheData(*pipeline_cache);
        if (result != vk::Result::eSuccess || data.size() > DriverCacheBlob::MaxBytes) {
            LOG_WARNING(Render_Vulkan, "Driver pipeline cache: snapshot unavailable ({})", vk::to_string(result));
            return;
        }
        bool written;
        {
            const IOFile file{temp, FileAccessMode::Create};
            written = file.IsOpen() && file.Write(DriverCacheBlob::Magic) == 1 &&
                      file.Write(DriverCacheBlob::Checksum(data)) == 1 && file.Write(data) == data.size() && file.Flush();
        }
        std::error_code ec;
        if (written) {
#ifdef _WIN32
            if (!MoveFileExW(temp.c_str(), driver_cache_path.c_str(),
                             MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
                ec = std::error_code(GetLastError(), std::system_category());
            }
#else
            std::filesystem::rename(temp, driver_cache_path, ec);
#endif
        }
        if (!written || ec) {
            LOG_WARNING(Render_Vulkan, "Driver pipeline cache: save failed: {}", ec.message());
            std::filesystem::remove(temp, ec);
        } else {
            CacheInfo(fmt::format("Driver pipeline cache: saved {} bytes to {}", data.size(), driver_cache_path.string()));
        }
    } catch (const std::exception& e) {
        LOG_WARNING(Render_Vulkan, "Driver pipeline cache: save failed: {}", e.what());
        std::error_code ec;
        std::filesystem::remove(temp, ec);
    }
}

void PipelineCache::StartWarmup() {
    if (!EmulatorSettings.IsBackgroundWarmupEnabled() && !EmulatorSettings.IsParallelWarmupEnabled()) {
        return;
    }
    const u32 threads = EmulatorSettings.IsParallelWarmupEnabled()
        ? std::clamp(std::thread::hardware_concurrency() / 4, 1u, 4u) : 1u;
    warmup_compiler = std::make_unique<PipelineCompiler>(threads);
    CacheInfo(fmt::format("Pipeline warmup: {} worker(s), {} (stage loading remains synchronous)",
             threads, EmulatorSettings.IsBackgroundWarmupEnabled() ? "background" : "wait at startup"));
}

void PipelineCache::SubmitWarmup(std::function<std::unique_ptr<Pipeline>()> build,
                                const GraphicsPipelineKey& graphics,
                                const ComputePipelineKey& compute, bool is_compute) {
    auto task = std::make_shared<std::packaged_task<std::unique_ptr<Pipeline>()>>(std::move(build));
    warmup_jobs.push_back({graphics, compute, is_compute, sel.infos, task->get_future()});
    warmup_compiler->Submit([task] { (*task)(); });
}

void PipelineCache::PumpWarmup(bool wait) {
    size_t published = 0;
    for (auto it = warmup_jobs.begin(); it != warmup_jobs.end() && (wait || published < 8);) {
        if (!wait && it->result.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
            break;
        }
        ++published;
        try {
            auto pipeline = it->result.get();
            if (it->is_compute) {
                pipeline->stages[u32(Shader::SwStage::Compute)] = it->originals[0];
                if (!compute_pipelines.contains(it->compute)) {
                    compute_pipelines.emplace(it->compute, std::unique_ptr<ComputePipeline>(
                        static_cast<ComputePipeline*>(pipeline.release())));
                    ++warmup_loaded;
                }
            } else {
                std::copy(it->originals.begin(), it->originals.end(), pipeline->stages.begin());
                if (!graphics_pipelines.contains(it->graphics)) {
                    graphics_pipelines.emplace(it->graphics, std::unique_ptr<GraphicsPipeline>(
                        static_cast<GraphicsPipeline*>(pipeline.release())));
                    ++warmup_loaded;
                }
            }
        } catch (const std::exception& e) {
            ++warmup_failed;
            LOG_WARNING(Render_Vulkan, "Warmup pipeline rejected; compile on demand: {}", e.what());
        }
        it = warmup_jobs.erase(it);
    }
    if (warmup_jobs.empty() && warmup_compiler) {
        warmup_compiler.reset();
        CacheInfo(fmt::format("Warmup completed: {} published, {} rejected", warmup_loaded, warmup_failed));
    }
}

// sacredfire: defined after PipelineCompiler, which the unique_ptr member needs complete here (libc++).
PipelineCache::PipelineCache(const Instance& instance_, Scheduler& scheduler_,
                             AmdGpu::Liverpool* liverpool_, u32 sparse_page_shift)
    : instance{instance_}, scheduler{scheduler_}, liverpool{liverpool_},
      desc_heap{instance, scheduler.GetWorkSemaphore(), DescriptorHeapSizes} {
    sel.regs = &liverpool->regs;
    const auto& vk12_props = instance.GetVk12Properties();
    profile = Shader::Profile{
        .max_viewport_width = instance.GetMaxViewportWidth(),
        .max_viewport_height = instance.GetMaxViewportHeight(),
        .max_shared_memory_size = instance.MaxComputeSharedMemorySize(),
        .supported_spirv = SpirvVersion1_6,
        .subgroup_size = instance.SubgroupSize(),
        .sparse_page_shift = sparse_page_shift,
        .support_int8 = instance.IsShaderInt8Supported(),
        .support_int16 = instance.IsShaderInt16Supported(),
        .support_int64 = instance.IsShaderInt64Supported(),
        .support_float16 = instance.IsShaderFloat16Supported(),
        .support_float64 = instance.IsShaderFloat64Supported(),
        .supports_denorm_behavior_independence =
            vk12_props.denormBehaviorIndependence != vk::ShaderFloatControlsIndependence::eNone,
        .supports_rounding_mode_independence =
            vk12_props.roundingModeIndependence != vk::ShaderFloatControlsIndependence::eNone,
        .support_fp16_denorm_preserve = bool(vk12_props.shaderDenormPreserveFloat16),
        .support_fp16_denorm_flush = bool(vk12_props.shaderDenormFlushToZeroFloat16),
        .support_fp16_round_to_zero = bool(vk12_props.shaderRoundingModeRTZFloat16),
        .support_fp32_denorm_preserve = bool(vk12_props.shaderDenormPreserveFloat32),
        .support_fp32_denorm_flush = bool(vk12_props.shaderDenormFlushToZeroFloat32),
        .support_fp32_round_to_zero = bool(vk12_props.shaderRoundingModeRTZFloat32),
        .support_fp64_denorm_preserve = bool(vk12_props.shaderDenormPreserveFloat64),
        .support_fp64_denorm_flush = bool(vk12_props.shaderDenormFlushToZeroFloat64),
        .support_fp64_round_to_zero = bool(vk12_props.shaderRoundingModeRTZFloat64),
        .support_fp16_signed_zero_inf_nan_preserve =
            bool(vk12_props.shaderSignedZeroInfNanPreserveFloat16),
        .support_fp32_signed_zero_inf_nan_preserve =
            bool(vk12_props.shaderSignedZeroInfNanPreserveFloat32),
        .support_fp64_signed_zero_inf_nan_preserve =
            bool(vk12_props.shaderSignedZeroInfNanPreserveFloat64),
        .supports_image_load_store_lod = instance_.IsImageLoadStoreLodSupported(),
        .supports_native_cube_calc = instance_.IsAmdGcnShaderSupported(),
        .supports_trinary_minmax = instance_.IsAmdShaderTrinaryMinMaxSupported(),
        .supports_buffer_fp32_atomic_min_max =
            instance_.IsShaderAtomicFloatBuffer32MinMaxSupported(),
        .supports_image_fp32_atomic_min_max = instance_.IsShaderAtomicFloatImage32MinMaxSupported(),
        .supports_buffer_int64_atomics = instance_.IsBufferInt64AtomicsSupported(),
        .supports_shared_int64_atomics = instance_.IsSharedInt64AtomicsSupported(),
        .supports_workgroup_explicit_memory_layout =
            instance_.IsWorkgroupMemoryExplicitLayoutSupported(),
        .supports_amd_shader_explicit_vertex_parameter =
            instance_.IsAmdShaderExplicitVertexParameterSupported(),
        .supports_fragment_shader_barycentric = instance_.IsFragmentShaderBarycentricSupported(),
        .supports_shader_subgroup_clock = instance_.IsShaderSubgroupClockSupported(),
        .needs_manual_interpolation = instance.IsFragmentShaderBarycentricSupported() &&
                                      instance.GetDriverID() == vk::DriverId::eNvidiaProprietary,
        // bbport: older NVIDIA (Pascal) has no barycentrics; BB_INTERP_INT_FIX=0/1 overrides.
        .needs_integer_interpolation_fix = [&] {
            if (const char* env = std::getenv("BB_INTERP_INT_FIX")) {
                return env[0] == '1';
            }
            return !instance.IsFragmentShaderBarycentricSupported() &&
                   instance.GetDriverID() == vk::DriverId::eNvidiaProprietary;
        }(),
        .needs_lds_barriers = instance.GetDriverID() == vk::DriverId::eNvidiaProprietary ||
                              instance.GetDriverID() == vk::DriverId::eMesaKosmickrisp,
        .needs_buffer_offsets = instance.StorageMinAlignment() > 4,
        .needs_unorm_fixup = instance.GetDriverID() == vk::DriverId::eMesaKosmickrisp,
        .needs_clip_distance_emulation = instance.GetDriverID() == vk::DriverId::eNvidiaProprietary,
        .supports_shader_stencil_export = instance_.IsShaderStencilExportSupported(),
        .fuse_mad = [] {
            const char* env = std::getenv("BB_FUSED_MAD");
            return !env || env[0] != '0';
        }(),
        .relaxed_fp = [] {
            const char* env = std::getenv("BB_RELAXED_FP");
            return env && env[0] == '1';
        }(),
    };
    CreateDriverCache();
    WarmUp();
    StartRecipes();
}

// ufc4mons: BB_SHADERS_ONLY=1, the launcher's "Prepare shaders" (PrepareShaders). The game does not run: the
// driver's work is kept, in its cache. The translated shaders are not: the next session translates them again
// while the game loads, which is quick without the driver's part, and shows no message for these.
static bool ShadersOnly() {
    static const bool on = [] {
        const char* env = std::getenv("BB_SHADERS_ONLY");
        return env && *env == '1';
    }();
    return on;
}

// The launcher asks for an early end by making this file: what is being built ends and is saved.
static bool ShadersStop() {
    static const char* const path = std::getenv("BB_SHADERS_STOP");
    std::error_code ec;
    return path && std::filesystem::exists(path, ec);
}

void PipelineCache::StartRecipes() {
    if (!TranslatesAhead()) {
        return;
    }
    std::unordered_set<u64> known;
    for (const auto& [hash, program] : program_cache) {
        known.insert(hash);
        // Before any other thread runs: a recipe may need a cached program that no draw used yet.
        if (program && !program->info_template) {
            program->info_template = std::make_unique<Shader::Info>(program->info);
        }
    }
    Recipes::RecordKnown(known);
    std::unordered_set<u64> built, prepared;
    if (!driver_cache_path.empty() && std::filesystem::exists(driver_cache_path)) {
        const auto read = [this](const char* name, std::unordered_set<u64>& ids) {
            const Common::FS::IOFile file{std::filesystem::path{driver_cache_path} += name,
                                          Common::FS::FileAccessMode::Read};
            for (u64 id; file.IsOpen() && file.Read(id);) {
                ids.insert(id);
            }
        };
        read(".recipes", built);
        read(".prepared", prepared);
        std::erase_if(prepared, [&](u64 id) { return built.contains(id); });
        if (ShadersOnly()) {
            built.merge(prepared);
        }
    }
    recipe_watcher = std::make_unique<Recipes::Watcher>(known, built, [this, quick = u32(prepared.size())](u32 total) {
        if (ShadersOnly()) {
            std::printf("shaders: 0 / %u\n", total); // the launcher reads these
            recipes_total = total;
        } else if (total >= 20 + quick) { // a few left over are not worth a message
            recipes_total = total;
            BbOverlay::ShaderProgress(0, int(total));
        }
    }, [this](std::shared_ptr<const Recipes::Recipe> recipe) {
        if (!recipe_builders) {
            recipe_builders = std::make_unique<PipelineCompiler>(
                ShadersOnly() ? std::max(std::thread::hardware_concurrency(), 3u) - 2 // nothing else runs
                              : std::clamp(std::thread::hardware_concurrency() / 4, 1u, 4u));
        }
        ++recipes_given;
        recipe_builders->Submit([this, recipe = std::move(recipe)] { BuildRecipe(*recipe); });
    }, !ShadersOnly());
}

bool PipelineCache::PrepareShaders(const std::filesystem::path& game) {
    PumpWarmup(true); // the pipelines of earlier sessions, when the driver changed
    if (!recipe_watcher || !recipe_watcher->Left()) {
        SaveDriverCache();
        return true;
    }
    const u32 files = Ufc4::ForEachShaderFile(game, [this](std::span<const u8> file) { recipe_watcher->Look(file); });
    std::printf("GPU: %u files with shaders, %u recipes not found in them\n", files, recipe_watcher->Left());
    recipe_builders.reset(); // ends when every job is done
    std::scoped_lock lk{recipes_mutex};
    SaveRecipesDone();
    return files > 1; // eboot.bin and a package at least
}

void PipelineCache::SaveRecipesDone() {
    SaveDriverCache();
    if (!driver_cache_path.empty()) {
        const Common::FS::IOFile file{std::filesystem::path{driver_cache_path} += ShadersOnly() ? ".prepared" : ".recipes",
                                      Common::FS::FileAccessMode::Append};
        if (file.IsOpen() && file.Write(recipes_done) == recipes_done.size()) {
            recipes_done.clear();
        }
    }
    std::printf("GPU: recipes: %u pipelines built ahead, %u not possible, %.0f ms of work\n",
                recipes_built.load(), recipes_failed.load(), recipes_ns / 1e6);
}

struct PipelineCache::PendingPipeline {
    std::mutex mutex;
    std::condition_variable cv;
    bool done = false;
    std::unique_ptr<GraphicsPipeline> pipeline;
    GraphicsPipeline::SerializationSupport sdata{};
    std::array<vk::ShaderModule, MaxShaderStages> modules{};
};

PipelineCache::~PipelineCache() {
    recipe_watcher.reset();
    recipe_builders.reset();
    translators.reset();
    compiler.reset();
    warmup_compiler.reset();
    PumpWarmup(true);
    // Serialize against the window-close checkpoint before destroying the Vulkan cache.
    std::scoped_lock lock{driver_caches_mutex};
    SaveDriverCache();
    std::erase(driver_caches, this);
}

// bbport: shader/pipeline compile time on the GPU thread, reported by BB_FRAME_STATS.
std::atomic<u64> g_bb_compile_ns;
std::atomic<u32> g_bb_compiles;
std::atomic<u32> g_bb_hot_pipelines;
namespace {
std::atomic<u64> deferred_ns, deferred_count; ///< compiled on workers for a command already read
struct CompileTimer {
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    ~CompileTimer() {
        g_bb_compile_ns += u64(std::chrono::duration_cast<std::chrono::nanoseconds>(
                                   std::chrono::steady_clock::now() - start)
                                   .count());
        ++g_bb_compiles;
    }
};
} // namespace

static Shader::Pools& JobPools() {
    static thread_local Shader::Pools pools;
    return pools;
}

bool PipelineCache::TranslatesAhead() {
    static const bool enabled = [] {
        const char* env = std::getenv("BB_TRANSLATE_AHEAD");
        return !(env && env[0] == '0') && !EmulatorSettings.IsPatchShaders() &&
               !EmulatorSettings.IsDumpShaders() && !EmulatorSettings.IsShaderCollect();
    }();
    return enabled;
}

/// Under early_mutex.
PipelineCompiler& PipelineCache::Translators() {
    if (!translators) {
        const char* env = std::getenv("BB_TRANSLATE_THREADS");
        const u32 threads = env && *env ? std::max(u32(std::strtoul(env, nullptr, 10)), 1u)
                                        : std::clamp(std::thread::hardware_concurrency() / 2, 1u, 8u);
        translators = std::make_unique<PipelineCompiler>(threads);
        std::printf("GPU: new shaders are translated ahead on %u threads (BB_TRANSLATE_AHEAD=0: on the "
                    "GPU thread)\n", threads);
    }
    return *translators;
}

void PipelineCache::TranslateComputeAhead(const AmdGpu::ComputeProgram& program) {
    // Without a look at guest memory: the scanner comes here for every dispatch.
    const u64 id = HashCombine(u64(program.address), std::bit_cast<u64>(program.settings));
    if (!TranslatesAhead() || program.address == 0 || !early_compute.insert(id).second) {
        return;
    }
    std::scoped_lock lk{early_mutex};
    Translators().Submit([this, copy = std::make_shared<AmdGpu::ComputeProgram>(program)] {
        PrepWorker worker{};
        worker.pools = &JobPools();
        worker.cs = copy.get();
        PipelineSelection job{};
        job.worker = &worker;
        Shader::Backend::Bindings binding{};
        GetProgram(job, HwStage::Compute, SwStage::Compute, AmdGpu::GetParams(*copy), binding);
    });
}

/// BB_TRANSLATE_LOG=1: each translation, wait and driver compile: thread, start, length.
static void LogAhead(const char* what, u64 hash, std::chrono::steady_clock::time_point start, size_t size = 0) {
    static const bool enabled = std::getenv("BB_TRANSLATE_LOG") != nullptr;
    if (enabled) {
        const auto us = [](auto d) { return (long long)std::chrono::duration_cast<std::chrono::microseconds>(d).count(); };
        std::printf("[ahead] %s %016llx t%zu at %lld us %lld size %zu\n", what, (unsigned long long)hash,
                    std::hash<std::thread::id>{}(std::this_thread::get_id()) % 100000,
                    us(start.time_since_epoch()), us(std::chrono::steady_clock::now() - start), size);
    }
}

struct PipelineCache::EarlyModule {
    enum : u32 { Busy, Ready, Failed };
    Shader::RuntimeInfo runtime_info{}; ///< as asked for (translation may change its copy)
    Shader::Backend::Bindings start{}, end{};
    std::unique_ptr<Shader::Info> info;
    Shader::StageSpecialization spec;
    vk::ShaderModule module;
    std::vector<u32> spv;
    std::atomic<u32> state{Busy};

    void Finish(u32 result) {
        state.store(result, std::memory_order_release);
        state.notify_all();
    }
};

/// The translated module this draw needs, with `info` and `spec` for the draw's own registers.
/// Waits for one being translated. `create`: none fits; the caller translates the new entry.
std::shared_ptr<PipelineCache::EarlyModule> PipelineCache::FindEarly(
    const Shader::ShaderParams& params, const Shader::RuntimeInfo& runtime_info,
    const Shader::Backend::Bindings& start, Shader::Info& info, Shader::StageSpecialization& spec,
    std::shared_ptr<EarlyModule>* create) {
    std::vector<std::shared_ptr<EarlyModule>> tried;
    for (;;) {
        std::shared_ptr<EarlyModule> entry;
        {
            std::scoped_lock lk{early_mutex};
            const auto it = early.find(params.hash);
            if (it != early.end()) {
                for (const auto& e : it->second) {
                    if (!(e->start != start) && !(e->runtime_info != runtime_info) &&
                        std::ranges::find(tried, e) == tried.end()) {
                        entry = e;
                        break;
                    }
                }
            }
            if (!entry) {
                if (create) {
                    *create = std::make_shared<EarlyModule>();
                    (*create)->runtime_info = runtime_info;
                    (*create)->start = start;
                    early[params.hash].push_back(*create);
                }
                return {};
            }
        }
        if (entry->state.load(std::memory_order_acquire) == EarlyModule::Busy) {
            const auto wait = std::chrono::steady_clock::now();
            entry->state.wait(EarlyModule::Busy, std::memory_order_acquire);
            if (!create) { // the GPU thread: part of its compile time
                const u64 ns = u64(std::chrono::nanoseconds(std::chrono::steady_clock::now() - wait).count());
                g_bb_compile_ns += ns;
                early_wait_ns += ns;
                LogAhead("wait", params.hash, wait);
                ++early_waits;
            }
        }
        if (entry->state.load(std::memory_order_acquire) == EarlyModule::Ready) {
            info = *entry->info;
            info.pgm_base = params.Base();
            info.user_data = params.user_data;
            info.RefreshFlatBuf();
            spec = Shader::StageSpecialization(info, entry->spec.runtime_info, profile, start);
            if (entry->spec == spec) {
                return entry;
            }
        }
        tried.push_back(std::move(entry));
    }
}

/// GPU thread: the module becomes permutation `perm_idx` of the program.
void PipelineCache::AdoptEarly(const std::shared_ptr<EarlyModule>& entry, u64 hash, size_t perm_idx,
                               Shader::Backend::Bindings& binding) {
    binding = entry->end;
    ++early_used;
    RegisterShaderBinary(std::move(entry->spv), hash, perm_idx);
    SetObjectName(instance.GetDevice(), entry->module, GetShaderName(entry->info->hw_stage, hash, perm_idx));
    std::scoped_lock lk{early_mutex};
    std::erase(early[hash], entry);
}

/// Translation job: the stage as the GPU thread will ask for it.
PipelineCache::Result PipelineCache::TranslateEarly(PrepWorker& worker, HwStage hw_stage, SwStage sw_stage,
                                                    const Shader::ShaderParams& params,
                                                    const Shader::RuntimeInfo& runtime_info,
                                                    Shader::Backend::Bindings& binding) {
    auto& info = worker.early_infos.emplace_back(hw_stage, sw_stage, params);
    auto& spec = worker.early_specs.emplace_back();
    std::shared_ptr<EarlyModule> own;
    // As in GetProgram: the guest memory read here may already be reused. The jump leaks what the
    // translator held (rare); an entry of this job must not stay busy.
    bb_fault_jmp_buf recover;
    if (bb_fault_setjmp(recover)) {
        bb_assert_recovers = false;
        if (own) {
            own->Finish(EarlyModule::Failed);
        }
        worker.failed = true;
        return {};
    }
    runtime_fault_recover = &recover;
    bb_assert_recovers = true; // the GPU thread decides, with the real state
    auto entry = FindEarly(params, runtime_info, binding, info, spec, &own);
    if (!entry) {
        const auto began = std::chrono::steady_clock::now();
        info = Shader::Info(hw_stage, sw_stage, params);
        auto translated_info = runtime_info;
        auto end = binding;
        const std::vector<u32> code(params.code.begin(), params.code.end());
        const auto program = Shader::TranslateProgram(code, *worker.pools, info, translated_info, profile);
        own->spv = Shader::Backend::SPIRV::EmitSPIRV(profile, translated_info, program, end);
        own->spec = Shader::StageSpecialization(info, translated_info, profile, binding);
        own->module = CompileSPV(own->spv, instance.GetDevice());
        own->end = end;
        own->info = std::make_unique<Shader::Info>(info);
        entry = own;
        own->Finish(EarlyModule::Ready);
        LogAhead("job", params.hash, began, code.size());
    }
    runtime_fault_recover = nullptr;
    bb_assert_recovers = false;
    binding = entry->end;
    return std::make_tuple(&info, entry->module, entry->spec.fetch_shader_data,
                           HashCombine(params.hash, u64{0})); // the first permutation's, as in GetProgram
}

/// Draw-preparation worker: a draw uses a program that was never translated. Its stages are
/// translated on other threads: the first frames of a scene bring up to 200 new shaders, one
/// after the other they kept the GPU thread for 0.2-0.3 s.
void PipelineCache::TranslateAhead(const PipelineSelection& worker_sel) {
    const auto& regs = *worker_sel.regs;
    if (!TranslatesAhead() || regs.stage_enable.raw != AmdGpu::ShaderStageEnable::VgtStages::Vs) {
        return;
    }
    // The scanner asked for the programs (TranslateDrawAhead); a variant by what the draw's resources
    // are (formats, kinds of image) is seen only here. A few times for each pair of programs.
    u64 id = 0;
    for (const auto* pgm : {regs.ProgramForStage(u32(HwStage::Fragment)), regs.ProgramForStage(u32(HwStage::Vertex))}) {
        id = HashCombine(id, pgm && pgm->Address<u32*>() ? AmdGpu::GetParams(*pgm).hash : u64{0});
    }
    for (const auto& target : worker_sel.graphics_key.color_buffers) {
        id = HashCombine(id, (u64(target.data_format) << 32) ^ (u64(target.num_format) << 16) ^
                                 u64(target.export_format));
    }
    {
        std::scoped_lock lk{early_mutex};
        if (++early_requested[id] > 8) {
            return;
        }
    }
    SubmitAhead(regs);
}

/// Scanner: a draw the GPU thread has yet to reach, in any scene and of any kind (indirect too).
/// Everything outside of guest memory that selects the shader variants and the pipeline makes the
/// id, so each new combination is asked for once, when the game submits it.
void PipelineCache::TranslateDrawAhead(const AmdGpu::Regs& regs) {
    if (!TranslatesAhead() || regs.stage_enable.raw != AmdGpu::ShaderStageEnable::VgtStages::Vs) {
        return;
    }
    std::array<u64, 40> words{};
    size_t count = 0;
    const auto add = [&](const auto& field) {
        ASSERT(count * sizeof(u64) + sizeof(field) <= sizeof(words));
        std::memcpy(&words[count], &field, sizeof(field));
        count += (sizeof(field) + 7) / 8;
    };
    add(regs.ps_program.Address<u64>());
    add(regs.vs_program.Address<u64>());
    add(regs.ps_program.settings);
    add(regs.vs_program.settings);
    add(regs.ps_input_ena);
    add(regs.ps_input_addr);
    add(regs.num_interp);
    add(regs.z_export_format);
    add(regs.color_export_format);
    add(regs.color_shader_mask);
    add(regs.color_target_mask);
    add(regs.color_control);
    add(regs.blend_control);
    add(regs.depth_shader_control);
    add(regs.vs_output_control);
    add(regs.clipper_control);
    add(regs.primitive_type);
    add(regs.depth_buffer.DepthValid() ? u32(regs.depth_buffer.z_info.format) + 1 : 0u);
    add(regs.depth_buffer.StencilValid());
    u64 id = XXH3_64bits(words.data(), count * sizeof(u64));
    id = XXH3_64bits_withSeed(regs.ps_inputs.data(),
                              std::min<size_t>(regs.num_interp, regs.ps_inputs.size()) *
                                  sizeof(regs.ps_inputs[0]), id);
    for (const auto& target : regs.color_buffers) {
        id = HashCombine(id, target ? (u64(target.GetDataFmt()) << 32) ^ (u64(target.GetNumberFmt()) << 16) ^
                                          (u64(target.info.comp_swap) << 8) ^ target.NumSamples()
                                    : u64{0});
    }
    if (early_draws.insert(id).second) {
        SubmitAhead(regs);
    }
}

/// The state a job works on, and the copies its selection points to.
struct PipelineCache::AheadJob {
    AmdGpu::Regs regs;
    PrepWorker worker;
    PipelineSelection sel;
};

void PipelineCache::SubmitAhead(const AmdGpu::Regs& regs) {
    std::scoped_lock lk{early_mutex};
    const auto job = std::make_shared<AheadJob>();
    job->regs = regs;
    job->sel.regs = &job->regs;
    job->sel.worker = &job->worker;
    Translators().Submit([this, job] {
        job->worker.pools = &JobPools();
        PrepareGraphicsPipeline(job->sel);
    });
}

/// A builder's job: the state of the recipe through the path of a draw, then the driver's work, whose
/// result stays in its pipeline cache.
void PipelineCache::BuildRecipe(const Recipes::Recipe& recipe) {
    if (ShadersOnly() && ShadersStop()) {
        return;
    }
    const auto start = std::chrono::steady_clock::now();
    const auto job = std::make_unique<AheadJob>();
    job->sel.regs = &job->regs;
    job->sel.worker = &job->worker;
    job->worker.pools = &JobPools();
    boost::container::static_vector<const Shader::Replay*, MaxShaderStages> replays;
    for (const auto& stage : recipe.stages) {
        replays.push_back(&stage.replay);
    }
    Shader::Info::replays = {replays.data(), replays.size()};
    SCOPE_EXIT {
        Shader::Info::replays = {};
        recipes_ns += u64(std::chrono::nanoseconds(std::chrono::steady_clock::now() - start).count());
    };
    bool built = false;
    size_t key_hash = 0; // BB_RECIPES_LOG=1: which recipes give the same pipeline (tools/ufc4_recipes.py --same)
    if (recipe.compute) {
        AmdGpu::ComputeProgram program;
        std::memcpy(&program, recipe.program.data(), sizeof(program));
        program.address = std::bit_cast<u64>(recipe.stages[0].code.get()) >> 8;
        job->worker.cs = &program;
        Shader::Backend::Bindings binding{};
        ComputePipelineKey key{};
        const Shader::Info* info{};
        vk::ShaderModule module{};
        std::optional<Shader::Gcn::FetchShaderData> fetch;
        std::tie(info, module, fetch, key.value) = GetProgram(job->sel, HwStage::Compute, SwStage::Compute,
                                                              AmdGpu::GetParams(program), binding);
        if (info && module && !job->worker.failed) {
            key_hash = std::hash<ComputePipelineKey>{}(key);
            job->sel.modules[0] = module;
            ComputePipeline::SerializationSupport sdata{};
            const ComputePipeline pipeline{instance, scheduler, desc_heap, profile, *pipeline_cache,
                                           key, *info, module, sdata, false, PipelineBuild{}};
            built = true;
        }
    } else {
        for (const auto& [first, words] : recipe.regs) {
            std::ranges::copy(words, job->regs.reg_array.begin() + first);
        }
        bool usable = true;
        for (const auto& stage : recipe.stages) {
            auto* program = const_cast<AmdGpu::ShaderProgram*>(job->regs.ProgramForStage(u32(stage.replay.hw_stage)));
            if (!program) {
                usable = false;
                break;
            }
            program->address = std::bit_cast<u64>(stage.code.get()) >> 8;
        }
        if (usable && PrepareGraphicsPipeline(job->sel)) {
            key_hash = std::hash<GraphicsPipelineKey>{}(job->sel.graphics_key);
            GraphicsPipeline::SerializationSupport sdata{};
            const GraphicsPipeline pipeline{instance, scheduler, desc_heap, profile, job->sel.graphics_key,
                                            *pipeline_cache, job->sel.infos, job->sel.runtime_infos,
                                            job->sel.fetch_shader, job->sel.modules, sdata, false,
                                            PipelineBuild{}};
            built = true;
        }
    }
    static const bool log = std::getenv("BB_RECIPES_LOG") != nullptr;
    if (log && built) {
        // The key of a job names every variant of a shader as its first: the module tells them apart.
        for (const auto module : job->sel.modules) {
            key_hash = HashCombine(u64(key_hash), std::bit_cast<u64>(static_cast<VkShaderModule>(module)));
        }
        std::printf("[recipe] %u %016llx\n", recipe.index, static_cast<unsigned long long>(key_hash));
    }
    std::scoped_lock lk{recipes_mutex};
    ++(built ? recipes_built : recipes_failed);
    recipes_done.push_back(recipe.id);
    const u32 done = recipes_built + recipes_failed;
    if (ShadersOnly()) { // PrepareShaders saves, once
        std::printf("shaders: %u / %u\n", done, recipes_total);
        return;
    }
    // The few that come later (a mode's own) do not bring the message back.
    const bool over = done == recipes_given && done >= recipes_total * 9 / 10;
    if (recipes_total) {
        BbOverlay::ShaderProgress(int(over ? recipes_total : done), int(recipes_total));
        recipes_total = over ? 0 : recipes_total;
    }
    if (done == recipes_given) { // all that is in memory by now
        SaveRecipesDone();
    }
}

bool PipelineCache::PrepareGraphicsPipeline(PipelineSelection& worker_sel) {
    // Tessellation stages read constant buffers from memory at selection time: not prepared.
    if (worker_sel.regs->stage_enable.hs_en) {
        return false;
    }
    auto& worker = *worker_sel.worker;
    worker.missing = false;
    const bool ready = RefreshGraphicsKey(worker_sel) && !worker.failed;
    if (worker.missing && !worker.pools) {
        TranslateAhead(worker_sel);
    }
    return ready;
}

const GraphicsPipeline* PipelineCache::TryPreparedPipeline(const PreparedDraw& prepared) {
    if (prepared.state.load(std::memory_order_acquire) != PreparedDraw::Ready ||
        prepared.reg_checksum != liverpool->gfx_reg_checksum) {
        return nullptr;
    }
    // Same registers; the stage programs and their flattened user data (which also covers
    // everything read from guest memory for the specialization) must match as well. This is
    // the per-stage work GetProgram does on the regular path.
    const auto& regs = liverpool->regs;
    for (u32 i = 0; i < prepared.num_stages; ++i) {
        const auto& stage = prepared.stages[i];
        const auto* pgm = regs.ProgramForStage(static_cast<u32>(stage.hw_stage));
        if (!pgm || !pgm->Address<u32*>()) {
            return nullptr;
        }
        const auto params = AmdGpu::GetParams(*pgm);
        if (params.hash != stage.hash) {
            return nullptr;
        }
        auto& info = const_cast<Program*>(stage.program)->info;
        info.pgm_base = params.Base();
        info.user_data = params.user_data;
        info.RefreshFlatBuf();
        if (info.pgm_base != stage.pgm_base || info.flattened_ud_buf.size() != stage.flat_size ||
            std::memcmp(info.flattened_ud_buf.data(), stage.flat,
                        stage.flat_size * sizeof(u32)) != 0) {
            return nullptr;
        }
    }
    const auto it = graphics_pipelines.find(prepared.key);
    if (it == graphics_pipelines.end() || (Recipes::Recording() && !it->second->recorded)) {
        return nullptr; // the regular path writes its recipe
    }
    return it->second.get();
}

namespace {
/// bbport BB_ASYNC_PIPELINES: per render target (its address), how many frames in a row draws
/// went to it. Only the GPU thread (pipeline selection) touches it.
struct TargetStreak {
    u32 last_frame = ~0u;
    u32 frames = 0;
};
std::unordered_map<u64, TargetStreak> target_streaks;

/// The draw's render target: its first color buffer written, else its depth buffer, else 0.
u64 DrawTarget(const AmdGpu::Regs& regs) {
    if (regs.color_control.mode != AmdGpu::ColorControl::OperationMode::Disable) {
        for (u32 cb = 0; cb < AmdGpu::NUM_COLOR_BUFFERS; ++cb) {
            if (regs.color_buffers[cb] && regs.color_target_mask.GetMask(cb)) {
                return regs.color_buffers[cb].Address();
            }
        }
    }
    return regs.depth_buffer.DepthValid() ? regs.depth_buffer.DepthAddress() : 0;
}

/// Counts the frames in a row a target is drawn to (once per frame and target).
void NoteDrawTarget(const AmdGpu::Regs& regs) {
    static u64 last_target = 0;
    static u32 last_frame = ~0u;
    const u32 frame = BbStats::frame_number.load(std::memory_order_relaxed);
    const u64 target = DrawTarget(regs);
    if (target == 0 || (target == last_target && frame == last_frame)) {
        return;
    }
    last_target = target;
    last_frame = frame;
    auto& streak = target_streaks[target];
    if (streak.last_frame != frame) {
        streak.frames = streak.last_frame + 1 == frame ? streak.frames + 1 : 1;
        streak.last_frame = frame;
    }
}
} // namespace

namespace {
/// [T7] trace (UFC-7): once per session, every draw of two frames that renders to the colour or
/// depth target of the DB_ALPHA_TO_MASK draws or samples them, in order: what is drawn under and
/// over the hair and torso, and what reads the target afterwards. Armed on the
/// BB_T7_TRACE_AFTER-th frame with such draws (unset or 0: never; it changes the frames it
/// traces, which skip the prepared pipelines). GPU thread, except NoteAlphaToMaskDraw
/// (draw-preparation workers too).
struct AlphaToMaskTrace {
    std::mutex mutex;
    u64 color = 0, depth = 0;
    u32 frames = 0, last_frame = ~0u;
    std::atomic<u32> first{~0u};
    u32 draws = 0, listed = 0;
    bool ended = false;
};
AlphaToMaskTrace a2m_trace;
constexpr u32 TraceFrames = 2;
constexpr u32 TraceMaxLines = 800;

u32 TraceAfterFrames() {
    static const u32 after = [] {
        const char* env = std::getenv("BB_T7_TRACE_AFTER");
        return env && *env ? u32(std::strtoul(env, nullptr, 10)) : 0u;
    }();
    return after;
}

/// A draw with DB_ALPHA_TO_MASK set: its targets, and the frame count that arms the trace.
void NoteAlphaToMaskDraw(const PipelineSelection& sel) {
    if ((sel.worker && sel.worker->failed) || TraceAfterFrames() == 0) {
        return;
    }
    const auto& regs = *sel.regs;
    const u32 frame = BbStats::frame_number.load(std::memory_order_relaxed);
    std::scoped_lock lock{a2m_trace.mutex};
    if (!a2m_trace.color && regs.color_buffers[0]) {
        a2m_trace.color = regs.color_buffers[0].Address();
    }
    if (!a2m_trace.depth && regs.depth_buffer.DepthValid()) {
        a2m_trace.depth = regs.depth_buffer.DepthAddress();
    }
    if (a2m_trace.last_frame == frame) {
        return;
    }
    a2m_trace.last_frame = frame;
    if (++a2m_trace.frames == TraceAfterFrames()) {
        a2m_trace.first.store(frame + 1, std::memory_order_relaxed);
        std::printf("[T7] trace: frames %u-%u, draws on CB %#llx / depth %#llx or sampling them\n",
                    frame + 1, frame + TraceFrames, static_cast<unsigned long long>(a2m_trace.color),
                    static_cast<unsigned long long>(a2m_trace.depth));
        std::fflush(stdout);
    }
}

/// GPU thread: inside the traced frames (draws then skip the prepared pipelines, so that each
/// goes through RefreshGraphicsKey and is listed).
bool TracingAlphaToMask() {
    const u32 first = a2m_trace.first.load(std::memory_order_relaxed);
    if (first == ~0u || a2m_trace.ended) {
        return false;
    }
    const u32 frame = BbStats::frame_number.load(std::memory_order_relaxed);
    if (frame < first) {
        return false;
    }
    if (frame >= first + TraceFrames || a2m_trace.listed >= TraceMaxLines) {
        a2m_trace.ended = true;
        std::printf("[T7] trace end: %u draws, %u listed\n", a2m_trace.draws, a2m_trace.listed);
        std::fflush(stdout);
        return false;
    }
    return true;
}

void TraceAlphaToMaskDraw(const PipelineSelection& sel, const char* mode) {
    const auto& regs = *sel.regs;
    const u32 ordinal = a2m_trace.draws++;
    const auto* fs = sel.infos[static_cast<u32>(Shader::SwStage::Fragment)];
    const auto* vs = sel.infos[static_cast<u32>(Shader::SwStage::Vertex)];
    u64 color, depth;
    {
        std::scoped_lock lock{a2m_trace.mutex};
        color = a2m_trace.color;
        depth = a2m_trace.depth;
    }
    bool related = std::string_view{mode} != "-";
    std::string targets;
    if (regs.color_control.mode != AmdGpu::ColorControl::OperationMode::Disable) {
        for (u32 cb = 0; cb < AmdGpu::NUM_COLOR_BUFFERS; ++cb) {
            const auto& buffer = regs.color_buffers[cb];
            if (!buffer || !regs.color_target_mask.GetMask(cb)) {
                continue;
            }
            related |= buffer.Address() == color;
            const auto& bc = regs.blend_control[cb];
            targets += fmt::format(" CB{} {:#x} fmt {}/{} x{} mask {:#x} blend {}", cb,
                                   buffer.Address(), u32(buffer.GetDataFmt()),
                                   u32(buffer.GetNumberFmt()), buffer.NumSamples(),
                                   regs.color_target_mask.GetMask(cb),
                                   bc.enable && !buffer.info.blend_bypass
                                       ? fmt::format("{}*src {} {}*dst", u32(bc.color_src_factor),
                                                     u32(bc.color_func), u32(bc.color_dst_factor))
                                       : std::string{"off"});
        }
    }
    targets += fmt::format(" colour mode {}", u32(regs.color_control.mode));
    if (regs.depth_buffer.DepthValid()) {
        related |= regs.depth_buffer.DepthAddress() == depth;
        targets += fmt::format(" | depth {:#x} x{} test {} func {} write {} stencil {}",
                               regs.depth_buffer.DepthAddress(), regs.depth_buffer.NumSamples(),
                               u32(regs.depth_control.depth_enable),
                               u32(regs.depth_control.depth_func),
                               u32(regs.depth_control.depth_write_enable),
                               u32(regs.depth_control.stencil_enable));
    }
    std::string images;
    for (u32 i = 0; fs && i < fs->images.size(); ++i) {
        const auto tsharp = fs->images[i].GetSharp(*fs);
        related |= tsharp.Address() == color || tsharp.Address() == depth;
        images += fmt::format(" t{}={:#x} {}x{} {}/{}", i, tsharp.Address(),
                              u32(tsharp.width) + 1, u32(tsharp.height) + 1,
                              u32(tsharp.data_format), u32(tsharp.num_format));
    }
    if (!related) {
        return;
    }
    ++a2m_trace.listed;
    std::printf("[T7] #%u f%u ps %016llx vs %016llx: %u indices x%u; a2m %s;%s;%s\n", ordinal,
                BbStats::frame_number.load(std::memory_order_relaxed),
                static_cast<unsigned long long>(fs ? fs->pgm_hash : 0),
                static_cast<unsigned long long>(vs ? vs->pgm_hash : 0), regs.num_indices,
                regs.num_instances.num_instances, mode, targets.c_str(), images.c_str());
    std::fflush(stdout);
}
} // namespace

const GraphicsPipeline* PipelineCache::GetGraphicsPipeline(const DrawIndirectParams params,
                                                           const PreparedDraw* prepared,
                                                           bool indirect) {
    PumpWarmup();
    used_prepared = nullptr;
    NoteDrawTarget(liverpool->regs);
    if (prepared && !TracingAlphaToMask()) {
        if (const auto* pipeline = TryPreparedPipeline(*prepared)) {
            used_prepared = prepared;
            return pipeline;
        }
    }
    sel.draw_indirect_params = params;
    if (!RefreshGraphicsKey(sel)) {
        return nullptr;
    }
    if (const auto found = graphics_pipelines.find(sel.graphics_key); found != graphics_pipelines.end()) {
        if (Recipes::Recording() && !std::exchange(found->second->recorded, true)) {
            Recipes::RecordGraphics(liverpool->regs, sel.infos, sel.fetch_shader);
        }
        return found->second.get();
    }
    // bbport BB_ASYNC_PIPELINES: being compiled on a worker, or to be.
    const bool skippable = AsyncSkippable(sel, indirect);
    if (const auto pending = pending_graphics.find(sel.graphics_key); pending != pending_graphics.end()) {
        const std::shared_ptr<PendingPipeline> job = pending->second;
        {
            std::unique_lock lk{job->mutex};
            if (!job->done) {
                if (skippable) {
                    ++async_skipped;
                    return nullptr; // drawn from the frame its pipeline is ready
                }
                // A pass that is not drawn every frame needs it now: the wait is compile time.
                const auto start = std::chrono::steady_clock::now();
                job->cv.wait(lk, [&] { return job->done; });
                g_bb_compile_ns += u64(std::chrono::duration_cast<std::chrono::nanoseconds>(
                                           std::chrono::steady_clock::now() - start)
                                           .count());
                ++async_waited;
            }
        }
        pending_graphics.erase(sel.graphics_key);
        return FinishPipeline(sel.graphics_key, *job);
    }
    if (skippable) {
        auto job = std::make_shared<PendingPipeline>();
        job->modules = sel.modules;
        pending_graphics.emplace(sel.graphics_key, job);
        ++async_started;
        ++g_bb_hot_pipelines;
        ++g_bb_compiles;
        Compiler().Submit([this, job, key = sel.graphics_key, infos = sel.infos,
                          runtime_infos = sel.runtime_infos, fetch = sel.fetch_shader,
                          modules = sel.modules]() mutable {
            GraphicsPipeline::SerializationSupport sdata{};
            auto pipeline = std::make_unique<GraphicsPipeline>(
                instance, scheduler, desc_heap, profile, key, *pipeline_cache, infos,
                runtime_infos, fetch, modules, sdata, false);
            std::scoped_lock lk{job->mutex};
            job->pipeline = std::move(pipeline);
            job->sdata = std::move(sdata);
            job->done = true;
            job->cv.notify_all();
        });
        sel.fetch_shader.reset();
        return nullptr;
    }
    const auto [it, is_new] = graphics_pipelines.try_emplace(sel.graphics_key);
    if (is_new) {
        const auto pipeline_hash = std::hash<GraphicsPipelineKey>{}(sel.graphics_key);
        LOG_INFO(Render_Vulkan, "Compiling graphics pipeline {:#x}", pipeline_hash);
        ++g_bb_hot_pipelines;
        CompileTimer timer;

        GraphicsPipeline::SerializationSupport sdata{};
        const bool defer = DeferPipelines();
        it.value() = std::make_unique<GraphicsPipeline>(
            instance, scheduler, desc_heap, profile, sel.graphics_key, *pipeline_cache, sel.infos,
            sel.runtime_infos, sel.fetch_shader, sel.modules, sdata, false, PipelineBuild{.defer = defer});
        if (defer) {
            CompileDeferred(*it.value(), [this, key = sel.graphics_key, infos = sel.infos,
                                          runtime_infos = sel.runtime_infos, fetch = sel.fetch_shader,
                                          modules = sel.modules](vk::PipelineLayout layout) mutable {
                GraphicsPipeline::SerializationSupport state{};
                return std::make_unique<GraphicsPipeline>(
                    instance, scheduler, desc_heap, profile, key, *pipeline_cache, infos, runtime_infos,
                    fetch, modules, state, false, PipelineBuild{.layout = layout});
            });
        }

        RegisterPipelineData(sel.graphics_key, pipeline_hash, sdata);
        ++num_new_pipelines;
        MaybeSaveDriverCache();

        if (EmulatorSettings.IsShaderCollect()) {
            for (auto stage = 0; stage < MaxShaderStages; ++stage) {
                if (sel.infos[stage]) {
                    auto& m = sel.modules[stage];
                    module_related_pipelines[m].emplace_back(sel.graphics_key);
                }
            }
        }
        sel.fetch_shader.reset();
    }
    return it->second.get();
}

bool PipelineCache::DeferPipelines() const {
    static const bool on = [this] {
        const char* env = std::getenv("BB_DEFERRED_PIPELINES");
        // The state read from the vertex buffers must not be needed (as in AsyncSkippable).
        return !(env && env[0] == '0') && instance.IsVertexInputDynamicState() &&
               !EmulatorSettings.IsShaderCollect();
    }();
    return on;
}

PipelineCompiler& PipelineCache::Compiler() {
    if (!compiler) {
        const char* env = std::getenv("BB_ASYNC_PIPELINE_THREADS");
        const u32 threads = env && *env ? std::max(u32(std::strtoul(env, nullptr, 10)), 1u)
                                        : std::clamp(std::thread::hardware_concurrency() / 2, 1u, 8u);
        compiler = std::make_unique<PipelineCompiler>(threads);
        std::printf("GPU: new pipelines compile on %u threads (BB_ASYNC_PIPELINES=0, "
                    "BB_DEFERRED_PIPELINES=0: on the GPU thread)\n",
                    threads);
    }
    return *compiler;
}

template <typename Build>
void PipelineCache::CompileDeferred(Pipeline& target, Build build) {
    target.compiling.store(true, std::memory_order_relaxed);
    Compiler().Submit([&target, build = std::move(build)]() mutable {
        const auto start = std::chrono::steady_clock::now();
        const auto built = build(*target.pipeline_layout);
        LogAhead("driver", 0, start);
        target.pipeline = std::move(built->pipeline);
        target.compiling.store(false, std::memory_order_release);
        target.compiling.notify_all();
        deferred_ns += u64(std::chrono::nanoseconds(std::chrono::steady_clock::now() - start).count());
        ++deferred_count;
    });
}

const GraphicsPipeline* PipelineCache::FinishPipeline(const GraphicsPipelineKey& key,
                                                      PendingPipeline& job) {
    const auto pipeline_hash = std::hash<GraphicsPipelineKey>{}(key);
    RegisterPipelineData(key, pipeline_hash, job.sdata);
    ++num_new_pipelines;
    MaybeSaveDriverCache();
    if (EmulatorSettings.IsShaderCollect()) {
        for (const vk::ShaderModule module : job.modules) {
            if (module) {
                module_related_pipelines[module].emplace_back(key);
            }
        }
    }
    auto& slot = graphics_pipelines[key];
    slot = std::move(job.pipeline);
    return slot.get();
}

bool PipelineCache::AsyncSkippable(const PipelineSelection& selection, bool indirect) {
    // Only a pass drawn every frame may go without a draw for a frame or two (its render target
    // drawn to in each of the last frames, below). A one-time render compiles at once, as during
    // loading screens (a frame of fewer than 300 draws before this one). The pipeline must not
    // depend on the draw's vertex buffers (VK_EXT_vertex_input_dynamic_state). A size rule (the
    // scene's, the output's) missed most passes: many set a 16384 scissor.
    // On by default (BB_ASYNC_PIPELINES=0 turns it off), but opt-in on the Steam Deck: there, runs
    // with pipelines compiling in the background hit the clobbered-dword bug (STATUS.md: a dword of
    // a submitted command buffer or a shader address register overwritten with 1) within 3-4
    // minutes in 2 of 3 cold starts; runs without it did not
    // (docs/sacredfire/11-upstream-backports.md). ROG Ally: 3 cold fights of 240 s without it.
    static const bool enabled = [this] {
        if (const char* env = std::getenv("BB_ASYNC_PIPELINES"); env && *env) {
            return env[0] == '1';
        }
        const u32 device = instance.GetDeviceID();
        const bool steam_deck =
            instance.GetVendorID() == 0x1002 && (device == 0x163f || device == 0x1435);
        return !steam_deck;
    }();
    if (!enabled || !instance.IsVertexInputDynamicState() || !selection.regs) {
        return false;
    }
    static u32 frame_seen = ~0u;
    static u64 draws_at_start = 0, last_frame_draws = 0;
    const u32 frame = BbStats::frame_number.load(std::memory_order_relaxed);
    const u64 draws = BbStats::draws.load(std::memory_order_relaxed);
    if (frame != frame_seen) {
        last_frame_draws = draws - draws_at_start;
        draws_at_start = draws;
        frame_seen = frame;
        static u32 printed = 0;
        const u32 second = BbStats::coarse_second.load(std::memory_order_relaxed);
        if (deferred_count != 0 && second - printed >= 5) {
            std::printf("GPU: shaders translated ahead and used %llu, on the GPU thread %llu (%llu compute, %.1f ms); "
                        "it waited %llu times, %.1f ms, and recording %.1f ms for the driver\n",
                        (unsigned long long)early_used, (unsigned long long)early_missed,
                        (unsigned long long)early_missed_compute, early_missed_ns / 1e6,
                        (unsigned long long)early_waits, early_wait_ns / 1e6, Pipeline::waited_ns / 1e6);
            const u64 count = deferred_count.exchange(0);
            std::printf("GPU: %llu pipelines needed at once compiled on workers, %.0f ms in all\n",
                        (unsigned long long)count, deferred_ns.exchange(0) / 1e6);
            if (async_started == 0) {
                printed = second;
            }
        }
        if (async_started != 0 && second - printed >= 5) {
            printed = second;
            std::printf("GPU: %llu pipelines compiled in the background, %llu draws went without "
                        "theirs meanwhile, %llu waited for one\n",
                        (unsigned long long)async_started, (unsigned long long)async_skipped,
                        (unsigned long long)async_waited);
            async_started = async_skipped = async_waited = 0;
        }
    }
    if (last_frame_draws < 300) {
        return false;
    }
    // A full-screen pass (one triangle or quad: lighting, fog, post-processing) waits for its
    // pipeline: going without one for a frame left whole frames grey. So does an indirect draw
    // (its size unknown here). What may go without is geometry, which shows a frame later.
    constexpr u32 FullScreenIndices = 12;
    if (indirect || selection.regs->num_indices <= FullScreenIndices) {
        return false;
    }
    // A pass drawn every frame: its render target drawn to in each of the last 8 frames (the
    // scene, the output, shadow maps, half-size and depth-only passes alike). A one-time render
    // (a face baked for a character, a texture made once) goes to a target new or used now and
    // then: compiled at once, as before.
    constexpr u32 PerFrameStreak = 8;
    const u64 target = DrawTarget(*selection.regs);
    const auto streak = target_streaks.find(target);
    return target != 0 && streak != target_streaks.end() && streak->second.frames >= PerFrameStreak;
}

const ComputePipeline* PipelineCache::GetComputePipeline() {
    PumpWarmup();
    if (!RefreshComputeKey()) {
        return nullptr;
    }
    const auto [it, is_new] = compute_pipelines.try_emplace(compute_key);
    if (is_new) {
        const auto pipeline_hash = std::hash<ComputePipelineKey>{}(compute_key);
        LOG_INFO(Render_Vulkan, "Compiling compute pipeline {:#x}", pipeline_hash);
        ++g_bb_hot_pipelines;
        CompileTimer timer;

        ComputePipeline::SerializationSupport sdata{};
        const bool defer = DeferPipelines();
        it.value() = std::make_unique<ComputePipeline>(instance, scheduler, desc_heap, profile,
                                                       *pipeline_cache, compute_key, *sel.infos[0],
                                                       sel.modules[0], sdata, false, PipelineBuild{.defer = defer});
        if (defer) {
            CompileDeferred(*it.value(), [this, key = compute_key, info = sel.infos[0],
                                          module = sel.modules[0]](vk::PipelineLayout layout) {
                ComputePipeline::SerializationSupport state{};
                return std::make_unique<ComputePipeline>(instance, scheduler, desc_heap, profile,
                                                         *pipeline_cache, key, *info, module, state, false,
                                                         PipelineBuild{.layout = layout});
            });
        }
        RegisterPipelineData(compute_key, sdata);
        ++num_new_pipelines;
        MaybeSaveDriverCache();

        if (EmulatorSettings.IsShaderCollect()) {
            auto& m = sel.modules[0];
            module_related_pipelines[m].emplace_back(compute_key);
        }
    }
    if (Recipes::Recording() && !std::exchange(it->second->recorded, true)) {
        Recipes::RecordCompute(liverpool->GetCsRegs(), *sel.infos[0]);
    }
    return it->second.get();
}

/// bbport: BB_ALPHA_TO_MASK=0 turns off the DB_ALPHA_TO_MASK emulation (69ab1996).
static bool AlphaToMaskEnabled() {
    static const bool enabled = [] {
        const char* env = std::getenv("BB_ALPHA_TO_MASK");
        return !env || env[0] != '0';
    }();
    return enabled;
}

/// bbport: BB_ALPHA_TO_MASK=coverage: multisampled targets use Vulkan alphaToCoverageEnable (the
/// fork's choice). By default they take the shader dither too: whole pixels, every sample alike.
/// With alphaToCoverage on the UFC 3 Create Fighter 4x MSAA pass the hair came out right and the
/// fighter's torso dark (UFC-7).
static bool AlphaToCoverageWanted() {
    static const bool wanted = [] {
        const char* env = std::getenv("BB_ALPHA_TO_MASK");
        return env && std::string_view{env} == "coverage";
    }();
    return wanted;
}

/// bbport: BB_ALPHA_TO_MASK_SKIP=<hash>,<hash>: pixel shaders (pgm_hash from the [T7] lines)
/// left out of the emulation, to tell from one run which draw a wrong one is.
static bool AlphaToMaskSkipped(u64 ps_hash) {
    static const std::unordered_set<u64> skipped = [] {
        std::unordered_set<u64> hashes;
        const char* env = std::getenv("BB_ALPHA_TO_MASK_SKIP");
        while (env && *env) {
            char* end{};
            const u64 hash = std::strtoull(env, &end, 16);
            if (end == env) {
                break;
            }
            hashes.insert(hash);
            env = *end ? end + 1 : end;
        }
        return hashes;
    }();
    return !skipped.empty() && skipped.contains(ps_hash);
}

/// bbport: BB_ALPHA_TO_MASK_DRAWS=<indices>,...: per-draw A/B without recompiling. Positive
/// entries: only draws with that index count are emulated; negative ones (-23682): those are left
/// out.
struct AlphaToMaskDrawList {
    std::unordered_set<u32> only, except;
    bool set = false;
};
static const AlphaToMaskDrawList& AlphaToMaskDraws() {
    static const AlphaToMaskDrawList list = [] {
        AlphaToMaskDrawList l;
        const char* env = std::getenv("BB_ALPHA_TO_MASK_DRAWS");
        l.set = env && *env;
        while (env && *env) {
            char* end{};
            const long long n = std::strtoll(env, &end, 10);
            if (end == env) {
                break;
            }
            (n < 0 ? l.except : l.only).insert(u32(n < 0 ? -n : n));
            env = *end ? end + 1 : end;
        }
        return l;
    }();
    return list;
}
static bool AlphaToMaskDrawWanted(u32 num_indices) {
    const auto& list = AlphaToMaskDraws();
    return !list.except.contains(num_indices) &&
           (list.only.empty() || list.only.contains(num_indices));
}

/// UFC-7 colour-map rule, opt-in since UFC-12 (BB_ALPHA_TO_MASK=colourmap; BB_ALPHA_TO_MASK_DRAWS
/// turns it off, so the list alone decides): DB_ALPHA_TO_MASK emulated only for pixel shaders that
/// sample an uncompressed 8_8_8_8 sRGB texture. It left out every hair and beard of the fights: the
/// game compresses its colour maps to BC on the GPU (mips down to one 4x4 block: 512x512 has 8),
/// and authored ones are BC too. The draw it was made for (6456 indices over the Create Fighter
/// torso) samples the same kind of map as the created fighter's hair in a fight (GPU-compressed
/// BC3 512x512, 8 mips, same t1/t4 and VS), so no T# tells them apart; and every test that showed
/// that torso dark ran without UFC-6, when GPU-compressed textures (the created fighter's skin
/// under that layer) were not read through memory yet. Default (and =all): no rule.
static bool AlphaToMaskColourMapRule() {
    static const bool rule = [] {
        const char* env = std::getenv("BB_ALPHA_TO_MASK");
        return env && std::string_view{env} == "colourmap" && !AlphaToMaskDraws().set;
    }();
    return rule;
}
static bool SamplesRuntimeColourMap(const Shader::Info& fs) {
    for (const auto& image : fs.images) {
        const auto tsharp = image.GetSharp(fs);
        if (AmdGpu::DataFormat(tsharp.data_format) == AmdGpu::DataFormat::Format8_8_8_8 &&
            AmdGpu::NumberFormat(tsharp.num_format) == AmdGpu::NumberFormat::Srgb) {
            return true;
        }
    }
    return false;
}

/// Alpha to mask takes the coverage from the alpha of the MRT0 export: off when that export
/// format has no alpha (or nothing is exported).
static bool ExportHasAlpha(AmdGpu::ShaderExportFormat format) {
    using enum AmdGpu::ShaderExportFormat;
    return format != Zero && format != R_32 && format != GR_32;
}

/// [T7] once per pixel shader and outcome, every draw with DB_ALPHA_TO_MASK enabled: the
/// register, the hardware gates and the MRT0 state, to tell coverage draws (hair) from the rest.
static void LogAlphaToMask(const PipelineSelection& sel, u32 reg, u32 samples, const char* mode) {
    const auto& regs = *sel.regs;
    const auto& key = sel.graphics_key;
    const auto* fs = sel.infos[static_cast<u32>(Shader::SwStage::Fragment)];
    if (sel.worker && sel.worker->failed) {
        return; // a draw-preparation worker that met an uncompiled program: no stages to tell
    }
    const u64 hash = fs ? fs->pgm_hash : 0;
    static std::mutex log_mutex;
    static std::unordered_set<u64> logged;
    std::scoped_lock lock{log_mutex};
    if (!logged.insert(hash ^ (u64{reg} << 32) ^ std::hash<std::string_view>{}(mode)).second) {
        return;
    }
    const auto& cb0 = regs.color_buffers[0];
    const bool cb0_bound = cb0 && regs.color_target_mask.GetMask(0);
    std::printf("[T7] ps %016llx: reg 0x2DC %#07x (offsets %u%u%u%u, round %u), "
                "DB_SHADER_CONTROL a2m_disable %u mask_export %u kill %u; MRT0 %s fmt %u/%u "
                "export %u blend %s mask %#x written %s; MRTs bound %u written %u (mask %#x); "
                "samples %u (key %u) -> %s\n",
                static_cast<unsigned long long>(hash), reg, (reg >> 8) & 3, (reg >> 10) & 3,
                (reg >> 12) & 3, (reg >> 14) & 3, (reg >> 16) & 1,
                u32(regs.depth_shader_control.alpha_to_mask_disable),
                u32(regs.depth_shader_control.mask_export_enable),
                u32(regs.depth_shader_control.kill_enable), cb0_bound ? "bound" : "unbound",
                cb0_bound ? u32(cb0.GetDataFmt()) : 0u, cb0_bound ? u32(cb0.GetNumberFmt()) : 0u,
                u32(regs.color_export_format.GetFormat(0)),
                regs.blend_control[0].enable && cb0_bound && !cb0.info.blend_bypass ? "on"
                                                                                     : "off",
                regs.color_target_mask.GetMask(0), key.mrt_mask & 1 ? "yes" : "no",
                [&] {
                    u32 bound = 0;
                    for (s32 cb = 0; cb < AmdGpu::NUM_COLOR_BUFFERS; ++cb) {
                        bound += (regs.color_buffers[cb] && regs.color_target_mask.GetMask(cb));
                    }
                    return bound;
                }(),
                u32(std::popcount(key.mrt_mask)), key.mrt_mask, samples, u32(key.num_samples),
                mode);
    std::fflush(stdout);
}

/// [T7] draw: one line per distinct draw that has DB_ALPHA_TO_MASK honoured (first 64): its
/// stages, targets and the T#s/V#s of the pixel shader, to tell which draws of a coverage
/// shader are hair and which are not, and what reads the target afterwards.
static void LogAlphaToMaskDraw(const PipelineSelection& sel, const char* mode) {
    if (sel.worker && sel.worker->failed) {
        return;
    }
    const auto& regs = *sel.regs;
    const auto& key = sel.graphics_key;
    const auto* fs = sel.infos[static_cast<u32>(Shader::SwStage::Fragment)];
    const auto* vs = sel.infos[static_cast<u32>(Shader::SwStage::Vertex)];
    if (!fs) {
        return;
    }
    const auto& cb0 = regs.color_buffers[0];
    const bool db = regs.depth_buffer.DepthValid();
    std::string images;
    u64 signature = fs->pgm_hash ^ (vs ? vs->pgm_hash << 1 : 0) ^ (u64{regs.num_indices} << 20) ^
                    (cb0 ? cb0.Address() << 3 : 0) ^ (db ? regs.depth_buffer.DepthAddress() : 0);
    for (u32 i = 0; i < fs->images.size(); ++i) {
        const auto tsharp = fs->images[i].GetSharp(*fs);
        signature = signature * 0x100000001B3ull ^ tsharp.Address();
        images += fmt::format(" t{}={:#x} {}x{} fmt {}/{} type {} sel {}{}{}{} smp {} mips {}", i,
                              tsharp.Address(), u32(tsharp.width) + 1, u32(tsharp.height) + 1,
                              u32(tsharp.data_format), u32(tsharp.num_format), u32(tsharp.type),
                              u32(tsharp.dst_sel_x), u32(tsharp.dst_sel_y),
                              u32(tsharp.dst_sel_z), u32(tsharp.dst_sel_w), tsharp.NumSamples(),
                              tsharp.NumLevels());
    }
    std::string buffers;
    for (u32 i = 0; i < fs->buffers.size(); ++i) {
        const auto vsharp = fs->buffers[i].GetSharp(*fs);
        buffers += fmt::format(" b{}={:#x}+{}", i, vsharp.base_address, vsharp.GetSize());
        // 39d6a7df: MRT0 alpha = b2 dword 24 x red of t4 (second UV set); dwords 20-24 of each
        // small constant buffer, to compare the alpha scale of the hair and torso draws.
        // GPU thread only: ahead of it a worker may find that memory already reused.
        if (!sel.worker && vsharp.base_address != 0 && vsharp.GetSize() >= 25 * 4 &&
            vsharp.GetSize() <= 4096) {
            const auto* f = reinterpret_cast<const float*>(vsharp.base_address);
            buffers += fmt::format(" [20..24] {} {} {} {} {}", f[20], f[21], f[22], f[23], f[24]);
        }
    }
    signature ^= std::hash<std::string_view>{}(mode);
    static std::mutex log_mutex;
    static std::unordered_set<u64> logged;
    std::scoped_lock lock{log_mutex};
    if (logged.size() >= 64 || !logged.insert(signature).second) {
        return;
    }
    std::printf("[T7] draw ps %016llx vs %016llx (%s): %u indices x%u; CB0 %#llx samples %u "
                "(pipeline %u, raster %u); depth %#llx samples %u test %u func %u write %u "
                "stencil %u;%s;%s\n",
                static_cast<unsigned long long>(fs->pgm_hash),
                static_cast<unsigned long long>(vs ? vs->pgm_hash : 0), mode, regs.num_indices,
                regs.num_instances.num_instances,
                static_cast<unsigned long long>(cb0 ? cb0.Address() : 0),
                cb0 ? cb0.NumSamples() : 0u, u32(key.color_samples[0]), u32(key.num_samples),
                static_cast<unsigned long long>(db ? regs.depth_buffer.DepthAddress() : 0),
                db ? regs.depth_buffer.NumSamples() : 0u, u32(regs.depth_control.depth_enable),
                u32(regs.depth_control.depth_func), u32(regs.depth_control.depth_write_enable),
                u32(regs.depth_control.stencil_enable), images.c_str(), buffers.c_str());
    std::fflush(stdout);
}

bool PipelineCache::RefreshGraphicsKey(PipelineSelection& sel) {
    std::memset(&sel.graphics_key, 0, sizeof(GraphicsPipelineKey));
    const auto& regs = (*sel.regs);
    auto& key = sel.graphics_key;

    const bool db_enabled = regs.depth_buffer.DepthValid() || regs.depth_buffer.StencilValid();

    key.z_format = regs.depth_buffer.DepthValid() ? regs.depth_buffer.z_info.format
                                                  : AmdGpu::DepthBuffer::ZFormat::Invalid;
    key.stencil_format = regs.depth_buffer.StencilValid()
                             ? regs.depth_buffer.stencil_info.format
                             : AmdGpu::DepthBuffer::StencilFormat::Invalid;
    key.depth_clamp_enable = !regs.depth_render_override.disable_viewport_clamp;
    key.depth_clip_enable = regs.clipper_control.ZclipEnable();
    key.clip_space = regs.clipper_control.clip_space;
    key.provoking_vtx_last = regs.polygon_control.provoking_vtx_last;
    key.prim_type = regs.primitive_type;
    key.polygon_mode = regs.polygon_control.PolyMode();
    key.patch_control_points =
        regs.stage_enable.hs_en ? regs.ls_hs_config.hs_input_control_points : 0;
    key.logic_op = regs.color_control.rop3;
    key.depth_samples = db_enabled ? regs.depth_buffer.NumSamples() : 1;
    key.num_samples = key.depth_samples;
    key.cb_shader_mask = regs.color_shader_mask;

    const bool skip_cb_binding =
        regs.color_control.mode == AmdGpu::ColorControl::OperationMode::Disable;

    // Only potentially animated G-buffer draws may use the extra motion attachment. The
    // ordinary stage variant is needed first to inspect the vertex shader's resources.
    bool motion_possible = false;
    {
        u32 bound = 0;
        for (s32 cb = 0; cb < AmdGpu::NUM_COLOR_BUFFERS && !skip_cb_binding; ++cb) {
            bound += (regs.color_buffers[cb] && regs.color_target_mask.GetMask(cb)) ? 1 : 0;
        }
        motion_possible = Shader::MotionVectors::positions_address != 0 && bound >= 5 &&
                          !regs.color_buffers[Shader::MotionVectors::Output] &&
                          regs.depth_buffer.DepthValid() &&
                          regs.depth_buffer.NumSamples() == 1 && !regs.IsClipDisabled() &&
                          regs.stage_enable.raw == AmdGpu::ShaderStageEnable::VgtStages::Vs;
    }
    sel.motion = false;

    u32 bound_samples = key.depth_samples;
    // First pass to fill render target information needed by shader recompiler
    for (s32 cb = 0; cb < AmdGpu::NUM_COLOR_BUFFERS && !skip_cb_binding; ++cb) {
        const auto& col_buf = regs.color_buffers[cb];
        if (!col_buf || !regs.color_target_mask.GetMask(cb)) {
            // No attachment bound or writing to it is disabled.
            continue;
        }

        bound_samples = std::max<u32>(bound_samples, col_buf.NumSamples());

        // Fill color target information
        auto& color_buffer = key.color_buffers[cb];
        color_buffer.data_format = col_buf.GetDataFmt();
        color_buffer.num_format = col_buf.GetNumberFmt();
        color_buffer.num_conversion = col_buf.GetNumberConversion();
        color_buffer.export_format = regs.color_export_format.GetFormat(cb);
        color_buffer.swizzle = col_buf.Swizzle();

        const auto& bc = regs.blend_control[cb];
        color_buffer.blend_self_scale =
            bc.enable && !col_buf.info.blend_bypass &&
            (bc.color_func == AmdGpu::BlendControl::BlendFunc::Min ||
             bc.color_func == AmdGpu::BlendControl::BlendFunc::Max) &&
            bc.color_src_factor == AmdGpu::BlendControl::BlendFactor::SrcColor &&
            bc.color_dst_factor == AmdGpu::BlendControl::BlendFactor::DstColor;
    }

    // DB_ALPHA_TO_MASK (69ab1996): a dither discard in the fragment shader; with
    // BB_ALPHA_TO_MASK=coverage multisampled targets use Vulkan alpha to coverage instead, as in
    // the fork. Decided before the stages are compiled, from the samples of the bound targets.
    // The register is context state that stays set across draws; the hardware ignores it when
    // the pixel shader's DB_SHADER_CONTROL sets ALPHA_TO_MASK_DISABLE or MRT0 exports no alpha.
    // The register gates, BB_ALPHA_TO_MASK_SKIP and _DRAWS are decided here; the MRT0-export and
    // (opt-in) colour-map gates after the plain stages are selected. A draw left out never selects
    // the dither variant, so it goes through exactly the path of BB_ALPHA_TO_MASK=0. (UFC-7: the
    // fourth pass compiled and bound the variant first and only then dropped it; with no draw
    // emulated the result already differed from =0.)
    const u32 alpha_to_mask = regs.reg_array[AmdGpu::Regs::ContextRegWordOffset + 0x2DC];
    const bool alpha_to_mask_set = AlphaToMaskEnabled() && (alpha_to_mask & 1);
    bool alpha_to_mask_on = alpha_to_mask_set;
    const char* alpha_to_mask_mode = "none";
    if (alpha_to_mask_set) {
        if (regs.depth_shader_control.alpha_to_mask_disable) {
            alpha_to_mask_mode = "off (DB_SHADER_CONTROL)";
            alpha_to_mask_on = false;
        } else if (!ExportHasAlpha(regs.color_export_format.GetFormat(0))) {
            alpha_to_mask_mode = "off (MRT0 export without alpha)";
            alpha_to_mask_on = false;
        } else if (!regs.ps_program.Address<u32*>()) {
            alpha_to_mask_mode = "off (no pixel shader)";
            alpha_to_mask_on = false;
        } else if (AlphaToMaskSkipped(AmdGpu::GetParams(regs.ps_program).hash)) {
            alpha_to_mask_mode = "off (BB_ALPHA_TO_MASK_SKIP)";
            alpha_to_mask_on = false;
        } else if (!AlphaToMaskDrawWanted(regs.num_indices)) {
            alpha_to_mask_mode = "off (BB_ALPHA_TO_MASK_DRAWS)";
            alpha_to_mask_on = false;
        }
    }
    const bool alpha_to_coverage = AlphaToCoverageWanted() && bound_samples > 1;
    sel.alpha_to_mask = 0;

    // Compile and bind shader stages. The plain variant first: the gates below need the pixel
    // shader's info (MRT0 export, T#s), and a draw they leave out keeps exactly this selection,
    // the BB_ALPHA_TO_MASK=0 one. Only a draw that takes the dither selects the stages again.
    if (!RefreshGraphicsStages(sel)) {
        return false;
    }
    if (alpha_to_mask_on) {
        const auto* fs = sel.infos[static_cast<u32>(Shader::SwStage::Fragment)];
        if (fs && !(fs->mrt_mask & 1)) {
            // A pixel shader without an MRT0 export has nothing to take coverage from.
            alpha_to_mask_mode = "off (no MRT0 export)";
            alpha_to_mask_on = false;
        } else if (fs && AlphaToMaskColourMapRule() && !SamplesRuntimeColourMap(*fs)) {
            alpha_to_mask_mode = "off (no 8_8_8_8 sRGB colour map)";
            alpha_to_mask_on = false;
        } else if (!alpha_to_coverage) {
            sel.alpha_to_mask = alpha_to_mask & 0x1FF01;
            if (!RefreshGraphicsStages(sel)) {
                return false;
            }
        }
    }
    if (motion_possible) {
        const auto* vs = sel.infos[static_cast<u32>(Shader::SwStage::Vertex)];
        if (vs) {
            // Shaders with a bone palette (motion_history.h). Small skeletons (weapons,
            // props) also include static world pieces: the rasterizer gives those
            // history only while their constants change.
            for (const auto& resource : vs->buffers) {
                if (resource.IsSpecial()) continue;
                const auto buffer = resource.GetSharp(*vs);
                if (buffer.Valid() && buffer.GetStride() == 16 &&
                    Motion::ClassifyBuffer(buffer.GetSize()) != Motion::BufferRole::Other) {
                    sel.motion = true;
                    break;
                }
            }
        }
        // BB_MOTION_SELECT_LOG=1: each G-buffer vertex shader once, with its buffer sizes
        // and the selection, to find animated models that the size rule leaves out.
        static const bool select_log = [] {
            const char* value = std::getenv("BB_MOTION_SELECT_LOG");
            return value && value[0] == '1';
        }();
        if (select_log && vs) {
            std::string sizes;
            for (const auto& resource : vs->buffers) {
                if (resource.IsSpecial()) continue;
                const auto buffer = resource.GetSharp(*vs);
                sizes += fmt::format(" {}/{}", buffer.GetSize(), buffer.GetStride());
            }
            static std::mutex log_mutex;
            static std::unordered_set<u64> logged;
            std::scoped_lock lock{log_mutex};
            if (logged.insert(vs->pgm_hash ^ std::hash<std::string>{}(sizes)).second) {
                std::printf("Motion select: vs %016llx %s, buffers (size/stride):%s\n",
                            static_cast<unsigned long long>(vs->pgm_hash),
                            sel.motion ? "ON " : "off", sizes.c_str());
            }
        }
        // Keep the old broad path available for visual A/B tests.
        static const bool all_motion = [] {
            const char* value = std::getenv("BB_OBJECT_MOTION_ALL");
            return value && value[0] == '1';
        }();
        if (all_motion) {
            sel.motion = true;
        }
        if (sel.motion && !RefreshGraphicsStages(sel)) {
            return false;
        }
    }

    // Second pass to mask out render targets not written by shader and fill remaining info
    u8 color_samples = 0;
    bool all_color_samples_same = true;
    for (s32 cb = 0; cb < key.num_color_attachments && !skip_cb_binding; ++cb) {
        const auto& col_buf = regs.color_buffers[cb];
        const u32 target_mask = regs.color_target_mask.GetMask(cb);
        if (!col_buf || !target_mask) {
            continue;
        }
        if ((key.mrt_mask & (1u << cb)) == 0) {
            std::memset(&key.color_buffers[cb], 0, sizeof(Shader::PsColorBuffer));
            continue;
        }

        // Fill color blending information
        if (regs.blend_control[cb].enable && !col_buf.info.blend_bypass) {
            key.blend_controls[cb] = regs.blend_control[cb];
        }

        // Apply swizzle to target mask
        key.write_masks[cb] =
            vk::ColorComponentFlags{key.color_buffers[cb].swizzle.ApplyMask(target_mask)};

        // Fill color samples
        const u8 prev_color_samples = std::exchange(color_samples, col_buf.NumSamples());
        all_color_samples_same &= color_samples == prev_color_samples || prev_color_samples == 0;
        key.color_samples[cb] = color_samples;
        key.num_samples = std::max(key.num_samples, color_samples);
    }

    if (sel.motion) {
        constexpr u32 mv = Shader::MotionVectors::Output;
        key.motion_vectors = 1;
        key.mrt_mask |= 1u << mv;
        key.num_color_attachments = mv + 1;
        auto& color_buffer = key.color_buffers[mv];
        color_buffer.data_format = AmdGpu::DataFormat::Format32_32_32_32;
        color_buffer.num_format = AmdGpu::NumberFormat::Float;
        color_buffer.swizzle = AmdGpu::IdentityMapping;
        key.write_masks[mv] = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG |
                              vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA;
        key.color_samples[mv] = 1;
    }

    // Force all color samples to match depth samples to avoid unsupported MSAA configuration
    if (color_samples != 0) {
        const bool depth_mismatch = db_enabled && color_samples != key.depth_samples;
        if (!all_color_samples_same && !instance.IsMixedAnySamplesSupported() ||
            all_color_samples_same && depth_mismatch && !instance.IsMixedDepthSamplesSupported()) {
            key.color_samples.fill(key.depth_samples);
            key.num_samples = key.depth_samples;
        }
    }

    key.alpha_to_coverage = alpha_to_mask_on && alpha_to_coverage && key.num_samples > 1;
    if (alpha_to_mask_set) {
        if (alpha_to_mask_on) {
            alpha_to_mask_mode = key.alpha_to_coverage ? "alphaToCoverage"
                                 : sel.alpha_to_mask   ? "shader dither"
                                                       : "none (samples)";
        }
        // ufc4mons: BB_T7_LOG=1. Their text was made for each of these draws (hair and crowd), printed or not,
        // and it reads the constants back from the game's memory.
        static const bool log = std::getenv("BB_T7_LOG") != nullptr;
        if (log) {
            LogAlphaToMaskDraw(sel, alpha_to_mask_mode);
            LogAlphaToMask(sel, alpha_to_mask, bound_samples, alpha_to_mask_mode);
        }
        NoteAlphaToMaskDraw(sel);
    }
    if (!sel.worker && TracingAlphaToMask()) {
        TraceAlphaToMaskDraw(sel, alpha_to_mask_set ? alpha_to_mask_mode : "-");
    }

    return true;
}

bool PipelineCache::RefreshGraphicsStages(PipelineSelection& sel) {
    const auto& regs = (*sel.regs);
    auto& key = sel.graphics_key;
    sel.fetch_shader = std::nullopt;

    Shader::Backend::Bindings binding{};
    const auto bind_stage = [&](HwStage stage_in, SwStage stage_out) -> bool {
        const auto stage_in_idx = static_cast<u32>(stage_in);
        const auto stage_out_idx = static_cast<u32>(stage_out);
        if (!regs.stage_enable.IsStageEnabled(stage_in_idx)) {
            key.stage_hashes[stage_out_idx] = 0;
            sel.infos[stage_out_idx] = nullptr;
            return false;
        }

        const auto* pgm = regs.ProgramForStage(stage_in_idx);
        if (!pgm || !pgm->Address<u32*>()) {
            key.stage_hashes[stage_out_idx] = 0;
            sel.infos[stage_out_idx] = nullptr;
            return false;
        }

        const auto params = AmdGpu::GetParams(*pgm);
        std::optional<Shader::Gcn::FetchShaderData> fetch_shader_;
        std::tie(sel.infos[stage_out_idx], sel.modules[stage_out_idx], fetch_shader_,
                 key.stage_hashes[stage_out_idx]) =
            GetProgram(sel, stage_in, stage_out, params, binding);
        if (fetch_shader_) {
            sel.fetch_shader = fetch_shader_;
        }
        return true;
    };

    sel.infos.fill(nullptr);
    sel.modules.fill(nullptr);

    bind_stage(HwStage::Fragment, SwStage::Fragment);

    const auto* fs_info = sel.infos[static_cast<u32>(SwStage::Fragment)];
    key.mrt_mask = fs_info ? fs_info->mrt_mask : 0u;
    key.num_color_attachments = std::bit_width(key.mrt_mask);

    switch (regs.stage_enable.raw) {
    case AmdGpu::ShaderStageEnable::VgtStages::EsGs:
        if (!instance.IsGeometryStageSupported()) {
            LOG_WARNING(Render_Vulkan, "Geometry shader stage unsupported, skipping");
            return false;
        }
        if (regs.vgt_gs_mode.onchip || regs.vgt_strmout_config.raw) {
            LOG_WARNING(Render_Vulkan, "Geometry shader features unsupported, skipping");
            return false;
        }
        if (!bind_stage(HwStage::Export, SwStage::Vertex)) {
            return false;
        }
        if (!bind_stage(HwStage::Geometry, SwStage::Geometry)) {
            return false;
        }
        break;
    case AmdGpu::ShaderStageEnable::VgtStages::LsHs:
        if (!instance.IsTessellationSupported()) {
            return false;
        }
        if (!bind_stage(HwStage::Hull, SwStage::TessellationControl)) {
            return false;
        }
        if (!bind_stage(HwStage::Vertex, SwStage::TessellationEval)) {
            return false;
        }
        if (!bind_stage(HwStage::Local, SwStage::Vertex)) {
            return false;
        }
        break;
    case AmdGpu::ShaderStageEnable::VgtStages::LsHsEsGs:
        if (!instance.IsTessellationSupported()) {
            return false;
        }
        if (!instance.IsGeometryStageSupported()) {
            LOG_WARNING(Render_Vulkan, "Geometry shader stage unsupported, skipping");
            return false;
        }
        if (regs.vgt_gs_mode.onchip || regs.vgt_strmout_config.raw) {
            LOG_WARNING(Render_Vulkan, "Geometry shader features unsupported, skipping");
            return false;
        }
        if (!bind_stage(HwStage::Hull, SwStage::TessellationControl)) {
            return false;
        }
        if (!bind_stage(HwStage::Export, SwStage::TessellationEval)) {
            return false;
        }
        if (!bind_stage(HwStage::Local, SwStage::Vertex)) {
            return false;
        }
        if (!bind_stage(HwStage::Geometry, SwStage::Geometry)) {
            return false;
        }
        break;
    case AmdGpu::ShaderStageEnable::VgtStages::Vs:
        bind_stage(HwStage::Vertex, SwStage::Vertex);
        break;
    default:
        LOG_WARNING(Render_Vulkan, "unimplemented shader stage {}", (u32)regs.stage_enable.raw);
        return false;
    }

    const auto* vs_info = sel.infos[static_cast<u32>(SwStage::Vertex)];
    if (vs_info && sel.fetch_shader && !instance.IsVertexInputDynamicState()) {
        // Without vertex input dynamic state, the pipeline needs to specialize on format.
        // Stride will still be handled outside the pipeline using dynamic state.
        u32 vertex_binding = 0;
        for (const auto& attrib : sel.fetch_shader->attributes) {
            const auto& buffer = attrib.GetSharp(*vs_info);
            ASSERT_MSG(vertex_binding < MaxVertexBufferCount,
                       "Vertex attribute binding count exceeded limit: {} >= {}", vertex_binding,
                       MaxVertexBufferCount);
            key.vertex_buffer_formats[vertex_binding++] =
                Vulkan::LiverpoolToVK::SurfaceFormat(buffer.GetDataFmt(), buffer.GetNumberFmt());
        }
    }

    return true;
}

bool PipelineCache::RefreshComputeKey() {
    Shader::Backend::Bindings binding{};
    const auto& cs_pgm = liverpool->GetCsRegs();
    const auto cs_params = AmdGpu::GetParams(cs_pgm);
    std::tie(sel.infos[0], sel.modules[0], sel.fetch_shader, compute_key.value) =
        GetProgram(sel, HwStage::Compute, SwStage::Compute, cs_params, binding);
    return true;
}

vk::ShaderModule PipelineCache::CompileModule(Shader::Info& info, Shader::RuntimeInfo& runtime_info,
                                              const std::span<const u32>& code, size_t perm_idx,
                                              Shader::Backend::Bindings& binding) {
    ++early_missed;
    early_missed_compute += info.hw_stage == HwStage::Compute;
    LOG_INFO(Render_Vulkan, "Compiling {} shader {:#x} {}", info.hw_stage, info.pgm_hash,
             perm_idx != 0 ? "(permutation)" : "");
    DumpShader(code, info.pgm_hash, info.hw_stage, perm_idx, "bin");
    CompileTimer timer;
    const auto began = std::chrono::steady_clock::now();
    SCOPE_EXIT {
        LogAhead("own", info.pgm_hash, began, code.size());
        early_missed_ns += u64(std::chrono::nanoseconds(std::chrono::steady_clock::now() - began).count());
    };

    const auto ir_program = Shader::TranslateProgram(code, pools, info, runtime_info, profile);
    auto spv = Shader::Backend::SPIRV::EmitSPIRV(profile, runtime_info, ir_program, binding);
    DumpShader(spv, info.pgm_hash, info.hw_stage, perm_idx, "spv");

    vk::ShaderModule module;

    auto patch = GetShaderPatch(info.pgm_hash, info.hw_stage, perm_idx, "spv");
    const bool is_patched = patch && EmulatorSettings.IsPatchShaders();
    if (is_patched) {
        LOG_INFO(Loader, "Loaded patch for {} shader {:#x}", info.hw_stage, info.pgm_hash);
        module = CompileSPV(*patch, instance.GetDevice());
    } else {
        module = CompileSPV(spv, instance.GetDevice());
    }

    // ufc3: the on-disk cache preloads this binary on later starts; store the patch when one
    // is used, or a cached run would quietly drop it.
    RegisterShaderBinary(is_patched ? std::vector<u32>(*patch) : std::move(spv), info.pgm_hash,
                         perm_idx);

    const auto name = GetShaderName(info.hw_stage, info.pgm_hash, perm_idx);
    Vulkan::SetObjectName(instance.GetDevice(), module, name);
    if (EmulatorSettings.IsShaderCollect()) {
        DebugState.CollectShader(name, info.sw_stage, module, spv, code,
                                 patch ? *patch : std::span<const u32>{}, is_patched);
    }
    return module;
}

PipelineCache::Result PipelineCache::GetProgram(PipelineSelection& sel, HwStage hw_stage,
                                                SwStage sw_stage,
                                                const Shader::ShaderParams& params,
                                                Shader::Backend::Bindings& binding) {
    auto runtime_info = BuildRuntimeInfo(sel, hw_stage, sw_stage);
    if (sel.worker) {
        // bbport: draw-preparation worker: look up only, with the worker's own Info copy.
        auto& worker = *sel.worker;
        std::shared_lock lk{programs_mutex};
        const auto found_program = program_cache.find(params.hash);
        if (found_program == program_cache.end() || !found_program->second->info_template) {
            if (worker.pools && found_program == program_cache.end()) {
                lk.unlock();
                return TranslateEarly(worker, hw_stage, sw_stage, params, runtime_info, binding);
            }
            worker.missing = true;
            worker.failed = true;
            return {};
        }
        const Program* program = found_program->second.get();
        auto [it_info, new_info] = worker.infos.try_emplace(program, *program->info_template);
        auto& info = it_info->second;
        info.pgm_base = params.Base();
        info.user_data = params.user_data;
        // The walk of resource tables and the fetch shader parse read guest memory through
        // pointers in the registers; ahead of the GPU thread that memory may already be
        // reused. A fault returns here (runtime_fault_recover) and the draw is left to the GPU
        // thread. A jump out of the specialization leaks its partial allocations (rare).
        bb_fault_jmp_buf recover; // sacredfire: the host's recovery buffer (platform.h)
        if (bb_fault_setjmp(recover)) {
            worker.failed = true;
            return {};
        }
        runtime_fault_recover = &recover;
        info.RefreshFlatBuf();
        auto spec = Shader::StageSpecialization(info, runtime_info, profile, binding);
        runtime_fault_recover = nullptr;
        const auto it = std::ranges::find(program->modules, spec, &Program::Module::spec);
        if (it == program->modules.end()) {
            if (worker.pools) {
                lk.unlock();
                return TranslateEarly(worker, hw_stage, sw_stage, params, runtime_info, binding);
            }
            worker.missing = true;
            worker.failed = true;
            return {};
        }
        info.AddBindings(binding);
        const size_t perm_idx = std::distance(program->modules.begin(), it);
        worker.stages.push_back(
            {program, params.hash, hw_stage, info.pgm_base, &info.flattened_ud_buf});
        return std::make_tuple(&info, it->module, it->spec.fetch_shader_data,
                               HashCombine(params.hash, perm_idx));
    }

    auto it_pgm = program_cache.find(params.hash); // this thread is the only writer
    if (it_pgm == program_cache.end()) {
        auto new_program = std::make_unique<Program>(hw_stage, sw_stage, params);
        auto start = binding;
        Shader::StageSpecialization spec;
        vk::ShaderModule module;
        if (const auto ready = FindEarly(params, runtime_info, start, new_program->info, spec, nullptr)) {
            module = ready->module;
            AdoptEarly(ready, params.hash, 0, binding);
        } else {
            new_program->info = Shader::Info(hw_stage, sw_stage, params);
            module = CompileModule(new_program->info, runtime_info, params.code, 0, binding);
            spec = Shader::StageSpecialization(new_program->info, runtime_info, profile, start);
        }
        const auto perm_hash = HashCombine(params.hash, 0);

        RegisterShaderMeta(new_program->info, spec.fetch_shader_data, spec, perm_hash, 0);
        new_program->AddPermut(module, std::move(spec));
        new_program->info_template = std::make_unique<Shader::Info>(new_program->info);
        Program* program = new_program.get();
        {
            std::unique_lock lk{programs_mutex};
            program_cache.emplace(params.hash, std::move(new_program));
        }
        return std::make_tuple(&program->info, module, program->modules[0].spec.fetch_shader_data,
                               perm_hash);
    }

    auto& program = it_pgm.value();
    if (!program->info_template) {
        // Programs loaded by the pipeline cache warm-up get their template on first use.
        std::unique_lock lk{programs_mutex};
        program->info_template = std::make_unique<Shader::Info>(program->info);
    }
    auto& info = program->info;
    info.pgm_base = params.Base(); // Needs to be actualized for inline cbuffer address fixup
    info.user_data = params.user_data;
    info.RefreshFlatBuf();
    auto spec = Shader::StageSpecialization(info, runtime_info, profile, binding);

    size_t perm_idx = program->modules.size();
    u64 perm_hash = HashCombine(params.hash, perm_idx);

    vk::ShaderModule module{};

    // bbport: consecutive draws of a program almost always use the same permutation.
    auto it = program->last_used < program->modules.size() &&
                      program->modules[program->last_used].spec == spec
                  ? program->modules.begin() + program->last_used
                  : std::ranges::find(program->modules, spec, &Program::Module::spec);
    if (it != program->modules.end()) {
        program->last_used = std::distance(program->modules.begin(), it);
    }
    if (it == program->modules.end()) {
        auto new_info = Shader::Info(hw_stage, sw_stage, params);
        Shader::StageSpecialization early_spec;
        if (const auto ready = FindEarly(params, runtime_info, binding, new_info, early_spec, nullptr)) {
            module = ready->module;
            AdoptEarly(ready, params.hash, perm_idx, binding);
        } else {
            new_info = Shader::Info(hw_stage, sw_stage, params);
            module = CompileModule(new_info, runtime_info, params.code, perm_idx, binding);
        }

        RegisterShaderMeta(info, spec.fetch_shader_data, spec, perm_hash, perm_idx);
        std::unique_lock lk{programs_mutex};
        program->AddPermut(module, std::move(spec));
    } else {
        info.AddBindings(binding);
        module = it->module;
        perm_idx = std::distance(program->modules.begin(), it);
        perm_hash = HashCombine(params.hash, perm_idx);
    }
    return std::make_tuple(&program->info, module,
                           program->modules[perm_idx].spec.fetch_shader_data, perm_hash);
}

std::optional<vk::ShaderModule> PipelineCache::ReplaceShader(vk::ShaderModule module,
                                                             std::span<const u32> spv_code) {
    std::optional<vk::ShaderModule> new_module{};
    for (const auto& [_, program] : program_cache) {
        for (auto& m : program->modules) {
            if (m.module == module) {
                const auto& d = instance.GetDevice();
                d.destroyShaderModule(m.module);
                m.module = CompileSPV(spv_code, d);
                new_module = m.module;
            }
        }
    }
    if (module_related_pipelines.contains(module)) {
        auto& pipeline_keys = module_related_pipelines[module];
        for (auto& key : pipeline_keys) {
            if (std::holds_alternative<GraphicsPipelineKey>(key)) {
                auto& graphics_key = std::get<GraphicsPipelineKey>(key);
                graphics_pipelines.erase(graphics_key);
            } else if (std::holds_alternative<ComputePipelineKey>(key)) {
                auto& compute_key = std::get<ComputePipelineKey>(key);
                compute_pipelines.erase(compute_key);
            }
        }
    }
    return new_module;
}

std::string PipelineCache::GetShaderName(Shader::HwStage stage, u64 hash,
                                         std::optional<size_t> perm) {
    if (perm) {
        return fmt::format("{}_{:#018x}_{}", stage, hash, *perm);
    }
    return fmt::format("{}_{:#018x}", stage, hash);
}

void PipelineCache::DumpShader(std::span<const u32> code, u64 hash, Shader::HwStage stage,
                               size_t perm_idx, std::string_view ext) {
    if (!EmulatorSettings.IsDumpShaders()) {
        return;
    }

    using namespace Common::FS;
    const auto dump_dir = GetUserPath(PathType::ShaderDir) / "dumps";
    if (!std::filesystem::exists(dump_dir)) {
        std::filesystem::create_directories(dump_dir);
    }
    const auto filename = fmt::format("{}.{}", GetShaderName(stage, hash, perm_idx), ext);
    const auto file = IOFile{dump_dir / filename, FileAccessMode::Create};
    file.WriteSpan(code);
}

std::optional<std::vector<u32>> PipelineCache::GetShaderPatch(u64 hash, Shader::HwStage stage,
                                                              size_t perm_idx,
                                                              std::string_view ext) {

    using namespace Common::FS;
    const auto patch_dir = GetUserPath(PathType::ShaderDir) / "patch";
    if (!std::filesystem::exists(patch_dir)) {
        std::filesystem::create_directories(patch_dir);
    }
    const auto filename = fmt::format("{}.{}", GetShaderName(stage, hash, perm_idx), ext);
    const auto filepath = patch_dir / filename;
    if (!std::filesystem::exists(filepath)) {
        return {};
    }
    const auto file = IOFile{patch_dir / filename, FileAccessMode::Read};
    std::vector<u32> code(file.GetSize() / sizeof(u32));
    file.Read(code);
    return code;
}
} // namespace Vulkan
