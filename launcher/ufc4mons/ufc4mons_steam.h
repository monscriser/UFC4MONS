// SPDX-License-Identifier: GPL-2.0-or-later
// UFC4MONS Linux/Ally Steam Non-Steam Shortcut (shortcuts.vdf) + SteamGridDB artwork helper.
#pragma once

#include "ufc4mons_i18n.h"

#include <strings.h>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace ufc4mons {
namespace steam {

namespace fs = std::filesystem;

inline uint32_t Crc32(const std::string& s) {
    uint32_t crc = 0xFFFFFFFFu;
    for (unsigned char b : s) {
        crc ^= b;
        for (int i = 0; i < 8; ++i) {
            crc = (crc & 1u) ? ((crc >> 1) ^ 0xEDB88320u) : (crc >> 1);
        }
    }
    return ~crc;
}

inline uint32_t ComputeShortcutAppId(const std::string& exe_quoted, const std::string& app_name) {
    return Crc32(exe_quoted + app_name) | 0x80000000u;
}

struct VdfEntry {
    std::map<std::string, std::string> strings;
    std::map<std::string, uint32_t> ints;
    std::map<std::string, std::string> tags;
};

inline std::vector<VdfEntry> ReadShortcutsVdf(const fs::path& path) {
    std::vector<VdfEntry> out;
    std::ifstream f(path, std::ios::binary);
    if (!f) return out;
    std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    size_t i = 0;
    auto read_z = [&]() -> std::string {
        size_t s = i;
        while (i < b.size() && b[i] != 0) ++i;
        std::string r(reinterpret_cast<const char*>(b.data() + s), i - s);
        if (i < b.size()) ++i;
        return r;
    };
    if (i >= b.size() || b[i++] != 0x00) return out;
    if (read_z() != "shortcuts") return out;
    while (i < b.size() && b[i] != 0x08) {
        if (b[i++] != 0x00) break;
        (void)read_z(); // index
        VdfEntry e;
        while (i < b.size() && b[i] != 0x08) {
            uint8_t t = b[i++];
            std::string k = read_z();
            if (t == 0x01) {
                e.strings[k] = read_z();
            } else if (t == 0x02) {
                if (i + 4 > b.size()) break;
                uint32_t v = 0;
                std::memcpy(&v, b.data() + i, 4);
                i += 4;
                e.ints[k] = v;
            } else if (t == 0x00) {
                while (i < b.size() && b[i] != 0x08) {
                    uint8_t st = b[i++];
                    std::string sk = read_z();
                    if (st == 0x01) {
                        std::string sv = read_z();
                        if (k == "tags") e.tags[sk] = sv;
                    } else if (st == 0x02) {
                        i += 4;
                    }
                }
                if (i < b.size() && b[i] == 0x08) ++i;
            } else {
                break;
            }
        }
        if (i < b.size() && b[i] == 0x08) ++i;
        out.push_back(std::move(e));
    }
    return out;
}

inline bool WriteShortcutsVdf(const fs::path& path, const std::vector<VdfEntry>& entries) {
    std::vector<uint8_t> buf;
    auto wz = [&](const std::string& s) {
        buf.insert(buf.end(), s.begin(), s.end());
        buf.push_back(0);
    };
    buf.push_back(0x00);
    wz("shortcuts");
    for (size_t idx = 0; idx < entries.size(); ++idx) {
        const auto& e = entries[idx];
        buf.push_back(0x00);
        wz(std::to_string(idx));
        for (const auto& [k, v] : e.ints) {
            buf.push_back(0x02);
            wz(k);
            uint8_t raw[4];
            std::memcpy(raw, &v, 4);
            buf.insert(buf.end(), raw, raw + 4);
        }
        for (const auto& [k, v] : e.strings) {
            buf.push_back(0x01);
            wz(k);
            wz(v);
        }
        buf.push_back(0x00);
        wz("tags");
        for (const auto& [tk, tv] : e.tags) {
            buf.push_back(0x01);
            wz(tk);
            wz(tv);
        }
        buf.push_back(0x08);
        buf.push_back(0x08);
    }
    buf.push_back(0x08);
    buf.push_back(0x08);

    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    if (fs::exists(path, ec)) {
        fs::path bak = path.string() + ".bak";
        if (!fs::exists(bak, ec)) {
            fs::copy_file(path, bak, ec);
        }
    }
    fs::path tmp = path.string() + ".tmp";
    std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write(reinterpret_cast<const char*>(buf.data()), static_cast<std::streamsize>(buf.size()));
    f.flush();
    if (!f) return false;
    f.close();
    fs::rename(tmp, path, ec);
    return !ec;
}

inline std::vector<fs::path> FindLinuxSteamUserDirs(const fs::path& override_userdata = {}) {
    std::vector<fs::path> res;
    std::error_code ec;
    std::vector<fs::path> candidates;
    if (!override_userdata.empty()) {
        candidates.push_back(override_userdata);
#ifdef _WIN32
    } else if (const char* pf = std::getenv("ProgramFiles(x86)"); pf && *pf) { // default install only
        candidates.push_back(fs::path(pf) / "Steam" / "userdata");
#endif
    } else if (const char* home = std::getenv("HOME"); home && *home) {
        candidates.push_back(fs::path(home) / ".local" / "share" / "Steam" / "userdata");
        candidates.push_back(fs::path(home) / ".steam" / "steam" / "userdata");
    }
    for (const auto& ud : candidates) {
        if (!fs::is_directory(ud, ec)) continue;
        for (const auto& e : fs::directory_iterator(ud, ec)) {
            if (!e.is_directory(ec)) continue;
            const std::string name = e.path().filename().string();
            if (name != "0" && !name.empty() &&
                std::all_of(name.begin(), name.end(), [](unsigned char c) { return std::isdigit(c); })) {
                res.push_back(e.path());
            }
        }
        if (!res.empty()) break;
    }
    return res;
}

inline std::string AddToSteamLinux(const fs::path& exe_dir,
                                   const fs::path& data_dir,
                                   const fs::path& override_userdata = {}) {
    const auto user_dirs = FindLinuxSteamUserDirs(override_userdata);
    if (user_dirs.empty()) {
        return T(Text::SteamNotFound);
    }
    const char* appimg = std::getenv("APPIMAGE");
    fs::path target_exe = (appimg && *appimg) ? fs::path(appimg) : (exe_dir / "ufc4mons-launcher");
#ifdef _WIN32
    target_exe += ".exe";
    char self[32768]; // launcher.exe in the package
    if (const DWORD n = GetModuleFileNameA(nullptr, self, sizeof(self)); n > 0 && n < sizeof(self)) target_exe = self;
#endif
    std::error_code ec;
    target_exe = fs::weakly_canonical(target_exe, ec);
    const std::string app_name = "EA SPORTS UFC 4";
    const std::string exe_quoted = "\"" + target_exe.string() + "\"";
    const std::string start_dir = "\"" + target_exe.parent_path().string() + "\"";
    const uint32_t app_id = ComputeShortcutAppId(exe_quoted, app_name);

    fs::path art_dir = exe_dir / "../share/ufc4mons/assets";
    if (!fs::is_directory(art_dir, ec)) art_dir = exe_dir / "data/assets"; // Windows package
    if (!fs::is_directory(art_dir, ec)) art_dir = exe_dir / "../../launcher/ufc4mons/assets"; // build tree
    if (!fs::is_directory(art_dir, ec)) art_dir = exe_dir / "../../../launcher/ufc4mons/assets"; // out/windows/bin
    // Steam reads the icon at every start; the AppImage's own files are gone when it closes.
    const fs::path icon = data_dir / "steam_icon.png";
    fs::create_directories(data_dir, ec);
    fs::copy_file(art_dir / "steam_icon.png", icon, fs::copy_options::overwrite_existing, ec);
    int profiles = 0;
    for (const auto& udir : user_dirs) {
        const fs::path cfg_dir = udir / "config";
        const fs::path vdf_path = cfg_dir / "shortcuts.vdf";
        const fs::path grid_dir = cfg_dir / "grid";
        fs::create_directories(grid_dir, ec);

        auto entries = ReadShortcutsVdf(vdf_path);
        VdfEntry entry;
        entry.ints["appid"] = app_id;
        entry.ints["IsHidden"] = 0;
        entry.ints["AllowDesktopConfig"] = 1;
        entry.ints["AllowOverlay"] = 1;
        entry.ints["OpenVR"] = 0;
        entry.ints["Devkit"] = 0;
        entry.ints["LastPlayTime"] = 0;
        entry.strings["AppName"] = app_name;
        entry.strings["Exe"] = exe_quoted;
        entry.strings["StartDir"] = start_dir;
        entry.strings["icon"] = icon.string();
        entry.strings["ShortcutPath"] = "";
        entry.strings["LaunchOptions"] = "--play"; // straight into the game
        entry.strings["DevkitGameID"] = "";
        entry.tags["0"] = "UFC4MONS";

        bool replaced = false;
        for (auto& existing : entries) {
            // Steam writes some keys back in lower case ("appname"). A shortcut of the same name to
            // another program (another way to run the game) is the player's: kept.
            std::string name, exe;
            for (const auto& [key, value] : existing.strings) {
                if (strcasecmp(key.c_str(), "AppName") == 0) name = value;
                if (strcasecmp(key.c_str(), "Exe") == 0) exe = value;
            }
            if (name == app_name && (exe == exe_quoted || exe.find("UFC4MONS") != std::string::npos ||
                                     exe.find("ufc4mons") != std::string::npos)) {
                existing = entry;
                replaced = true;
                break;
            }
        }
        if (!replaced) entries.push_back(entry);
        if (!WriteShortcutsVdf(vdf_path, entries)) {
            return T(Text::WriteFailed) + vdf_path.string();
        }

        // The pictures of the library: portrait (600x900), wide (920x430), the page's background (1920x620), the logo
        // over it and the icon. Adding again brings the package's own back.
        const std::string id = std::to_string(app_id);
        const std::pair<const char*, std::string> art[] = {{"cover_p.png", id + "p.png"}, {"cover_wide.png", id + ".png"},
            {"cover_hero.png", id + "_hero.png"}, {"cover_logo.png", id + "_logo.png"}, {"steam_icon.png", id + "_icon.png"}};
        for (const auto& [from, to] : art) fs::copy_file(art_dir / from, grid_dir / to, fs::copy_options::overwrite_existing, ec);
        // Where the logo stands on the background; a place the player chose stays.
        if (const fs::path place = grid_dir / (id + ".json"); !fs::exists(place, ec))
            std::ofstream(place) << R"({"nVersion":1,"logoPosition":{"pinnedPosition":"BottomCenter","nWidthPct":42,"nHeightPct":52}})";
        ++profiles;
    }
    return T(Text::SteamAdded) + std::to_string(profiles) + ".";
}

} // namespace steam
} // namespace ufc4mons
