// SPDX-License-Identifier: GPL-2.0-or-later
// UFC4MONS External Launcher — Faithful visual implementation of Inicio.png & Abas.jpg
// Responsive SDL3 + SDLRenderer3 + Dear ImGui (720p/800p/1080p/1440p/HiDPI/Steam Game Mode).
// Full-bleed fight.png art, Barlow fonts, slanted lime #CEFA0A + purple #8B5CF6 JOGAR button,
// bottom slanted tab bar, in-app controller/touch folder browser, Steam shortcut + cover art.
// Zero references to F1 or START+SELECT in-game overlays.
#include "../../src/ufc4_trophy_list.hpp"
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
#include <utility>
#include <map>
#include <sstream>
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
    Trophies = 3,
    SaveEditor = 4,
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
        exe_dir / "data" / "assets",
        exe_dir / ".." / ".." / "launcher" / "ufc4mons" / "assets",
        exe_dir / ".." / ".." / ".." / "launcher" / "ufc4mons" / "assets", // out/windows/bin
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
    std::function<void(const fs::path&)> pick; // empty: the game's folder

    void Open(const std::string& initial, std::function<void(const fs::path&)> use = {}) {
        pick = std::move(use);
        std::error_code ec;
        if (!initial.empty() && fs::is_directory(initial, ec)) {
            current = fs::path(initial);
        } else if (const char* home = std::getenv("HOME"); home && *home) {
            current = fs::path(home);
#ifdef _WIN32
        } else if (const char* profile = std::getenv("USERPROFILE"); profile && *profile) {
            current = fs::path(profile);
#endif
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
#ifdef _WIN32
        if (current == current.root_path()) { // the top of a drive also lists the other drives
            for (DWORD mask = GetLogicalDrives(), i = 0; i < 26; ++i) {
                const std::string drive = std::string(1, static_cast<char>('A' + i)) + ":\\";
                if ((mask >> i & 1) && drive != current.string() && GetDriveTypeA(drive.c_str()) != DRIVE_NO_ROOT_DIR)
                    subdirs.push_back(drive);
            }
        }
#endif
    }
};

/// A question with a list of answers, for controller, touch, mouse and keyboard.
struct Dialog {
    struct Item {
        std::string label, detail;
        std::function<void()> act; // the dialog is closed before it runs
    };
    bool open = false;
    std::string title, text;
    std::vector<Item> items;
    int selected = 0;

    void Ask(std::string question, std::string more, std::vector<Item> answers) {
        title = std::move(question);
        text = std::move(more);
        items = std::move(answers);
        selected = 0;
        open = true;
    }
};

struct RowItem {
    std::string label;
    std::string value;
    std::string desc;
    bool has_arrows = false;
    std::function<void(int)> adjust; // -1 left, +1 right, 0 activate
    int box = -1; // a check box in place of the value: 0 empty, 1 ticked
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

enum class Icon { Cage, Screen, Bolt, Cup, Belt, Pad, Gear, Folder, Minimize, Close, Up, Down, Left, Right };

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
    case Icon::Cup: // a trophy
        p.Fill({{7, 3}, {17, 3}, {16.2f, 11}, {13.2f, 14.6f}, {10.8f, 14.6f}, {7.8f, 11}}, col);
        p.Line({{7, 5}, {3, 5}, {4, 10}, {8, 11.5f}}, col);
        p.Line({{17, 5}, {21, 5}, {20, 10}, {16, 11.5f}}, col);
        p.Line({{12, 14}, {12, 18}}, col);
        p.Fill({{8, 18}, {16, 18}, {17, 21}, {7, 21}}, accent);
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
        // Under the top bar. Home: enlarged from the left, so that the logo painted on the mat is clear of
        // the folder box and the play button, which cover the left 38% of the window.
        const float k = std::max(vp_w / bg_w, (vp_h - top_h) / bg_h) * (is_home ? 1.22f : 1.0f);
        const float y = top_h - std::max(0.0f, bg_h * k - (vp_h - top_h)) * (is_home ? 0.35f : 0.0f);
        dl->PushClipRect(ImVec2(0, top_h), ImVec2(vp_w, vp_h), true);
        dl->AddImage((ImTextureID)(intptr_t)bg_tex, ImVec2(0, y), ImVec2(bg_w * k, y + bg_h * k));
        dl->PopClipRect();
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

float LayoutScale(float w, float h) {
    return std::clamp(std::min(w / 1280.0f, h / 720.0f), 0.72f, 2.0f);
}

/// The window has no system frame (its buttons doubled the launcher's own): the top bar moves it
/// and the edges resize it.
SDL_HitTestResult SDLCALL WindowHitTest(SDL_Window* window, const SDL_Point* at, void*) {
    int w = 0, h = 0;
    SDL_GetWindowSize(window, &w, &h);
    const float sc = LayoutScale(static_cast<float>(w), static_cast<float>(h));
    if (!(SDL_GetWindowFlags(window) & (SDL_WINDOW_MAXIMIZED | SDL_WINDOW_FULLSCREEN))) {
        const int edge = static_cast<int>(7.0f * sc);
        const bool left = at->x < edge, right = at->x >= w - edge, top = at->y < edge, bottom = at->y >= h - edge;
        if (top) return left ? SDL_HITTEST_RESIZE_TOPLEFT : right ? SDL_HITTEST_RESIZE_TOPRIGHT : SDL_HITTEST_RESIZE_TOP;
        if (bottom)
            return left ? SDL_HITTEST_RESIZE_BOTTOMLEFT : right ? SDL_HITTEST_RESIZE_BOTTOMRIGHT : SDL_HITTEST_RESIZE_BOTTOM;
        if (left) return SDL_HITTEST_RESIZE_LEFT;
        if (right) return SDL_HITTEST_RESIZE_RIGHT;
    }
    // the last 150 units of the bar are the minimize and close buttons (DrawTopBar)
    return at->y < 68.0f * sc && at->x < w - 150.0f * sc ? SDL_HITTEST_DRAGGABLE : SDL_HITTEST_NORMAL;
}

void DrawTopBar(ImDrawList* dl, float vp_w, float top_h, float sc, ImFont* font_brand,
                int focus, bool press, SDL_Window* window, bool own_frame, bool& quit_req) {
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(vp_w, top_h), kColTopBar);
    // 3 slanted lime bars (/// MONSCRISER)
    const float bx = 57.0f * sc, bh = 24.0f * sc, by = (top_h - bh) * 0.5f;
    for (int i = 0; i < 3; ++i) {
        const float x = bx + i * 13.5f * sc;
        DrawSlantedQuad(dl, ImVec2(x, by), ImVec2(x + 8.5f * sc, by + bh), 7.0f * sc, kColLime);
    }
    dl->AddText(font_brand, 24.0f * sc, ImVec2(bx + 55.0f * sc, (top_h - 24.0f * sc) * 0.5f - 1.0f * sc),
                kColWhite, "MONSCRISER");

    if (!own_frame) return;
    // Right side: minimize (focus 1) + close (focus 2)
    float btn_w = 48.0f * sc;
    float close_x = vp_w - btn_w - 16.0f * sc;
    float min_x = close_x - btn_w - 22.0f * sc;

    ImVec2 mp = ImGui::GetMousePos();
    bool clicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);

    auto draw_win_btn = [&](float x, Icon icon, bool is_close) {
        const bool focused = focus == (is_close ? 2 : 1);
        ImVec2 a(x, 10.0f * sc), b(x + btn_w, top_h - 10.0f * sc);
        bool hov = mp.x >= a.x && mp.x <= b.x && mp.y >= a.y && mp.y <= b.y;
        if (hov || focused) {
            dl->AddRectFilled(a, b, is_close ? IM_COL32(220, 38, 38, 220) : IM_COL32(45, 52, 68, 220), 4.0f * sc);
        }
        const float isize = 22.0f * sc;
        DrawIcon(dl, icon, ImVec2((a.x + b.x - isize) * 0.5f, (a.y + b.y - isize) * 0.5f), isize, kColWhite, kColWhite);
        if (focused) dl->AddRect(a, b, kColLime, 4.0f * sc, 0, 2.0f * sc);
        return (hov && clicked) || (focused && press);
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
        T(Text::TabTrophies),
        T(Text::TabSaveEditor),
        T(Text::TabControls),
        T(Text::TabSystem),
    };
    const int n = static_cast<int>(Tab::Count);
    constexpr Icon icons[] = {Icon::Cage, Icon::Screen, Icon::Bolt, Icon::Cup, Icon::Belt, Icon::Pad, Icon::Gear};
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

/// 50000000 -> "50.000.000" (Portuguese and Spanish) or "50,000,000".
std::string Grouped(int64_t v) {
    std::string s = std::to_string(v);
    for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3)
        s.insert(static_cast<size_t>(i), 1, ActiveTextColumn() == 1 ? ',' : '.');
    return s;
}

/// Fingers: SDL turns them into a mouse whose button goes down at the touch, which would press
/// whatever lies under a finger that only wants to scroll. The press is held back: a tap presses
/// when the finger leaves, one kept still for a moment presses then (arrows held to change a
/// number), and one that moves scrolls and presses nothing.
struct TouchInput {
    static constexpr float kSlop = 14.0f;       // window points before a touch is a drag
    static constexpr uint64_t kHoldMs = 350;
    bool down = false, dragging = false, pressed = false;
    float start_x = 0, start_y = 0, last_y = 0, pending = 0; // pending: points moved, not yet used
    uint64_t since = 0;
    SDL_Event press{};
    std::function<void(const SDL_Event&)> forward = [](const SDL_Event& e) { ImGui_ImplSDL3_ProcessEvent(&e); };

    /// True when the event was a finger's and is dealt with here.
    bool Event(const SDL_Event& ev) {
        if ((ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN || ev.type == SDL_EVENT_MOUSE_BUTTON_UP) &&
            ev.button.which == SDL_TOUCH_MOUSEID && ev.button.button == SDL_BUTTON_LEFT) {
            if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                down = true;
                dragging = pressed = false;
                pending = 0;
                start_x = ev.button.x;
                start_y = last_y = ev.button.y;
                since = SDL_GetTicks();
                press = ev;
            } else {
                if (down && !dragging && !pressed) forward(press); // the tap
                if (down && !dragging) forward(ev);
                down = dragging = pressed = false;
            }
            return true;
        }
        if (ev.type == SDL_EVENT_MOUSE_MOTION && ev.motion.which == SDL_TOUCH_MOUSEID && down && !pressed) {
            if (!dragging && std::hypot(ev.motion.x - start_x, ev.motion.y - start_y) > kSlop) dragging = true;
            if (dragging) pending += ev.motion.y - last_y;
            if (dragging) last_y = ev.motion.y;
        }
        return false; // the pointer follows the finger
    }
    void Frame() {
        if (down && !dragging && !pressed && SDL_GetTicks() - since >= kHoldMs) {
            pressed = true;
            forward(press);
        }
    }
    /// Whole rows to scroll (positive: further down the list).
    int Rows(float row) {
        const int n = static_cast<int>(-pending / row);
        pending += static_cast<float>(n) * row;
        return n;
    }
    float TakePixels() { return std::exchange(pending, 0.0f); }
};
TouchInput touch;

/// The career save's values: changed here, written only by Apply (with the tool's backup).
struct SaveEditor {
    struct Field {
        const char* json;
        const char* option;
        int64_t max;
        int64_t saved = 0, value = 0;
    };
    Field fields[2] = {{"\"evo_points\"", "--set-evo", 9999}, {"\"money\"", "--set-money", 50000000}};
    std::string fighter;
    bool loaded = false, found = false;
    int typing = -1;
    bool typed = false;       // a digit or Backspace arrived: until then the old number stays
    int held_dir = 0;
    int mouse_dir = 0;        // an arrow held with the mouse or a finger
    uint64_t held_since = 0, held_last = 0;

    void Load(const fs::path& exe_dir) {
        loaded = true;
        found = false;
        std::error_code ec;
        if (!fs::is_directory(CareerSaveSlotPath(), ec)) return;
        const std::string json = RunCareerCheatToolSync(exe_dir, {"--inspect", "--json"});
        const auto after = [&](const char* key) {
            const size_t at = json.find(key);
            return at == std::string::npos ? std::string() : json.substr(json.find(':', at) + 1, 80);
        };
        for (Field& f : fields) {
            const std::string text = after(f.json);
            if (text.empty() || text.find("null") < 8) return;
            f.saved = f.value = std::atoll(text.c_str());
        }
        if (after("\"write_supported\"").find("true") > 3) return;
        const std::string name = after("\"fighter_name\"");
        const size_t a = name.find('"'), b = name.find('"', a + 1);
        fighter = a != std::string::npos && b != std::string::npos ? name.substr(a + 1, b - a - 1) : "?";
        fighter += "  ·  " + std::to_string(std::atoi(after("\"wins\"").c_str())) + "-" +
                   std::to_string(std::atoi(after("\"losses\"").c_str()));
        found = true;
    }
    bool Changed() const { return fields[0].value != fields[0].saved || fields[1].value != fields[1].saved; }
    void Step(int i, int dir) {
        Field& f = fields[i];
        // One by one at first; held, the step doubles about twice a second.
        const uint64_t held = held_dir ? SDL_GetTicks() - held_since : 0;
        const int64_t step = std::min(int64_t{1} << std::min<uint64_t>(held / 450, 30), std::max<int64_t>(f.max / 100, 1));
        f.value = std::clamp(f.value + dir * step, int64_t{0}, std::max(f.max, f.saved));
    }
    /// True when a held direction must act again.
    bool Held(int dir) {
        const uint64_t now = SDL_GetTicks();
        if (dir != held_dir) {
            held_dir = dir;
            held_since = held_last = now;
            return false;
        }
        if (dir == 0 || now - held_since < 400 || now - held_last < 60) return false;
        held_last = now;
        return true;
    }
    void StartTyping(SDL_Window* window, int i) {
        typing = i;
        typed = false;
        SDL_StartTextInput(window); // Game Mode opens Steam's keyboard
    }
    void StopTyping(SDL_Window* window) {
        if (typing < 0) return;
        if (typing == kPlayerName) name_done = true;
        typing = -1;
        SDL_StopTextInput(window);
    }
    static constexpr int kPlayerName = 100; // typed into `name`, not into a field
    std::string* name = nullptr;
    bool name_done = false;
    void Type(const char* text) {
        if (typing == kPlayerName) { // the console's limit: 16 bytes
            if (name->size() + std::strlen(text) <= 16) *name += text;
            return;
        }
        Field& f = fields[typing];
        for (; *text; ++text) {
            if (*text < '0' || *text > '9') continue;
            if (!typed) f.value = 0; // the first digit replaces the number
            typed = true;
            f.value = std::min(f.value * 10 + (*text - '0'), f.max);
        }
    }
    void Backspace() {
        if (typing == kPlayerName) {
            while (!name->empty() && (static_cast<unsigned char>(name->back()) & 0xC0) == 0x80) name->pop_back();
            if (!name->empty()) name->pop_back();
            return;
        }
        typed = true;
        fields[typing].value /= 10;
    }
    std::string Apply(const fs::path& exe_dir) {
        std::vector<std::string> args = {"--offline"};
        for (const Field& f : fields) {
            if (f.value == f.saved) continue;
            args.push_back(f.option);
            args.push_back(std::to_string(f.value));
        }
        const std::string res = RunCareerCheatToolSync(exe_dir, args);
        std::ofstream(WritableBaseDir() / "user" / "save_edited") << "1\n"; // unlocks from now are Casual in RecompLauncher
        loaded = false;
        return res;
    }
};

struct TrophyFonts {
    ImFont *title, *semi, *reg;
};

/// The trophy list of the PS4: progress and cups at the top, then picture, name, how to earn it,
/// grade and date. The pictures come from the player's copy of the game.
struct TrophyView {
    SDL_Texture* icons[ufc4::kTrophyCount] = {};
    std::string icons_of;
    std::string dates[ufc4::kTrophyCount];
    uint64_t read_at = 0;
    int scroll = 0;

    static ImU32 GradeColor(char g) {
        return g == 'P' ? IM_COL32(150, 190, 235, 255) : g == 'G' ? IM_COL32(236, 190, 60, 255)
             : g == 'S' ? IM_COL32(196, 204, 214, 255) : IM_COL32(200, 122, 72, 255);
    }
    void Load(SDL_Renderer* renderer, const std::string& game_dir) {
        const uint64_t now = SDL_GetTicks();
        if (read_at == 0 || now - read_at > 2000) {
            read_at = now + 1;
            for (auto& d : dates) d.clear();
            fs::path file;
            for (const auto& t : LoadUnlockedTrophies(file)) {
                if (t.id < 0 || t.id >= ufc4::kTrophyCount) continue;
                std::string d = t.unlocked_at; // 2026-12-29T21:03:11Z, UTC
                std::tm tm{};
                if (std::sscanf(d.c_str(), "%d-%d-%dT%d:%d:%d", &tm.tm_year, &tm.tm_mon, &tm.tm_mday, &tm.tm_hour,
                                &tm.tm_min, &tm.tm_sec) == 6) {
                    tm.tm_year -= 1900;
                    tm.tm_mon -= 1;
#ifdef _WIN32
                    const std::time_t at = _mkgmtime(&tm);
#else
                    const std::time_t at = timegm(&tm);
#endif
                    char buf[32];
                    std::strftime(buf, sizeof buf, ActiveTextColumn() == 1 ? "%Y-%m-%d  %H:%M" : "%d/%m/%Y  %H:%M",
                                  std::localtime(&at));
                    d = buf;
                }
                dates[t.id] = d.empty() ? "-" : d;
            }
        }
        if (icons_of == game_dir) return;
        icons_of = game_dir;
        for (int i = 0; i < ufc4::kTrophyCount; ++i) {
            if (icons[i]) SDL_DestroyTexture(icons[i]);
            icons[i] = nullptr;
            const auto png = ufc4::ReadTrophyIcon((fs::path(game_dir) / "sce_sys/trophy/trophy00.trp").string(), i);
            if (png.empty()) continue;
            if (SDL_Surface* surf = SDL_LoadPNG_IO(SDL_IOFromConstMem(png.data(), png.size()), true)) {
                icons[i] = SDL_CreateTextureFromSurface(renderer, surf);
                SDL_DestroySurface(surf);
            }
        }
    }
    void Draw(ImDrawList* dl, SDL_Renderer* renderer, const std::string& game_dir, const TrophyFonts& font, float sc,
              float vp_w, float top, float bottom, int nav_v, ImVec2 mp, bool click, int& selected, bool sound, bool& toggle_sound) {
        Load(renderer, game_dir);
        const int lang = ActiveTextColumn();
        const float x0 = 61.0f * sc, x1 = vp_w - 69.0f * sc;
        // Header: title, percentage bar and the four cups.
        int have = 0, by_grade[4] = {};
        const auto slot = [](char g) { return g == 'P' ? 0 : g == 'G' ? 1 : g == 'S' ? 2 : 3; };
        for (int i = 0; i < ufc4::kTrophyCount; ++i) {
            if (dates[i].empty()) continue;
            ++have;
            ++by_grade[slot(ufc4::kTrophies[i].grade)];
        }
        dl->AddText(font.title, 58.0f * sc, ImVec2(x0 + 3.0f * sc, top + 8.0f * sc), kColWhite, T(Text::TrophiesTitle));
        {
            const float tx = x0 + 28.0f * sc + font.title->CalcTextSizeA(58.0f * sc, FLT_MAX, 0.0f, T(Text::TrophiesTitle)).x;
            const std::string label = std::string(T(Text::TrophySound)) + ":  " + T(sound ? Text::Enabled : Text::Disabled);
            const ImVec2 size = font.semi->CalcTextSizeA(18.0f * sc, FLT_MAX, 0.0f, label.c_str());
            const ImVec2 a(tx, top + 20.0f * sc), b(tx + size.x + 32.0f * sc, top + 60.0f * sc);
            const bool hov = mp.x >= a.x && mp.x <= b.x && mp.y >= a.y && mp.y <= b.y;
            dl->AddRectFilled(a, b, hov ? IM_COL32(48, 50, 74, 235) : IM_COL32(26, 27, 42, 220));
            dl->AddLine(ImVec2(a.x, b.y), b, sound ? kColLime : kColMuted, 2.0f * sc);
            dl->AddText(font.semi, 18.0f * sc, ImVec2(a.x + 16.0f * sc, a.y + 9.0f * sc), sound ? kColWhite : kColMuted, label.c_str());
            if (hov && click) toggle_sound = true;
        }
        const char grades[] = "PGSB";
        float cx = x1;
        for (int g = 3; g >= 0; --g) {
            const std::string n = std::to_string(by_grade[g]);
            const float w = font.semi->CalcTextSizeA(24.0f * sc, FLT_MAX, 0.0f, n.c_str()).x;
            cx -= w;
            dl->AddText(font.semi, 24.0f * sc, ImVec2(cx, top + 25.0f * sc), kColWhite, n.c_str());
            cx -= 36.0f * sc;
            DrawIcon(dl, Icon::Cup, ImVec2(cx, top + 24.0f * sc), 28.0f * sc, GradeColor(grades[g]), GradeColor(grades[g]));
            cx -= 24.0f * sc;
        }
        const int percent = have * 100 / ufc4::kTrophyCount;
        const ImVec2 bar(x0 + 3.0f * sc, top + 78.0f * sc);
        const float bar_w = x1 - bar.x - 160.0f * sc;
        dl->AddRectFilled(bar, ImVec2(bar.x + bar_w, bar.y + 8.0f * sc), IM_COL32(255, 255, 255, 38), 4.0f * sc);
        if (have) dl->AddRectFilled(bar, ImVec2(bar.x + bar_w * have / ufc4::kTrophyCount, bar.y + 8.0f * sc), kColLime, 4.0f * sc);
        const std::string total = std::to_string(percent) + "%   " + std::to_string(have) + " / " + std::to_string(ufc4::kTrophyCount);
        const float tw = font.semi->CalcTextSizeA(20.0f * sc, FLT_MAX, 0.0f, total.c_str()).x;
        dl->AddText(font.semi, 20.0f * sc, ImVec2(x1 - tw, bar.y - 8.0f * sc), kColWhite, total.c_str());

        const float list_y = top + 104.0f * sc, row_h = 88.0f * sc, gap = 5.0f * sc;
        const int visible = std::max(1, static_cast<int>((bottom - 12.0f * sc - list_y + gap) / (row_h + gap)));
        const float wheel = ImGui::GetIO().MouseWheel;
        if (const int moved = touch.Rows(row_h + gap)) {
            scroll = std::clamp(scroll + moved, 0, std::max(0, ufc4::kTrophyCount - visible));
            selected = std::clamp(selected, scroll, scroll + visible - 1);
        }
        selected = std::clamp(selected + nav_v + (wheel > 0.0f ? -1 : wheel < 0.0f ? 1 : 0), 0, ufc4::kTrophyCount - 1);
        scroll = std::clamp(scroll, std::max(0, selected - visible + 1), std::min(selected, ufc4::kTrophyCount - visible));
        for (int v = 0; v < visible; ++v) {
            const int i = scroll + v;
            const ufc4::TrophyInfo& t = ufc4::kTrophies[i];
            const bool got = !dates[i].empty();
            const ImVec2 a(x0, list_y + v * (row_h + gap)), b(x1, a.y + row_h);
            if (click && mp.x >= a.x && mp.x <= b.x && mp.y >= a.y && mp.y <= b.y) selected = i;
            dl->AddRectFilled(a, b, i == selected ? IM_COL32(48, 51, 78, 240) : kColRowBg);
            if (i == selected) dl->AddRectFilled(a, ImVec2(a.x + 4.0f * sc, b.y), kColLime);
            const float isz = row_h - 12.0f * sc;
            const ImVec2 ia(a.x + 14.0f * sc, a.y + 6.0f * sc), ib(ia.x + isz, ia.y + isz);
            if (icons[i]) {
                dl->AddImage((ImTextureID)(intptr_t)icons[i], ia, ib, ImVec2(0, 0), ImVec2(1, 1),
                             got ? IM_COL32_WHITE : IM_COL32(255, 255, 255, 60));
            }
            if (!got) { // a padlock over the picture
                const ImVec2 c((ia.x + ib.x) * 0.5f, (ia.y + ib.y) * 0.5f + 3.0f * sc);
                dl->AddCircle(ImVec2(c.x, c.y - 6.0f * sc), 7.0f * sc, kColWhite, 0, 2.6f * sc);
                dl->AddRectFilled(ImVec2(c.x - 11.0f * sc, c.y - 4.0f * sc), ImVec2(c.x + 11.0f * sc, c.y + 13.0f * sc), kColWhite, 2.0f * sc);
            }
            const float tx = ib.x + 20.0f * sc, right = b.x - 200.0f * sc;
            dl->AddText(font.semi, 23.0f * sc, ImVec2(tx, a.y + 15.0f * sc), got ? kColWhite : kColMuted,
                        FitText(font.semi, 23.0f * sc, t.name[lang], right - tx).c_str());
            dl->AddText(font.reg, 18.0f * sc, ImVec2(tx, a.y + 47.0f * sc), kColMuted,
                        FitText(font.reg, 18.0f * sc, t.desc[lang], right - tx).c_str());
            const ImU32 cup = got ? GradeColor(t.grade) : (GradeColor(t.grade) & 0x00FFFFFFu) | 0x60000000u;
            DrawIcon(dl, Icon::Cup, ImVec2(b.x - 50.0f * sc, a.y + (got ? 14.0f : 28.0f) * sc), 32.0f * sc, cup, cup);
            if (got) {
                const float dw = font.reg->CalcTextSizeA(16.0f * sc, FLT_MAX, 0.0f, dates[i].c_str()).x;
                dl->AddText(font.reg, 16.0f * sc, ImVec2(b.x - 20.0f * sc - dw, a.y + 56.0f * sc), kColMuted, dates[i].c_str());
            }
        }
        const float track = visible * (row_h + gap) - gap, thumb = track * visible / ufc4::kTrophyCount;
        const float y = list_y + (track - thumb) * scroll / std::max(1, ufc4::kTrophyCount - visible);
        dl->AddRectFilled(ImVec2(x1 + 8.0f * sc, y), ImVec2(x1 + 12.0f * sc, y + thumb), kColLime);
    }
};

/// A tap presses, a drag scrolls without pressing, a held finger presses.
bool TouchSelfTest() {
    TouchInput t;
    int presses = 0, releases = 0;
    t.forward = [&](const SDL_Event& e) { ++(e.type == SDL_EVENT_MOUSE_BUTTON_DOWN ? presses : releases); };
    const auto send = [&](Uint32 type, float y) {
        SDL_Event e{};
        e.type = type;
        if (type == SDL_EVENT_MOUSE_MOTION) {
            e.motion.which = SDL_TOUCH_MOUSEID;
            e.motion.y = y;
        } else {
            e.button.which = SDL_TOUCH_MOUSEID;
            e.button.button = SDL_BUTTON_LEFT;
            e.button.y = y;
        }
        return t.Event(e);
    };
    bool ok = send(SDL_EVENT_MOUSE_BUTTON_DOWN, 300) && presses == 0; // held back
    send(SDL_EVENT_MOUSE_MOTION, 306);                                 // a finger is never still
    ok = ok && send(SDL_EVENT_MOUSE_BUTTON_UP, 306) && presses == 1 && releases == 1;
    send(SDL_EVENT_MOUSE_BUTTON_DOWN, 300);
    for (float y = 290; y >= 170; y -= 10) send(SDL_EVENT_MOUSE_MOTION, y);
    ok = ok && t.dragging && t.Rows(61) == 2 && t.Rows(61) == 0;       // up by 130: two rows down
    send(SDL_EVENT_MOUSE_MOTION, 300);
    ok = ok && t.Rows(61) == -2;
    send(SDL_EVENT_MOUSE_BUTTON_UP, 300);
    ok = ok && presses == 1 && releases == 1;
    send(SDL_EVENT_MOUSE_BUTTON_DOWN, 300);
    SDL_Delay(TouchInput::kHoldMs + 20);
    t.Frame();
    ok = ok && presses == 2;
    send(SDL_EVENT_MOUSE_BUTTON_UP, 300);
    return ok && presses == 2 && releases == 2 && !t.down;
}

/// --pad "down,a,hold:down:900,shot:name,...": with --shots, a virtual controller plays the list and
/// the launcher prints where each step left it (QA of the navigation; point LOCALAPPDATA or
/// XDG_DATA_HOME at an empty folder, the options it changes are saved).
struct PadScript {
    std::vector<std::string> steps;
    size_t at = 0;
    SDL_Joystick* pad = nullptr;
    int phase = 0;
    uint64_t until = 0;
    std::string shot; // picture to save after this frame

    explicit PadScript(const std::string& list) {
        std::stringstream in(list);
        for (std::string s; std::getline(in, s, ',');) steps.push_back(s);
        SDL_VirtualJoystickDesc desc;
        SDL_INIT_INTERFACE(&desc);
        desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
        desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
        desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
        desc.button_mask = (1u << SDL_GAMEPAD_BUTTON_COUNT) - 1;
        desc.axis_mask = (1u << SDL_GAMEPAD_AXIS_COUNT) - 1;
        desc.name = "UFC4MONS QA";
        pad = SDL_OpenJoystick(SDL_AttachVirtualJoystick(&desc));
    }
    void Set(const std::string& name, bool down) {
        static const std::map<std::string, SDL_GamepadButton> buttons = {
            {"up", SDL_GAMEPAD_BUTTON_DPAD_UP}, {"down", SDL_GAMEPAD_BUTTON_DPAD_DOWN},
            {"left", SDL_GAMEPAD_BUTTON_DPAD_LEFT}, {"right", SDL_GAMEPAD_BUTTON_DPAD_RIGHT},
            {"a", SDL_GAMEPAD_BUTTON_SOUTH}, {"b", SDL_GAMEPAD_BUTTON_EAST}, {"x", SDL_GAMEPAD_BUTTON_WEST},
            {"y", SDL_GAMEPAD_BUTTON_NORTH}, {"start", SDL_GAMEPAD_BUTTON_START},
            {"lb", SDL_GAMEPAD_BUTTON_LEFT_SHOULDER}, {"rb", SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER}};
        if (const auto b = buttons.find(name); b != buttons.end()) SDL_SetJoystickVirtualButton(pad, b->second, down);
        const Sint16 push = down ? 32767 : 0;
        if (name == "stick_down") SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFTY, push);
        if (name == "stick_up") SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFTY, static_cast<Sint16>(-push));
        if (name == "stick_right") SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFTX, push);
        if (name == "stick_left") SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFTX, static_cast<Sint16>(-push));
    }
    /// Once a frame; false when the list is over. `state` describes the launcher.
    bool Frame(const std::string& state) {
        if (SDL_GetTicks() < until) return true;
        if (at >= steps.size()) return false;
        std::string name = steps[at];
        int hold = 60;
        if (name.rfind("hold:", 0) == 0) {
            const size_t colon = name.rfind(':');
            hold = std::atoi(name.c_str() + colon + 1);
            name = name.substr(5, colon - 5);
        }
        if (name.rfind("shot:", 0) == 0) {
            shot = name.substr(5);
            ++at;
            return true;
        }
        if (phase == 0 || phase == 1) Set(name, phase == 0);
        until = SDL_GetTicks() + (phase == 0 ? hold : 60);
        if (++phase == 3) {
            std::printf("UFC4MONS pad: %-14s %s\n", steps[at].c_str(), state.c_str());
            phase = 0;
            ++at;
        }
        return true;
    }
};

int RunSelfTest(const Config& cfg, const fs::path& exe_dir) {
    for (int level = kLevelLow; level <= kLevelHigh; ++level) {
        Config c;
        SetGraphicsLevel(c, level);
        const bool same = GraphicsLevel(c) == level;
        c.shadows = !c.shadows;
        if (!same || GraphicsLevel(c) != kLevelCustom || GraphicsLevel(Config{}) != kLevelHigh) {
            std::fprintf(stderr, "UFC4MONS SelfTest FAILED: graphics level %d\n", level);
            return 1;
        }
    }
    if (ResolveSupportRoot(exe_dir).empty()) {
        std::fprintf(stderr, "UFC4MONS SelfTest FAILED: the files that prepare the game are missing\n");
        return 1;
    }
    if (!TouchSelfTest()) {
        std::fprintf(stderr, "UFC4MONS SelfTest FAILED: touch\n");
        return 1;
    }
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

#ifdef _WIN32
    has_x11 = SDL_GetNumVideoDrivers() > 0; // the "windows" driver is always built in
#endif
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

    // --game DIR: plays this folder whatever the settings say; "" leaves theirs.
    for (int i = 1; i + 1 < argc; ++i)
        if (std::strcmp(argv[i], "--game") == 0) GameDirOverride() = argv[i + 1];
    Config cfg = LoadConfig();
    // These also change in the UFC4MONS entry of the game's own menu.
    cfg.fps_limit = ReadGameSetting("fps_limit", cfg.fps_limit);
    int games_ended = 0; // the options above are read again after each game
    bool self_test = false;
    bool play = false, prepare = false;
    DetectSystemLanguage();
    // --shots DIR [--size WxH] [--lang CODE]: draws every tab to DIR/<n>.png without a window (layout
    // checks), the end of the lists that scroll to <n>_end.png and the folder browser to browser*.png.
    // Texts that do not fit are named in the output. --lang (pt_BR, en, es_419, es_ES or auto) is
    // not saved.
    fs::path shots_dir;
    std::string pad_script_list;
    int shot_w = 1280, shot_h = 720;
    std::string shot_lang;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--shots") == 0 && i + 1 < argc) shots_dir = argv[i + 1];
        if (std::strcmp(argv[i], "--pad") == 0 && i + 1 < argc) pad_script_list = argv[i + 1];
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
        if (std::strcmp(argv[i], "--prepare") == 0) prepare = true;
    }
    if (prepare) return RunPrepareStep(cfg.game_dir, exe_dir);
    if (!shot_lang.empty() && (self_test || !shots_dir.empty())) cfg.language = LanguageFromTag(shot_lang);
    ActiveTextColumn() = ResolveLanguage(cfg.language).column;
    if (self_test) return RunSelfTest(cfg, exe_dir);
    std::string play_error;
    LaunchResult crashed; // the last game, when it ended with an error: the launcher says why
    if (play) { // straight into the game (the Steam shortcut); the launcher only when it cannot start
        std::string id;
        if (DetectGameStatus(cfg.game_dir, id) == "ready") {
            const LaunchResult lr = PlayGame(cfg, ResolveRuntimeBinary(cfg, exe_dir), exe_dir);
            std::printf("UFC4MONS: exit code %d %s\nrecording: %s\n", lr.exit_code, lr.error.c_str(), lr.run_dir.c_str());
            const char* const tests = std::getenv("UFC4MONS_MINIMIZED");
            const bool explain = lr.Crashed() && !(tests && *tests == '1' && shots_dir.empty());
            if ((lr.error.empty() && !explain) || Managed()) return lr.exit_code; // there it shows the reason (exit_codes)
            play_error = lr.error;
            if (explain) crashed = lr;
        } else {
            play_error = T(Text::SelectBeforePlay);
            if (Managed()) {
                std::printf("UFC4MONS: %s\n", play_error.c_str());
                return kExitNoGame;
            }
        }
    }

#ifndef _WIN32
    if (shots_dir.empty()) PackMeasurements(ResolveSupportRoot(exe_dir)); // sessions without their .zip yet
#endif
    if (!pad_script_list.empty())
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1"); // no window has the focus
#ifndef _WIN32 // Windows has no EGL for the offscreen driver: a hidden window is used instead
    if (!shots_dir.empty()) {
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
        SDL_SetHint(SDL_HINT_RENDER_DRIVER, "opengl"); // the software one skips the art
    }
#endif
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
    SDL_WindowFlags wflags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_BORDERLESS;
    if (gamescope) {
        wflags |= SDL_WINDOW_FULLSCREEN;
        if (dm) { init_w = dm->w; init_h = dm->h; }
    }

    if (!shots_dir.empty()) {
        wflags = SDL_WINDOW_HIGH_PIXEL_DENSITY; // SDL_VIDEO_DRIVER=wayland: at the real screen's scale
        init_w = shot_w;
        init_h = shot_h;
#ifdef _WIN32
        wflags |= SDL_WINDOW_HIDDEN | SDL_WINDOW_BORDERLESS; // borderless: may exceed the desktop
#endif
    }
    SDL_Window* window = SDL_CreateWindow("UFC4MONS", init_w, init_h, wflags);
    if (!window) {
        std::fprintf(stderr, "UFC4MONS: SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    bool own_frame = true;
    if (shots_dir.empty() && !gamescope) {
        SDL_SetWindowMinimumSize(window, 800, 450);
        if (!SDL_SetWindowHitTest(window, WindowHitTest, nullptr)) {
            // cannot be moved without the system's frame: that one stays, with its buttons
            SDL_SetWindowBordered(window, true);
            own_frame = false;
        }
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
        // Barlow has only Latin letters: names and folders in others come from the system's fonts. The large
        // ones, of Asian languages, only when the player's folder or the game's may need them.
        std::vector<const char*> others;
#ifdef _WIN32
        const char* const home = std::getenv("USERPROFILE");
        others = {"C:/Windows/Fonts/segoeui.ttf"};
        const std::vector<const char*> asian = {"C:/Windows/Fonts/msyh.ttc", "C:/Windows/Fonts/malgun.ttf", "C:/Windows/Fonts/YuGothM.ttc"};
#else
        const char* const home = std::getenv("HOME");
        others = {"/usr/share/fonts/noto/NotoSans-Regular.ttf", "/usr/share/fonts/TTF/DejaVuSans.ttf",
                  "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                  "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans.ttf"};
        const std::vector<const char*> asian = {"/usr/share/fonts/noto-cjk/NotoSansCJK-Regular.ttc", "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc"};
#endif
        const std::string folders = std::string(home ? home : "") + cfg.game_dir;
        if (std::any_of(folders.begin(), folders.end(), [](char c) { return static_cast<unsigned char>(c) >= 0xE1; }))
            others.insert(others.end(), asian.begin(), asian.end());
        fc.MergeMode = true;
        fc.OversampleH = fc.OversampleV = 1;
        fc.FontDataOwnedByAtlas = false;
        for (const char* path : others) {
            std::error_code found;
            if (!fs::is_regular_file(path, found)) continue;
            size_t size = 0;
            void* const data = SDL_LoadFile(path, &size); // one copy for the three, until the launcher ends
            if (!data) continue;
            for (auto [font, height] : {std::pair{font_semi, 26.0f}, std::pair{font_reg, 22.0f}, std::pair{font_bold_it, 48.0f}}) {
                if (!font) continue;
                fc.DstFont = font;
                io.Fonts->AddFontFromMemoryTTF(data, static_cast<int>(size), height, &fc);
            }
        }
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
    Dialog dialog;
    const auto modal = [&] { return browser.open || dialog.open; };
    std::string status_msg = play_error;
    const UpdatePlace update_place = ResolveUpdatePlace(exe_dir);
    if (shots_dir.empty()) {
        bool unfinished = false;
        if (const std::string said = TakeUpdateMessage(update_place, unfinished); !said.empty() && status_msg.empty()) status_msg = said;
        if (unfinished && StartUpdater(exe_dir, update_place, "recover")) return 0; // comes back when undone
    }
    SaveEditor editor;
    bool nav_reload = false;
    std::function<void()> busy; // takes a second or more: runs once its message is on the screen
    int busy_frames = 0;
    bool running = true;
    int exit_code = 0; // the game's
    bool trigger_launch = false;
    bool trigger_shaders = false;
    ShaderPreparer shaders;
    GamePreparer preparer;
    bool play_when_prepared = false; // Play was pressed before the preparation ended

    // An answer of tools/ufc4_saves.py, for the status line.
    const auto save_answer = [&](const std::vector<std::vector<std::string>>& rows) -> std::string {
        const std::string kind = rows.empty() ? "" : rows[0][0], what = !rows.empty() && rows[0].size() > 1 ? rows[0][1] : "";
        editor.loaded = false; // the career shown may be another one now
        if (kind == "RESTORED") return T(Text::SaveRestored) + what;
        if (kind == "IMPORTED") return T(Text::SaveImported) + what;
        if (kind == "EXPORTED") return T(Text::SaveExported) + what;
        if (kind == "ERROR") {
            if (what == "bad") return T(Text::SaveBad);
            if (what == "missing") return T(Text::SaveMissing);
            if (what == "empty") return T(Text::SaveEmpty);
            return T(Text::WriteFailed) + (rows[0].size() > 2 ? rows[0][2] : std::string());
        }
        return kind.empty() ? T(Text::StartFailed) : kind;
    };
    const auto save_work = [&](const char* command, const std::string& what) {
        status_msg = T(Text::Writing);
        busy = [&, command, what] { status_msg = save_answer(RunSaveTool(exe_dir, {command, what})); };
    };
    const auto name_or_none = [](const std::string& name) { return name == "-" ? std::string(T(Text::NoCareer)) : name; };
    const auto ask_copies = [&] {
        std::vector<Dialog::Item> items;
        const auto rows = RunSaveTool(exe_dir, {"list"});
        for (const auto& r : rows)
            if (r[0] == "COPY" && r.size() > 3) items.push_back({r[3], name_or_none(r[2]), [&, name = r[1]] { save_work("restore", name); }});
        status_msg.clear();
        if (items.empty()) {
            status_msg = !rows.empty() && rows[0][0] == "ERROR" ? save_answer(rows) : T(Text::NoSaveCopies);
            return;
        }
        items.push_back({T(Text::Cancel), "", {}});
        dialog.Ask(T(Text::SaveCopiesTitle), T(Text::SaveCopiesText), items);
    };
    const auto ask_import = [&] {
        std::vector<std::string> args = ExportFolders(exe_dir);
        args.insert(args.begin(), "sources");
        std::vector<Dialog::Item> items;
        for (const auto& r : RunSaveTool(exe_dir, args)) {
            if (r[0] != "SOURCE" || r.size() < 5) continue;
            const fs::path at(r[2]);
            const std::string title = at.filename().string().rfind("CUSA", 0) == 0 ? "  ·  " + at.filename().string() : "";
            items.push_back({(r[1] == "file" ? T(Text::ExportedFile) : r[1]) + std::string("  ·  ") + name_or_none(r[3]),
                             r[4] + title, [&, path = r[2]] { save_work("import", path); }});
        }
        status_msg.clear();
        const bool none = items.empty();
        items.push_back({T(Text::ImportOther), "", [&] {
            browser.Open("", [&](const fs::path& folder) { save_work("import", folder.string()); });
        }});
        items.push_back({T(Text::Cancel), "", {}});
        dialog.Ask(T(Text::ImportTitle), T(none ? Text::ImportNone : Text::ImportText), items);
    };
    const auto explain_crash = [&](const LaunchResult& lr) {
        char code[32];
        std::snprintf(code, sizeof(code), lr.exit_code < 0 ? "0x%08X" : "%d", static_cast<unsigned>(lr.exit_code));
        // The report is made at once, in Downloads: the next start writes over the log.
        std::vector<std::string> args = {lr.log.string(), code, PackageVersion(ResolveSupportRoot(exe_dir)), ConfigFilePath().string()};
        if (const fs::path downloads = DownloadsDir(); !downloads.empty()) args.push_back(downloads.string());
        for (const auto& folder : ExportFolders(exe_dir)) args.push_back(folder);
        const auto rows = ToolRows(RunTool(exe_dir, "ufc4_error_report.py", args));
        const bool done = !rows.empty() && rows[0][0] == "REPORT" && rows[0].size() > 1;
        dialog.Ask(T(Text::CrashTitle),
                   std::string(T(CrashReason(lr))) + (lr.save_safe ? std::string(" ") + T(Text::CrashSaveSafe) : "") + "\n" + T(Text::CrashCode) + code +
                       "\n\n" + (done ? T(Text::ReportSaved) + rows[0][1] + "\n" + T(Text::ReportPrivate) : std::string(T(Text::ReportFailed))),
                   {{T(Text::TryAgain), "", [&] { trigger_launch = true; }}, {T(Text::BackToLauncher), "", {}}});
    };
    if (!crashed.log.empty()) explain_crash(crashed); // set only by a game that ran

    auto switch_tab = [&](int delta) {
        int next = (static_cast<int>(active_tab) + delta + static_cast<int>(Tab::Count)) % static_cast<int>(Tab::Count);
        editor.StopTyping(window);
        active_tab = static_cast<Tab>(next);
    };

    // Everything is reachable from a controller: the D-pad or the left stick moves (held: repeats),
    // Up from the first item reaches the window's buttons, LB/RB change tab, A selects, B goes back.
    int top_focus = 0;       // 1 minimize, 2 close
    bool nav_shown = false;  // the last input was not the mouse: the focused item is outlined
    int held_dir = 0;        // -1 up, 1 down, -2 left, 2 right
    uint64_t held_next = 0;
    if (!ReadGameText("port.2").empty()) WriteGameText("port.2", ""); // player 2 joins by pressing a button

    while (running) {
        // The two numbers of the career's save, after its name and the player's.
        const auto on_number = [&] {
            const int row = selected_row[static_cast<int>(Tab::SaveEditor)];
            return active_tab == Tab::SaveEditor && editor.found && (row == 2 || row == 3);
        };
        int nav_v = 0, nav_h = 0;
        bool nav_ok = false, nav_back = false, nav_x = false, nav_repeat = false;

        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (touch.Event(ev)) continue;
            ImGui_ImplSDL3_ProcessEvent(&ev);
            if (ev.type == SDL_EVENT_QUIT) running = false;
            else if (ev.type == SDL_EVENT_GAMEPAD_ADDED || ev.type == SDL_EVENT_GAMEPAD_REMOVED) scan_pads();
            else if (ev.type == SDL_EVENT_TEXT_INPUT && editor.typing >= 0) editor.Type(ev.text.text);
            else if (ev.type == SDL_EVENT_KEY_DOWN && editor.typing >= 0 && ev.key.key == SDLK_BACKSPACE) editor.Backspace();
            else if (ev.type == SDL_EVENT_KEY_DOWN && editor.typing >= 0 &&
                     (ev.key.key == SDLK_ESCAPE || ev.key.key == SDLK_RETURN || ev.key.key == SDLK_KP_ENTER))
                editor.StopTyping(window);
            else if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat) {
                switch (ev.key.key) {
                case SDLK_TAB: case SDLK_PAGEDOWN: if (!modal()) switch_tab(1); break;
                case SDLK_PAGEUP: if (!modal()) switch_tab(-1); break;
                case SDLK_UP: nav_v = -1; break;
                case SDLK_DOWN: nav_v = 1; break;
                case SDLK_LEFT: nav_h = -1; break;
                case SDLK_RIGHT: nav_h = 1; break;
                case SDLK_RETURN: case SDLK_KP_ENTER: nav_ok = true; break;
                case SDLK_ESCAPE: nav_back = true; break;
                case SDLK_SPACE: nav_x = true; break;
                case SDLK_F5: if (!modal()) trigger_launch = true; break;
                default: break;
                }
            } else if (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                switch (ev.gbutton.button) {
                case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: if (!modal()) switch_tab(-1); break;
                case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: if (!modal()) switch_tab(1); break;
                case SDL_GAMEPAD_BUTTON_DPAD_UP: nav_v = -1; break;
                case SDL_GAMEPAD_BUTTON_DPAD_DOWN: nav_v = 1; break;
                case SDL_GAMEPAD_BUTTON_DPAD_LEFT: nav_h = -1; break;
                case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: nav_h = 1; break;
                case SDL_GAMEPAD_BUTTON_SOUTH: nav_ok = true; break;
                case SDL_GAMEPAD_BUTTON_EAST: nav_back = true; break;
                case SDL_GAMEPAD_BUTTON_WEST: nav_x = true; break;
                case SDL_GAMEPAD_BUTTON_NORTH: case SDL_GAMEPAD_BUTTON_START: if (!modal()) trigger_launch = true; break;
                default: break;
                }
            }
        }

        touch.Frame();

        int stick_h = 0;
        {
            int pad_dir = 0, stick_dir = 0;
            for (SDL_Gamepad* g : pads) {
                const auto on = [g](SDL_GamepadButton b) { return SDL_GetGamepadButton(g, b); };
                if (on(SDL_GAMEPAD_BUTTON_DPAD_UP)) pad_dir = -1;
                if (on(SDL_GAMEPAD_BUTTON_DPAD_DOWN)) pad_dir = 1;
                if (on(SDL_GAMEPAD_BUTTON_DPAD_LEFT)) pad_dir = -2;
                if (on(SDL_GAMEPAD_BUTTON_DPAD_RIGHT)) pad_dir = 2;
                const int x = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTX), y = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY);
                // easier to keep a direction than to start it: the stick does not flicker at the edge
                const int need = held_dir ? 12000 : 18000;
                if (std::max(std::abs(x), std::abs(y)) > need)
                    stick_dir = std::abs(y) >= std::abs(x) ? (y < 0 ? -1 : 1) : (x < 0 ? -2 : 2);
            }
            const int dir = pad_dir ? pad_dir : stick_dir;
            if (stick_dir == 2 || stick_dir == -2) stick_h = stick_dir / 2;
            const uint64_t now = SDL_GetTicks();
            bool act = false;
            if (dir != held_dir) {
                held_dir = dir;
                held_next = now + 400;
                act = dir && !pad_dir; // the D-pad's first step came as an event
            } else if (dir && now >= held_next) {
                held_next = now + 90;
                act = nav_repeat = true;
            }
            if (act && std::abs(dir) == 1) nav_v = dir;
            // on the save's numbers a held left or right has its own, faster pace
            if (act && std::abs(dir) == 2 && !(nav_repeat && on_number())) nav_h = dir / 2;
        }
        if (nav_v || nav_h || nav_ok || nav_x) nav_shown = true;
        if (io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f) nav_shown = false;
        if (static Tab last_tab = active_tab; last_tab != active_tab) {
            last_tab = active_tab;
            top_focus = 0; // A on the new tab must not close the launcher
        }
        if (!modal()) {
            const bool list_top = active_tab == Tab::Home ? selected_row[0] == 1 : selected_row[static_cast<int>(active_tab)] == 0;
            if (top_focus) {
                if (nav_h) top_focus = nav_h < 0 ? 1 : 2;
                if (nav_v > 0 || nav_back) top_focus = 0;
                nav_v = nav_h = 0;
                nav_back = false;
            } else if (nav_v < 0 && list_top) {
                if (!nav_repeat && own_frame) top_focus = 2;
                nav_v = 0;
            }
        } else {
            top_focus = 0;
        }
        const bool top_press = top_focus && nav_ok;
        if (top_focus) nav_ok = false;
        if (nav_back && !modal()) {
            if (editor.typing >= 0) editor.StopTyping(window);
            else if (active_tab != Tab::Home) active_tab = Tab::Home;
        }

        if (active_tab == Tab::SaveEditor && !modal()) {
            // Holding left or right keeps changing the number, faster and faster.
            const bool* keys = SDL_GetKeyboardState(nullptr);
            int dir = keys[SDL_SCANCODE_RIGHT] - keys[SDL_SCANCODE_LEFT];
            for (SDL_Gamepad* g : pads) {
                dir += SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_RIGHT) - SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_LEFT);
            }
            dir += editor.mouse_dir + stick_h;
            editor.mouse_dir = 0;
            if (editor.Held(on_number() ? std::clamp(dir, -1, 1) : 0) && nav_h == 0) nav_h = std::clamp(dir, -1, 1);
            if (nav_v != 0) editor.StopTyping(window);
        }

        if (modal() && nav_back) {
            (browser.open ? browser.open : dialog.open) = false;
            nav_back = false;
        }

        int win_w = 1280, win_h = 720;
        SDL_GetWindowSize(window, &win_w, &win_h);
        const float vp_w = static_cast<float>(win_w);
        const float vp_h = static_cast<float>(win_h);
        const float sc = LayoutScale(vp_w, vp_h);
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
        DrawTopBar(fg_dl, vp_w, top_h, sc, font_bold_it, top_focus, top_press, window, own_frame, quit_req);
        if (top_press) top_focus = 0;
        if (quit_req) running = false;
        DrawBottomTabBar(fg_dl, vp_w, vp_h, bot_h, sc, font_semi, active_tab);

        std::string title_id;
        const std::string gstatus = DetectGameStatus(cfg.game_dir, title_id);
        const bool game_ok = (gstatus == "ready");
        const fs::path rt_bin = ResolveRuntimeBinary(cfg, exe_dir);
        // The chosen game is prepared at once, also when an update of the game or the launcher asks for it again.
        if (shots_dir.empty() || !pad_script_list.empty()) preparer.Update(game_ok ? cfg.game_dir : std::string(), exe_dir);
        if (preparer.Preparing()) {
            status_msg = std::string(T(Text::Preparing)) + std::string(1 + SDL_GetTicks() / 400 % 3, '.');
        } else if (preparer.Finished()) {
            status_msg = preparer.Failure().empty() ? T(Text::PrepareDone) : preparer.Failure();
        }
        if (LaunchResult lr; shaders.Busy()) {
            status_msg = std::string(T(Text::PreparingShaders)) +
                         (shaders.Progress().empty() ? std::string(1 + SDL_GetTicks() / 400 % 3, '.') : "  " + shaders.Progress());
        } else if (shaders.Finished(lr)) {
            status_msg = !lr.error.empty() ? lr.error : T(lr.exit_code == kExitNoShaders ? Text::ShadersNotFound : Text::ShadersDone);
            if (lr.exit_code != kExitNoShaders && lr.Crashed()) {
                status_msg.clear();
                play_when_prepared = false;
                explain_crash(lr);
            }
        }
        if (play_when_prepared && !preparer.Busy() && !shaders.Busy()) {
            play_when_prepared = false;
            trigger_launch = preparer.Failure().empty();
        }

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
                if (!pads.empty()) ImGui::TextDisabled("%s", T(Text::BrowserPadHelp));
                if (ImGui::Button(T(Text::BrowserUp)) || nav_h < 0) {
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
                if (const float dy = touch.TakePixels(); dy != 0.0f) ImGui::SetScrollY(ImGui::GetScrollY() - dy);
                for (int i = 0; i < static_cast<int>(browser.subdirs.size()); ++i) {
                    const auto& d = browser.subdirs[i];
                    const bool is_game = fs::is_regular_file(d / "eboot.bin", ec);
                    std::string lbl = (d.has_filename() ? d.filename().string() : d.string()) + (is_game ? std::string("  ") + T(Text::BrowserReadyTag) : "/");
                    bool sel = (i == browser.selected);
                    const bool open_it = ImGui::Selectable(lbl.c_str(), sel) || (sel && (nav_ok || nav_h > 0));
                    if (sel && nav_v != 0) ImGui::SetScrollHereY();
                    if (open_it) {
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
                                             : T(Text::BrowserUse)) || nav_x) {
                    browser.open = false;
                    if (browser.pick) {
                        browser.pick(browser.current);
                    } else {
                        cfg.game_dir = browser.current.string();
                        SaveConfigAtomic(cfg);
                        preparer.Retry();
                    }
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
        } else if (dialog.open) {
            // Drawn like the lists of the tabs: the selected answer in lime, its detail at the right.
            const float w = std::min(vp_w * 0.88f, 980.0f * sc), x = (vp_w - w) * 0.5f, inner = w - 64.0f * sc;
            const float text_h = font_reg->CalcTextSizeA(19.0f * sc, FLT_MAX, inner, dialog.text.c_str()).y;
            const float row_h = 54.0f * sc, gap = 5.0f * sc, head = 84.0f * sc + text_h + 20.0f * sc;
            const int count = static_cast<int>(dialog.items.size());
            const int visible = std::clamp(static_cast<int>((vp_h - top_h - bot_h - head - 40.0f * sc) / (row_h + gap)), 1, std::max(count, 1));
            const float h = head + static_cast<float>(visible) * (row_h + gap) + 24.0f * sc;
            const float y = top_h + (vp_h - top_h - bot_h - h) * 0.5f;
            if (nav_v != 0 && count > 0) dialog.selected = (dialog.selected + nav_v + count) % count;
            if (const int moved = touch.Rows(row_h + gap)) dialog.selected = std::clamp(dialog.selected + moved, 0, count - 1);
            if (const float wheel = ImGui::GetIO().MouseWheel; wheel != 0.0f)
                dialog.selected = std::clamp(dialog.selected + (wheel > 0.0f ? -1 : 1), 0, count - 1);
            const int first = std::clamp(dialog.selected - visible + 1, 0, std::max(0, count - visible));
            bg_dl->AddRectFilled(ImVec2(0, top_h), ImVec2(vp_w, vp_h - bot_h), IM_COL32(6, 7, 12, 150));
            bg_dl->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), IM_COL32(16, 17, 27, 250));
            bg_dl->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + 4.0f * sc), kColLime);
            const std::string title = FitText(font_bold_it, 38.0f * sc, dialog.title, inner);
            bg_dl->AddText(font_bold_it, 38.0f * sc, ImVec2(x + 32.0f * sc, y + 24.0f * sc), kColWhite, title.c_str());
            bg_dl->AddText(font_reg, 19.0f * sc, ImVec2(x + 32.0f * sc, y + 80.0f * sc), kColMuted, dialog.text.c_str(), nullptr, inner);
            const bool moved = !touch.dragging && (ImGui::GetIO().MouseDelta.x != 0.0f || ImGui::GetIO().MouseDelta.y != 0.0f);
            int chosen = nav_ok && count > 0 ? dialog.selected : -1;
            for (int i = first; i < std::min(count, first + visible); ++i) {
                const Dialog::Item& item = dialog.items[static_cast<size_t>(i)];
                const ImVec2 a(x + 24.0f * sc, y + head + static_cast<float>(i - first) * (row_h + gap)), b(x + w - 24.0f * sc, a.y + row_h);
                const bool hov = mp.x >= a.x && mp.x <= b.x && mp.y >= a.y && mp.y <= b.y;
                if (hov && (moved || mouse_click)) dialog.selected = i;
                if (hov && mouse_click) chosen = i;
                const bool sel = i == dialog.selected;
                bg_dl->AddRectFilled(a, b, sel ? kColLime : hov ? IM_COL32(44, 46, 68, 225) : IM_COL32(28, 30, 46, 255));
                const float fsz = 21.0f * sc, ty = a.y + (row_h - fsz * 1.2f) * 0.5f;
                const std::string label = FitText(font_semi, fsz, item.label, b.x - a.x - 36.0f * sc);
                bg_dl->AddText(font_semi, fsz, ImVec2(a.x + 18.0f * sc, ty), sel ? kColBlack : kColWhite, label.c_str());
                const float after = a.x + 42.0f * sc + font_semi->CalcTextSizeA(fsz, FLT_MAX, 0.0f, label.c_str()).x;
                if (const float room = b.x - 18.0f * sc - after; !item.detail.empty() && room > 60.0f * sc) {
                    const std::string detail = FitText(font_reg, 18.0f * sc, item.detail, room);
                    const float dw = font_reg->CalcTextSizeA(18.0f * sc, FLT_MAX, 0.0f, detail.c_str()).x;
                    bg_dl->AddText(font_reg, 18.0f * sc, ImVec2(b.x - 18.0f * sc - dw, ty + 2.0f * sc), sel ? kColBlack : kColMuted, detail.c_str());
                }
            }
            if (count > visible) {
                const float track = static_cast<float>(visible) * (row_h + gap) - gap, thumb = track * static_cast<float>(visible) / static_cast<float>(count);
                const float at = y + head + (track - thumb) * static_cast<float>(first) / static_cast<float>(count - visible);
                bg_dl->AddRectFilled(ImVec2(x + w - 14.0f * sc, at), ImVec2(x + w - 10.0f * sc, at + thumb), kColLime);
            }
            if (chosen >= 0) {
                const Dialog::Item item = dialog.items[static_cast<size_t>(chosen)]; // its action may open another dialog
                dialog.open = false;
                if (item.act) item.act();
            }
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
            if (nav_shown && !top_focus && selected_row[0] == 1) bg_dl->AddRect(ba, bb, kColWhite, 0.0f, 0, 2.5f * sc);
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

            if (nav_shown && !top_focus && selected_row[0] == 0) {
                const ImVec2 edge[] = {{pa.x + skew, pa.y}, {pb.x + skew, pa.y}, {pb.x, pb.y}, {pa.x, pb.y}};
                bg_dl->AddPolyline(edge, 4, kColWhite, ImDrawFlags_Closed, 3.0f * sc);
            }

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
            if (nav_v != 0) selected_row[0] = nav_v < 0 ? 1 : 0; // the folder is above the button

            // Hint bar under JOGAR (ZERO F1 / START+SELECT!)
            const char* hints = !pads.empty()
                ? T(Text::HintsPad)
                : T(Text::HintsKeyboard);
            bg_dl->AddText(font_semi, 16.0f * sc, ImVec2(hx - 3.0f * sc, btn_y + btn_h + 14.0f * sc), kColWhite, hints);

            if (!status_msg.empty()) {
                bg_dl->AddText(font_semi, 16.0f * sc, ImVec2(hx - 3.0f * sc, btn_y + btn_h + 34.0f * sc),
                               kColLime,
                               FitTextEnd(font_semi, 16.0f * sc, status_msg, vp_w - hx * 2.0f).c_str());
            }
        } else if (active_tab == Tab::Trophies) {
            static TrophyView trophies;
            bool toggle_sound = nav_ok;
            trophies.Draw(bg_dl, renderer, cfg.game_dir, {font_bold_it, font_semi, font_reg}, sc, vp_w, top_h,
                          vp_h - bot_h, nav_v, mp, mouse_click, selected_row[static_cast<int>(Tab::Trophies)], cfg.trophy_sound, toggle_sound);
            if (toggle_sound) {
                cfg.trophy_sound = !cfg.trophy_sound;
                SaveConfigAtomic(cfg);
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
                    std::array{T(Text::Scene900), T(Text::Scene1080), "2560x1440", "3840x2160 (4K)", "1280x720", "960x540"}[cfg.scene_1080p],
                    T(Text::SceneResolutionDesc),
                    true, [&](int d) { // the saved numbers are older than the smaller sizes: 540p, 720p, 900p, 1080p, 1440p, 4K
                        static constexpr std::array order{5, 4, 0, 1, 2, 3};
                        const auto at = std::find(order.begin(), order.end(), cfg.scene_1080p) - order.begin();
                        cfg.scene_1080p = order[(at + (d < 0 ? 5 : 1)) % 6]; SaveConfigAtomic(cfg);
                    }
                });
                static int show_fps, settings_read = -1;
                if (settings_read != games_ended) {
                    settings_read = games_ended;
                    show_fps = ReadGameSetting("show_fps");
                }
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
                        cfg.fps_limit = vals[idx]; SaveConfigAtomic(cfg); WriteGameSetting("fps_limit", cfg.fps_limit);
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
                static int brightness = 100, aniso16 = 0, antialiasing = kAntiAliasingDefault;
                static Uint64 settings_read = 0;
                if (const Uint64 now = SDL_GetTicks(); !settings_read || now - settings_read > 500) {
                    aniso16 = ReadGameSetting("aniso16");
                    if (aniso16 == 1) aniso16 = 16;
                    brightness = std::clamp(ReadGameSetting("brightness", 100), 60, 140);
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
                    aniso16 ? T(Text::AnisoTimes) + std::to_string(aniso16) + "x"
                            : T(Text::Disabled),
                    T(Text::TextureFilterDesc),
                    true, [&](int d) {
                        const int levels[] = {0, 2, 4, 8, 16};
                        const int at = static_cast<int>(std::find(levels, levels + 5, aniso16) - levels) % 5;
                        const int next = levels[(at + (d < 0 ? 4 : 1)) % 5];
                        if (WriteGameSetting("aniso16", next)) aniso16 = next;
                    }
                });
                rows.push_back({
                    T(Text::Brightness), std::to_string(brightness) + "%", T(Text::BrightnessDesc),
                    true, [&](int d) {
                        const int next = std::clamp(brightness + (d < 0 ? -10 : 10), 60, 140);
                        if (WriteGameSetting("brightness", next)) brightness = next;
                    }
                });
                const auto effect = [&](Text name, Text description, bool Config::*option) {
                    rows.push_back({
                        T(name), cfg.*option ? T(Text::Enabled) : T(Text::Disabled), T(description),
                        true, [&cfg, option](int) { cfg.*option = !(cfg.*option); SaveConfigAtomic(cfg); }
                    });
                };
                const int level = GraphicsLevel(cfg);
                const char* const level_names[] = {T(Text::LevelLow), T(Text::LevelMedium), T(Text::LevelHigh), T(Text::LevelCustom)};
                rows.insert(rows.begin(), {
                    T(Text::GraphicsLevelRow), level_names[level], T(Text::GraphicsLevelDesc),
                    true, [&cfg, level](int d) {
                        SetGraphicsLevel(cfg, level == kLevelCustom ? kLevelHigh : (level + (d < 0 ? 2 : 1)) % 3);
                        SaveConfigAtomic(cfg);
                    }
                });
                effect(Text::Shadows, Text::ShadowsDesc, &Config::shadows);
                effect(Text::Crowd, Text::CrowdDesc, &Config::crowd);
                effect(Text::Bloom, Text::BloomDesc, &Config::bloom);
                effect(Text::MotionBlur, Text::MotionBlurDesc, &Config::motion_blur);
                effect(Text::FilmGrain, Text::FilmGrainDesc, &Config::film_grain);
                effect(Text::Vignette, Text::VignetteDesc, &Config::vignette);
            } else if (active_tab == Tab::SaveEditor) {
                tab_title = T(Text::SaveEditorTitle);
                if (nav_reload) editor.loaded = false;
                nav_reload = false;
                if (!editor.loaded && !shots_dir.empty()) editor.Load(exe_dir);
                if (!editor.loaded && !busy) busy = [&] { editor.Load(exe_dir); };
                rows.push_back({T(Text::CareerSave), !editor.loaded ? "..." : editor.found ? editor.fighter : T(Text::NoCareerSave),
                                T(Text::CareerSaveDesc), false, [&](int) { editor.loaded = false; }});
                if (editor.name_done) {
                    editor.name_done = false;
                    SaveConfigAtomic(cfg);
                }
                const bool typing_name = editor.typing == editor.kPlayerName;
                rows.push_back({
                    T(Text::PlayerName),
                    typing_name ? cfg.player_name + "_" : cfg.player_name.empty() ? "Player 1" : cfg.player_name,
                    T(Text::PlayerNameDesc),
                    false, [&, typing_name](int) {
                        editor.name = &cfg.player_name;
                        typing_name ? editor.StopTyping(window) : editor.StartTyping(window, editor.kPlayerName);
                    }
                });
                for (int i = 0; i < 2 && editor.found; ++i) {
                    SaveEditor::Field& field = editor.fields[i];
                    const bool typing = editor.typing == i;
                    rows.push_back({
                        T(i == 0 ? Text::EvoPoints : Text::CareerMoney),
                        (field.value != field.saved ? Grouped(field.saved) + "  >  " : std::string()) +
                            Grouped(field.value) + (typing ? "_" : ""),
                        std::string(T(i == 0 ? Text::EvoPointsDesc : Text::CareerMoneyDesc)) + " " +
                            T(Text::EditorHelp) + Grouped(field.max) + ".",
                        true, [&editor, window, i](int d) {
                            if (d == 0) editor.typing == i ? editor.StopTyping(window) : editor.StartTyping(window, i);
                            else editor.Step(i, d);
                        }});
                }
                if (editor.found) {
                    rows.push_back({T(Text::ApplyChanges),
                                    editor.Changed() ? T(Text::ApplyBackup) : T(Text::NothingToApply),
                                    T(Text::ApplyChangesDesc), false, [&](int) {
                                        editor.StopTyping(window);
                                        if (busy || !editor.Changed()) return;
                                        status_msg = T(Text::Writing);
                                        busy = [&] { status_msg = editor.Apply(exe_dir); };
                                    }});
                }
                rows.push_back({T(Text::RestoreCareer), T(Text::Restore), T(Text::RestoreCareerDesc), false,
                                [&](int) {
                                    editor.StopTyping(window);
                                    if (busy) return;
                                    status_msg = T(Text::Writing);
                                    busy = [&] {
                                        status_msg = RunCareerCheatToolSync(exe_dir, {"--restore"});
                                        editor.loaded = false;
                                    };
                                }});
                rows.push_back({
                    T(Text::DlcUnlock),
                    cfg.dlc_unlock ? T(Text::Enabled) : T(Text::DisabledDefault),
                    T(Text::DlcUnlockDesc),
                    true, [&](int) { cfg.dlc_unlock = !cfg.dlc_unlock; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    T(Text::SkipIntro), cfg.skip_intro ? T(Text::Enabled) : T(Text::DisabledDefault), T(Text::SkipIntroDesc),
                    true, [&](int) { cfg.skip_intro = !cfg.skip_intro; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    T(Text::SkipEntrance), cfg.skip_entrance ? T(Text::Enabled) : T(Text::DisabledDefault), T(Text::SkipEntranceDesc),
                    true, [&](int) { cfg.skip_entrance = !cfg.skip_entrance; SaveConfigAtomic(cfg); }
                });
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
                rows.push_back({
                    T(Text::Rumble),
                    cfg.vibration ? T(Text::RumbleOn)
                                  : T(Text::RumbleOff),
                    T(Text::RumbleDesc),
                    true, [&](int) { cfg.vibration = !cfg.vibration; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    T(Text::ButtonIcons), cfg.xbox_buttons ? "Xbox" : "PlayStation", T(Text::ButtonIconsDesc),
                    true, [&](int) { cfg.xbox_buttons = !cfg.xbox_buttons; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    T(Text::MouseSticks), cfg.mouse_sticks ? T(Text::Enabled) : T(Text::Disabled), T(Text::MouseSticksDesc),
                    true, [&](int) { cfg.mouse_sticks = !cfg.mouse_sticks; SaveConfigAtomic(cfg); }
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
                    T(Text::Records), "", T(Text::RecordsDesc),
                    false, [&](int) { cfg.measurement_mode = !cfg.measurement_mode; SaveConfigAtomic(cfg); },
                    cfg.measurement_mode ? 1 : 0
                });
                rows.push_back({
                    T(Text::AddToSteam),
                    T(Text::Run),
                    T(Text::AddToSteamDesc),
                    false, [&](int) {
                        status_msg = steam::AddToSteamLinux(exe_dir, WritableBaseDir());
                    }
                });
                if (!update_place.root.empty()) {
                    static fs::path package;
                    static Uint64 looked = 0;
                    if (looked == 0 || SDL_GetTicks() - looked > 3000) {
                        looked = std::max<Uint64>(SDL_GetTicks(), 1);
                        package = FindUpdatePackage(update_place);
                    }
                    rows.push_back({
                        T(Text::UpdateRow),
                        package.empty() ? T(Text::UpdateNone) : package.filename().string(),
                        T(Text::UpdateDesc),
                        false, [&](int) {
                            if (!package.empty() && StartUpdater(exe_dir, update_place, "install", package)) running = false;
                        }
                    });
                    if (std::error_code ec; fs::is_directory(update_place.root / ".ufc4mons-update" / "old", ec)) {
                        rows.push_back({
                            T(Text::RollbackRow),
                            T(Text::Run),
                            T(Text::RollbackDesc),
                            false, [&](int) { if (StartUpdater(exe_dir, update_place, "rollback")) running = false; }
                        });
                    }
                }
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
                    T(Text::SaveCopies), T(Text::Restore), T(Text::SaveCopiesDesc),
                    false, [&](int) {
                        if (busy) return;
                        status_msg = T(Text::Looking);
                        busy = [&] { ask_copies(); };
                    }
                });
                rows.push_back({
                    T(Text::ExportSave), T(Text::Run), T(Text::ExportSaveDesc),
                    false, [&](int) {
                        if (busy) return;
                        status_msg = T(Text::Writing);
                        busy = [&] {
                            std::vector<std::string> args = ExportFolders(exe_dir);
                            args.insert(args.begin(), "export");
                            status_msg = save_answer(RunSaveTool(exe_dir, args));
                        };
                    }
                });
                rows.push_back({
                    T(Text::ImportSave), T(Text::SelectEllipsis), T(Text::ImportSaveDesc),
                    false, [&](int) {
                        if (busy) return;
                        status_msg = T(Text::Looking);
                        busy = [&] { ask_import(); };
                    }
                });
                rows.push_back({
                    T(Text::PrepareShaders), T(Text::Run), T(Text::PrepareShadersDesc),
                    false, [&](int) { trigger_shaders = true; }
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
                        if (shaders.Busy()) return; // it is writing there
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
            // A finger moves the list with it; the selection stays inside what is shown.
            if (const int moved = scrolls ? touch.Rows(row_h + row_gap) : 0) {
                scroll[ti] = std::clamp(scroll[ti] + moved, 0, max_scroll);
                selected_row[ti] = std::clamp(selected_row[ti], scroll[ti], std::min(count, scroll[ti] + max_vis) - 1);
            }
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
            const bool mouse_moved = !touch.dragging && (ImGui::GetIO().MouseDelta.x != 0.0f || ImGui::GetIO().MouseDelta.y != 0.0f);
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
                } else if (row.box >= 0) {
                    const float s = 26.0f * sc, x = rb.x - 28.0f * sc - s, y = ry + (row_h - s) * 0.5f;
                    bg_dl->AddRect(ImVec2(x, y), ImVec2(x + s, y + s), label_col, 0.0f, 0, 2.5f * sc);
                    if (row.box) {
                        const ImVec2 tick[] = {{x + s * 0.22f, y + s * 0.52f}, {x + s * 0.43f, y + s * 0.73f}, {x + s * 0.79f, y + s * 0.28f}};
                        bg_dl->AddPolyline(tick, 3, sel ? kColBlack : kColLime, 0, 4.0f * sc);
                    }
                } else {
                    const std::string value = FitText(font_semi, fsz, row.value, rb.x - 60.0f * sc - label_end);
                    const ImVec2 vsz = font_semi->CalcTextSizeA(fsz, FLT_MAX, 0.0f, value.c_str());
                    bg_dl->AddText(font_semi, fsz, ImVec2(rb.x - 28.0f * sc - vsz.x, ty), value_col, value.c_str());
                }
                if (active_tab == Tab::SaveEditor && row.has_arrows && hov) {
                    const float reach = 34.0f * sc; // arrows: hold to change; the number: type
                    const int dir = std::abs(mp.x - arrow_l) < reach ? -1 : std::abs(mp.x - arrow_r) < reach ? 1 : 0;
                    if (ImGui::GetIO().MouseDown[0]) editor.mouse_dir = dir;
                    if (mouse_click) {
                        const auto adjust = row.adjust;
                        adjust(dir);
                    }
                } else if (hov && mouse_click && row.adjust) {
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
            const char* nav = T(pads.empty() ? Text::NavHelp : Text::NavHelpPad);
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
            } else if (preparer.Busy() || shaders.Busy()) {
                shaders.Stop(); // the game prepares the rest
                play_when_prepared = true; // the game opens as soon as it is prepared
            } else {
                SaveConfigAtomic(cfg);
                SDL_HideWindow(window);
                LaunchResult lr = PlayGame(cfg, rt_bin, exe_dir); // with the options changed in the game's menu
                if (lr.error.empty() && !lr.Crashed()) { // the launcher ends with the game; "restart" in its menu is handled above
                    exit_code = lr.exit_code;
                    running = false;
                } else { // it could not start: say why
                    status_msg = lr.error;
                    if (lr.Crashed()) explain_crash(lr);
                    nav_reload = true;
                    SDL_PumpEvents();
                    SDL_FlushEvents(SDL_EVENT_KEY_DOWN, SDL_EVENT_FINGER_CANCELED);
                    ++games_ended;
                    scan_pads();
                    held_dir = 0;
                    SDL_ShowWindow(window);
                    SDL_RaiseWindow(window);
                }
            }
        }

        if (std::exchange(trigger_shaders, false)) {
            if (!game_ok || rt_bin.empty() || preparer.Busy()) {
                status_msg = T(!game_ok ? Text::SelectBeforePlay : rt_bin.empty() ? Text::RuntimeNotFound : Text::Preparing);
            } else {
                shaders.Start(cfg, rt_bin);
            }
        }

        ImGui::Render();
        SDL_SetRenderDrawColor(renderer, 10, 12, 16, 255);
        SDL_RenderClear(renderer);
        // The layout is in window points; a scaled desktop has more pixels than that (1.5 on the Ally).
        SDL_SetRenderScale(renderer, io.DisplayFramebufferScale.x, io.DisplayFramebufferScale.y);
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
        if (!pad_script_list.empty() && !shots_dir.empty()) {
            static PadScript script(pad_script_list);
            const std::string state = "tab=" + std::to_string(static_cast<int>(active_tab)) + " row=" +
                                      std::to_string(selected_row[static_cast<int>(active_tab)]) + " top=" +
                                      std::to_string(top_focus) + (browser.open ? " browser=" + browser.current.string() + " item=" +
                                      std::to_string(browser.selected) : std::string()) + (dialog.open ? " dialog=" + dialog.title + " item=" +
                                      dialog.items[static_cast<size_t>(dialog.selected)].label : std::string()) + (status_msg.empty() ? "" : " status=" + status_msg);
            if (!running) std::printf("UFC4MONS pad: closed with the controller\n");
            if (!script.shot.empty()) {
                if (SDL_Surface* shot = SDL_RenderReadPixels(renderer, nullptr)) {
                    SDL_SavePNG(shot, (shots_dir / (script.shot + ".png")).string().c_str());
                    SDL_DestroySurface(shot);
                }
                script.shot.clear();
            }
            if (!script.Frame(state)) running = false;
        } else if (!shots_dir.empty()) {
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
        if (busy && ++busy_frames >= 2) {
            const auto work = std::move(busy);
            busy = nullptr;
            busy_frames = 0;
            work();
        }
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
    return exit_code;
}
