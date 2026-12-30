// SPDX-License-Identifier: GPL-2.0-or-later
// Session recorder (Linux): what the machine and the game's threads did, beside the runtime's own
// frames.csv and runtime.log. It runs in the launcher at the lowest priority and stays far below 1% of the
// CPU; it never stops the game (no smaps: that would hold the game's memory map lock).
//   info.txt      machine, memory, power limits and clock tables, once
//   system.csv    1/s: CPU, GPU, clocks, temperatures, power, battery, memory, disk
//   gpu_metrics.csv  1/s: the driver's raw table (per-core power and clocks, throttling)
//   threads.csv   every 2 s: per thread, CPU in user and kernel mode, time waiting for a core, sleeps
//   samples.bin   100/s of each thread's CPU time: where it runs {float t; u32 tid; u64 address}
//   stacks.csv    the same with callers, summed; maps.txt says which module an address is in
// Times count from CLOCK_MONOTONIC zero (info.txt); runtime.log says where frames.csv starts.
#pragma once
#ifndef _WIN32

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include <dirent.h>
#include <linux/perf_event.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <sys/utsname.h>
#include <unistd.h>

namespace ufc4mons {

class SessionRecorder {
    using Path = std::filesystem::path;

public:
    void Start(const Path& run_dir, pid_t game) {
        dir = run_dir;
        pid = game;
        worker = std::thread([this] { Run(); });
    }
    void Stop() {
        stop = true;
        if (worker.joinable()) worker.join();
    }
    ~SessionRecorder() { Stop(); }

private:
    static double Now() {
        timespec t{};
        clock_gettime(CLOCK_MONOTONIC, &t);
        return double(t.tv_sec) + double(t.tv_nsec) / 1e9;
    }
    static std::string Text(const Path& p) {
        std::ifstream f(p, std::ios::binary);
        std::string s((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        while (!s.empty() && (s.back() == '\n' || s.back() == ' ')) s.pop_back();
        return s;
    }
    /// A number from a one-line file, times `scale`; empty where there is none (the column stays empty).
    static std::string Number(const Path& p, double scale = 1.0) {
        const std::string s = Text(p);
        if (s.empty() || (!std::isdigit(static_cast<unsigned char>(s[0])) && s[0] != '-')) return {};
        char out[32];
        std::snprintf(out, sizeof(out), "%.4g", std::strtod(s.c_str(), nullptr) * scale);
        return scale == 1.0 ? s : out;
    }
    static double Field(const std::string& text, const char* key) {
        const auto at = text.find(key);
        return at == std::string::npos ? 0.0 : std::strtod(text.c_str() + at + std::strlen(key), nullptr);
    }
    /// The active line of a clock table ("1: 800Mhz *").
    static std::string ActiveClock(const Path& p) {
        std::istringstream in(Text(p));
        for (std::string line; std::getline(in, line);) {
            if (line.find('*') == std::string::npos) continue;
            const auto colon = line.find(':');
            return colon == std::string::npos ? "" : std::to_string(std::atoi(line.c_str() + colon + 1));
        }
        return {};
    }

    void FindDevices() {
        std::error_code ec;
        for (const auto& e : std::filesystem::directory_iterator("/sys/class/drm", ec)) {
            const std::string name = e.path().filename().string();
            if (name.rfind("card", 0) == 0 && name.find('-') == std::string::npos &&
                std::filesystem::exists(e.path() / "device/gpu_busy_percent", ec)) gpu = e.path() / "device";
        }
        for (const auto& e : std::filesystem::directory_iterator("/sys/class/hwmon", ec)) {
            const std::string name = Text(e.path() / "name");
            if (name == "amdgpu") gpu_hwmon = e.path();
            else if (name == "k10temp" || name == "coretemp") cpu_hwmon = e.path();
            else if (name == "asus") fan_hwmon = e.path();
        }
        for (const auto& e : std::filesystem::directory_iterator("/sys/class/power_supply", ec))
            if (e.path().filename().string().rfind("BAT", 0) == 0) battery = e.path();
    }

    void WriteInfo() {
        std::ofstream out(dir / "info.txt", std::ios::trunc);
        utsname un{};
        uname(&un);
        char date[40];
        const std::time_t now = std::time(nullptr);
        std::strftime(date, sizeof(date), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
        out << "started: " << date << "\nmonotonic: " << std::fixed << t0 << "\nkernel: " << un.release << ' '
            << un.version << "\n";
        const auto lines = [&](const char* file, std::initializer_list<const char*> keys) {
            for (const char* key : keys) {
                std::ifstream f(file);
                for (std::string line; std::getline(f, line);)
                    if (line.rfind(key, 0) == 0) { out << line << "\n"; break; }
            }
        };
        lines("/etc/os-release", {"PRETTY_NAME", "VERSION_ID"});
        lines("/proc/cpuinfo", {"model name"});
        lines("/proc/meminfo", {"MemTotal", "SwapTotal"});
        out << "logical cpus: " << sysconf(_SC_NPROCESSORS_ONLN) << "\n";
        for (const char* name : {"SteamOS", "SteamGamepadUI", "XDG_SESSION_TYPE", "XDG_CURRENT_DESKTOP", "DISPLAY",
                                 "WAYLAND_DISPLAY", "GAMESCOPE_WAYLAND_DISPLAY", "SDL_VIDEO_DRIVER", "ENABLE_GAMESCOPE_WSI",
                                 "LD_PRELOAD", "RADV_PERFTEST", "RADV_DEBUG", "MESA_SHADER_CACHE_MAX_SIZE"})
            if (const char* value = std::getenv(name)) out << "env " << name << "=" << value << "\n";
        const Path cpu = "/sys/devices/system/cpu";
        for (const Path& p : {Path("/sys/firmware/acpi/platform_profile"), cpu / "cpu0/cpufreq/scaling_driver",
                              cpu / "cpu0/cpufreq/scaling_governor", cpu / "cpu0/cpufreq/energy_performance_preference",
                              cpu / "cpu0/cpufreq/cpuinfo_max_freq", cpu / "cpufreq/boost", cpu / "smt/active",
                              Path("/sys/kernel/mm/transparent_hugepage/enabled"), Path("/sys/kernel/mm/transparent_hugepage/shmem_enabled"),
                              Path("/proc/sys/vm/swappiness"), Path("/proc/sys/vm/unprivileged_userfaultfd"),
                              Path("/proc/sys/kernel/perf_event_paranoid"), Path("/proc/sys/kernel/split_lock_mitigate"),
                              gpu / "power_dpm_force_performance_level", gpu / "pp_dpm_sclk", gpu / "pp_dpm_mclk",
                              gpu / "pp_dpm_fclk", gpu / "pp_dpm_socclk", gpu / "pp_power_profile_mode",
                              gpu / "mem_info_vram_total", gpu / "mem_info_gtt_total", gpu / "current_link_width",
                              gpu_hwmon / "power1_cap", gpu_hwmon / "power1_cap_max", battery / "status"})
            if (const std::string s = Text(p); !s.empty())
                out << p.string() << (s.find('\n') == std::string::npos ? ": " : ":\n") << s << "\n";
    }

    void System(double t, std::FILE* csv, std::FILE* metrics) {
        // The game: CPU ticks, memory, page faults, disk
        const Path proc = "/proc/" + std::to_string(pid);
        const std::string stat = Text(proc / "stat"), status = Text(proc / "status"), io = Text(proc / "io");
        const std::string mem = Text("/proc/meminfo");
        std::array<double, 14> v{}; // fields 10.. after the name: 7 minflt, 9 majflt, 11 utime, 12 stime
        if (const auto at = stat.rfind(')'); at != std::string::npos) {
            std::istringstream in(stat.substr(at + 1));
            std::string state;
            in >> state;
            for (double& x : v) in >> x;
        }
        std::istringstream all(Text("/proc/stat"));
        std::string cpu_name;
        std::array<double, 8> c{};
        all >> cpu_name;
        for (double& x : c) all >> x;
        double busy = 0, total = 0;
        for (size_t i = 0; i < c.size(); ++i) { total += c[i]; busy += i == 3 || i == 4 ? 0 : c[i]; }
        const double read_mb = Field(io, "\nread_bytes:") / 1e6, write_mb = Field(io, "\nwrite_bytes:") / 1e6;
        double mhz = 0, mhz_max = 0;
        const long cores = sysconf(_SC_NPROCESSORS_ONLN);
        for (long i = 0; i < cores; ++i) {
            const double f = std::atof(Text("/sys/devices/system/cpu/cpu" + std::to_string(i) + "/cpufreq/scaling_cur_freq").c_str()) / 1000;
            mhz += f / double(cores);
            mhz_max = std::max(mhz_max, f);
        }
        const double dt = std::max(0.001, t - last_t), hz = double(sysconf(_SC_CLK_TCK));
        const std::array<double, 7> now{v[10], v[11], busy, total, v[8], read_mb, write_mb};
        if (last_t > 0) {
            const auto d = [&](size_t i) { return now[i] - last[i]; };
            std::string power = Number(gpu_hwmon / "power1_average", 1e-6);
            if (power.empty()) power = Number(gpu_hwmon / "power1_input", 1e-6);
            const double amps = std::atof(Text(battery / "current_now").c_str()) / 1e6, volts = std::atof(Text(battery / "voltage_now").c_str()) / 1e6;
            const double watts = amps > 0 ? amps * volts : std::atof(Text(battery / "power_now").c_str()) / 1e6;
            std::string fan = Number(fan_hwmon / "fan1_input");
            if (fan.empty()) fan = Number(gpu_hwmon / "fan1_input");
            std::fprintf(csv, "%.3f,%.1f,%.1f,%.1f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.1f,%.2f,%.2f,%.0f,%.0f,"
                              "%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%.2f,%s,%s,%s,%.0f\n",
                         t, d(0) / hz / dt * 100, d(1) / hz / dt * 100, d(3) > 0 ? d(2) / d(3) * 100 : 0.0,
                         Field(status, "VmRSS:") / 1024, Field(status, "RssAnon:") / 1024, Field(status, "RssShmem:") / 1024,
                         Field(status, "VmSwap:") / 1024, Field(mem, "MemAvailable:") / 1024, Field(mem, "SwapFree:") / 1024,
                         Field(mem, "\nCached:") / 1024, d(4) / dt, d(5) / dt, d(6) / dt, mhz, mhz_max,
                         Number(gpu / "gpu_busy_percent").c_str(), Number(gpu_hwmon / "freq1_input", 1e-6).c_str(),
                         ActiveClock(gpu / "pp_dpm_mclk").c_str(), ActiveClock(gpu / "pp_dpm_fclk").c_str(),
                         Number(gpu / "mem_info_vram_used", 1.0 / 1048576).c_str(), Number(gpu / "mem_info_gtt_used", 1.0 / 1048576).c_str(),
                         Number(gpu_hwmon / "temp1_input", 1e-3).c_str(), Number(cpu_hwmon / "temp1_input", 1e-3).c_str(),
                         power.c_str(), Number(gpu_hwmon / "power1_cap", 1e-6).c_str(), watts,
                         Text(battery / "capacity").c_str(), Text(battery / "status").c_str(), fan.c_str(),
                         Field(status, "Threads:"));
            std::fflush(csv);
        }
        last = now;
        last_t = t;
        if (const std::string table = Text(gpu / "gpu_metrics"); !table.empty()) {
            std::fprintf(metrics, "%.3f,", t);
            for (const unsigned char byte : table) std::fprintf(metrics, "%02x", byte);
            std::fputc('\n', metrics);
        }
    }

    struct Thread {
        std::string name;
        double user = 0, kernel = 0, wait = 0, sleeps = 0, preempted = 0;
        int fd = -1;
        perf_event_mmap_page* ring = nullptr;
        bool seen = false;
    };
    static constexpr size_t RingBytes = 16384;

    void OpenSampler(pid_t tid, Thread& th) {
        if (sampler_failed) return;
        perf_event_attr a{};
        a.size = sizeof(a);
        a.type = PERF_TYPE_SOFTWARE;
        a.config = PERF_COUNT_SW_TASK_CLOCK;
        a.sample_period = 10'000'000; // 10 ms of the thread's own CPU time
        a.sample_type = PERF_SAMPLE_TIME | PERF_SAMPLE_CALLCHAIN;
        a.sample_max_stack = 6;
        a.exclude_kernel = a.exclude_hv = a.exclude_callchain_kernel = 1;
        a.use_clockid = 1;
        a.clockid = CLOCK_MONOTONIC;
        th.fd = int(syscall(SYS_perf_event_open, &a, tid, -1, -1, PERF_FLAG_FD_CLOEXEC));
        if (th.fd < 0) {
            if (errno != ESRCH) { // not allowed here: say so once and record the rest
                sampler_failed = true;
                std::ofstream(dir / "info.txt", std::ios::app) << "cpu samples: " << std::strerror(errno) << "\n";
            }
            return;
        }
        void* map = mmap(nullptr, 4096 + RingBytes, PROT_READ | PROT_WRITE, MAP_SHARED, th.fd, 0);
        if (map == MAP_FAILED) { close(th.fd); th.fd = -1; return; }
        th.ring = static_cast<perf_event_mmap_page*>(map);
    }
    void CloseSampler(pid_t tid, Thread& th) {
        if (!th.ring) return;
        Drain(tid, th);
        munmap(th.ring, 4096 + RingBytes);
        close(th.fd);
        th.ring = nullptr;
    }
    void Drain(pid_t tid, Thread& th) {
        if (!th.ring) return;
        const uint64_t head = __atomic_load_n(&th.ring->data_head, __ATOMIC_ACQUIRE);
        uint64_t tail = th.ring->data_tail;
        const char* data = reinterpret_cast<const char*>(th.ring) + 4096;
        const auto word = [&](uint64_t at) { uint64_t x; std::memcpy(&x, data + at % RingBytes, 8); return x; }; // records are 8-byte aligned
        while (tail < head) {
            const uint64_t h = word(tail);
            const uint32_t type = uint32_t(h), size = uint32_t(h >> 48);
            if (size < 8) break;
            if (type == PERF_RECORD_SAMPLE) {
                const uint64_t when = word(tail + 8), count = word(tail + 16);
                std::array<uint64_t, 5> stack{};
                size_t n = 0;
                for (uint64_t i = 0; i < count && n < stack.size() && 24 + i * 8 < size; ++i) {
                    const uint64_t ip = word(tail + 24 + i * 8);
                    if (ip < PERF_CONTEXT_MAX) stack[n++] = ip; // not a context marker
                }
                if (n) {
                    struct __attribute__((packed)) { float t; uint32_t tid; uint64_t ip; } s{float(double(when) / 1e9 - t0), uint32_t(tid), stack[0]};
                    std::fwrite(&s, sizeof(s), 1, samples);
                    ++sample_count;
                    if (stacks.size() < 200000 || stacks.contains({th.name, stack})) ++stacks[{th.name, stack}];
                }
            } else if (type == PERF_RECORD_LOST) {
                lost += word(tail + 16);
            }
            tail += size;
        }
        __atomic_store_n(&th.ring->data_tail, tail, __ATOMIC_RELEASE);
    }

    void Threads(double t, std::FILE* csv) {
        const std::string base = "/proc/" + std::to_string(pid) + "/task";
        DIR* d = opendir(base.c_str());
        if (!d) return;
        for (auto& [tid, th] : threads) th.seen = false;
        const double dt = std::max(0.001, t - threads_t), hz = double(sysconf(_SC_CLK_TCK));
        while (const dirent* e = readdir(d)) {
            const pid_t tid = std::atoi(e->d_name);
            if (tid <= 0) continue;
            const std::string at = base + "/" + e->d_name, stat = Text(at + "/stat"), status = Text(at + "/status");
            const auto open = stat.find('('), close_at = stat.rfind(')');
            if (open == std::string::npos || close_at == std::string::npos) continue;
            auto [it, added] = threads.try_emplace(tid);
            Thread& th = it->second;
            th.seen = true;
            std::istringstream in(stat.substr(close_at + 4));
            double x = 0, user = 0, kernel = 0;
            for (int i = 0; i < 12; ++i) { in >> x; if (i == 10) user = x; if (i == 11) kernel = x; }
            double ran = 0, wait = 0;
            std::istringstream(Text(at + "/schedstat")) >> ran >> wait;
            const double sleeps = Field(status, "\nvoluntary_ctxt_switches:"), preempted = Field(status, "nonvoluntary_ctxt_switches:");
            th.name = stat.substr(open + 1, close_at - open - 1); // named after it started
            std::replace(th.name.begin(), th.name.end(), '"', '\'');
            if (added) OpenSampler(tid, th);
            else if (user + kernel > th.user + th.kernel || wait > th.wait)
                std::fprintf(csv, "%.3f,%d,\"%s\",%.1f,%.1f,%.1f,%.0f,%.0f\n", t, tid, th.name.c_str(), (user - th.user) / hz / dt * 100,
                             (kernel - th.kernel) / hz / dt * 100, (wait - th.wait) / 1e7 / dt, (sleeps - th.sleeps) / dt,
                             (preempted - th.preempted) / dt);
            th.user = user; th.kernel = kernel; th.wait = wait; th.sleeps = sleeps; th.preempted = preempted;
        }
        closedir(d);
        std::fflush(csv);
        threads_t = t;
        for (auto it = threads.begin(); it != threads.end();) {
            if (it->second.seen) { ++it; continue; }
            CloseSampler(it->first, it->second);
            it = threads.erase(it);
        }
    }

    void WriteStacks() {
        std::FILE* f = std::fopen((dir / "stacks.csv").c_str(), "w");
        if (!f) return;
        std::fputs("thread,samples,address,caller1,caller2,caller3,caller4\n", f);
        for (const auto& [key, n] : stacks) {
            std::fprintf(f, "\"%s\",%u", key.first.c_str(), n);
            for (const uint64_t ip : key.second) std::fprintf(f, ",%llx", static_cast<unsigned long long>(ip));
            std::fputc('\n', f);
        }
        std::fclose(f);
    }

    void Run() {
        setpriority(PRIO_PROCESS, 0, 19); // this thread only
        t0 = Now();
        FindDevices();
        WriteInfo();
        const auto create = [&](const char* name, const char* header) {
            std::FILE* f = std::fopen((dir / name).c_str(), "wb");
            if (f && *header) std::fprintf(f, "%s\n", header);
            return f;
        };
        std::FILE* sys = create("system.csv", "t_s,game_user_pct,game_kernel_pct,all_cpu_pct,rss_mb,anon_mb,shared_mb,game_swap_mb,"
                                              "ram_free_mb,swap_free_mb,file_cache_mb,major_faults_s,read_mb_s,write_mb_s,cpu_mhz_avg,"
                                              "cpu_mhz_max,gpu_busy_pct,gpu_mhz,mclk_mhz,fclk_mhz,vram_mb,gtt_mb,gpu_c,cpu_c,power_w,"
                                              "limit_w,battery_w,battery_pct,battery,fan_rpm,threads");
        std::FILE* metrics = create("gpu_metrics.csv", "t_s,table");
        std::FILE* th = create("threads.csv", "t_s,tid,name,user_pct,kernel_pct,core_wait_pct,sleeps_s,preempted_s");
        samples = create("samples.bin", "");
        if (sys && metrics && th && samples) {
            for (unsigned tick = 0; !stop; ++tick) {
                const double t = Now() - t0;
                System(t, sys, metrics);
                if (tick % 2 == 0) Threads(t, th);
                for (auto& [tid, one] : threads) Drain(tid, one);
                // At the start (a crash there), once the game is up, then every 10 minutes.
                if (tick == 1 || tick == 45 || tick % 600 == 599) {
                    if (const std::string maps = Text("/proc/" + std::to_string(pid) + "/maps"); !maps.empty())
                        std::ofstream(dir / "maps.txt", std::ios::trunc) << maps << "\n";
                    WriteStacks();
                    std::fflush(samples);
                    std::fflush(metrics);
                }
                for (int i = 0; i < 10 && !stop; ++i) usleep(100000);
            }
        }
        for (auto& [tid, one] : threads) CloseSampler(tid, one);
        WriteStacks();
        rusage own{};
        getrusage(RUSAGE_THREAD, &own);
        const double cpu = double(own.ru_utime.tv_sec + own.ru_stime.tv_sec) + double(own.ru_utime.tv_usec + own.ru_stime.tv_usec) / 1e6;
        std::ofstream(dir / "info.txt", std::ios::app) << "samples: " << sample_count << ", lost " << lost << "\nrecorder: "
                                                       << cpu / std::max(1.0, Now() - t0) * 100 << "% of one core\n";
        for (std::FILE* f : {sys, metrics, th, samples}) if (f) std::fclose(f);
    }

    Path dir, gpu, gpu_hwmon, cpu_hwmon, fan_hwmon, battery;
    pid_t pid = 0;
    std::thread worker;
    std::atomic<bool> stop{false};
    double t0 = 0, last_t = 0, threads_t = 0;
    std::array<double, 7> last{};
    std::map<pid_t, Thread> threads;
    std::map<std::pair<std::string, std::array<uint64_t, 5>>, unsigned> stacks;
    std::FILE* samples = nullptr;
    uint64_t sample_count = 0, lost = 0;
    bool sampler_failed = false;
};

} // namespace ufc4mons
#endif
