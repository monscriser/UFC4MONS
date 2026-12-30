// SPDX-License-Identifier: GPL-2.0-or-later

#include <algorithm>
#include <cstdlib>

#include "bbport_toggles.h"
#include "video_core/renderer_vulkan/vk_gpu_profiler.h"
#include "video_core/renderer_vulkan/vk_instance.h"
#include "video_core/renderer_vulkan/vk_scheduler.h"

namespace Vulkan {

void GpuProfiler::Init(const Instance& instance, Scheduler& scheduler) {
    const char* env = std::getenv("BB_GPU_PROFILE");
    if (!env || env[0] < '1' || env[0] > '4' || instance_ptr) {
        return;
    }
    per_shader = env[0] == '2';
    instance_ptr = new GpuProfiler(instance, scheduler);
    instance_ptr->rotate = env[0] >= '3';
    instance_ptr->rest = std::chrono::seconds(env[0] == '4' ? 55 : 5);
    instance_ptr->paused = instance_ptr->rotate;
}

GpuProfiler::GpuProfiler(const Instance& instance, Scheduler& scheduler_)
    : device{instance.GetDevice()}, scheduler{scheduler_} {
    const vk::QueryPoolCreateInfo info = {
        .queryType = vk::QueryType::eTimestamp,
        .queryCount = NumSlices * SliceQueries,
    };
    pool = Check<"create timestamp query pool">(device.createQueryPoolUnique(info));
    device.resetQueryPool(*pool, 0, NumSlices * SliceQueries);
    period_ns = instance.GetPhysicalDevice().getProperties().limits.timestampPeriod;
    for (auto& k : keys) {
        k.reserve(SliceQueries);
    }
    std::printf("GPU profile: on (timestamp period %.2f ns)\n", period_ns);
}

void GpuProfiler::WriteTimestamp(u64 key) {
    if (paused) {
        return;
    }
    if (used[slice] + 1 >= SliceQueries) {
        return; // the frame's slice is full: the rest of the frame goes to the last label
    }
    // Outside render passes: radv_CmdWriteTimestamp2 crashed inside some. Marks sit where a
    // pass, dispatch or submission ends anyway.
    scheduler.EndRendering();
    const u32 query = slice * SliceQueries + used[slice]++;
    keys[slice].push_back(key);
    current = key;
    scheduler.Record([pool = *pool, query](vk::CommandBuffer cmdbuf) {
        cmdbuf.writeTimestamp2(vk::PipelineStageFlagBits2::eAllCommands, pool, query);
    });
}

void GpuProfiler::BeginFrame() {
    // Close the frame: one more timestamp without a label.
    if (used[slice] > 0 && used[slice] < SliceQueries) {
        scheduler.EndRendering();
        const u32 query = slice * SliceQueries + used[slice]++;
        scheduler.Record([pool = *pool, query](vk::CommandBuffer cmdbuf) {
            cmdbuf.writeTimestamp2(vk::PipelineStageFlagBits2::eAllCommands, pool, query);
        });
        pending[slice] = true;
    }
    slice = (slice + 1) % NumSlices;
    // The oldest slice: its frame was submitted four frames ago.
    if (pending[slice]) {
        Collect(slice);
    }
    if (used[slice]) {
        device.resetQueryPool(*pool, slice * SliceQueries, used[slice]);
    }
    used[slice] = 0;
    keys[slice].clear();
    pending[slice] = false;
    Print();
}

void GpuProfiler::Collect(u32 which) {
    const u32 count = used[which];
    std::vector<u64> stamps(count);
    // Four frames on this is complete unless the GPU lags that far: then wait for it.
    const auto result = device.getQueryPoolResults(
        *pool, which * SliceQueries, count, count * sizeof(u64), stamps.data(), sizeof(u64),
        vk::QueryResultFlagBits::e64 | vk::QueryResultFlagBits::eWait);
    if (result != vk::Result::eSuccess) {
        return;
    }
    if (stale > 0) {
        --stale;
        return;
    }
    // ufc4mons: a frame the GPU took long over (a hitch) is lost in the 5 s average: its own lines.
    if (count > 1 && double(stamps[count - 1] - stamps[0]) * period_ns / 1e6 > 40.0) {
        std::vector<std::pair<double, u32>> longest;
        for (u32 i = 0; i + 1 < count; ++i) {
            longest.emplace_back(double(stamps[i + 1] - stamps[i]) * period_ns / 1e6, i);
        }
        std::ranges::sort(longest, std::greater{});
        std::printf("GPU profile: long frame, %.1f ms over %u segments\n",
                    double(stamps[count - 1] - stamps[0]) * period_ns / 1e6, count - 1);
        std::unordered_map<u64, Total> labels;
        std::unordered_map<std::string, Total> kinds; // by the label's first word
        for (const auto& [ms, i] : longest) {
            const auto& name = described[keys[which][i]];
            for (Total* total : {&labels[keys[which][i]], &kinds[name.substr(0, name.find(' '))]}) {
                total->ms += ms;
                ++total->segments;
            }
        }
        for (const auto& [kind, total] : kinds) {
            std::printf("  long kind: %7.2f ms %5llu x %s\n", total.ms,
                        static_cast<unsigned long long>(total.segments), kind.c_str());
        }
        std::vector<std::pair<double, u64>> by_label;
        for (const auto& [key, total] : labels) {
            by_label.emplace_back(total.ms, key);
        }
        std::ranges::sort(by_label, std::greater{});
        for (u32 n = 0; n < std::min<u32>(by_label.size(), 14); ++n) {
            std::printf("  long sum: %7.2f ms %5llu x %s\n", by_label[n].first,
                        static_cast<unsigned long long>(labels[by_label[n].second].segments),
                        described[by_label[n].second].c_str());
        }
        for (u32 n = 0; n < std::min<u32>(longest.size(), 12); ++n) {
            const auto [ms, i] = longest[n];
            std::printf("  long: %7.2f ms at %7.2f  %s\n", ms,
                        double(stamps[i] - stamps[0]) * period_ns / 1e6,
                        described[keys[which][i]].c_str());
        }
    }
    for (u32 i = 0; i + 1 < count; ++i) {
        const double ms = double(stamps[i + 1] - stamps[i]) * period_ns / 1e6;
        auto& total = totals[keys[which][i]];
        total.ms += ms;
        ++total.segments;
    }
    ++frames;
}

void GpuProfiler::Print() {
    const auto now = std::chrono::steady_clock::now();
    if (now - window < (paused ? rest : std::chrono::seconds(5)) || (frames == 0 && !paused)) {
        return;
    }
    window = now;
    if (paused) {
        NextPhase();
        return;
    }
    std::vector<std::pair<u64, Total>> sorted(totals.begin(), totals.end());
    std::ranges::sort(sorted, [](const auto& a, const auto& b) { return a.second.ms > b.second.ms; });
    double sum = 0;
    for (const auto& [key, total] : sorted) {
        sum += total.ms;
    }
    std::printf("GPU profile: %.2f ms/frame over %llu frames, %zu labels\n", sum / frames,
                static_cast<unsigned long long>(frames), sorted.size());
    for (size_t i = 0; i < std::min<size_t>(sorted.size(), per_shader ? 80 : 30); ++i) {
        const auto& [key, total] = sorted[i];
        std::printf("  %6.3f ms/frame %5.1f/frame  %s\n", total.ms / frames,
                    double(total.segments) / frames, described[key].c_str());
    }
    totals.clear();
    frames = 0;
    if (rotate) {
        NextPhase();
    }
}

void GpuProfiler::NextPhase() {
    // off -> passes -> shaders -> off (BB_GPU_PROFILE=4: off -> passes -> off)
    if (paused) {
        paused = false;
        per_shader = false;
    } else if (!per_shader && rest == std::chrono::seconds(5)) {
        per_shader = true;
    } else {
        paused = true;
        per_shader = false;
    }
    stale = u32(std::ranges::count(pending, true));
    std::printf("GPU profile: phase %s from frame %u\n",
                paused ? "off" : (per_shader ? "shaders" : "passes"),
                BbStats::frame_number.load(std::memory_order_relaxed));
}

} // namespace Vulkan
