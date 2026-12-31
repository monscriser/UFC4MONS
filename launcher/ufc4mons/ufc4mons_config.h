// SPDX-License-Identifier: GPL-2.0-or-later
// UFC4MONS External Launcher — configuration, game validation, runtime launch & Ally telemetry.
#pragma once

#include "ufc4mons_i18n.h"
#include "ufc4mons_steam.h"

#include <cctype>
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <unistd.h>
#include "ufc4mons_measure.h"
#endif

namespace ufc4mons {

namespace fs = std::filesystem;

enum class MeasurePreset : int {
    Off = 0,
    B1_Opt = 1,
    A_Control = 2,
    B2_Prep4 = 3,
    B2_Prep0 = 4,
    C30_Timing = 5,
    D720_Diag = 6,
    B3_EarlyZ = 7,
    Play = 8, ///< the player's own settings, only recorded
};

struct Config {
    int schema_version = 3;
    int language = kLangAuto; // Language in ufc4mons_i18n.h
    std::string game_dir;
    std::string player_name; // shown by the game; empty: Player 1
    std::string runtime_path; // optional override; auto-detected beside launcher if empty

    // Graphics (1080p native High, FG off by default)
    int internal_width = 1920;
    int internal_height = 1080;
    bool fullscreen = true;
    int fps_limit = 0; // 0 = uncapped, 30 = fallback, 60
    // Effects of the game (src/ufc4_graphics.c); on: as the game draws them.
    bool shadows = true;
    bool crowd = true;
    bool bloom = true;
    bool motion_blur = true;
    bool film_grain = true;
    bool vignette = true;

    // Performance (validated C1.2 / C2 / D1 optimizations)
    bool write_step = true;
    bool write_window = true;
    int write_window_max_bytes = 256; // Proven safe threshold (5/5 runs zero crash)
    bool timer_sleep = true;          // BB_TIMER_SLEEP=1 (cgodoi 00ec5f26)
    int timer_spin_us = 0;            // 0 us on handheld APU saves TDP watts for RDNA3 GPU
    bool guest_mxcsr = true;          // BB_GUEST_MXCSR=1 (cgodoi 96cb18d0)
    bool bp5240_first_page = true;    // BB_BP5240=1 (GNSB 321fb39d / shadPS4 #5240)
    bool depth_as_color_reuse = true; // !BB_DEPTH_COLOR_ALWAYS (cgodoi 4ee1acf1)
    bool readback_linear_s = true;    // BB_READBACK_LINEAR_ONLY=s (GNSB PR #41; false = 'a' for Career compat)
    bool deferred_readback = true;    // BB_DEFERRED_READBACK=1 (GNSB UFC-91)
    bool driver_pipeline_cache = true;// BB_DRIVER_PIPELINE_CACHE=1 (GNSB UFC-90)
    bool parallel_warmup = true;      // BB_PARALLEL_WARMUP=1 (GNSB UFC-90)
    bool radv_dcc_opt = true;         // BB_RADV_DCC_OPT=1 + RADV_PERFTEST=dccmsaa (+6.3% 1% low, -1.32 ms P99)
    int scene_1080p = 1;              // the 3D scene: 0 1600x900 (base PS4), 1 1920x1080 (BB_NEO=1), 2 2560x1440, 3 3840x2160, 4 1280x720, 5 960x540
    bool fused_mad = true;            // BB_FUSED_MAD=1: one instruction per GCN mad in pixel/compute shaders
    bool wave32_gfx = false;          // BB_WAVE32_GFX=1 (RDNA3 opt-in, best P99)
    bool early_z_5264 = false;        // BB_BP5264=1 (shadPS4 #5264 opt-in)
    int prep_workers = 2;             // 240s Ally 20W record: 7.42 us/draw, 42.09 1% low, 97.7% GPU

    bool dlc_unlock = false;          // UFC4_ROSTER_UNLOCK + UFC4_VANITY_UNLOCK: skips the ownership checks

    bool skip_intro = false;          // UFC4_SKIP_INTRO + BB_SKIP_MOVIES: the game's opening video
    bool skip_entrance = false;       // UFC4_SKIP_ENTRANCE: the fighters' entrance before a fight

    // Audio & Controller
    bool vibration = true;
    bool xbox_buttons = true;         // UFC4_BUTTONS: Xbox button pictures in the game
    bool mouse_sticks = true;         // UFC4_MOUSE_STICKS: left/right button held: the mouse is that stick
    bool trophy_sound = true;         // UFC4_TROPHY_SOUND

    // Records of each session (frame times, processor, GPU). Off, but on in a package made to measure
    // (its data folder has a file measurement-build); each kind of package has its own choice.
    bool measurement_mode = false;
    int measure_preset = static_cast<int>(MeasurePreset::Play);
    std::string tdp_label = "25W";
};

inline std::string AutoDetectGameDir() {
    std::error_code ec;
    auto check_cand = [&](const fs::path& p) -> bool {
        return !p.empty() && fs::exists(p / "eboot.bin", ec);
    };
    if (const char* env_g = std::getenv("UFC4_GAME"); env_g && *env_g) {
        if (check_cand(env_g)) return env_g;
    }
    std::vector<fs::path> roots;
    if (const char* appimg = std::getenv("APPIMAGE"); appimg && *appimg) {
        roots.push_back(fs::path(appimg).parent_path());
    }
#ifndef _WIN32
    if (const char* home = std::getenv("HOME"); home && *home) {
        roots.push_back(fs::path(home) / "Games" / "UFC4");
        roots.push_back(fs::path(home) / "Games");
        roots.push_back(fs::path(home) / "UFC4");
        roots.push_back(fs::path(home) / "Desktop");
        roots.push_back(fs::path(home) / "Downloads");
    }
#else
    char self[32768];
    if (const DWORD n = GetModuleFileNameA(nullptr, self, sizeof(self)); n > 0 && n < sizeof(self)) {
        roots.push_back(fs::path(self).parent_path());
        roots.push_back(fs::path(self).parent_path().parent_path());
    }
#endif
    for (const auto& r : roots) {
        for (const char* sub : {"", "CUSA14209", "CUSA14204", "UFC4/CUSA14209", "UFC4/CUSA14204"}) {
            fs::path cand = (*sub) ? (r / sub) : r;
            if (check_cand(cand)) return cand.string();
        }
    }
    return {};
}

/// Started by RecompLauncher (recomplauncher.json, docs/RECOMPLAUNCHER.md): it installs, updates and moves the
/// game as one folder, so everything written goes to the folder it names and nothing here updates itself.
inline bool Managed() {
    const char* on = std::getenv("RECOMPLAUNCHER");
    return on && std::strcmp(on, "1") == 0;
}

/// --game DIR: this folder instead of the saved one, for as long as the launcher runs.
inline std::string& GameDirOverride() {
    static std::string dir;
    return dir;
}

inline fs::path WritableBaseDir() {
    if (const char* data = std::getenv("RECOMPLAUNCHER_DATA"); data && *data) return fs::path(data);
#ifdef _WIN32
    if (const char* appdata = std::getenv("LOCALAPPDATA"); appdata && *appdata) {
        return fs::path(appdata) / "UFC4MONS";
    }
    return fs::current_path() / "UFC4MONS_data";
#else
    if (const char* xdg = std::getenv("XDG_DATA_HOME"); xdg && *xdg) {
        return fs::path(xdg) / "UFC4MONS";
    }
    if (const char* home = std::getenv("HOME"); home && *home) {
        return fs::path(home) / ".local" / "share" / "UFC4MONS";
    }
    return fs::path("/tmp/UFC4MONS");
#endif
}

inline fs::path ConfigFilePath() {
    return WritableBaseDir() / "ufc4mons_config.ini";
}

/// Settings the game reads itself (BB_CONFIG, gpu/shim/bbport_settings.cpp).
inline fs::path GameSettingsPath() {
    return WritableBaseDir() / "ufc4.ini";
}

/// Options kept only in the game's settings file: "aniso16" (forced filtering, 2 to 16 times; 0: the game's own; 1, older: 16) and "antialiasing"
/// (BbSettings::AntiAliasing: 0 MSAA 4x, 1 MSAA 2x, 2 SMAA, 3 FXAA, 4 off).
inline int ReadGameSetting(const std::string& key, int fallback = 0) {
    std::ifstream f(GameSettingsPath());
    std::string line;
    int value = fallback;
    while (std::getline(f, line)) {
        if (line.rfind(key + "=", 0) == 0) {
            value = std::atoi(line.c_str() + key.size() + 1);
        }
    }
    return value;
}

inline bool WriteGameText(const std::string& key, const std::string& value) {
    const fs::path path = GameSettingsPath();
    std::string out, line;
    {
        std::ifstream f(path);
        while (std::getline(f, line)) {
            if (line.rfind(key + "=", 0) != 0) {
                out += line + "\n";
            }
        }
    }
    out += key + "=" + value + "\n";
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    const fs::path tmp = path.string() + ".launcher.tmp";
    {
        std::ofstream f(tmp, std::ios::trunc);
        f << out;
        f.flush();
        if (!f) {
            return false;
        }
    }
    fs::rename(tmp, path, ec);
    return !ec;
}

inline bool WriteGameSetting(const std::string& key, int value) {
    return WriteGameText(key, std::to_string(value));
}

/// The same file, a text value ("port.2": the GUID of player 2's controller; empty: none).
inline std::string ReadGameText(const std::string& key) {
    std::ifstream f(GameSettingsPath());
    std::string line, value;
    while (std::getline(f, line)) {
        if (line.rfind(key + "=", 0) == 0) {
            value = line.substr(key.size() + 1);
        }
    }
    return value;
}

inline constexpr int kAntiAliasingCount = 5;
inline constexpr int kAntiAliasingDefault = 2; // SMAA, as in BbSettings

inline fs::path ResolveSupportRoot(const fs::path& exe_dir);

/// This package was made to measure with (MEASURE=1 in scripts/build-appimage-ufc4mons.sh).
inline bool MeasurementBuild() {
#ifdef _WIN32
    return false;
#else
    static const bool made = [] {
        std::error_code ec;
        const fs::path support = ResolveSupportRoot(fs::read_symlink("/proc/self/exe", ec).parent_path());
        return !support.empty() && fs::exists(support / "measurement-build", ec);
    }();
    return made;
#endif
}

inline fs::path MeasurementsDir() {
    return WritableBaseDir() / "measurements";
}

/// Title of the selected game folder: the saves, the trophies and the prepared files go by it.
inline std::string& ActiveTitle() {
    static std::string title = "CUSA14209";
    return title;
}

/// CUSA14209 (EU) or CUSA14204 (US) from the folder's param.sfo, else its name; empty: neither.
inline std::string ReadGameTitle(const fs::path& dir) {
    std::ifstream f(dir / "sce_sys" / "param.sfo", std::ios::binary);
    const std::string sfo((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    for (const std::string& text : {sfo, dir.string()})
        for (const char* title : {"CUSA14209", "CUSA14204"})
            if (text.find(title) != std::string::npos) return title;
    return "";
}

inline std::string DetectGameStatus(const std::string& dir, std::string& title_id_out) {
    title_id_out.clear();
    if (dir.empty()) {
        return "none";
    }
    std::error_code ec;
    fs::path p(dir);
    if (!fs::exists(p, ec) || !fs::is_directory(p, ec)) {
        return "missing";
    }
    if (!fs::exists(p / "eboot.bin", ec)) {
        return "no_eboot";
    }
    static std::string known_dir, known_title; // asked every frame
    if (dir != known_dir) {
        known_dir = dir;
        known_title = ReadGameTitle(p);
        ActiveTitle() = known_title.empty() ? "CUSA14209" : known_title;
    }
    title_id_out = known_title == "CUSA14209" ? "CUSA14209 (EU)" : known_title == "CUSA14204" ? "CUSA14204 (US)" : "PS4 (eboot.bin)";
    return "ready";
}

inline fs::path ResolveRuntimeBinary(const Config& cfg, const fs::path& exe_dir) {
    std::error_code ec;
    if (!cfg.runtime_path.empty() && fs::is_regular_file(cfg.runtime_path, ec)) {
        return fs::path(cfg.runtime_path);
    }
#ifdef _WIN32
    const char* names[] = {"ufc4.exe", "sacredfire-game.exe", "ufc4-runtime.exe", "bin/sacredfire-game.exe",
                           "bin/ufc4-runtime.exe"};
#else
    const char* names[] = {"sacredfire-game", "sacredfire", "ufc4-runtime",
                           "bin/sacredfire-game", "../bin/sacredfire-game",
                           "../../out/sacredfire", "../sacredfire"};
#endif
    for (const char* n : names) {
        fs::path cand = exe_dir / n;
        if (fs::is_regular_file(cand, ec)) {
            return cand;
        }
    }
    return {};
}

inline bool SaveConfigAtomic(const Config& cfg) {
    std::error_code ec;
    const fs::path path = ConfigFilePath();
    fs::create_directories(path.parent_path(), ec);
    const fs::path tmp = path.string() + ".tmp";
    std::ofstream f(tmp, std::ios::trunc);
    if (!f) {
        return false;
    }
    f << "schema_version=" << cfg.schema_version << "\n"
      << "language=" << cfg.language << "\n"
      << "game_dir=" << cfg.game_dir << "\n"
      << "runtime_path=" << cfg.runtime_path << "\n"
      << "player_name=" << cfg.player_name << "\n"
      << "internal_width=" << cfg.internal_width << "\n"
      << "internal_height=" << cfg.internal_height << "\n"
      << "fullscreen=" << (cfg.fullscreen ? 1 : 0) << "\n"
      << "fps_limit=" << cfg.fps_limit << "\n"
      << "shadows=" << (cfg.shadows ? 1 : 0) << "\n"
      << "crowd=" << (cfg.crowd ? 1 : 0) << "\n"
      << "bloom=" << (cfg.bloom ? 1 : 0) << "\n"
      << "motion_blur=" << (cfg.motion_blur ? 1 : 0) << "\n"
      << "film_grain=" << (cfg.film_grain ? 1 : 0) << "\n"
      << "vignette=" << (cfg.vignette ? 1 : 0) << "\n"
      << "write_step=" << (cfg.write_step ? 1 : 0) << "\n"
      << "write_window=" << (cfg.write_window ? 1 : 0) << "\n"
      << "write_window_max_bytes=" << cfg.write_window_max_bytes << "\n"
      << "timer_sleep=" << (cfg.timer_sleep ? 1 : 0) << "\n"
      << "timer_spin_us=" << cfg.timer_spin_us << "\n"
      << "guest_mxcsr=" << (cfg.guest_mxcsr ? 1 : 0) << "\n"
      << "bp5240_first_page=" << (cfg.bp5240_first_page ? 1 : 0) << "\n"
      << "depth_as_color_reuse=" << (cfg.depth_as_color_reuse ? 1 : 0) << "\n"
      << "readback_linear_s=" << (cfg.readback_linear_s ? 1 : 0) << "\n"
      << "deferred_readback=" << (cfg.deferred_readback ? 1 : 0) << "\n"
      << "driver_pipeline_cache=" << (cfg.driver_pipeline_cache ? 1 : 0) << "\n"
      << "parallel_warmup=" << (cfg.parallel_warmup ? 1 : 0) << "\n"
      << "radv_dcc_opt=" << (cfg.radv_dcc_opt ? 1 : 0) << "\n"
      << "scene_1080p=" << cfg.scene_1080p << "\n"
      << "fused_mad=" << (cfg.fused_mad ? 1 : 0) << "\n"
      << "wave32_gfx=" << (cfg.wave32_gfx ? 1 : 0) << "\n"
      << "early_z_5264=" << (cfg.early_z_5264 ? 1 : 0) << "\n"
      << "dlc_unlock=" << (cfg.dlc_unlock ? 1 : 0) << "\n"
      << "skip_intro=" << (cfg.skip_intro ? 1 : 0) << "\n"
      << "skip_entrance=" << (cfg.skip_entrance ? 1 : 0) << "\n"
      << "prep_workers=" << cfg.prep_workers << "\n"
      << "vibration=" << (cfg.vibration ? 1 : 0) << "\n"
      << "xbox_buttons=" << (cfg.xbox_buttons ? 1 : 0) << "\n"
      << "mouse_sticks=" << (cfg.mouse_sticks ? 1 : 0) << "\n"
      << "trophy_sound=" << (cfg.trophy_sound ? 1 : 0) << "\n"
      << "measurement_mode=" << (cfg.measurement_mode ? 1 : 0) << "\n"
      << "measurement_build=" << (MeasurementBuild() ? 1 : 0) << "\n"
      << "measure_preset=" << cfg.measure_preset << "\n"
      << "tdp_label=" << cfg.tdp_label << "\n";
    f.flush();
    if (!f) {
        return false;
    }
    f.close();
    fs::rename(tmp, path, ec);
    if (ec) {
        fs::remove(path, ec);
        fs::rename(tmp, path, ec);
    }
    return !ec;
}

inline Config LoadSavedConfig() {
    Config cfg;
    cfg.measurement_mode = MeasurementBuild();
    // Who chose: this kind of package, or RecompLauncher's own settings, which only write the value.
    bool records_chosen = std::getenv("RECOMPLAUNCHER") != nullptr;
    int records = -1;
    if (const char* pad = std::getenv("RECOMPLAUNCHER_PAD"); pad && *pad) // until the player chooses
        cfg.xbox_buttons = std::strcmp(pad, "playstation") != 0;
    std::ifstream f(ConfigFilePath());
    if (!f) {
        cfg.game_dir = AutoDetectGameDir();
        return cfg;
    }
    int schema = 1, saved_language = kLangAuto;
    std::string line;
    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        const auto eq = line.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        const std::string k = line.substr(0, eq);
        const std::string v = line.substr(eq + 1);
        auto as_int = [&](int def) {
            try { return std::stoi(v); } catch (...) { return def; }
        };
        if (k == "language") {
            saved_language = as_int(kLangAuto);
            cfg.language = std::clamp(saved_language, static_cast<int>(kLangAuto), kLangCount - 1);
        }
        else if (k == "game_dir") cfg.game_dir = v;
        else if (k == "runtime_path") cfg.runtime_path = v;
        else if (k == "player_name") cfg.player_name = v;
        else if (k == "internal_width") cfg.internal_width = as_int(1920);
        else if (k == "internal_height") cfg.internal_height = as_int(1080);
        else if (k == "fullscreen") cfg.fullscreen = as_int(1) != 0;
        else if (k == "schema_version") schema = as_int(1);
        else if (k == "fps_limit") cfg.fps_limit = as_int(0);
        else if (k == "shadows") cfg.shadows = as_int(1) != 0;
        else if (k == "crowd") cfg.crowd = as_int(1) != 0;
        else if (k == "bloom") cfg.bloom = as_int(1) != 0;
        else if (k == "motion_blur") cfg.motion_blur = as_int(1) != 0;
        else if (k == "film_grain") cfg.film_grain = as_int(1) != 0;
        else if (k == "vignette") cfg.vignette = as_int(1) != 0;
        else if (k == "write_step") cfg.write_step = as_int(1) != 0;
        else if (k == "write_window") cfg.write_window = as_int(1) != 0;
        else if (k == "write_window_max_bytes") cfg.write_window_max_bytes = as_int(256);
        else if (k == "timer_sleep") cfg.timer_sleep = as_int(1) != 0;
        else if (k == "timer_spin_us") cfg.timer_spin_us = as_int(0);
        else if (k == "guest_mxcsr") cfg.guest_mxcsr = as_int(1) != 0;
        else if (k == "bp5240_first_page") cfg.bp5240_first_page = as_int(1) != 0;
        else if (k == "depth_as_color_reuse") cfg.depth_as_color_reuse = as_int(1) != 0;
        else if (k == "readback_linear_s") cfg.readback_linear_s = as_int(1) != 0;
        else if (k == "deferred_readback") cfg.deferred_readback = as_int(1) != 0;
        else if (k == "driver_pipeline_cache") cfg.driver_pipeline_cache = as_int(1) != 0;
        else if (k == "parallel_warmup") cfg.parallel_warmup = as_int(1) != 0;
        else if (k == "radv_dcc_opt") cfg.radv_dcc_opt = as_int(1) != 0;
        else if (k == "scene_1080p") cfg.scene_1080p = std::clamp(as_int(1), 0, 5);
        else if (k == "fused_mad") cfg.fused_mad = as_int(1) != 0;
        else if (k == "wave32_gfx") cfg.wave32_gfx = as_int(0) != 0;
        else if (k == "early_z_5264") cfg.early_z_5264 = as_int(0) != 0;
        else if (k == "dlc_unlock") cfg.dlc_unlock = as_int(0) != 0;
        else if (k == "skip_intro") cfg.skip_intro = as_int(0) != 0;
        else if (k == "skip_entrance") cfg.skip_entrance = as_int(0) != 0;
        else if (k == "prep_workers") cfg.prep_workers = as_int(2);
        else if (k == "vibration") cfg.vibration = as_int(1) != 0;
        else if (k == "xbox_buttons") cfg.xbox_buttons = as_int(1) != 0;
        else if (k == "mouse_sticks") cfg.mouse_sticks = as_int(1) != 0;
        else if (k == "trophy_sound") cfg.trophy_sound = as_int(1) != 0;
        else if (k == "measurement_mode") records = as_int(0) != 0;
        else if (k == "measurement_build") records_chosen = (as_int(0) != 0) == MeasurementBuild();
        else if (k == "measure_preset") cfg.measure_preset = as_int(1);
        else if (k == "tdp_label") cfg.tdp_label = v;
    }
    if (records >= 0 && records_chosen) cfg.measurement_mode = records != 0;
    if (cfg.game_dir.empty()) {
        cfg.game_dir = AutoDetectGameDir();
    }
    if (schema < 2) {
        // Measuring replaced the player's settings by a preset's (no FPS limit, no timer spin): now
        // it only records them, and those two are the defaults.
        cfg.measure_preset = static_cast<int>(MeasurePreset::Play);
        if (cfg.fps_limit == 60) cfg.fps_limit = 0;
        if (cfg.timer_spin_us == 200) cfg.timer_spin_us = 0;
    }
    if (schema < 3) { // French, Italian and German left; Spanish (Spain) was 6
        cfg.language = saved_language == 6 ? static_cast<int>(kLangEsSpain)
                                           : (saved_language > 2 ? static_cast<int>(kLangAuto) : saved_language);
    }
    cfg.schema_version = 3;
    return cfg;
}

inline Config LoadConfig() {
    Config cfg = LoadSavedConfig();
    if (!GameDirOverride().empty()) cfg.game_dir = GameDirOverride();
    return cfg;
}

inline const char* PresetName(MeasurePreset p) {
    switch (p) {
    case MeasurePreset::B1_Opt: return "B1_opt";
    case MeasurePreset::A_Control: return "A_control";
    case MeasurePreset::B2_Prep4: return "B2_prep4";
    case MeasurePreset::B2_Prep0: return "B2_prep0";
    case MeasurePreset::C30_Timing: return "C30_timing";
    case MeasurePreset::D720_Diag: return "D720_diag";
    case MeasurePreset::B3_EarlyZ: return "B3_earlyz";
    case MeasurePreset::Play: return "jogo";
    default: return "custom";
    }
}

/// The Performance tab's overall level: only a combination of the options below it.
enum { kLevelLow, kLevelMedium, kLevelHigh, kLevelCustom };
inline void SetGraphicsLevel(Config& cfg, int level) {
    cfg.shadows = cfg.crowd = cfg.bloom = level >= kLevelMedium;
    cfg.motion_blur = cfg.film_grain = cfg.vignette = level >= kLevelHigh;
}
inline int GraphicsLevel(const Config& cfg) {
    const bool scene = cfg.shadows, post = cfg.motion_blur;
    if (cfg.crowd != scene || cfg.bloom != scene || cfg.film_grain != post || cfg.vignette != post) return kLevelCustom;
    return scene ? (post ? kLevelHigh : kLevelMedium) : (post ? kLevelCustom : kLevelLow);
}

inline std::map<std::string, std::string> BuildRuntimeEnv(const Config& cfg,
                                                          const fs::path& run_dir) {
    std::map<std::string, std::string> env;
    const fs::path user_dir = WritableBaseDir() / "user";
    env["BB_DMEM_MB"] = "8192";
    env["BB_GAME_PROFILE"] = "ufc4";
    env["BB_GAME_VARIANT"] = "ufc4-known";
    env["BB_CONFIG"] = GameSettingsPath().string();
    env["BB_USER_DIR"] = user_dir.string();
    env["BB_GPU_USER_DIR"] = user_dir.string();
    env["BB_NEO"] = cfg.scene_1080p ? "1" : "0";
    if (cfg.scene_1080p > 1) env["UFC4_SCENE_HEIGHT"] = std::array{"1440", "2160", "720", "540"}[cfg.scene_1080p - 2]; // src/ufc4_graphics.c
    env["BB_FUSED_MAD"] = cfg.fused_mad ? "1" : "0";
    env["BB_HEAP_HOOKS"] = "0";
    env["BB_HEAP_SITES"] = "0";
    env["BB_FREE_CHECK"] = "0";
    env["BB_DISCARD_HOOK"] = "0";
    env["BB_GNM_OBSERVE"] = "0";
    env["BB_PATCH_SHADERS"] = "0";
    env["BB_Z16S8_AS_D16"] = "1";
    env["SHADPS4_BC_MODE"] = "3";
    env["MESA_SHADER_CACHE_MAX_SIZE"] = "4G";
    if (Managed()) env["MESA_SHADER_CACHE_DIR"] = (WritableBaseDir() / "cache" / "mesa").string();
    if (std::error_code ec; fs::exists(WritableBaseDir() / "user" / "save_edited", ec)) env["UFC4_SAVE_EDITED"] = "1";
    env["BB_USER_NAME"] = cfg.player_name.empty() ? "Player 1" : cfg.player_name;
    env["BB_LANGUAGE"] = std::to_string(ResolveLanguage(cfg.language).game_language);

    env["BB_INTERNAL_WIDTH"] = std::to_string(cfg.internal_width);
    env["BB_INTERNAL_HEIGHT"] = std::to_string(cfg.internal_height);
    env["BB_WINDOW_SIZE"] = std::to_string(cfg.internal_width) + "x" + std::to_string(cfg.internal_height);
    const char* managed_mode = std::getenv("RECOMPLAUNCHER_MODE");
    const bool big_picture = managed_mode && std::strcmp(managed_mode, "bigpicture") == 0;
    env["BB_FULLSCREEN"] = cfg.fullscreen || big_picture ? "1" : "0";
    env["BB_FPS_LIMIT"] = std::to_string(cfg.fps_limit);
    env["BB_PRESENT_MODE"] = "Mailbox";
    env["BB_VBLANK_HZ"] = "480";
    env["BB_FLIP_RATE"] = "0";
    env["BB_PREUPLOAD"] = "0";
    env["BB_COPY_THREADS"] = "4"; // asleep without copies; 1 made the loads long
    env["BB_PIPE_SPIN_US"] = "0";
    env["BB_GPU_SPIN_US"] = "0";
    env["BB_RECORD_SPIN_US"] = "0";
    env["BB_HONEST_LABELS"] = "1";
    env["BB_COPY_GPU_BUFFERS"] = "1";
    env["BB_READBACKS"] = "2";
    env["BB_READBACK_LINEAR"] = "1";
    env["BB_READBACK_LINEAR_ONLY"] = cfg.readback_linear_s ? "s" : "a";
    env["BB_DEFERRED_READBACK"] = cfg.deferred_readback ? "1" : "0";
    env["BB_DRIVER_PIPELINE_CACHE"] = cfg.driver_pipeline_cache ? "1" : "0";
    env["BB_PARALLEL_WARMUP"] = cfg.parallel_warmup ? "1" : "0";
    env["BB_BACKGROUND_WARMUP"] = "0"; // ready before the game starts: under 1 s for ~400 pipelines
    env["BB_RADV_DCC_OPT"] = cfg.radv_dcc_opt ? "1" : "0";
    if (cfg.radv_dcc_opt) {
        env["RADV_PERFTEST"] = "dccmsaa";
    }
    env["BB_WAVE32_GFX"] = cfg.wave32_gfx ? "1" : "0";
    env["BB_GC_STALE_SECONDS"] = "60";
    env["BB_BP5264"] = cfg.early_z_5264 ? "1" : "0";
    env["UFC4_SHADOWS"] = cfg.shadows ? "1" : "0";
    env["UFC4_CROWD"] = cfg.crowd ? "1" : "0";
    env["UFC4_BLOOM"] = cfg.bloom ? "1" : "0";
    env["UFC4_MOTION_BLUR"] = cfg.motion_blur ? "1" : "0";
    env["UFC4_FILM_GRAIN"] = cfg.film_grain ? "1" : "0";
    env["UFC4_VIGNETTE"] = cfg.vignette ? "1" : "0";
    env["UFC4_BUTTONS"] = cfg.xbox_buttons ? "xbox" : "ps";
    env["UFC4_MOUSE_STICKS"] = cfg.mouse_sticks ? "1" : "0";
    env["UFC4_TROPHY_SOUND"] = cfg.trophy_sound ? "1" : "0";
    env["BB_VIBRATION"] = cfg.vibration ? "1" : "0";
    env["UFC4_ROSTER_UNLOCK"] = cfg.dlc_unlock ? "1" : "0";
    env["UFC4_VANITY_UNLOCK"] = cfg.dlc_unlock ? "1" : "0";
    env["UFC4_SKIP_INTRO"] = cfg.skip_intro ? "1" : "0";
    env["UFC4_SKIP_ENTRANCE"] = cfg.skip_entrance ? "1" : "0";
    env["BB_SKIP_MOVIES"] = cfg.skip_intro ? "1" : "0"; // the clip: BB_SKIP_MOVIE_FILE, LaunchRuntimeSync
    env["BB_GPU_WRITE_TWINS"] = "0";
    env["BB_ALPHA_TO_MASK"] = "1";

    env["BB_WRITE_STEP"] = cfg.write_step ? "1" : "0";
    env["BB_WRITE_WINDOW"] = (cfg.write_step && cfg.write_window) ? "1" : "0";
    if (cfg.write_window_max_bytes > 0) {
        env["BB_WRITE_WINDOW_MAX_BYTES"] = std::to_string(cfg.write_window_max_bytes);
    }
    env["BB_TIMER_SLEEP"] = cfg.timer_sleep ? "1" : "0";
    env["BB_TIMER_SPIN_US"] = std::to_string(cfg.timer_spin_us);
    env["BB_GUEST_MXCSR"] = cfg.guest_mxcsr ? "1" : "0";
    env["BB_BP5240"] = cfg.bp5240_first_page ? "1" : "0";
    env["BB_DEPTH_COLOR_ALWAYS"] = cfg.depth_as_color_reuse ? "0" : "1";
    // 2: as measured at 20 W on the ROG Ally (4 take CPU time and power from the rest).
    env["BB_PREP_WORKERS"] = std::to_string(cfg.prep_workers >= 0 ? cfg.prep_workers : 2);

#ifndef _WIN32
    if (!std::getenv("BB_UFFD")) env["BB_UFFD"] = "1"; // write tracking without mprotect: ~19 times cheaper per fault (page_manager.cpp)
#endif
    if (cfg.measurement_mode && !run_dir.empty()) {
        env["BB_FRAME_STATS"] = "1";
        env["BB_FRAME_LOG"] = (run_dir / "frames.csv").string();
        env["BB_RECIPES_OUT"] = (run_dir / "recipes.bin").string(); // the shaders this player's game uses, for the package's list
        env["BB_BIG_UPLOAD_LOG"] = "1"; // large allocations and texture uploads (stutters)
        env["BB_GPU_PROFILE"] = "4";    // GPU time per pass for 5 s of every minute
        const auto preset = static_cast<MeasurePreset>(cfg.measure_preset);
        if (preset == MeasurePreset::A_Control) {
            env["BB_FPS_LIMIT"] = "0";
            env["BB_WRITE_STEP"] = "0";
            env["BB_WRITE_WINDOW"] = "0";
            env["BB_TIMER_SLEEP"] = "0";
            env["BB_GUEST_MXCSR"] = "0";
            env["BB_BP5240"] = "0";
            env["BB_DEPTH_COLOR_ALWAYS"] = "1";
        } else if (preset == MeasurePreset::B1_Opt) {
            env["BB_FPS_LIMIT"] = "0";
            env["BB_WRITE_STEP"] = "1";
            env["BB_WRITE_WINDOW"] = "1";
            env["BB_WRITE_WINDOW_MAX_BYTES"] = "256";
            env["BB_TIMER_SLEEP"] = "1";
            env["BB_TIMER_SPIN_US"] = "0";
            env["BB_GUEST_MXCSR"] = "1";
            env["BB_BP5240"] = "1";
            env["BB_DEPTH_COLOR_ALWAYS"] = "0";
        } else if (preset == MeasurePreset::B2_Prep4) {
            env["BB_FPS_LIMIT"] = "0";
            env["BB_WRITE_STEP"] = "1";
            env["BB_WRITE_WINDOW"] = "1";
            env["BB_WRITE_WINDOW_MAX_BYTES"] = "256";
            env["BB_TIMER_SLEEP"] = "1";
            env["BB_GUEST_MXCSR"] = "1";
            env["BB_BP5240"] = "1";
            env["BB_DEPTH_COLOR_ALWAYS"] = "0";
            env["BB_PREP_WORKERS"] = "4";
        } else if (preset == MeasurePreset::B2_Prep0) {
            env["BB_FPS_LIMIT"] = "0";
            env["BB_WRITE_STEP"] = "1";
            env["BB_WRITE_WINDOW"] = "1";
            env["BB_WRITE_WINDOW_MAX_BYTES"] = "256";
            env["BB_TIMER_SLEEP"] = "1";
            env["BB_GUEST_MXCSR"] = "1";
            env["BB_BP5240"] = "1";
            env["BB_DEPTH_COLOR_ALWAYS"] = "0";
            env["BB_PREP_WORKERS"] = "0";
        } else if (preset == MeasurePreset::C30_Timing) {
            env["BB_FPS_LIMIT"] = "30";
        } else if (preset == MeasurePreset::D720_Diag) {
            env["BB_FPS_LIMIT"] = "0";
            env["BB_INTERNAL_WIDTH"] = "1280";
            env["BB_INTERNAL_HEIGHT"] = "720";
        } else if (preset == MeasurePreset::B3_EarlyZ) {
            env["BB_FPS_LIMIT"] = "0";
            env["BB_WRITE_STEP"] = "1";
            env["BB_WRITE_WINDOW"] = "1";
            env["BB_WRITE_WINDOW_MAX_BYTES"] = "256";
            env["BB_TIMER_SLEEP"] = "1";
            env["BB_GUEST_MXCSR"] = "1";
            env["BB_BP5240"] = "1";
            env["BB_READBACK_LINEAR_ONLY"] = "s";
            env["BB_PREP_WORKERS"] = "4";
            env["BB_BP5264"] = "1";
        }
    }
    return env;
}

inline void WriteFrameSummaryJson(const fs::path& frames_csv, const fs::path& summary_json) {
    std::ifstream f(frames_csv);
    if (!f) {
        return;
    }
    std::string header;
    if (!std::getline(f, header)) {
        return;
    }
    std::vector<double> ms;
    int col_frame_ms = -1;
    int col_idx = 0;
    std::stringstream hs(header);
    std::string col;
    while (std::getline(hs, col, ',')) {
        if (!col.empty() && col.back() == '\r') col.pop_back();
        if (col == "frame_ms") col_frame_ms = col_idx;
        ++col_idx;
    }
    if (col_frame_ms < 0) {
        return;
    }
    std::string line;
    while (std::getline(f, line)) {
        std::stringstream ls(line);
        std::string cell;
        int c = 0;
        while (std::getline(ls, cell, ',')) {
            if (c == col_frame_ms) {
                try {
                    const double v = std::stod(cell);
                    if (std::isfinite(v) && v > 0.0) ms.push_back(v);
                } catch (...) {}
                break;
            }
            ++c;
        }
    }
    if (ms.empty()) {
        return;
    }
    std::sort(ms.begin(), ms.end());
    const size_t n = ms.size();
    double sum = 0.0;
    size_t over16 = 0, over33 = 0;
    for (double v : ms) {
        sum += v;
        if (v > 16.67) ++over16;
        if (v > 33.33) ++over33;
    }
    const size_t w1 = std::max<size_t>(1, static_cast<size_t>(std::ceil(n * 0.01)));
    double sum_worst = 0.0;
    for (size_t i = n - w1; i < n; ++i) sum_worst += ms[i];

    std::ofstream out(summary_json, std::ios::trunc);
    out << std::fixed << std::setprecision(2)
        << "{\n"
        << "  \"flips\": " << n << ",\n"
        << "  \"avg_fps\": " << (1000.0 / (sum / n)) << ",\n"
        << "  \"low1_fps\": " << (1000.0 / (sum_worst / w1)) << ",\n"
        << "  \"p50_ms\": " << ms[(n - 1) / 2] << ",\n"
        << "  \"p95_ms\": " << ms[static_cast<size_t>(std::ceil(n * 0.95)) - 1] << ",\n"
        << "  \"p99_ms\": " << ms[static_cast<size_t>(std::ceil(n * 0.99)) - 1] << ",\n"
        << "  \"pct_over_16_67\": " << (100.0 * over16 / n) << ",\n"
        << "  \"pct_over_33_33\": " << (100.0 * over33 / n) << "\n"
        << "}\n";
}

/// The player's Downloads folder, also where its name is another ("Transferências").
inline fs::path DownloadsDir() {
#ifdef _WIN32
    const char* home = std::getenv("USERPROFILE");
#else
    const char* home = std::getenv("HOME");
    const char* config = std::getenv("XDG_CONFIG_HOME");
    std::ifstream names((config && *config ? fs::path(config) : fs::path(home ? home : "") / ".config") / "user-dirs.dirs");
    for (std::string line; std::getline(names, line);) { // XDG_DOWNLOAD_DIR="$HOME/Downloads"
        const size_t a = line.find('"'), b = line.rfind('"');
        if (line.rfind("XDG_DOWNLOAD_DIR=", 0) != 0 || a == std::string::npos || b <= a) continue;
        std::string dir = line.substr(a + 1, b - a - 1);
        if (dir.rfind("$HOME/", 0) == 0 && home) dir = std::string(home) + dir.substr(5);
        std::error_code ec;
        if (dir.size() > 1 && dir[0] == '/' && fs::is_directory(dir, ec)) return dir;
    }
#endif
    return home && *home ? fs::path(home) / "Downloads" : fs::path();
}

/// Where the measurements' .zip files go: Downloads, else beside the AppImage, else the measurements folder.
inline fs::path MeasurementsZipDir() {
    std::error_code ec;
    std::vector<fs::path> dirs = {DownloadsDir()};
#ifndef _WIN32
    if (const char* image = std::getenv("APPIMAGE"); image && *image) dirs.push_back(fs::path(image).parent_path());
#endif
    for (const fs::path& dir : dirs) {
        if (dir.empty()) continue;
        fs::create_directories(dir, ec);
#ifdef _WIN32
        if (fs::is_directory(dir, ec)) return dir;
#else
        if (fs::is_directory(dir, ec) && access(dir.c_str(), W_OK) == 0) return dir;
#endif
    }
    return MeasurementsDir();
}

#ifdef _WIN32
inline std::string RunTool(const fs::path& exe_dir, const char* name, const std::vector<std::string>& args);
#else
inline std::string ReadSysfsOneLine(const fs::path& p) {
    std::ifstream f(p);
    std::string s;
    if (!std::getline(f, s)) return "NA";
    return s;
}

/// Packs the recorded sessions not packed yet into .zip files (MeasurementsZipDir), in a process of its own: it goes on when the launcher closes. With `game`, once that process ends:
/// Steam closes the launcher together with the game, and the .zip did not come.
inline void PackMeasurements(const fs::path& support, pid_t game = 0, const fs::path& run = {}) {
    std::error_code ec;
    const fs::path script = support / "tools" / "ally_medicao.py";
    if (support.empty() || !fs::is_regular_file(script, ec)) return;
    const std::string name = script.string(), from = MeasurementsDir().string(), to = MeasurementsZipDir().string();
    const std::string of = std::to_string(game), session = run.string();
    const pid_t pid = fork();
    if (pid == 0) {
        for (const int s : {SIGTERM, SIGINT, SIGHUP}) signal(s, SIG_IGN); // before Python takes over
        if (fork() != 0) _exit(0); // nobody waits for the grandchild
        setsid();
        nice(10);
        unsetenv("LD_LIBRARY_PATH"); // points into this AppImage
        if (chdir("/") != 0) _exit(127);
        if (game > 0)
            execlp("python3", "python3", "-B", name.c_str(), "wait", from.c_str(), to.c_str(), of.c_str(), session.c_str(), nullptr);
        else
        execlp("python3", "python3", "-B", name.c_str(), "pack", from.c_str(), to.c_str(), nullptr);
        _exit(127);
    }
    if (pid > 0) waitpid(pid, nullptr, 0);
}
#endif

/// What the launcher itself answers, explained to the player in recomplauncher.json.
enum { kExitNoGame = 20, kExitPrepare = 21, kExitStart = 22 };

struct LaunchResult {
    int exit_code = -1;
    std::string run_dir;
    std::string error;
    fs::path log;           // what the game printed; on Linux kept only while it may explain an error
    bool save_safe = false; // there is a copy of the save from before this start
    /// The game ended by itself with an error: not closed by the player or the system's own request to end.
    bool Crashed() const {
#ifdef _WIN32
        const bool asked = exit_code == static_cast<int>(0xC000013A); // Ctrl+C, the console closed
#else
        const bool asked = exit_code == 128 + SIGINT || exit_code == 128 + SIGTERM || exit_code == 128 + SIGHUP;
#endif
        return error.empty() && exit_code != 0 && !asked;
    }
};

/// Why the game ended, from its log and exit code, in words for the player.
inline Text CrashReason(const LaunchResult& res) {
    std::string end;
    if (std::ifstream f(res.log, std::ios::binary); f) {
        f.seekg(0, std::ios::end);
        f.seekg(std::max<std::streamoff>(0, static_cast<std::streamoff>(f.tellg()) - (256 << 10)));
        end.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        for (char& c : end) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    const auto has = [&](const char* text) { return end.find(text) != std::string::npos; };
    if (has("devicelost") || has("device_lost") || has("device lost")) return Text::CrashGpu;
    if (has("out of memory") || has("erroroutof") || has("error_out_of")) return Text::CrashMemory;
#ifndef _WIN32
    if (res.exit_code == 128 + SIGKILL) return Text::CrashMemory; // the system ends the largest program
#endif
    return Text::CrashOther;
}

inline fs::path ResolveSupportRoot(const fs::path& exe_dir) {
    std::error_code ec;
    const fs::path candidates[] = {
        exe_dir / ".." / "share" / "ufc4mons",
        exe_dir / "share" / "ufc4mons",
        exe_dir / "data", // Windows package: launcher.exe, ufc4.exe and data
        exe_dir / ".." / "..",
        exe_dir / ".." / ".." / "..", // out/windows/bin
        exe_dir / "..",
        exe_dir,
    };
    for (const auto& c : candidates) {
        if (fs::is_regular_file(c / "scripts" / "prepare.py", ec) &&
            fs::is_regular_file(c / "share" / "aerolib.inl", ec)) {
            return fs::weakly_canonical(c, ec);
        }
    }
    return {};
}

/// "1.0.<build>" of the package (release.json); a build tree has none.
inline std::string PackageVersion(const fs::path& support) {
    std::ifstream f(support / "release.json");
    const std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    const auto at = text.find("\"build\"");
    const auto digit = at == std::string::npos ? at : text.find_first_of("0123456789", at);
    return "1.0." + (digit == std::string::npos ? std::string("0") : std::to_string(std::atoi(text.c_str() + digit)));
}

inline int ParseTlsLoadsFromLinkJson(const fs::path& link_json) {
    std::ifstream f(link_json);
    if (!f) return 55;
    std::string content((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    const auto pos = content.find("\"fs_loads_patched\"");
    if (pos == std::string::npos) return 55;
    const auto colon = content.find(':', pos);
    if (colon == std::string::npos) return 55;
    try {
        return std::stoi(content.substr(colon + 1));
    } catch (...) {
        return 55;
    }
}

#ifdef _WIN32
/// One argument quoted for CommandLineToArgvW and the C runtime.
inline std::string QuoteArg(const std::string& a) {
    std::string out = "\"";
    size_t slashes = 0;
    for (const char ch : a) {
        if (ch == '\\') {
            ++slashes;
        } else {
            if (ch == '"') out.append(slashes + 1, '\\');
            slashes = 0;
        }
        out += ch;
    }
    out.append(slashes, '\\');
    return out + "\"";
}

/// Runs a program without a console and waits. Its output goes to `log` (none when empty).
/// Returns false when it could not start; `error` is then the Windows error.
inline bool RunProcessWin(const std::vector<std::string>& args, const fs::path& cwd, const fs::path& log,
                          DWORD& exit_code, DWORD& error) {
    std::string cmd;
    for (const auto& a : args) cmd += (cmd.empty() ? "" : " ") + QuoteArg(a);
    SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
    STARTUPINFOA si{};
    si.cb = sizeof(si);
    if (const char* m = std::getenv("UFC4MONS_MINIMIZED"); m && *m == '1') { // automatic tests: no focus taken
        si.dwFlags |= STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_SHOWMINNOACTIVE;
    }
    HANDLE out = INVALID_HANDLE_VALUE;
    HANDLE in = INVALID_HANDLE_VALUE;
    if (!log.empty()) {
        out = CreateFileA(log.string().c_str(), GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS,
                          FILE_ATTRIBUTE_NORMAL, nullptr);
        in = CreateFileA("NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
        if (out != INVALID_HANDLE_VALUE && in != INVALID_HANDLE_VALUE) {
            si.dwFlags |= STARTF_USESTDHANDLES;
            si.hStdInput = in;
            si.hStdOutput = si.hStdError = out;
        }
    }
    const bool inherit = (si.dwFlags & STARTF_USESTDHANDLES) != 0;
    PROCESS_INFORMATION pi{};
    const BOOL ok = CreateProcessA(nullptr, cmd.data(), nullptr, nullptr, inherit, CREATE_NO_WINDOW, nullptr,
                                   cwd.empty() ? nullptr : cwd.string().c_str(), &si, &pi);
    error = ok ? 0 : GetLastError();
    if (out != INVALID_HANDLE_VALUE) CloseHandle(out);
    if (in != INVALID_HANDLE_VALUE) CloseHandle(in);
    if (!ok) return false;
    WaitForSingleObject(pi.hProcess, INFINITE);
    exit_code = 1;
    GetExitCodeProcess(pi.hProcess, &exit_code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return true;
}

/// The Python of the package, or the system's in a build tree.
inline std::string ResolvePython(const fs::path& support) {
    std::error_code ec;
    const fs::path own = support / "python" / "python.exe";
    SetEnvironmentVariableA("PYTHONUTF8", "1");
    SetEnvironmentVariableA("PYTHONDONTWRITEBYTECODE", "1");
    return fs::is_regular_file(own, ec) ? own.string() : std::string("python.exe");
}

inline std::string RunPythonToolWin(const fs::path& script, const fs::path& support,
                                    const std::vector<std::string>& tool_args) {
    std::vector<std::string> args{ResolvePython(support), script.string()};
    args.insert(args.end(), tool_args.begin(), tool_args.end());
    std::error_code ec;
    fs::create_directories(WritableBaseDir(), ec);
    const fs::path log = WritableBaseDir() / "tool_output.txt";
    DWORD code = 0, error = 0;
    if (!RunProcessWin(args, support, log, code, error)) {
        return std::string(T(Text::StartFailed)) + " (python, " + std::to_string(error) + ").";
    }
    std::string output;
    {
        std::ifstream f(log, std::ios::binary);
        output.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    }
    fs::remove(log, ec);
    std::erase(output, '\r');
    while (!output.empty() && output.back() == '\n') output.pop_back();
    return output;
}
#endif

/// The updater (tools/ufc4_update.py) works on the folder of the package: launcher.exe's, or the AppImage's.
struct UpdatePlace {
    fs::path root, program; ///< empty in a build tree: nothing to update there
};
inline UpdatePlace ResolveUpdatePlace(const fs::path& exe_dir) {
    std::error_code ec;
    if (Managed()) return {}; // RecompLauncher brings the updates
#ifdef _WIN32
    if (fs::is_regular_file(exe_dir / "data" / "release.json", ec)) return {exe_dir, "launcher.exe"};
#else
    (void)exe_dir;
    if (const char* image = std::getenv("APPIMAGE"); image && *image && access(fs::path(image).parent_path().c_str(), W_OK) == 0)
        return {fs::path(image).parent_path(), fs::path(image).filename()};
#endif
    (void)ec;
    return {};
}

/// The last package put beside the program or in Downloads; the updater checks it.
inline fs::path FindUpdatePackage(const UpdatePlace& place) {
#ifdef _WIN32
    const std::string prefix = "UFC4MONS-Windows";
    const char* home = std::getenv("USERPROFILE");
#else
    const std::string prefix = "UFC4MONS-Linux";
    const char* home = std::getenv("HOME");
#endif
    fs::path best;
    fs::file_time_type best_time{};
    for (const fs::path& dir : {place.root, home ? fs::path(home) / "Downloads" : fs::path()}) {
        std::error_code ec;
        if (dir.empty()) continue;
        for (const auto& e : fs::directory_iterator(dir, fs::directory_options::skip_permission_denied, ec)) {
            const std::string name = e.path().filename().string();
            if (name.rfind(prefix, 0) != 0 || e.path().extension() != ".zip") continue;
            if (const auto time = e.last_write_time(ec); !ec && (best.empty() || time > best_time)) best = e.path(), best_time = time;
        }
    }
    return best;
}

/// Starts the updater on its own; it waits for this launcher to close, then opens the resulting one.
inline bool StartUpdater(const fs::path& exe_dir, const UpdatePlace& place, const std::string& action, const fs::path& package = {}) {
    const fs::path support = ResolveSupportRoot(exe_dir), script = support / "tools" / "ufc4_update.py";
    std::error_code ec;
    if (place.root.empty() || !fs::is_regular_file(script, ec)) return false;
    std::vector<std::string> args{script.string(), action};
    if (!package.empty()) args.push_back(package.string());
    args.insert(args.end(), {place.root.string(), "--start", place.program.string()});
#ifdef _WIN32
    args.insert(args.begin(), ResolvePython(support));
    args.insert(args.end(), {"--wait", std::to_string(GetCurrentProcessId())});
    std::string cmd;
    for (const auto& a : args) cmd += (cmd.empty() ? "" : " ") + QuoteArg(a);
    STARTUPINFOA si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessA(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, place.root.string().c_str(), &si, &pi))
        return false;
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return true;
#else
    args.insert(args.begin(), {"python3", "-B"});
    args.insert(args.end(), {"--appimage", place.program.string(), "--wait", std::to_string(getpid())});
    std::vector<char*> argv;
    for (auto& a : args) argv.push_back(a.data());
    argv.push_back(nullptr);
    const pid_t pid = fork();
    if (pid == 0) {
        if (fork() != 0) _exit(0);
        setsid();
        unsetenv("LD_LIBRARY_PATH"); // points into this AppImage, gone once it closes
        if (chdir(place.root.c_str()) != 0) _exit(127);
        execvp("python3", argv.data());
        _exit(127);
    }
    if (pid > 0) waitpid(pid, nullptr, 0);
    return pid > 0;
#endif
}

/// What the updater has to say since the last start (once); `unfinished`: an installation was cut short.
inline std::string TakeUpdateMessage(const UpdatePlace& place, bool& unfinished) {
    unfinished = false;
    if (place.root.empty()) return {};
    const fs::path work = place.root / ".ufc4mons-update";
    const auto read = [](const fs::path& p) {
        std::ifstream f(p, std::ios::binary);
        return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    };
    unfinished = read(work / "journal.json").find("\"done\": false") != std::string::npos;
    std::string text = read(work / "message.txt");
    std::error_code ec;
    fs::remove(work / "message.txt", ec);
    while (!text.empty() && (text.back() == '\n' || text.back() == '\r')) text.pop_back();
    return text;
}

/// What the prepared files were made from: written when all of them are there, so an interrupted preparation, an
/// updated game or another folder of the same name prepares again.
inline std::string PreparedStamp(const fs::path& game) {
    std::error_code ec;
    const fs::path eboot = game / "eboot.bin";
    const auto size = fs::file_size(eboot, ec);
    if (ec) return {};
    const auto time = fs::last_write_time(eboot, ec).time_since_epoch().count();
    return game.string() + "|" + std::to_string(size) + "|" + std::to_string(static_cast<long long>(time));
}

/// Turns the game's own files into what the runtime loads (a few seconds, once per game). `only_check`: just
/// says whether that is done.
inline bool EnsureGamePrepared(const std::string& game_dir, const fs::path& exe_dir,
                               fs::path& cache_dir_out, int& tls_loads_out, std::string& err_out,
                               bool only_check = false) {
    static std::mutex one_at_a_time; // the launcher prepares in the background
    std::lock_guard lock(one_at_a_time);
    std::error_code ec;
    fs::path g(game_dir);
    std::string cache_name = g.filename().string();
    if (cache_name.empty()) cache_name = "CUSA14209";
    // The regions' libraries differ: never the files prepared from the other one.
    if (ReadGameTitle(g) == "CUSA14204" && cache_name.find("CUSA14204") == std::string::npos) cache_name += "-CUSA14204";
    cache_dir_out = WritableBaseDir() / "cache" / cache_name;
    fs::create_directories(cache_dir_out, ec);

    const std::string stamp = PreparedStamp(g);
    std::string made_from;
    if (std::ifstream f(cache_dir_out / "prepared.txt", std::ios::binary); f) std::getline(f, made_from, '\0');
    const bool ready = made_from == stamp && fs::is_regular_file(cache_dir_out / "boot-linked.bin", ec) &&
                       fs::is_regular_file(cache_dir_out / "link.json", ec) &&
                       fs::is_regular_file(cache_dir_out / "import_names.txt", ec) &&
                       fs::is_regular_file(cache_dir_out / "content.bin", ec);
    if (ready) {
        tls_loads_out = ParseTlsLoadsFromLinkJson(cache_dir_out / "link.json");
        return true;
    }
    if (only_check) return false;
    fs::remove(cache_dir_out / "prepared.txt", ec);
    const auto done = [&] {
        tls_loads_out = ParseTlsLoadsFromLinkJson(cache_dir_out / "link.json");
        if (!fs::is_regular_file(cache_dir_out / "boot-linked.bin", ec)) {
            err_out = T(Text::PrepareFailed);
            return false;
        }
        std::ofstream(cache_dir_out / "prepared.txt", std::ios::binary) << stamp;
        return true;
    };
    const fs::path support = ResolveSupportRoot(exe_dir);
    if (support.empty()) {
        err_out = T(Text::PrepareMissing);
        return false;
    }
    const std::string py_code =
        "import sys, json; from pathlib import Path; "
        "root=Path(sys.argv[1]); game=Path(sys.argv[2]); cache=Path(sys.argv[3]); "
        "sys.path[:0]=[str(root/'scripts'), str(root/'tools')]; "
        "import game_check; from prepare import prepare; from link_modules import link; "
        "from content_profile import prepare as content; from gen_import_names import aerolib_names, generate; "
        "img=game_check.image_sha256(game); prof=game_check.profile(game, img); "
        "cache.mkdir(parents=True, exist_ok=True); "
        "prepare(game, cache); link(game, cache, prof['modules']); content(game, cache); "
        "info=json.loads((cache/'link.json').read_text()); "
        "lines=generate(info['unresolved_imports'], aerolib_names(root/'share/aerolib.inl')); "
        "(cache/'import_names.txt').write_text('# UFC4 import names\\n' + '\\n'.join(lines) + '\\n')";
#ifndef _WIN32
    pid_t pid = fork();
    if (pid == 0) {
        std::string s_root = support.string();
        std::string s_game = game_dir;
        std::string s_cache = cache_dir_out.string();
        char* argv[] = {
            const_cast<char*>("python3"), const_cast<char*>("-c"),
            const_cast<char*>(py_code.c_str()),
            s_root.data(), s_game.data(), s_cache.data(), nullptr
        };
        execvp("python3", argv);
        _exit(127);
    } else if (pid > 0) {
        int status = 0;
        waitpid(pid, &status, 0);
        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            err_out = T(Text::PrepareFailed);
            return false;
        }
    } else {
        err_out = std::string(T(Text::StartFailed)) + " (fork).";
        return false;
    }
    return done();
#else
    DWORD code = 0, error = 0;
    const fs::path log = cache_dir_out / "prepare.log"; // the reason of a failure
    if (!RunProcessWin({ResolvePython(support), "-c", py_code, support.string(), game_dir, cache_dir_out.string()},
                       support, log, code, error)) {
        err_out = std::string(T(Text::StartFailed)) + " (python, " + std::to_string(error) + ").";
        return false;
    }
    if (code != 0) {
        err_out = std::string(T(Text::PrepareFailed)) + " " + log.string();
        return false;
    }
    return done();
#endif
}

/// --prepare --game DIR: the setup step of RecompLauncher (docs/RECOMPLAUNCHER.md). No window and no question:
/// "progress <0..1> <text>" and "wrong-input game <reason>" lines, the reason of a failure last.
inline int RunPrepareStep(const std::string& game_dir, const fs::path& exe_dir) {
    const auto say = [](const std::string& line) { std::printf("%s\n", line.c_str()); std::fflush(stdout); };
    std::error_code ec;
    say("progress 0.01 Checking your copy");
    if (!fs::is_regular_file(fs::path(game_dir) / "eboot.bin", ec)) {
        say("wrong-input game There is no eboot.bin in that folder. Choose the CUSA14209 or CUSA14204 folder itself.");
        return kExitNoGame;
    }
    if (ReadGameTitle(game_dir).empty()) {
        say("wrong-input game That is another game. UFC4MONS needs EA SPORTS UFC 4 (CUSA14209 or CUSA14204).");
        return kExitNoGame;
    }
    const fs::path mark = WritableBaseDir() / "prepared.ok";
    fs::path cache;
    int tls = 0;
    std::string err;
    const bool ready = EnsureGamePrepared(game_dir, exe_dir, cache, tls, err, true);
    if (!ready) {
        fs::remove(mark, ec); // a preparation cut short never looks finished
        say("progress 0.2 Preparing the game's program");
        if (!EnsureGamePrepared(game_dir, exe_dir, cache, tls, err)) {
            std::string line, last;
            for (std::ifstream f(cache / "prepare.log"); std::getline(f, line);)
                if (!line.empty()) last = line;
            if (!last.empty()) say(last);
            say(err);
            return kExitPrepare;
        }
    }
    if (!(std::ofstream(mark, std::ios::trunc) << PreparedStamp(game_dir) << "\n").flush()) {
        say("Could not write to " + mark.string());
        return kExitPrepare;
    }
    say(ready ? "progress 1 Already built" : "progress 1 Ready to play");
    return 0;
}

/// Prepares the chosen game in the background, so that nothing is left for the Play button.
class GamePreparer {
public:
    ~GamePreparer() { if (worker.joinable()) worker.join(); }
    /// Every frame: `dir` is the chosen game (empty: none). Starts once per folder and launcher session.
    void Update(const std::string& dir, const fs::path& exe_dir) {
        if (running || dir.empty() || dir == asked) return;
        if (worker.joinable()) worker.join();
        asked = dir;
        failure.clear();
        started = false;
        running = true;
        worker = std::thread([this, dir, exe_dir] {
            fs::path cache;
            int tls = 0;
            std::string err;
            if (!EnsureGamePrepared(dir, exe_dir, cache, tls, err, true)) {
                started = true;
                if (!EnsureGamePrepared(dir, exe_dir, cache, tls, err)) failure = err;
            }
            running = false;
        });
    }
    void Retry() { if (!running) asked.clear(); }
    bool Busy() const { return running; }
    bool Preparing() const { return running && started; }
    /// Once after each preparation, done or failed.
    bool Finished() { return !running && started.exchange(false); }
    std::string Failure() const { return running ? std::string() : failure; }
private:
    std::thread worker;
    std::atomic<bool> running{false}, started{false};
    std::string asked, failure; // `failure` belongs to the worker while `running`
};

/// Keeps the newest `keep` recordings of played sessions (~40 MB an hour each).
inline void PruneRecordings(size_t keep) {
    std::error_code ec;
    std::vector<fs::path> runs;
    for (const auto& e : fs::directory_iterator(MeasurementsDir(), ec)) {
        const std::string name = e.path().filename().string();
        if (e.is_directory(ec) && name.size() == 20 && name.substr(15) == "_jogo") {
            runs.push_back(e.path());
        }
    }
    std::sort(runs.begin(), runs.end());
    for (size_t i = 0; i + keep < runs.size(); ++i) {
        fs::remove_all(runs[i], ec);
    }
}

/// Its presence asks the runtime to end the preparation of the shaders early.
inline fs::path ShadersStopFile() { return WritableBaseDir() / "user" / "shaders_stop"; }
enum { kExitNoShaders = 3 }; ///< the runtime's: the game's files have none (bbgpu_prepare_shaders)

/// `only_shaders`: prepares the shaders from the game's files; no window, the game does not run (bbgpu.h).
inline LaunchResult LaunchRuntimeSync(const Config& cfg, const fs::path& runtime_bin, bool only_shaders = false) {
    LaunchResult res;
    std::error_code ec;
    fs::path cache_dir;
    int tls_loads = 55;
    std::string prep_err;
    if (!EnsureGamePrepared(cfg.game_dir, runtime_bin.parent_path(), cache_dir, tls_loads, prep_err)) {
        res.error = prep_err;
        res.exit_code = kExitPrepare;
        return res;
    }
    const fs::path user_dir = WritableBaseDir() / "user";
    fs::create_directories(user_dir, ec);

    fs::path run_dir;
#ifndef _WIN32
    // A session cut short by the console. Not beside a new recording, which it could take for an old one and
    // remove: the packer that waits for this game's end does the old ones too.
    if (!cfg.measurement_mode || only_shaders) PackMeasurements(ResolveSupportRoot(runtime_bin.parent_path()));
#endif
    if (cfg.measurement_mode && !only_shaders) {
        const auto now = std::time(nullptr);
        char stamp[32];
        std::strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", std::localtime(&now));
        const auto preset_name = PresetName(static_cast<MeasurePreset>(cfg.measure_preset));
        run_dir = MeasurementsDir() / (std::string(stamp) + "_" + preset_name +
                                       (preset_name == std::string("jogo") ? "" : "_" + cfg.tdp_label));
        PruneRecordings(20);
        fs::create_directories(run_dir, ec);
        res.run_dir = run_dir.string();
    }
    auto env_map = BuildRuntimeEnv(cfg, run_dir);
    env_map["BB_SHADERS_ONLY"] = only_shaders ? "1" : "0";
    if (only_shaders) env_map["BB_SHADERS_STOP"] = ShadersStopFile().string();
    // The entries UFC4MONS and Quit game of the game's own menu (src/ufc4_menu.c).
    if (const fs::path support = ResolveSupportRoot(runtime_bin.parent_path()); !support.empty()) {
        env_map["UFC4_UI_DIR"] = (support / "scripts" / "ufc4_ui").string();
        env_map["UFC4_CONFIG"] = ConfigFilePath().string(); // the options changed there
        env_map["UFC4MONS_VERSION"] = PackageVersion(support);
        if (const fs::path recipes = support / "recipes.bin"; fs::is_regular_file(recipes, ec))
            env_map["BB_RECIPES"] = recipes.string(); // shaders prepared before their first use (vk_recipes.h)
        env_map["BB_SKIP_MOVIE_FILE"] = (support / "share" / "skip_movie.mkv").string(); // used with BB_SKIP_MOVIES=1
    }
    if (!run_dir.empty()) {
        std::ofstream ef(run_dir / "effective_env.txt", std::ios::trunc);
        ef << "preset=" << PresetName(static_cast<MeasurePreset>(cfg.measure_preset)) << "\n"
           << "tdp_label=" << cfg.tdp_label << "\n";
        for (const auto& [k, v] : env_map) {
            if (k == "BB_FRAME_LOG") {
                ef << k << "=<RUN_DIR>/frames.csv\n";
            } else {
                ef << k << "=" << v << "\n";
            }
        }
#ifndef _WIN32
        std::ofstream sf(run_dir / "system_info.txt", std::ios::trunc);
        struct utsname un{};
        if (uname(&un) == 0) {
            sf << "kernel=" << un.sysname << " " << un.release << " " << un.machine << "\n";
        }
        std::ifstream osr("/etc/os-release");
        std::string ol;
        while (std::getline(osr, ol)) {
            if (ol.rfind("PRETTY_NAME=", 0) == 0) {
                sf << ol << "\n";
                break;
            }
        }
        std::ifstream cpu("/proc/cpuinfo");
        while (std::getline(cpu, ol)) {
            if (ol.rfind("model name", 0) == 0) {
                sf << ol << "\n";
                break;
            }
        }
#endif
    }

#ifdef _WIN32
    for (const auto& [k, v] : env_map) {
        SetEnvironmentVariableA(k.c_str(), v.c_str());
    }
    const fs::path log = (run_dir.empty() ? WritableBaseDir() : run_dir) / "runtime.log";
    res.log = log;
    DWORD code = 0, error = 0;
    if (!RunProcessWin({runtime_bin.string(), (cache_dir / "boot-linked.bin").string(), "--app0", cfg.game_dir,
                        "--user", user_dir.string(), "--import-names", (cache_dir / "import_names.txt").string(),
                        "--content-profile", (cache_dir / "content.bin").string(), "--tls-loads",
                        std::to_string(tls_loads), "--timeout", "0"},
                       runtime_bin.parent_path(), log, code, error)) {
        res.error = std::string(T(Text::StartFailed)) + " (" + std::to_string(error) + ")";
        res.exit_code = kExitStart;
        return res;
    }
    res.exit_code = static_cast<int>(code);
#else
    SessionRecorder recorder;
    res.log = (run_dir.empty() ? WritableBaseDir() : run_dir) / "runtime.log";
    if (!run_dir.empty()) {
        std::ifstream version(ResolveSupportRoot(runtime_bin.parent_path()) / "VERSION");
        std::ofstream(run_dir / "version.txt") << version.rdbuf();
    }
    pid_t pid = fork();
    if (pid == 0) {
        if (const int log_fd = open(res.log.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644); log_fd >= 0) {
            dup2(log_fd, STDOUT_FILENO);
            dup2(log_fd, STDERR_FILENO);
            close(log_fd);
        }
        for (const auto& [k, v] : env_map) {
            setenv(k.c_str(), v.c_str(), 1);
        }
        std::string rt = runtime_bin.string();
        std::string boot_bin = (cache_dir / "boot-linked.bin").string();
        std::string gd = cfg.game_dir;
        std::string ud = user_dir.string();
        std::string imp = (cache_dir / "import_names.txt").string();
        std::string cprof = (cache_dir / "content.bin").string();
        std::string tls_str = std::to_string(tls_loads);
        char* argv[] = {
            rt.data(), boot_bin.data(),
            const_cast<char*>("--app0"), gd.data(),
            const_cast<char*>("--user"), ud.data(),
            const_cast<char*>("--import-names"), imp.data(),
            const_cast<char*>("--content-profile"), cprof.data(),
            const_cast<char*>("--tls-loads"), tls_str.data(),
            const_cast<char*>("--timeout"), const_cast<char*>("0"),
            nullptr
        };
        execv(rt.c_str(), argv);
        _exit(127);
    } else if (pid > 0) {
        if (!run_dir.empty()) {
            PackMeasurements(ResolveSupportRoot(runtime_bin.parent_path()), pid, run_dir);
            recorder.Start(run_dir, pid);
        }
        int status = 0;
        waitpid(pid, &status, 0);
        res.exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : WIFSIGNALED(status) ? 128 + WTERMSIG(status) : -1;
    } else {
        res.error = std::string(T(Text::StartFailed)) + " (fork).";
        res.exit_code = kExitStart;
    }
    recorder.Stop();
    if (run_dir.empty() && !res.Crashed()) fs::remove(res.log, ec); // no records unless the player asked for them
#endif
    if (!run_dir.empty()) {
        if (res.Crashed()) { // the packer removes the session's folder; the error report reads the log after it
            const fs::path kept = WritableBaseDir() / "runtime.log";
            fs::copy_file(res.log, kept, fs::copy_options::overwrite_existing, ec);
            if (!ec) res.log = kept;
        }
        WriteFrameSummaryJson(run_dir / "frames.csv", run_dir / "summary.json"); // the packer waits for it
#ifdef _WIN32
        // Nothing ends the launcher with the game here: packed at once, with any session left from before.
        RunTool(runtime_bin.parent_path(), "ally_medicao.py", {"pack", MeasurementsDir().string(), MeasurementsZipDir().string()});
#endif
    }
    return res;
}

inline std::string RunCareerCheatToolSync(const fs::path& exe_dir, const std::vector<std::string>& args);
inline std::vector<std::vector<std::string>> RunSaveTool(const fs::path& exe_dir, std::vector<std::string> args);

/// Copies the save if it changed (tools/ufc4_saves.py, the last 5 stay). False: no save yet, or no copy.
inline bool CopySave(const fs::path& exe_dir) {
    const auto rows = RunSaveTool(exe_dir, {"backup"});
    return !rows.empty() && (rows[0][0] == "COPIED" || rows[0][0] == "SAME");
}

/// "Prepare shaders": the runtime works on its own while the launcher stays open.
class ShaderPreparer {
public:
    ~ShaderPreparer() {
        Stop();
        if (worker.joinable()) worker.join();
    }
    void Start(const Config& cfg, const fs::path& runtime_bin) {
        if (running) return;
        if (worker.joinable()) worker.join();
        std::error_code ec;
        fs::remove(ShadersStopFile(), ec);
        // The answer of an earlier run is not this one's.
        fs::remove(WritableBaseDir() / "runtime.log", ec);
        progress.clear();
        next_look = {};
        running = true;
        worker = std::thread([this, cfg, runtime_bin] {
            result = LaunchRuntimeSync(cfg, runtime_bin, true);
            done = true;
            running = false;
        });
    }
    /// It ends in a moment, with what is ready saved.
    void Stop() {
        if (running) std::ofstream(ShadersStopFile()) << "1\n";
    }
    bool Busy() const { return running; }
    /// Once after each run, with its result.
    bool Finished(LaunchResult& out) {
        if (running || !done.exchange(false)) return false;
        worker.join();
        std::error_code ec;
        fs::remove(ShadersStopFile(), ec);
        out = result;
        return true;
    }
    /// "120 / 681", from the last line of the runtime's log that says so; empty before the first.
    const std::string& Progress() {
        const auto now = std::chrono::steady_clock::now();
        if (now < next_look) return progress;
        next_look = now + std::chrono::milliseconds(200);
        std::ifstream f(WritableBaseDir() / "runtime.log", std::ios::binary | std::ios::ate);
        if (!f) return progress;
        const std::streamoff size = f.tellg(), from = std::max<std::streamoff>(0, size - 4096);
        std::string text(static_cast<size_t>(size - from), '\0');
        f.seekg(from);
        f.read(text.data(), static_cast<std::streamsize>(text.size()));
        const std::string mark = "shaders: ";
        const size_t end = text.rfind('\n');
        const size_t at = end == std::string::npos ? end : text.rfind("\n" + mark, end - (end ? 1 : 0));
        if (at != std::string::npos) {
            const size_t first = at + 1 + mark.size();
            progress = text.substr(first, text.find_first_of("\r\n", first) - first);
        }
        return progress;
    }
private:
    std::thread worker;
    std::atomic<bool> running{false}, done{false};
    LaunchResult result; // the worker's while `running`
    std::string progress;
    std::chrono::steady_clock::time_point next_look{};
};

/// What the game's menu left for when the game is closed (user/on_restart, src/ufc4_menu.c): the career's save.
/// The answers go to user/on_restart.log.
inline void RunMenuTasks(const fs::path& exe_dir) {
    const fs::path user = WritableBaseDir() / "user", file = user / "on_restart";
    std::error_code ec;
    if (!fs::is_regular_file(file, ec)) return;
    std::map<std::string, std::string> tasks;
    {
        std::ifstream f(file);
        for (std::string line; std::getline(f, line);)
            if (const size_t at = line.find('='); at != std::string::npos) tasks[line.substr(0, at)] = line.substr(at + 1);
    }
    fs::remove(file, ec); // before the work: a problem does not repeat at every start
    std::ofstream log(user / "on_restart.log");
    if (tasks.count("undo")) log << RunCareerCheatToolSync(exe_dir, {"--restore"}) << "\n";
    std::vector<std::string> args = {"--offline"};
    if (tasks.count("evo")) args.insert(args.end(), {"--set-evo", tasks["evo"]});
    if (tasks.count("money")) args.insert(args.end(), {"--set-money", tasks["money"]});
    if (args.size() > 1) {
        log << RunCareerCheatToolSync(exe_dir, args) << "\n";
        std::ofstream(user / "save_edited") << "1\n"; // unlocks from now are Casual in RecompLauncher
    }
}

/// Runs the game, again for as long as its menu asks for a restart (the file `restart`, src/ufc4_menu.c), and
/// takes the options changed there into `cfg`.
inline LaunchResult PlayGame(Config& cfg, const fs::path& runtime_bin, const fs::path& exe_dir) {
    const fs::path asked = WritableBaseDir() / "user" / "restart";
    std::error_code ec;
    LaunchResult res;
    do {
        fs::remove(asked, ec);
        // Before the game and the menu's tasks change it, and after: Steam may close the launcher with the game.
        const bool safe = CopySave(exe_dir);
        RunMenuTasks(exe_dir);
        res = LaunchRuntimeSync(cfg, runtime_bin);
        res.save_safe = safe;
        cfg = LoadConfig();
        cfg.fps_limit = ReadGameSetting("fps_limit", cfg.fps_limit);
    } while (res.error.empty() && fs::exists(asked, ec));
    CopySave(exe_dir);
    RunMenuTasks(exe_dir);
    return res;
}

struct UnlockedTrophy {
    int id = 0;
    int user = 1;
    std::string unlocked_at;
};

inline fs::path ResolveTrophyFile() {
    std::error_code ec;
    const fs::path base = WritableBaseDir() / "user" / "trophies";
    const std::string names[] = {ActiveTitle() + ".json", ActiveTitle() + "_trophies.json"};
    for (const std::string& n : names) {
        fs::path cand = base / n;
        if (fs::is_regular_file(cand, ec)) return cand;
    }
    return base / (ActiveTitle() + ".json");
}

inline std::vector<UnlockedTrophy> LoadUnlockedTrophies(fs::path& file_out) {
    file_out = ResolveTrophyFile();
    std::vector<UnlockedTrophy> out;
    std::ifstream f(file_out);
    if (!f) return out;
    std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    size_t pos = 0;
    while ((pos = text.find("\"id\"", pos)) != std::string::npos) {
        size_t colon = text.find(':', pos);
        if (colon == std::string::npos) break;
        UnlockedTrophy t;
        try {
            t.id = std::stoi(text.substr(colon + 1));
        } catch (...) {
            pos = colon + 1;
            continue;
        }
        size_t brace_end = text.find('}', colon);
        if (brace_end == std::string::npos) brace_end = text.size();
        const std::string entry = text.substr(colon, brace_end - colon);
        auto upos = entry.find("\"user\"");
        if (upos != std::string::npos) {
            auto uc = entry.find(':', upos);
            if (uc != std::string::npos) {
                try { t.user = std::stoi(entry.substr(uc + 1)); } catch (...) {}
            }
        }
        auto apos = entry.find("\"at\"");
        if (apos != std::string::npos) {
            auto q1 = entry.find('"', apos + 4);
            if (q1 != std::string::npos) {
                auto q2 = entry.find('"', q1 + 1);
                if (q2 != std::string::npos) t.unlocked_at = entry.substr(q1 + 1, q2 - q1 - 1);
            }
        }
        out.push_back(t);
        pos = brace_end;
    }
    std::sort(out.begin(), out.end(), [](const UnlockedTrophy& a, const UnlockedTrophy& b) {
        return a.id < b.id;
    });
    return out;
}

inline uint64_t MeasureShaderCacheBytes() {
    std::error_code ec;
    const fs::path cdir = WritableBaseDir() / "user" / "cache";
    if (!fs::is_directory(cdir, ec)) return 0;
    uint64_t total = 0;
    for (const auto& e : fs::recursive_directory_iterator(cdir, ec)) {
        if (e.is_regular_file(ec)) {
            total += static_cast<uint64_t>(e.file_size(ec));
        }
    }
    return total;
}

inline std::string ClearShaderCacheSafe() {
    std::error_code ec;
    const fs::path base = WritableBaseDir() / "user";
    const fs::path cdir = base / "cache";
    if (!fs::is_directory(cdir, ec)) {
        return T(Text::ClearCacheEmpty);
    }
    // Module 11 safety: strictly operate inside user/cache; never touch savedata or trophies.
    uint64_t removed_files = 0;
    for (const auto& e : fs::directory_iterator(cdir, ec)) {
        removed_files += fs::remove_all(e.path(), ec);
    }
    return T(Text::ClearCacheDone) + std::to_string(removed_files) + ".";
}

inline fs::path CareerSaveSlotPath() {
    return WritableBaseDir() / "user" / "savedata" / "1" / ActiveTitle() / "CAREERSAVE0";
}

/// Runs tools/`name` of the package and waits; what it printed, as it is. Empty: it could not run.
inline std::string RunTool(const fs::path& exe_dir, const char* name, const std::vector<std::string>& args) {
    const fs::path support = ResolveSupportRoot(exe_dir);
    std::error_code ec;
    const fs::path script = support.empty() ? fs::path() : (support / "tools" / name);
    if (script.empty() || !fs::is_regular_file(script, ec)) {
        return std::string(T(Text::ToolNotFound)) + "tools/" + name;
    }
#ifdef _WIN32
    return RunPythonToolWin(script, support, args);
#else
    int pipefd[2];
    if (pipe(pipefd) != 0) return std::string(T(Text::StartFailed)) + " (pipe).";
    pid_t pid = fork();
    if (pid == 0) {
        close(pipefd[0]);
        dup2(pipefd[1], STDOUT_FILENO);
        dup2(pipefd[1], STDERR_FILENO);
        close(pipefd[1]);
        unsetenv("LD_LIBRARY_PATH"); // points into this AppImage
        std::vector<std::string> storage = {"python3", "-B", script.string()};
        for (const auto& a : args) storage.push_back(a);
        std::vector<char*> argv;
        for (auto& s : storage) argv.push_back(s.data());
        argv.push_back(nullptr);
        execvp("python3", argv.data());
        _exit(127);
    }
    close(pipefd[1]);
    std::string output;
    char buf[512];
    ssize_t n;
    while ((n = read(pipefd[0], buf, sizeof(buf))) > 0) {
        output.append(buf, static_cast<size_t>(n));
    }
    close(pipefd[0]);
    int st = 0;
    if (pid > 0) waitpid(pid, &st, 0);
    while (!output.empty() && (output.back() == '\n' || output.back() == '\r')) output.pop_back();
    return output;
#endif
}

/// The lines of an answer whose fields are separated by tabs (tools/ufc4_saves.py, tools/ufc4_error_report.py).
inline std::vector<std::vector<std::string>> ToolRows(const std::string& output) {
    std::vector<std::vector<std::string>> rows;
    std::stringstream lines(output);
    for (std::string line; std::getline(lines, line);) {
        std::vector<std::string> row;
        std::stringstream fields(line);
        for (std::string field; std::getline(fields, field, '\t');) row.push_back(field);
        if (!row.empty()) rows.push_back(row);
    }
    return rows;
}

inline std::vector<std::vector<std::string>> RunSaveTool(const fs::path& exe_dir, std::vector<std::string> args) {
    args.insert(args.begin(), {(WritableBaseDir() / "user").string(), ActiveTitle()});
    return ToolRows(RunTool(exe_dir, "ufc4_saves.py", args));
}

/// Where files made for the player go: beside the program, else Downloads, else the data folder.
inline std::vector<std::string> ExportFolders(const fs::path& exe_dir) {
    std::vector<std::string> out;
#ifdef _WIN32
    out.push_back(exe_dir.string());
#else
    (void)exe_dir;
    if (const char* image = std::getenv("APPIMAGE"); image && *image) out.push_back(fs::path(image).parent_path().string());
#endif
    if (const fs::path downloads = DownloadsDir(); !downloads.empty()) out.push_back(downloads.string());
    out.push_back(WritableBaseDir().string());
    return out;
}

inline std::string RunCareerCheatToolSync(const fs::path& exe_dir, const std::vector<std::string>& args) {
    std::vector<std::string> tool_args{CareerSaveSlotPath().string()};
    tool_args.insert(tool_args.end(), args.begin(), args.end());
    const std::string output = RunTool(exe_dir, "ufc4_career_cheats.py", tool_args);
    return output.empty() ? T(Text::ToolDone) : TranslateToolOutput(output);
}

} // namespace ufc4mons
