// SPDX-License-Identifier: GPL-2.0-or-later
// UFC4MONS External Launcher — Faithful visual implementation of Inicio.png & Abas.jpg
// Responsive SDL3 + SDLRenderer3 + Dear ImGui (720p/800p/1080p/1440p/HiDPI/Steam Game Mode).
// Full-bleed fight.png art, Barlow fonts, slanted lime #CEFA0A + purple #8B5CF6 JOGAR button,
// bottom slanted tab bar, in-app controller/touch folder browser, Steam shortcut + cover art.
// Zero references to F1 or START+SELECT in-game overlays.
#include "ufc4mons_config.h"
#include "ufc4mons_steam.h"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace {

using namespace ufc4mons;

constexpr ImU32 kColLime = IM_COL32(206, 250, 10, 255);        // #CEFA0A
constexpr ImU32 kColLimeHover = IM_COL32(224, 255, 64, 255);
constexpr ImU32 kColPurple = IM_COL32(147, 51, 234, 255);      // #9333EA
constexpr ImU32 kColBlack = IM_COL32(10, 12, 16, 255);
constexpr ImU32 kColWhite = IM_COL32(248, 250, 252, 255);
constexpr ImU32 kColMuted = IM_COL32(168, 178, 194, 255);
constexpr ImU32 kColTopBar = IM_COL32(11, 14, 20, 240);
constexpr ImU32 kColBotBar = IM_COL32(11, 14, 20, 248);
constexpr ImU32 kColRowBg = IM_COL32(26, 27, 42, 215);

enum class Tab : int {
    Home = 0,
    Graphics = 1,
    Performance = 2,
    Measurement = 3,
    Trophies = 4,
    Controls = 5,
    System = 6,
    Count = 7,
};

/// Asks SDL for the languages of the system, best first; the environment is the fallback.
void DetectSystemLanguage() {
    std::vector<std::string> tags;
    int count = 0;
    if (SDL_Locale** locales = SDL_GetPreferredLocales(&count)) {
        for (int i = 0; i < count; ++i) {
            tags.push_back(std::string(locales[i]->language) +
                           (locales[i]->country ? std::string("_") + locales[i]->country : ""));
        }
        SDL_free(locales);
    }
    DetectedLanguage() = PickSystemLanguage(tags.empty() ? LanguageTagsFromEnv() : tags);
}

std::string LanguageOptionName(int language) {
    const std::string name = ResolveLanguage(language).name;
    return language == kLangAuto ? std::string(T(Text::Automatic)) + "  ·  " + name : name;
}

/// "pt_BR · Português (BR)", or "ja_JP (no translation, uses English)".
std::string DescribeDetectedLanguage() {
    const SystemLanguage& sys = DetectedLanguage();
    if (!sys.tag.empty() && !sys.translated) return sys.tag + " (" + T(Text::LanguageNotTranslated) + ").";
    return (sys.tag.empty() ? std::string(T(Text::LanguageUnknown)) : sys.tag) + "  ·  " +
           kLanguages[sys.language].name + ".";
}

fs::path ResolveAssetFile(const fs::path& exe_dir, const char* filename) {
    std::error_code ec;
    const fs::path dirs[] = {
        exe_dir / ".." / "share" / "ufc4mons" / "assets",
        exe_dir / "share" / "ufc4mons" / "assets",
        exe_dir / "assets",
        exe_dir / ".." / ".." / "launcher" / "ufc4mons" / "assets",
        fs::path("/home/monscriser/UFC4MONS_WORK/source/launcher/ufc4mons/assets"),
    };
    for (const auto& d : dirs) {
        fs::path p = d / filename;
        if (fs::is_regular_file(p, ec)) return p;
    }
    return {};
}

struct InAppFolderBrowser {
    bool open = false;
    fs::path current;
    std::vector<fs::path> subdirs;
    int selected = 0;
    std::string error;

    void Open(const std::string& initial) {
        std::error_code ec;
        if (!initial.empty() && fs::is_directory(initial, ec)) {
            current = fs::path(initial);
        } else if (const char* home = std::getenv("HOME"); home && *home) {
            current = fs::path(home);
        } else {
            current = fs::current_path();
        }
        Refresh();
        open = true;
    }

    void Refresh() {
        subdirs.clear();
        error.clear();
        selected = 0;
        std::error_code ec;
        for (const auto& e : fs::directory_iterator(current, ec)) {
            if (e.is_directory(ec)) {
                const auto name = e.path().filename().string();
                if (!name.empty() && name[0] != '.') subdirs.push_back(e.path());
            }
        }
        if (ec) error = ec.message();
        std::sort(subdirs.begin(), subdirs.end());
    }
};

struct RowItem {
    std::string label;
    std::string value;
    std::string desc;
    bool has_arrows = false;
    std::function<void(int)> adjust; // -1 left, +1 right, 0 activate
};

void DrawSlantedQuad(ImDrawList* dl, ImVec2 p0, ImVec2 p1, float skew, ImU32 col) {
    ImVec2 pts[4] = {
        ImVec2(p0.x + skew, p0.y),
        ImVec2(p1.x + skew, p0.y),
        ImVec2(p1.x, p1.y),
        ImVec2(p0.x, p1.y),
    };
    dl->AddConvexPolyFilled(pts, 4, col);
}

/// Icons drawn for UFC4MONS on a 24x24 grid: one line weight, `accent` for the detail.
struct IconPen {
    ImDrawList* dl;
    ImVec2 o;
    float k;
    ImU32 col, accent;
    float w;
    ImVec2 At(float x, float y) const { return ImVec2(o.x + x * k, o.y + y * k); }
    void Line(std::initializer_list<ImVec2> pts, ImU32 c, bool closed = false) const {
        for (const ImVec2& p : pts) dl->PathLineTo(At(p.x, p.y));
        dl->PathStroke(c, closed ? ImDrawFlags_Closed : 0, w);
    }
    void Fill(std::initializer_list<ImVec2> pts, ImU32 c) const {
        for (const ImVec2& p : pts) dl->PathLineTo(At(p.x, p.y));
        dl->PathFillConcave(c);
    }
    void Ring(float x, float y, float r, ImU32 c) const { dl->AddCircle(At(x, y), r * k, c, 0, w); }
    void Dot(float x, float y, float r, ImU32 c) const { dl->AddCircleFilled(At(x, y), r * k, c); }
    void Octagon(float x, float y, float r, ImU32 c, bool filled = false) const {
        for (int i = 0; i < 8; ++i) {
            const float a = (i + 0.5f) * 3.14159265f / 4.0f;
            dl->PathLineTo(At(x + r * std::cos(a), y + r * std::sin(a)));
        }
        if (filled) dl->PathFillConvex(c);
        else dl->PathStroke(c, ImDrawFlags_Closed, w);
    }
};

enum class Icon { Cage, Screen, Bolt, Gauge, Belt, Pad, Gear, Folder, Minimize, Close, Up, Down, Left, Right, Keyboard };

void DrawIcon(ImDrawList* dl, Icon icon, ImVec2 pos, float size, ImU32 col, ImU32 accent) {
    const IconPen p{dl, pos, size / 24.0f, col, accent, std::max(1.2f, size * 0.078f)};
    switch (icon) {
    case Icon::Cage: // the octagon seen from above, the "4" of the logo in its centre
        p.Octagon(12, 12, 11, col);
        p.Line({{13.5f, 17.5f}, {15.0f, 6.5f}, {8.0f, 14.2f}, {16.5f, 14.2f}}, accent);
        break;
    case Icon::Screen: // a display with a slanted reflection
        p.Line({{2, 4}, {22, 4}, {22, 17}, {2, 17}}, col, true);
        p.Line({{8, 21}, {16, 21}}, col);
        p.Fill({{8.5f, 7}, {11, 7}, {8, 14}, {5.5f, 14}}, accent);
        p.Fill({{13, 7}, {15.5f, 7}, {12.5f, 14}, {10, 14}}, accent);
        break;
    case Icon::Bolt:
        p.Fill({{14.5f, 1.5f}, {4.5f, 13.5f}, {11, 13.5f}, {9, 22.5f}, {19.5f, 9.8f}, {12.8f, 9.8f}}, accent);
        break;
    case Icon::Gauge:
        dl->PathArcTo(p.At(12, 14), 10 * p.k, 3.14159265f * 0.92f, 3.14159265f * 2.08f, 24);
        dl->PathStroke(col, 0, p.w);
        p.Line({{12, 14}, {17, 8}}, accent);
        p.Dot(12, 14, 2.1f, accent);
        p.Line({{6.5f, 20}, {17.5f, 20}}, col);
        break;
    case Icon::Belt: // a championship belt
        p.Line({{1.5f, 8.5f}, {6, 7.2f}, {6, 16.8f}, {1.5f, 15.5f}}, col, true);
        p.Line({{22.5f, 8.5f}, {18, 7.2f}, {18, 16.8f}, {22.5f, 15.5f}}, col, true);
        p.Octagon(12, 12, 7, col);
        p.Fill({{12, 8.2f}, {13.1f, 10.8f}, {15.8f, 11}, {13.7f, 12.7f}, {14.4f, 15.4f}, {12, 13.9f},
                {9.6f, 15.4f}, {10.3f, 12.7f}, {8.2f, 11}, {10.9f, 10.8f}}, accent);
        break;
    case Icon::Pad:
        p.Line({{6.5f, 6}, {17.5f, 6}, {20.5f, 9}, {22.5f, 17}, {20.8f, 19}, {18.8f, 18.4f}, {16, 15},
                {8, 15}, {5.2f, 18.4f}, {3.2f, 19}, {1.5f, 17}, {3.5f, 9}}, col, true);
        p.Line({{8, 8.4f}, {8, 12.4f}}, accent);
        p.Line({{6, 10.4f}, {10, 10.4f}}, accent);
        p.Dot(14.6f, 11.6f, 1.25f, accent);
        p.Dot(17.2f, 9.2f, 1.25f, accent);
        break;
    case Icon::Gear: // an octagonal nut
        for (int i = 0; i < 8; ++i) {
            const float a = i * 3.14159265f / 4.0f;
            dl->AddLine(p.At(12 + 8.6f * std::cos(a), 12 + 8.6f * std::sin(a)),
                        p.At(12 + 11.4f * std::cos(a), 12 + 11.4f * std::sin(a)), col, p.w * 1.9f);
        }
        p.Octagon(12, 12, 8.4f, col);
        p.Octagon(12, 12, 3.6f, accent);
        break;
    case Icon::Folder:
        p.Line({{2, 4.5f}, {9, 4.5f}, {11.4f, 7.5f}, {22, 7.5f}, {22, 20}, {2, 20}}, col, true);
        p.Fill({{6.4f, 11.5f}, {18.6f, 11.5f}, {17.6f, 13.7f}, {5.4f, 13.7f}}, accent);
        break;
    case Icon::Minimize: p.Line({{4, 13}, {20, 13}}, col); break;
    case Icon::Close:
        p.Line({{5, 5}, {19, 19}}, col);
        p.Line({{19, 5}, {5, 19}}, col);
        break;
    case Icon::Up: p.Line({{5, 15.5f}, {12, 8.5f}, {19, 15.5f}}, col); break;
    case Icon::Down: p.Line({{5, 8.5f}, {12, 15.5f}, {19, 8.5f}}, col); break;
    case Icon::Left: p.Line({{15, 5}, {8, 12}, {15, 19}}, col); break;
    case Icon::Right: p.Line({{9, 5}, {16, 12}, {9, 19}}, col); break;
    case Icon::Keyboard:
        p.Line({{1.5f, 6}, {22.5f, 6}, {22.5f, 18}, {1.5f, 18}}, col, true);
        for (int i = 0; i < 4; ++i) p.Dot(5.5f + i * 4.35f, 10, 1.0f, accent);
        p.Line({{7, 14.3f}, {17, 14.3f}}, col);
        break;
    }
}

/// Text stretched sideways from its left edge (the wide letters of the MONS logo).
void AddTextWide(ImDrawList* dl, ImFont* font, float size, ImVec2 pos, ImU32 col, const char* text,
                 float stretch) {
    const int first = dl->VtxBuffer.Size;
    dl->AddText(font, size, pos, col, text);
    for (int i = first; i < dl->VtxBuffer.Size; ++i) {
        ImDrawVert& v = dl->VtxBuffer[i];
        v.pos.x = pos.x + (v.pos.x - pos.x) * stretch;
    }
}

/// `text`, shortened in the middle to fit `width` (long paths keep their last folders).
std::string FitText(ImFont* font, float size, const std::string& text, float width) {
    const auto fits = [&](const std::string& t) {
        return font->CalcTextSizeA(size, FLT_MAX, 0.0f, t.c_str()).x <= width;
    };
    if (fits(text)) return text;
    size_t skip = 1;
    while (skip < text.size()) {
        while (skip < text.size() && (static_cast<unsigned char>(text[skip]) & 0xC0) == 0x80) ++skip;
        std::string shorter = "\u2026" + text.substr(skip);
        if (fits(shorter)) return shorter;
        ++skip;
    }
    return "\u2026";
}

/// `text`, cut at its end to fit `width` (status messages keep their first words).
std::string FitTextEnd(ImFont* font, float size, std::string text, float width) {
    const auto wide = [&](const std::string& t) {
        return font->CalcTextSizeA(size, FLT_MAX, 0.0f, t.c_str()).x > width;
    };
    if (!wide(text)) return text;
    while (!text.empty() && wide(text + "\u2026")) {
        while (text.size() > 1 && (static_cast<unsigned char>(text.back()) & 0xC0) == 0x80) text.pop_back();
        text.pop_back();
    }
    return text + "\u2026";
}

void DrawBackgroundCover(ImDrawList* dl, SDL_Texture* bg_tex, float bg_w, float bg_h,
                         float vp_w, float vp_h, float top_h, bool is_home) {
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(vp_w, vp_h), kColBlack);
    if (bg_tex && bg_w > 0 && bg_h > 0) {
        // Under the top bar, anchored to the top right as in Inicio.png: the faces are never cut.
        const float k = std::max(vp_w / bg_w, (vp_h - top_h) / bg_h);
        dl->AddImage((ImTextureID)(intptr_t)bg_tex, ImVec2(vp_w - bg_w * k, top_h),
                     ImVec2(vp_w, top_h + bg_h * k));
    }
    if (is_home) {
        // Only the left third is darkened, fading out completely: no seam across the picture.
        const ImU32 dark = IM_COL32(8, 9, 18, 205), clear = IM_COL32(8, 9, 18, 0);
        dl->AddRectFilled(ImVec2(0, 0), ImVec2(vp_w * 0.20f, vp_h), dark);
        dl->AddRectFilledMultiColor(ImVec2(vp_w * 0.20f, 0), ImVec2(vp_w * 0.50f, vp_h), dark, clear, clear, dark);
    } else {
        // Dark translucent backdrop matching Abas.jpg
        dl->AddRectFilled(ImVec2(0, 0), ImVec2(vp_w, vp_h), IM_COL32(9, 10, 20, 222));
    }
}

void DrawTopBar(ImDrawList* dl, float vp_w, float top_h, float sc, ImFont* font_brand,
                ImFont* font_ui, bool has_gamepad, SDL_Window* window, bool& quit_req) {
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(vp_w, top_h), kColTopBar);
    // 3 slanted lime bars (/// MONSCRISER)
    const float bx = 57.0f * sc, bh = 24.0f * sc, by = (top_h - bh) * 0.5f;
    for (int i = 0; i < 3; ++i) {
        const float x = bx + i * 13.5f * sc;
        DrawSlantedQuad(dl, ImVec2(x, by), ImVec2(x + 8.5f * sc, by + bh), 7.0f * sc, kColLime);
    }
    dl->AddText(font_brand, 24.0f * sc, ImVec2(bx + 55.0f * sc, (top_h - 24.0f * sc) * 0.5f - 1.0f * sc),
                kColWhite, "MONSCRISER");

    // Right side: input mode badge + minimize + close
    const char* inp = has_gamepad ? T(Text::InputPad)
                                  : T(Text::InputKeyboard);
    const float ui_sz = 18.0f * sc;
    ImVec2 isz = font_ui->CalcTextSizeA(ui_sz, FLT_MAX, 0.0f, inp);
    float btn_w = 48.0f * sc;
    float close_x = vp_w - btn_w - 16.0f * sc;
    float min_x = close_x - btn_w - 22.0f * sc;
    float badge_x = min_x - isz.x - 110.0f * sc;
    dl->AddText(font_ui, ui_sz, ImVec2(badge_x, (top_h - isz.y) * 0.5f), kColMuted, inp);
    DrawIcon(dl, has_gamepad ? Icon::Pad : Icon::Keyboard,
             ImVec2(badge_x - 36.0f * sc, (top_h - 26.0f * sc) * 0.5f), 26.0f * sc, kColMuted, kColLime);

    ImVec2 mp = ImGui::GetMousePos();
    bool clicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);

    auto draw_win_btn = [&](float x, Icon icon, bool is_close) {
        ImVec2 a(x, 10.0f * sc), b(x + btn_w, top_h - 10.0f * sc);
        bool hov = mp.x >= a.x && mp.x <= b.x && mp.y >= a.y && mp.y <= b.y;
        if (hov) {
            dl->AddRectFilled(a, b, is_close ? IM_COL32(220, 38, 38, 220) : IM_COL32(45, 52, 68, 220), 4.0f * sc);
        }
        const float isize = 22.0f * sc;
        DrawIcon(dl, icon, ImVec2((a.x + b.x - isize) * 0.5f, (a.y + b.y - isize) * 0.5f), isize, kColWhite, kColWhite);
        return hov && clicked;
    };
    if (draw_win_btn(min_x, Icon::Minimize, false)) {
        SDL_MinimizeWindow(window);
    }
    if (draw_win_btn(close_x, Icon::Close, true)) {
        quit_req = true;
    }
}

void DrawBottomTabBar(ImDrawList* dl, float vp_w, float vp_h, float bot_h, float sc,
                      ImFont* font_semi, Tab& active_tab) {
    const float y0 = vp_h - bot_h;
    dl->AddRectFilled(ImVec2(0, y0), ImVec2(vp_w, vp_h), kColBotBar);
    dl->AddLine(ImVec2(0, y0), ImVec2(vp_w, y0), IM_COL32(255, 255, 255, 22), 1.0f);

    const char* names[static_cast<int>(Tab::Count)] = {
        T(Text::TabHome),
        T(Text::TabGraphics),
        T(Text::TabPerformance),
        T(Text::TabMeasurement),
        T(Text::TabTrophies),
        T(Text::TabControls),
        T(Text::TabSystem),
    };
    const int n = static_cast<int>(Tab::Count);
    constexpr Icon icons[] = {Icon::Cage, Icon::Screen, Icon::Bolt, Icon::Gauge, Icon::Belt, Icon::Pad, Icon::Gear};
    const float tab_w = (vp_w - 56.0f * sc) / n;
    const float skew = 18.0f * sc;
    ImVec2 mp = ImGui::GetMousePos();
    bool clicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);

    for (int i = 0; i < n; ++i) {
        float x0 = 24.0f * sc + i * tab_w;
        float x1 = x0 + tab_w;
        bool active = (static_cast<int>(active_tab) == i);
        bool hov = mp.x >= x0 && mp.x <= x1 && mp.y >= y0 && mp.y <= vp_h;
        if (active) {
            DrawSlantedQuad(dl, ImVec2(x0 + 2.0f * sc, y0), ImVec2(x1 - 2.0f * sc, vp_h), skew, kColLime);
        } else if (hov) {
            DrawSlantedQuad(dl, ImVec2(x0 + 2.0f * sc, y0), ImVec2(x1 - 2.0f * sc, vp_h), skew,
                            IM_COL32(255, 255, 255, 22));
        }
        const float fsz = 20.0f * sc, isize = 27.0f * sc, gap = 10.0f * sc;
        const ImVec2 tsz = font_semi->CalcTextSizeA(fsz, FLT_MAX, 0.0f, names[i]);
        const float left = x0 + (tab_w - tsz.x - isize - gap) * 0.5f + skew * 0.4f;
        const float mid = y0 + bot_h * 0.5f;
        const ImU32 col = active ? kColBlack : (hov ? kColWhite : kColMuted);
        DrawIcon(dl, icons[i], ImVec2(left, mid - isize * 0.5f), isize, col, active ? kColBlack : kColLime);
        dl->AddText(font_semi, fsz, ImVec2(left + isize + gap, mid - tsz.y * 0.54f), col, names[i]);
        if (hov && clicked) {
            active_tab = static_cast<Tab>(i);
        }
    }
}

int RunSelfTest(const Config& cfg, const fs::path& exe_dir) {
    const int ndrv = SDL_GetNumVideoDrivers();
    bool has_x11 = false, has_wayland = false;
    std::printf("UFC4MONS SelfTest: SDL3 video drivers (%d):", ndrv);
    for (int i = 0; i < ndrv; ++i) {
        const char* d = SDL_GetVideoDriver(i);
        std::printf(" %s", d ? d : "(null)");
        if (d && std::strcmp(d, "x11") == 0) has_x11 = true;
        if (d && std::strcmp(d, "wayland") == 0) has_wayland = true;
    }
    std::printf("\n");
    const fs::path rt = ResolveRuntimeBinary(cfg, exe_dir);
    std::printf("UFC4MONS SelfTest: runtime=%s\n", rt.empty() ? "(MISSING)" : rt.string().c_str());
    const fs::path bg = ResolveAssetFile(exe_dir, "fight.png");
    const fs::path fnt = ResolveAssetFile(exe_dir, "Barlow-ExtraBoldItalic.ttf");
    std::printf("UFC4MONS SelfTest: fight.png=%s, barlow=%s\n",
                bg.empty() ? "(MISSING)" : bg.string().c_str(),
                fnt.empty() ? "(MISSING)" : fnt.string().c_str());

    const LanguageInfo& lang = ResolveLanguage(cfg.language);
    std::printf("UFC4MONS SelfTest: language=%d system=%s -> %s (%s), BB_LANGUAGE=%s\n", cfg.language,
                DetectedLanguage().tag.empty() ? "(none)" : DetectedLanguage().tag.c_str(), lang.code, lang.name,
                BuildRuntimeEnv(cfg, {}).at("BB_LANGUAGE").c_str());

    std::error_code ec;
    const fs::path tmp_ud = fs::temp_directory_path() / "ufc4mons_steam_selftest";
    fs::remove_all(tmp_ud, ec);
    fs::create_directories(tmp_ud / "123456" / "config", ec);
    const std::string sres = steam::AddToSteamLinux(exe_dir, tmp_ud / "data", tmp_ud);
    const auto entries = steam::ReadShortcutsVdf(tmp_ud / "123456" / "config" / "shortcuts.vdf");
    const bool steam_icon = !entries.empty() && entries[0].strings.count("icon") &&
                            fs::is_regular_file(entries[0].strings.at("icon"), ec);
    int covers = 0;
    for (const auto& e : fs::directory_iterator(tmp_ud / "123456" / "config" / "grid", ec)) covers += e.is_regular_file(ec);
    fs::remove_all(tmp_ud, ec);
    std::printf("UFC4MONS SelfTest: steam=%s (entries=%zu, icon=%s, covers=%d)\n", sres.c_str(), entries.size(),
                steam_icon ? "ok" : "MISSING", covers);

    if (!has_x11 && !has_wayland) {
        std::fprintf(stderr, "UFC4MONS SelfTest FAILED: SDL3 built without x11/wayland!\n");
        return 2;
    }
    if (rt.empty() || bg.empty() || fnt.empty() || !steam_icon) {
        std::fprintf(stderr, "UFC4MONS SelfTest FAILED: missing runtime, assets, or Steam VDF.\n");
        return 3;
    }
    std::printf("UFC4MONS SelfTest: ALL OK\n");
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    fs::path exe_dir = fs::current_path();
    if (argc > 0 && argv[0]) {
        std::error_code ec;
        fs::path p = fs::weakly_canonical(argv[0], ec);
        if (!p.empty()) exe_dir = p.parent_path();
    }

    Config cfg = LoadConfig();
    bool self_test = false;
    bool play = false;
    DetectSystemLanguage();
    // --shots DIR [--size WxH] [--lang CODE]: draws every tab to DIR/<n>.png without a window (layout
    // checks), the end of the lists that scroll to <n>_end.png and the folder browser to browser*.png.
    // Texts that do not fit are named in the output. --lang (pt_BR, en, es_419, es_ES, fr, it, de or
    // auto) is not saved.
    fs::path shots_dir;
    int shot_w = 1280, shot_h = 720;
    std::string shot_lang;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--shots") == 0 && i + 1 < argc) shots_dir = argv[i + 1];
        if (std::strcmp(argv[i], "--size") == 0 && i + 1 < argc)
            std::sscanf(argv[i + 1], "%dx%d", &shot_w, &shot_h);
        if (std::strcmp(argv[i], "--lang") == 0 && i + 1 < argc) {
            shot_lang = argv[i + 1];
            const int language = LanguageFromTag(shot_lang);
            if (language == kLangAuto && shot_lang != "auto") {
                std::fprintf(stderr, "UFC4MONS: unknown language: %s\n", argv[i + 1]);
                return 2;
            }
        }
        if (std::strcmp(argv[i], "--version") == 0) {
            std::printf("UFC4MONS Launcher 2.0 (%s)\n", ResolveRuntimeBinary(cfg, exe_dir).string().c_str());
            return 0;
        }
        if (std::strcmp(argv[i], "--self-test") == 0) self_test = true;
        if (std::strcmp(argv[i], "--play") == 0) play = true;
    }
    if (!shot_lang.empty() && (self_test || !shots_dir.empty())) cfg.language = LanguageFromTag(shot_lang);
    ActiveTextColumn() = ResolveLanguage(cfg.language).column;
    if (self_test) return RunSelfTest(cfg, exe_dir);
    if (play) { // straight into the game, recorded as from the PLAY button
        const LaunchResult lr = LaunchRuntimeSync(cfg, ResolveRuntimeBinary(cfg, exe_dir));
        std::printf("UFC4MONS: exit code %d %s\nrecording: %s\n", lr.exit_code, lr.error.c_str(), lr.run_dir.c_str());
        return lr.error.empty() ? lr.exit_code : 1;
    }

    if (!shots_dir.empty()) {
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
        SDL_SetHint(SDL_HINT_RENDER_DRIVER, "opengl"); // the software one skips the art
    }
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        std::fprintf(stderr, "UFC4MONS: SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    const bool gamescope = std::getenv("GAMESCOPE_WAYLAND_DISPLAY") != nullptr ||
                           std::getenv("STEAM_GAMEPADUI") != nullptr;
    SDL_DisplayID disp = SDL_GetPrimaryDisplay();
    const SDL_DisplayMode* dm = disp ? SDL_GetCurrentDisplayMode(disp) : nullptr;
    int init_w = dm ? std::min(1280, static_cast<int>(dm->w * 0.90f)) : 1280;
    int init_h = dm ? std::min(720, static_cast<int>(dm->h * 0.88f)) : 720;
    SDL_WindowFlags wflags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (gamescope) {
        wflags |= SDL_WINDOW_FULLSCREEN;
        if (dm) { init_w = dm->w; init_h = dm->h; }
    }

    if (!shots_dir.empty()) {
        wflags = SDL_WINDOW_HIGH_PIXEL_DENSITY; // SDL_VIDEO_DRIVER=wayland: at the real screen's scale
        init_w = shot_w;
        init_h = shot_h;
    }
    SDL_Window* window = SDL_CreateWindow("UFC4MONS", init_w, init_h, wflags);
    if (!window) {
        std::fprintf(stderr, "UFC4MONS: SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer) {
        std::fprintf(stderr, "UFC4MONS: SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    if (const fs::path icon = ResolveAssetFile(exe_dir, "cover_icon.png"); !icon.empty()) {
        if (SDL_Surface* surf = SDL_LoadPNG(icon.string().c_str())) {
            SDL_SetWindowIcon(window, surf);
            SDL_DestroySurface(surf);
        }
    }
    SDL_SetRenderVSync(renderer, 1);

    // Load fight.png background via SDL3's built-in PNG loader
    SDL_Texture* bg_tex = nullptr;
    float bg_w = 0.0f, bg_h = 0.0f;
    if (fs::path bg_path = ResolveAssetFile(exe_dir, "fight.png"); !bg_path.empty()) {
        if (SDL_Surface* surf = SDL_LoadPNG(bg_path.string().c_str())) {
            bg_tex = SDL_CreateTextureFromSurface(renderer, surf);
            if (bg_tex) {
                bg_w = static_cast<float>(surf->w);
                bg_h = static_cast<float>(surf->h);
                SDL_SetTextureScaleMode(bg_tex, SDL_SCALEMODE_LINEAR);
            }
            SDL_DestroySurface(surf);
        }
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
    io.IniFilename = nullptr;

    // Load Barlow fonts (fall back to DejaVuSans or ImGui default)
    ImFont* font_semi = nullptr;
    ImFont* font_reg = nullptr;
    ImFont* font_bold_it = nullptr;
    {
        const fs::path p_semi = ResolveAssetFile(exe_dir, "Barlow-SemiBold.ttf");
        const fs::path p_reg = ResolveAssetFile(exe_dir, "Barlow-Regular.ttf");
        const fs::path p_bi = ResolveAssetFile(exe_dir, "Barlow-ExtraBoldItalic.ttf");
        ImFontConfig fc{};
        fc.OversampleH = 2;
        fc.OversampleV = 2;
        if (!p_semi.empty()) font_semi = io.Fonts->AddFontFromFileTTF(p_semi.string().c_str(), 26.0f, &fc);
        if (!p_reg.empty()) font_reg = io.Fonts->AddFontFromFileTTF(p_reg.string().c_str(), 22.0f, &fc);
        if (!p_bi.empty()) font_bold_it = io.Fonts->AddFontFromFileTTF(p_bi.string().c_str(), 48.0f, &fc);
        if (!font_semi) font_semi = io.Fonts->AddFontDefault();
        if (!font_reg) font_reg = font_semi;
        if (!font_bold_it) font_bold_it = font_semi;
    }

    ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);

    std::vector<SDL_Gamepad*> pads;
    auto scan_pads = [&] {
        for (auto* g : pads) SDL_CloseGamepad(g);
        pads.clear();
        int cnt = 0;
        if (SDL_JoystickID* ids = SDL_GetGamepads(&cnt)) {
            for (int i = 0; i < cnt; ++i) {
                if (SDL_Gamepad* g = SDL_OpenGamepad(ids[i])) pads.push_back(g);
            }
            SDL_free(ids);
        }
    };
    scan_pads();

    Tab active_tab = Tab::Home;
    int selected_row[static_cast<int>(Tab::Count)] = {};
    InAppFolderBrowser browser;
    std::string status_msg;
    bool running = true;
    bool trigger_launch = false;

    auto switch_tab = [&](int delta) {
        int next = (static_cast<int>(active_tab) + delta + static_cast<int>(Tab::Count)) % static_cast<int>(Tab::Count);
        active_tab = static_cast<Tab>(next);
    };

    while (running) {
        int nav_v = 0, nav_h = 0;
        bool nav_ok = false, nav_back = false;

        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            ImGui_ImplSDL3_ProcessEvent(&ev);
            if (ev.type == SDL_EVENT_QUIT) running = false;
            else if (ev.type == SDL_EVENT_GAMEPAD_ADDED || ev.type == SDL_EVENT_GAMEPAD_REMOVED) scan_pads();
            else if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat) {
                switch (ev.key.key) {
                case SDLK_TAB: case SDLK_PAGEDOWN: if (!browser.open) switch_tab(1); break;
                case SDLK_PAGEUP: if (!browser.open) switch_tab(-1); break;
                case SDLK_UP: nav_v = -1; break;
                case SDLK_DOWN: nav_v = 1; break;
                case SDLK_LEFT: nav_h = -1; break;
                case SDLK_RIGHT: nav_h = 1; break;
                case SDLK_RETURN: case SDLK_KP_ENTER: nav_ok = true; break;
                case SDLK_ESCAPE: nav_back = true; break;
                case SDLK_F5: if (!browser.open) trigger_launch = true; break;
                default: break;
                }
            } else if (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                switch (ev.gbutton.button) {
                case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: if (!browser.open) switch_tab(-1); break;
                case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: if (!browser.open) switch_tab(1); break;
                case SDL_GAMEPAD_BUTTON_DPAD_UP: nav_v = -1; break;
                case SDL_GAMEPAD_BUTTON_DPAD_DOWN: nav_v = 1; break;
                case SDL_GAMEPAD_BUTTON_DPAD_LEFT: nav_h = -1; break;
                case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: nav_h = 1; break;
                case SDL_GAMEPAD_BUTTON_SOUTH: nav_ok = true; break;
                case SDL_GAMEPAD_BUTTON_EAST: nav_back = true; break;
                case SDL_GAMEPAD_BUTTON_NORTH: if (!browser.open) trigger_launch = true; break;
                default: break;
                }
            }
        }

        if (browser.open && nav_back) {
            browser.open = false;
            nav_back = false;
        }

        int win_w = 1280, win_h = 720;
        SDL_GetWindowSize(window, &win_w, &win_h);
        const float vp_w = static_cast<float>(win_w);
        const float vp_h = static_cast<float>(win_h);
        const float sc = std::clamp(std::min(vp_w / 1280.0f, vp_h / 720.0f), 0.72f, 2.0f);
        const float top_h = 68.0f * sc;
        const float bot_h = 82.0f * sc;

        ActiveTextColumn() = ResolveLanguage(cfg.language).column;

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        ImDrawList* bg_dl = ImGui::GetBackgroundDrawList();
        DrawBackgroundCover(bg_dl, bg_tex, bg_w, bg_h, vp_w, vp_h, top_h, active_tab == Tab::Home);

        ImDrawList* fg_dl = ImGui::GetForegroundDrawList();
        bool quit_req = false;
        DrawTopBar(fg_dl, vp_w, top_h, sc, font_bold_it, font_reg, !pads.empty(), window, quit_req);
        if (quit_req) running = false;
        DrawBottomTabBar(fg_dl, vp_w, vp_h, bot_h, sc, font_semi, active_tab);

        std::string title_id;
        const std::string gstatus = DetectGameStatus(cfg.game_dir, title_id);
        const bool game_ok = (gstatus == "ready");
        const fs::path rt_bin = ResolveRuntimeBinary(cfg, exe_dir);

        ImVec2 mp = ImGui::GetMousePos();
        bool mouse_click = ImGui::IsMouseClicked(ImGuiMouseButton_Left);

        if (browser.open) {
            // In-app controller/touch folder browser modal
            ImGui::SetNextWindowPos(ImVec2(vp_w * 0.5f, vp_h * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
            ImGui::SetNextWindowSize(ImVec2(std::min(vp_w * 0.86f, 820.0f * sc), std::min(vp_h * 0.78f, 540.0f * sc)),
                                     ImGuiCond_Always);
            ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.055f, 0.065f, 0.095f, 0.97f));
            ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.808f, 0.980f, 0.039f, 0.85f));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 2.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10.0f * sc, 7.0f * sc)); // room for a finger
            ImGui::PushFont(font_semi, 20.0f * sc);
            if (ImGui::Begin((std::string(T(Text::BrowserTitle)) + "###browser").c_str(),
                             &browser.open, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize)) {
                ImGui::TextWrapped("%s", browser.current.string().c_str());
                if (ImGui::Button(T(Text::BrowserUp))) {
                    if (browser.current.has_parent_path()) {
                        browser.current = browser.current.parent_path();
                        browser.Refresh();
                    }
                }
                ImGui::SameLine();
                if (const char* home = std::getenv("HOME"); home && ImGui::Button(T(Text::BrowserHome))) {
                    browser.current = fs::path(home);
                    browser.Refresh();
                }
                ImGui::SameLine();
                if (const char* home = std::getenv("HOME"); home && ImGui::Button("~/Games")) {
                    fs::path g = fs::path(home) / "Games";
                    if (fs::is_directory(g)) { browser.current = g; browser.Refresh(); }
                }
                ImGui::SameLine();
                if (fs::is_directory("/run/media") && ImGui::Button("/run/media")) {
                    browser.current = "/run/media";
                    browser.Refresh();
                }
                std::error_code ec;
                ImGui::Separator();
                ImGui::BeginChild("dir_list", ImVec2(0, -ImGui::GetFrameHeightWithSpacing()), true);
                if (!browser.error.empty()) {
                    ImGui::TextWrapped("%s%s", T(Text::BrowserError), browser.error.c_str());
                }
                if (nav_v != 0 && !browser.subdirs.empty()) {
                    browser.selected = (browser.selected + nav_v + static_cast<int>(browser.subdirs.size())) %
                                       static_cast<int>(browser.subdirs.size());
                }
                for (int i = 0; i < static_cast<int>(browser.subdirs.size()); ++i) {
                    const auto& d = browser.subdirs[i];
                    const bool is_game = fs::is_regular_file(d / "eboot.bin", ec);
                    std::string lbl = d.filename().string() + (is_game ? std::string("  ") + T(Text::BrowserReadyTag) : "/");
                    bool sel = (i == browser.selected);
                    if (ImGui::Selectable(lbl.c_str(), sel) || (sel && nav_ok)) {
                        browser.current = d;
                        browser.Refresh();
                        nav_ok = false;
                        break;
                    }
                }
                ImGui::EndChild();
                const bool here_ready = fs::is_regular_file(browser.current / "eboot.bin", ec);
                if (here_ready) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.45f, 0.62f, 0.05f, 1.0f));
                if (ImGui::Button(here_ready ? T(Text::BrowserUseReady)
                                             : T(Text::BrowserUse))) {
                    cfg.game_dir = browser.current.string();
                    SaveConfigAtomic(cfg);
                    browser.open = false;
                }
                if (here_ready) ImGui::PopStyleColor();
                ImGui::SameLine();
                if (ImGui::Button(T(Text::BrowserClose))) {
                    browser.open = false;
                }
            }
            ImGui::End();
            ImGui::PopFont();
            ImGui::PopStyleVar(2);
            ImGui::PopStyleColor(2);
        } else if (active_tab == Tab::Home) {
            // Faithful Inicio.png hero layout on left side
            // Measured on Inicio.png (1280x720); taller windows centre the block between the bars.
            const float hx = 62.0f * sc;
            const float hy = top_h + (vp_h - top_h - bot_h - 570.0f * sc) * 0.5f;
            const float ufc_sz = 203.0f * sc, mons_sz = 122.0f * sc;
            const ImVec2 ufc_w = font_bold_it->CalcTextSizeA(ufc_sz, FLT_MAX, 0.0f, "UFC");
            bg_dl->AddText(font_bold_it, ufc_sz, ImVec2(hx, hy + 23.0f * sc), kColWhite, "UFC");
            bg_dl->AddText(font_bold_it, ufc_sz, ImVec2(hx + ufc_w.x, hy + 23.0f * sc), kColLime, "4");
            const ImVec2 mons_w = font_bold_it->CalcTextSizeA(mons_sz, FLT_MAX, 0.0f, "MONS");
            AddTextWide(bg_dl, font_bold_it, mons_sz, ImVec2(hx, hy + 191.0f * sc), kColWhite, "MONS",
                        352.0f * sc / std::max(1.0f, mons_w.x));

            // Game folder box with a lime line under it
            const float box_y = hy + 332.0f * sc;
            const float box_w = 414.0f * sc;
            const float box_h = 69.0f * sc;
            ImVec2 ba(hx - 1.0f * sc, box_y), bb(hx + box_w, box_y + box_h);
            bool box_hov = mp.x >= ba.x && mp.x <= bb.x && mp.y >= ba.y && mp.y <= bb.y;
            bg_dl->AddRectFilled(ba, bb, box_hov ? IM_COL32(30, 34, 52, 240) : IM_COL32(20, 21, 36, 225));
            bg_dl->AddLine(ImVec2(ba.x, bb.y), ImVec2(bb.x, bb.y), kColLime, 2.5f * sc);
            bg_dl->AddText(font_reg, 15.0f * sc, ImVec2(ba.x + 19.0f * sc, ba.y + 7.0f * sc), kColMuted,
                           T(Text::GameFolderCaption));
            std::string gline = game_ok ? ("EA SPORTS UFC 4  ·  " + title_id)
                                        : T(Text::SelectGameFolder);
            bg_dl->AddText(font_semi, 23.0f * sc, ImVec2(ba.x + 19.0f * sc, ba.y + 30.0f * sc),
                           game_ok ? kColWhite : kColLime, gline.c_str());
            DrawIcon(bg_dl, Icon::Folder, ImVec2(bb.x - 54.0f * sc, ba.y + 18.0f * sc), 34.0f * sc, kColWhite, kColLime);
            if ((box_hov && mouse_click) || (nav_ok && selected_row[0] == 1)) {
                browser.Open(cfg.game_dir);
                nav_ok = false;
            }

            // Giant slanted lime-green ▶ JOGAR button with slanted purple drop-shadow
            const float btn_y = box_y + box_h + 21.0f * sc;
            const float btn_w = 398.0f * sc;
            const float btn_h = 90.0f * sc;
            const float skew = 21.0f * sc;
            ImVec2 pa(hx - 1.0f * sc, btn_y), pb(hx - 1.0f * sc + btn_w, btn_y + btn_h);
            bool btn_hov = mp.x >= pa.x && mp.x <= pb.x + skew && mp.y >= pa.y && mp.y <= pb.y;
            // Purple offset shadow (bottom-left like Inicio.png)
            DrawSlantedQuad(bg_dl, ImVec2(pa.x - 8.0f * sc, pa.y + 7.0f * sc),
                            ImVec2(pb.x - 8.0f * sc, pb.y + 7.0f * sc), skew, kColPurple);
            DrawSlantedQuad(bg_dl, pa, pb, skew,
                            game_ok ? (btn_hov ? kColLimeHover : kColLime) : IM_COL32(95, 105, 85, 220));

            // Play triangle + JOGAR label
            const char* play_txt = T(Text::Play);
            const float play_fsz = 54.0f * sc;
            ImVec2 ptsz = font_bold_it->CalcTextSizeA(play_fsz, FLT_MAX, 0.0f, play_txt);
            float tri_s = 28.0f * sc;
            float total_w = tri_s + 24.0f * sc + ptsz.x;
            float cx = pa.x + (btn_w - total_w) * 0.5f + skew * 0.4f;
            float cy = pa.y + btn_h * 0.5f;
            bg_dl->AddTriangleFilled(ImVec2(cx, cy - tri_s * 0.64f), ImVec2(cx, cy + tri_s * 0.64f),
                                     ImVec2(cx + tri_s, cy), kColBlack);
            bg_dl->AddText(font_bold_it, play_fsz, ImVec2(cx + tri_s + 24.0f * sc, cy - ptsz.y * 0.52f),
                           kColBlack, play_txt);

            if ((btn_hov && mouse_click) || (nav_ok && selected_row[0] == 0)) {
                trigger_launch = true;
                nav_ok = false;
            }
            if (nav_v != 0) selected_row[0] = (selected_row[0] + 1) % 2;

            // Hint bar under JOGAR (ZERO F1 / START+SELECT!)
            const char* hints = !pads.empty()
                ? T(Text::HintsPad)
                : T(Text::HintsKeyboard);
            bg_dl->AddText(font_semi, 16.0f * sc, ImVec2(hx - 3.0f * sc, btn_y + btn_h + 23.0f * sc), kColWhite, hints);

            if (!status_msg.empty()) {
                bg_dl->AddText(font_semi, 16.0f * sc, ImVec2(hx - 3.0f * sc, btn_y + btn_h + 43.0f * sc),
                               kColLime,
                               FitTextEnd(font_semi, 16.0f * sc, status_msg, vp_w - hx * 2.0f).c_str());
            }
        } else {
            // Secondary tabs: Abas.jpg faithful full-width crisp list with #CEFA0A selected row
            std::vector<RowItem> rows;
            std::string tab_title;

            if (active_tab == Tab::Graphics) {
                tab_title = T(Text::GraphicsTitle);
                rows.push_back({
                    T(Text::DisplayMode),
                    cfg.fullscreen ? T(Text::Fullscreen)
                                   : T(Text::Windowed),
                    T(Text::DisplayModeDesc),
                    true, [&](int) { cfg.fullscreen = !cfg.fullscreen; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    T(Text::SceneResolution),
                    cfg.scene_1080p ? T(Text::Scene1080)
                                    : T(Text::Scene900),
                    T(Text::SceneResolutionDesc),
                    true, [&](int) { cfg.scene_1080p = !cfg.scene_1080p; SaveConfigAtomic(cfg); }
                });
                static int aniso16 = ReadGameSetting("aniso16");
                static int antialiasing = ReadGameSetting("antialiasing", kAntiAliasingDefault);
                static Uint64 settings_read = 0;
                if (const Uint64 now = SDL_GetTicks(); now - settings_read > 500) {
                    aniso16 = ReadGameSetting("aniso16");
                    antialiasing = std::clamp(ReadGameSetting("antialiasing", kAntiAliasingDefault), 0, kAntiAliasingCount - 1);
                    settings_read = now;
                }
                const char* aa_names[kAntiAliasingCount] = {
                    T(Text::MsaaOriginal),
                    "MSAA 2x", "SMAA", "FXAA", T(Text::AntiAliasingOff)};
                rows.push_back({
                    T(Text::AntiAliasing),
                    aa_names[antialiasing],
                    T(Text::AntiAliasingDesc),
                    true, [&](int d) {
                        const int next = (antialiasing + (d < 0 ? kAntiAliasingCount - 1 : 1)) % kAntiAliasingCount;
                        if (WriteGameSetting("antialiasing", next)) antialiasing = next;
                    }
                });
                rows.push_back({
                    T(Text::TextureFilter),
                    aniso16 ? T(Text::Aniso16)
                                      : T(Text::GameOwn),
                    T(Text::TextureFilterDesc),
                    true, [&](int) { if (WriteGameSetting("aniso16", !aniso16)) aniso16 = !aniso16; }
                });
                static int show_fps = ReadGameSetting("show_fps");
                rows.push_back({
                    T(Text::FpsCounter),
                    show_fps ? T(Text::Enabled) : T(Text::Disabled),
                    T(Text::FpsCounterDesc),
                    true, [&](int) { if (WriteGameSetting("show_fps", !show_fps)) show_fps = !show_fps; }
                });
                rows.push_back({
                    T(Text::OutputResolution),
                    std::to_string(cfg.internal_width) + "x" + std::to_string(cfg.internal_height),
                    T(Text::OutputResolutionDesc),
                    true, [&](int d) {
                        if (cfg.internal_height == 1080) { cfg.internal_width = 1280; cfg.internal_height = 720; }
                        else { cfg.internal_width = 1920; cfg.internal_height = 1080; }
                        (void)d; SaveConfigAtomic(cfg);
                    }
                });
                rows.push_back({
                    T(Text::FrameLimit),
                    cfg.fps_limit == 0 ? T(Text::Uncapped)
                                       : (std::to_string(cfg.fps_limit) + " FPS"),
                    T(Text::FrameLimitDesc),
                    true, [&](int d) {
                        const int vals[] = {0, 60, 30};
                        int idx = cfg.fps_limit == 60 ? 1 : (cfg.fps_limit == 30 ? 2 : 0);
                        idx = (idx + (d < 0 ? 2 : 1)) % 3;
                        cfg.fps_limit = vals[idx]; SaveConfigAtomic(cfg);
                    }
                });
                rows.push_back({
                    T(Text::FrameGen),
                    T(Text::ComingSoon),
                    T(Text::FrameGenDesc),
                    false, [&](int) {
                        cfg.frame_gen_fsr31 = false;
                        SaveConfigAtomic(cfg);
                    }
                });
                rows.push_back({
                    T(Text::GraphicsPreset),
                    T(Text::PresetHigh),
                    T(Text::GraphicsPresetDesc),
                    false, [&](int) {}
                });
            } else if (active_tab == Tab::Performance) {
                tab_title = T(Text::PerformanceTitle);
                rows.push_back({
                    T(Text::DeferredReadback),
                    cfg.deferred_readback ? T(Text::EnabledFps5)
                                          : T(Text::Disabled),
                    T(Text::DeferredReadbackDesc),
                    true, [&](int) { cfg.deferred_readback = !cfg.deferred_readback; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    T(Text::LinearReadback),
                    cfg.readback_linear_s ? T(Text::LinearStorage)
                                          : T(Text::LinearAll),
                    T(Text::LinearReadbackDesc),
                    true, [&](int) { cfg.readback_linear_s = !cfg.readback_linear_s; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    T(Text::WriteWindow),
                    cfg.write_window ? T(Text::Enabled256)
                                     : T(Text::Disabled),
                    T(Text::WriteWindowDesc),
                    true, [&](int) { cfg.write_window = !cfg.write_window; cfg.write_step = cfg.write_window; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    T(Text::PrepWorkers),
                    (cfg.prep_workers < 0 ? std::string(T(Text::Automatic))
                                             : std::to_string(cfg.prep_workers)),
                    T(Text::PrepWorkersDesc),
                    true, [&](int d) {
                        const int vals[] = {4, 2, 0, 8};
                        int idx = 0;
                        for (int k = 0; k < 4; ++k) if (vals[k] == cfg.prep_workers) idx = k;
                        idx = (idx + (d < 0 ? 3 : 1)) % 4;
                        cfg.prep_workers = vals[idx]; SaveConfigAtomic(cfg);
                    }
                });
                rows.push_back({
                    T(Text::WarmShaders),
                    (cfg.driver_pipeline_cache && cfg.parallel_warmup)
                        ? T(Text::EnabledFastBoot)
                        : T(Text::Disabled),
                    T(Text::WarmShadersDesc),
                    true, [&](int) {
                        bool on = !(cfg.driver_pipeline_cache && cfg.parallel_warmup);
                        cfg.driver_pipeline_cache = on;
                        cfg.parallel_warmup = on;
                        SaveConfigAtomic(cfg);
                    }
                });
                rows.push_back({
                    T(Text::TimerSleep),
                    cfg.timer_sleep ? T(Text::EnabledNoSpin)
                                    : T(Text::Disabled),
                    T(Text::TimerSleepDesc),
                    true, [&](int) { cfg.timer_sleep = !cfg.timer_sleep; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    T(Text::Dcc),
                    cfg.radv_dcc_opt ? T(Text::EnabledLow63)
                                     : T(Text::Disabled),
                    T(Text::DccDesc),
                    true, [&](int) { cfg.radv_dcc_opt = !cfg.radv_dcc_opt; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    T(Text::FusedMad),
                    cfg.fused_mad ? T(Text::Enabled)
                                  : T(Text::Disabled),
                    T(Text::FusedMadDesc),
                    true, [&](int) { cfg.fused_mad = !cfg.fused_mad; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    T(Text::Wave32),
                    cfg.wave32_gfx ? T(Text::EnabledP99)
                                   : T(Text::DisabledDefault),
                    T(Text::Wave32Desc),
                    true, [&](int) { cfg.wave32_gfx = !cfg.wave32_gfx; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    T(Text::EarlyZ),
                    cfg.early_z_5264 ? T(Text::EnabledExperimental)
                                     : T(Text::DisabledDefault),
                    T(Text::EarlyZDesc),
                    true, [&](int) { cfg.early_z_5264 = !cfg.early_z_5264; SaveConfigAtomic(cfg); }
                });
            } else if (active_tab == Tab::Measurement) {
                tab_title = T(Text::MeasurementTitle);
                rows.push_back({
                    T(Text::MeasureMode),
                    cfg.measurement_mode ? T(Text::Enabled)
                                         : T(Text::Disabled),
                    T(Text::MeasureModeDesc),
                    true, [&](int) { cfg.measurement_mode = !cfg.measurement_mode; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    T(Text::AbPreset),
                    PresetName(static_cast<MeasurePreset>(cfg.measure_preset)),
                    T(Text::AbPresetDesc),
                    true, [&](int d) {
                        int p = cfg.measure_preset + (d < 0 ? -1 : 1);
                        if (p < 1) p = 8;
                        if (p > 8) p = 1;
                        cfg.measure_preset = p; SaveConfigAtomic(cfg);
                    }
                });
                rows.push_back({
                    T(Text::TdpLabel),
                    cfg.tdp_label,
                    T(Text::TdpLabelDesc),
                    true, [&](int d) {
                        const char* tdps[] = {"20W", "25W", "15W"};
                        int idx = cfg.tdp_label == "25W" ? 1 : (cfg.tdp_label == "15W" ? 2 : 0);
                        idx = (idx + (d < 0 ? 2 : 1)) % 3;
                        cfg.tdp_label = tdps[idx]; SaveConfigAtomic(cfg);
                    }
                });
                rows.push_back({
                    T(Text::MeasureFolder),
                    MeasurementsDir().string(),
                    T(Text::MeasureFolderDesc),
                    false, [&](int) {}
                });
            } else if (active_tab == Tab::Trophies) {
                tab_title = T(Text::TrophiesTitle);
                fs::path tfile;
                const auto unlocked = LoadUnlockedTrophies(tfile);
                rows.push_back({
                    T(Text::LocalTrophies),
                    std::to_string(unlocked.size()) + " / 28",
                    T(Text::LocalTrophiesDesc),
                    false, [&](int) {}
                });
                static std::string career_info_cache;
                static int career_info_column = 0;
                if (career_info_cache.empty() || career_info_column != ActiveTextColumn()) {
                    career_info_column = ActiveTextColumn();
                    std::error_code ec_c;
                    if (fs::is_directory(CareerSaveSlotPath(), ec_c)) {
                        career_info_cache = RunCareerCheatToolSync(exe_dir, {"--inspect"});
                    } else {
                        career_info_cache = T(Text::NoCareerSave);
                    }
                }
                rows.push_back({
                    T(Text::CareerSave),
                    career_info_cache,
                    T(Text::CareerSaveDesc),
                    false, [&](int) {
                        career_info_cache = RunCareerCheatToolSync(exe_dir, {"--inspect"});
                        status_msg = career_info_cache;
                    }
                });
                rows.push_back({
                    T(Text::CheatAddEvo),
                    T(Text::ApplyBackup),
                    T(Text::CheatAddEvoDesc),
                    false, [&](int) {
                        status_msg = RunCareerCheatToolSync(exe_dir, {"--add-evo", "5000", "--offline"});
                        career_info_cache = RunCareerCheatToolSync(exe_dir, {"--inspect"});
                    }
                });
                rows.push_back({
                    T(Text::CheatSetEvo),
                    T(Text::ApplyBackup),
                    T(Text::CheatSetEvoDesc),
                    false, [&](int) {
                        status_msg = RunCareerCheatToolSync(exe_dir, {"--set-evo", "9999", "--offline"});
                        career_info_cache = RunCareerCheatToolSync(exe_dir, {"--inspect"});
                    }
                });
                rows.push_back({
                    T(Text::CheatMoney),
                    T(Text::ApplyBackup),
                    T(Text::CheatMoneyDesc),
                    false, [&](int) {
                        status_msg = RunCareerCheatToolSync(exe_dir, {"--set-money", "50000000", "--offline"});
                        career_info_cache = RunCareerCheatToolSync(exe_dir, {"--inspect"});
                    }
                });
                rows.push_back({
                    T(Text::RestoreCareer),
                    T(Text::Restore),
                    T(Text::RestoreCareerDesc),
                    false, [&](int) {
                        status_msg = RunCareerCheatToolSync(exe_dir, {"--restore"});
                        career_info_cache = RunCareerCheatToolSync(exe_dir, {"--inspect"});
                    }
                });
                for (const auto& t : unlocked) {
                    std::string ts = t.unlocked_at.empty() ? "offline" : t.unlocked_at;
                    rows.push_back({
                        std::string(T(Text::TrophyNumber)) + std::to_string(t.id),
                        ts,
                        T(Text::TrophyDesc),
                        false, [&](int) {}
                    });
                }
            } else if (active_tab == Tab::Controls) {
                tab_title = T(Text::ControlsTitle);
                rows.push_back({
                    T(Text::Gamepads),
                    pads.empty() ? T(Text::NoGamepads)
                                 : (std::to_string(pads.size()) + " (" +
                                    (SDL_GetGamepadName(pads[0]) ? SDL_GetGamepadName(pads[0]) : "Gamepad") + ")"),
                    T(Text::GamepadsDesc),
                    false, [&](int) { scan_pads(); }
                });
                static std::string player2 = ReadGameText("port.2");
                std::vector<std::pair<std::string, std::string>> choices{{"", T(Text::Player2PadNone)}};
                for (SDL_Gamepad* g : pads) {
                    char guid[33];
                    SDL_GUIDToString(SDL_GetGamepadGUIDForID(SDL_GetGamepadID(g)), guid, sizeof guid);
                    const char* name = SDL_GetGamepadName(g);
                    choices.emplace_back(guid, name ? name : "Gamepad");
                }
                size_t chosen = 0;
                while (chosen < choices.size() && choices[chosen].first != player2) ++chosen;
                rows.push_back({
                    T(Text::Player2Pad),
                    chosen < choices.size() ? choices[chosen].second : player2.substr(0, 8), // not connected now
                    T(Text::Player2PadDesc),
                    true, [&, choices, chosen](int d) {
                        const size_t n = choices.size();
                        const size_t next = chosen >= n ? 0 : (chosen + (d < 0 ? n - 1 : 1)) % n;
                        if (WriteGameText("port.2", choices[next].first)) player2 = choices[next].first;
                    }
                });
                rows.push_back({
                    T(Text::Rumble),
                    cfg.vibration ? T(Text::RumbleOn)
                                  : T(Text::RumbleOff),
                    T(Text::RumbleDesc),
                    true, [&](int) { cfg.vibration = !cfg.vibration; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    T(Text::Volume),
                    std::to_string(cfg.volume) + "%",
                    T(Text::VolumeDesc),
                    true, [&](int d) {
                        cfg.volume = std::clamp(cfg.volume + (d < 0 ? -10 : 10), 0, 100);
                        SaveConfigAtomic(cfg);
                    }
                });
            } else if (active_tab == Tab::System) {
                tab_title = T(Text::SystemTitle);
                rows.push_back({
                    T(Text::GameFolder),
                    cfg.game_dir.empty() ? T(Text::SelectEllipsis)
                                         : cfg.game_dir,
                    T(Text::GameFolderDesc),
                    false, [&](int) { browser.Open(cfg.game_dir); }
                });
                rows.push_back({
                    T(Text::AddToSteam),
                    T(Text::Run),
                    T(Text::AddToSteamDesc),
                    false, [&](int) {
                        status_msg = steam::AddToSteamLinux(exe_dir, WritableBaseDir());
                    }
                });
                rows.push_back({
                    T(Text::LanguageRow),
                    LanguageOptionName(cfg.language),
                    T(Text::LanguageDesc) + DescribeDetectedLanguage(),
                    true, [&](int d) {
                        const int n = static_cast<int>(std::size(kLanguageOrder));
                        const int at = static_cast<int>(std::find(kLanguageOrder, kLanguageOrder + n, cfg.language) - kLanguageOrder);
                        cfg.language = kLanguageOrder[(at + (d < 0 ? n - 1 : 1)) % n];
                        status_msg.clear();
                        SaveConfigAtomic(cfg);
                    }
                });
                rows.push_back({
                    T(Text::ValidateFolder),
                    T(Text::Verify),
                    T(Text::ValidateFolderDesc),
                    false, [&](int) {
                        if (cfg.game_dir.empty()) {
                            status_msg = T(Text::SelectFolderFirst);
                        } else {
                            status_msg = RunPkgToolSync(exe_dir, {"--import-folder", cfg.game_dir});
                        }
                    }
                });
                rows.push_back({
                    T(Text::ValidatePkg),
                    T(Text::Plan),
                    T(Text::ValidatePkgDesc),
                    false, [&](int) {
                        std::vector<std::string> pkgs;
                        std::error_code ec;
                        const char* home = std::getenv("HOME");
                        fs::path dl = home ? (fs::path(home) / "Downloads") : fs::path(".");
                        if (fs::is_directory(dl, ec)) {
                            for (const auto& e : fs::directory_iterator(dl, ec)) {
                                if (e.is_regular_file(ec) && e.path().extension() == ".pkg") {
                                    pkgs.push_back(e.path().string());
                                }
                            }
                        }
                        if (pkgs.empty()) {
                            status_msg = T(Text::NoPkg);
                        } else {
                            std::vector<std::string> args = {"--validate"};
                            for (const auto& p : pkgs) args.push_back(p);
                            args.push_back("--target");
                            args.push_back(cfg.game_dir.empty() ? dl.string() : cfg.game_dir);
                            status_msg = RunPkgToolSync(exe_dir, args);
                        }
                    }
                });
                rows.push_back({
                    T(Text::RuntimeRow),
                    rt_bin.empty() ? T(Text::Missing) : rt_bin.filename().string(),
                    T(Text::RuntimeDesc),
                    false, [&](int) {}
                });
                static bool confirm_clear_cache = false;
                const double cache_mib = static_cast<double>(MeasureShaderCacheBytes()) / (1024.0 * 1024.0);
                char cache_buf[64];
                std::snprintf(cache_buf, sizeof(cache_buf), "%.1f MiB", cache_mib);
                rows.push_back({
                    T(Text::ClearCache),
                    confirm_clear_cache
                        ? T(Text::ConfirmClear)
                        : (std::string(cache_buf) + T(Text::ClearSuffix)),
                    T(Text::ClearCacheDesc),
                    false, [&](int) {
                        if (!confirm_clear_cache) {
                            confirm_clear_cache = true;
                            status_msg = T(Text::PressAgainClear);
                        } else {
                            confirm_clear_cache = false;
                            status_msg = ClearShaderCacheSafe();
                        }
                    }
                });
                rows.push_back({
                    T(Text::DataFolder),
                    WritableBaseDir().string(),
                    T(Text::DataFolderDesc),
                    false, [&](int) {}
                });
            }

            const int ti = static_cast<int>(active_tab);
            if (!rows.empty()) {
                if (nav_v != 0) {
                    selected_row[ti] = (selected_row[ti] + nav_v + static_cast<int>(rows.size())) %
                                       static_cast<int>(rows.size());
                }
                selected_row[ti] = std::clamp(selected_row[ti], 0, static_cast<int>(rows.size()) - 1);
                if (nav_h != 0 && rows[selected_row[ti]].adjust) rows[selected_row[ti]].adjust(nav_h);
                if (nav_ok && rows[selected_row[ti]].adjust) rows[selected_row[ti]].adjust(0);
            }

            // Title, counter, rows and help: measured on Abas.jpg
            const float pad_x = 61.0f * sc;
            const float right = vp_w - 69.0f * sc;
            const float list_y = top_h + 102.0f * sc;
            const float row_h = 56.0f * sc, row_gap = 5.0f * sc;
            const int count = static_cast<int>(rows.size());
            const int max_vis = std::max(1, static_cast<int>((vp_h - bot_h - 98.0f * sc - list_y) / (row_h + row_gap)));
            static int scroll[static_cast<int>(Tab::Count)] = {};
            const int max_scroll = std::max(0, count - max_vis);
            const float wheel = ImGui::GetIO().MouseWheel;
            const bool scrolls = max_scroll > 0;
            const auto button = [&](Icon icon, float x) {
                const ImVec2 a(x, top_h + 30.0f * sc), b(x + 48.0f * sc, top_h + 78.0f * sc);
                const bool hov = mp.x >= a.x && mp.x <= b.x && mp.y >= a.y && mp.y <= b.y;
                bg_dl->AddRectFilled(a, b, hov ? IM_COL32(48, 50, 74, 235) : IM_COL32(26, 27, 42, 220));
                DrawIcon(bg_dl, icon, ImVec2(a.x + 12.0f * sc, a.y + 12.0f * sc), 24.0f * sc, kColWhite, kColWhite);
                return hov && mouse_click;
            };
            float counter_x = right - 26.0f * sc;
            int step = wheel > 0.0f ? -1 : (wheel < 0.0f ? 1 : 0);
            if (scrolls) {
                if (button(Icon::Down, right - 56.0f * sc)) step = 1;
                if (button(Icon::Up, right - 124.0f * sc)) step = -1;
                counter_x = right - 150.0f * sc;
            }
            if (step != 0 && count > 0) selected_row[ti] = std::clamp(selected_row[ti] + step, 0, count - 1);
            scroll[ti] = std::clamp(scroll[ti], std::max(0, selected_row[ti] - max_vis + 1),
                                    std::max(0, std::min(selected_row[ti], max_scroll)));

            bg_dl->AddText(font_bold_it, 58.0f * sc, ImVec2(pad_x + 3.0f * sc, top_h + 19.0f * sc), kColWhite,
                           tab_title.c_str());
            const std::string cnt_str = std::to_string(count ? selected_row[ti] + 1 : 0) + "  /  " + std::to_string(count);
            const ImVec2 csz = font_semi->CalcTextSizeA(20.0f * sc, FLT_MAX, 0.0f, cnt_str.c_str());
            bg_dl->AddText(font_semi, 20.0f * sc, ImVec2(counter_x - csz.x, top_h + 43.0f * sc), kColWhite,
                           cnt_str.c_str());

            const float arrow_l = pad_x + (right - pad_x) * 0.60f;
            const float arrow_r = right - 40.0f * sc;
            const bool mouse_moved = ImGui::GetIO().MouseDelta.x != 0.0f || ImGui::GetIO().MouseDelta.y != 0.0f;
            for (int vi = 0; vi < max_vis && scroll[ti] + vi < count; ++vi) {
                const int i = scroll[ti] + vi;
                const RowItem& row = rows[i];
                const float ry = list_y + vi * (row_h + row_gap);
                const ImVec2 ra(pad_x, ry), rb(right, ry + row_h);
                const bool hov = mp.x >= ra.x && mp.x <= rb.x && mp.y >= ra.y && mp.y <= rb.y;
                // A resting mouse pointer must not take the selection back from the gamepad.
                if (hov && (mouse_moved || mouse_click)) selected_row[ti] = i;
                const bool sel = i == selected_row[ti];
                bg_dl->AddRectFilled(ra, rb, sel ? kColLime : (hov ? IM_COL32(44, 46, 68, 225) : kColRowBg));
                const ImU32 label_col = sel ? kColBlack : kColWhite;
                const ImU32 value_col = sel ? kColBlack : kColMuted;
                const float fsz = 21.0f * sc;
                const float ty = ry + (row_h - fsz * 1.2f) * 0.5f;
                bg_dl->AddText(font_semi, fsz, ImVec2(ra.x + 22.0f * sc, ty), label_col, row.label.c_str());
                const float label_end = ra.x + 22.0f * sc +
                                        font_semi->CalcTextSizeA(fsz, FLT_MAX, 0.0f, row.label.c_str()).x;
                if (row.has_arrows) {
                    const float isize = 20.0f * sc, iy = ry + (row_h - isize) * 0.5f;
                    DrawIcon(bg_dl, Icon::Left, ImVec2(arrow_l - isize * 0.5f, iy), isize, label_col, label_col);
                    DrawIcon(bg_dl, Icon::Right, ImVec2(arrow_r - isize * 0.5f, iy), isize, label_col, label_col);
                    const std::string value = FitText(font_semi, fsz, row.value, arrow_r - arrow_l - 48.0f * sc);
                    const ImVec2 vsz = font_semi->CalcTextSizeA(fsz, FLT_MAX, 0.0f, value.c_str());
                    bg_dl->AddText(font_semi, fsz, ImVec2((arrow_l + arrow_r - vsz.x) * 0.5f, ty), value_col, value.c_str());
                } else {
                    const std::string value = FitText(font_semi, fsz, row.value, rb.x - 60.0f * sc - label_end);
                    const ImVec2 vsz = font_semi->CalcTextSizeA(fsz, FLT_MAX, 0.0f, value.c_str());
                    bg_dl->AddText(font_semi, fsz, ImVec2(rb.x - 28.0f * sc - vsz.x, ty), value_col, value.c_str());
                }
                if (hov && mouse_click && row.adjust) {
                    const auto adjust = row.adjust;
                    adjust(row.has_arrows ? (mp.x < (arrow_l + arrow_r) * 0.5f && mp.x > arrow_l - 30.0f * sc ? -1 : 1) : 0);
                }
            }
            if (scrolls) {
                const float track = max_vis * (row_h + row_gap) - row_gap;
                const float thumb = track * max_vis / count;
                const float y = list_y + (track - thumb) * scroll[ti] / max_scroll;
                bg_dl->AddRectFilled(ImVec2(right + 8.0f * sc, y), ImVec2(right + 12.0f * sc, y + thumb), kColLime);
            }

            if (!shots_dir.empty() && selected_row[ti] == 0) {
                const auto width = [&](ImFont* font, float size, const std::string& t) {
                    return font->CalcTextSizeA(size * sc, FLT_MAX, 0.0f, t.c_str()).x;
                };
                const auto report = [&](const char* what, const std::string& text) {
                    std::printf("UFC4MONS shots: %s does not fit: %s\n", what, text.c_str());
                };
                if (pad_x + width(font_bold_it, 58.0f, tab_title) > counter_x - csz.x - 20.0f * sc) report("title", tab_title);
                for (const RowItem& row : rows) {
                    const float label = pad_x + 22.0f * sc + width(font_semi, 21.0f, row.label);
                    if (row.has_arrows && label > arrow_l - 16.0f * sc) report("label", row.label);
                    if (width(font_semi, 21.0f, row.value) >
                        (row.has_arrows ? arrow_r - arrow_l - 48.0f * sc : right - 60.0f * sc - label)) report("value", row.value);
                    if (font_semi->CalcTextSizeA(18.0f * sc, FLT_MAX, right - pad_x, row.desc.c_str()).y > 50.0f * sc)
                        report("help", row.desc);
                }
            }

            // Help of the selected row, then a status or navigation line
            const float desc_y = vp_h - bot_h - 86.0f * sc;
            if (count > 0) {
                bg_dl->AddText(font_semi, 18.0f * sc, ImVec2(pad_x + 2.0f * sc, desc_y), kColWhite,
                               rows[selected_row[ti]].desc.c_str(), nullptr, right - pad_x);
            }
            const char* nav = T(Text::NavHelp);
            bg_dl->AddText(font_reg, 16.0f * sc, ImVec2(pad_x + 2.0f * sc, vp_h - bot_h - 34.0f * sc),
                           status_msg.empty() ? kColMuted : kColLime, status_msg.empty() ? nav
                                              : FitTextEnd(font_reg, 16.0f * sc, status_msg, right - pad_x).c_str());
        }

        if (trigger_launch) {
            trigger_launch = false;
            if (!game_ok) {
                status_msg = T(Text::SelectBeforePlay);
                browser.Open(cfg.game_dir);
            } else if (rt_bin.empty()) {
                status_msg = T(Text::RuntimeNotFound);
            } else {
                SaveConfigAtomic(cfg);
                SDL_HideWindow(window);
                LaunchResult lr = LaunchRuntimeSync(cfg, rt_bin);
                SDL_ShowWindow(window);
                SDL_RaiseWindow(window);
                if (!lr.error.empty()) {
                    status_msg = lr.error;
                } else if (!lr.run_dir.empty()) {
                    status_msg = std::string(T(Text::SessionEnded)) +
                                 std::to_string(lr.exit_code) + ") -> " + lr.run_dir;
                } else {
                    status_msg = std::string(T(Text::GameExited)) +
                                 std::to_string(lr.exit_code) + ")";
                }
            }
        }

        ImGui::Render();
        SDL_SetRenderDrawColor(renderer, 10, 12, 16, 255);
        SDL_RenderClear(renderer);
        // The layout is in window points; a scaled desktop has more pixels than that (1.5 on the Ally).
        SDL_SetRenderScale(renderer, io.DisplayFramebufferScale.x, io.DisplayFramebufferScale.y);
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
        if (!shots_dir.empty()) {
            // Two frames per picture: the first one may still upload font glyphs.
            static int shot_frame = 0;
            static bool at_end = false; // the last row of the list is selected
            if (shot_frame % 2 == 1) {
                const int ti = static_cast<int>(active_tab);
                const std::string name = browser.open ? (at_end ? "browser_list" : "browser")
                                                      : std::to_string(ti) + (at_end ? "_end" : "");
                if (SDL_Surface* shot = SDL_RenderReadPixels(renderer, nullptr)) {
                    SDL_SavePNG(shot, (shots_dir / (name + ".png")).string().c_str());
                    SDL_DestroySurface(shot);
                }
                if (browser.open) {
                    if (at_end) break;
                    at_end = true;
                    browser.Open(browser.current.parent_path().string());
                } else if (!at_end && active_tab != Tab::Home) {
                    at_end = true;
                    selected_row[ti] = 1000; // clamped to the last row
                } else if (at_end = false; ti + 1 < static_cast<int>(Tab::Count)) {
                    switch_tab(1);
                } else {
                    browser.Open(cfg.game_dir);
                }
            }
            ++shot_frame;
        }
        SDL_RenderPresent(renderer);
    }

    if (shots_dir.empty()) SaveConfigAtomic(cfg);
    for (auto* g : pads) SDL_CloseGamepad(g);
    if (bg_tex) SDL_DestroyTexture(bg_tex);
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
