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

const char* L(int lang, const char* pt, const char* en, const char* es) {
    return lang == 1 ? en : (lang == 2 ? es : pt);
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
                ImFont* font_ui, bool has_gamepad, int lang, SDL_Window* window, bool& quit_req) {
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
    const char* inp = has_gamepad ? L(lang, "Controle conectado", "Controller active", "Mando conectado")
                                  : L(lang, "Teclado e mouse", "Keyboard & mouse", "Teclado y ratón");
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
                      ImFont* font_semi, int lang, Tab& active_tab) {
    const float y0 = vp_h - bot_h;
    dl->AddRectFilled(ImVec2(0, y0), ImVec2(vp_w, vp_h), kColBotBar);
    dl->AddLine(ImVec2(0, y0), ImVec2(vp_w, y0), IM_COL32(255, 255, 255, 22), 1.0f);

    const char* names[static_cast<int>(Tab::Count)] = {
        L(lang, "Início", "Home", "Início"),
        L(lang, "Gráficos", "Graphics", "Gráficos"),
        L(lang, "Desempenho", "Performance", "Rendimiento"),
        L(lang, "Medição", "Benchmark", "Medición"),
        L(lang, "Troféus", "Trophies", "Trofeos"),
        L(lang, "Controles", "Controls", "Controles"),
        L(lang, "Sistema", "System", "Sistema"),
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
    // --shots DIR [--size WxH]: draws every tab to DIR/<n>.png without a window (layout checks).
    fs::path shots_dir;
    int shot_w = 1280, shot_h = 720;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--shots") == 0 && i + 1 < argc) shots_dir = argv[i + 1];
        if (std::strcmp(argv[i], "--size") == 0 && i + 1 < argc)
            std::sscanf(argv[i + 1], "%dx%d", &shot_w, &shot_h);
        if (std::strcmp(argv[i], "--version") == 0) {
            std::printf("UFC4MONS Launcher 2.0 (%s)\n", ResolveRuntimeBinary(cfg, exe_dir).string().c_str());
            return 0;
        }
        if (std::strcmp(argv[i], "--self-test") == 0) self_test = true;
    }
    if (self_test) return RunSelfTest(cfg, exe_dir);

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
        wflags = 0;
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

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        ImDrawList* bg_dl = ImGui::GetBackgroundDrawList();
        DrawBackgroundCover(bg_dl, bg_tex, bg_w, bg_h, vp_w, vp_h, top_h, active_tab == Tab::Home);

        ImDrawList* fg_dl = ImGui::GetForegroundDrawList();
        bool quit_req = false;
        DrawTopBar(fg_dl, vp_w, top_h, sc, font_bold_it, font_reg, !pads.empty(), cfg.language, window, quit_req);
        if (quit_req) running = false;
        DrawBottomTabBar(fg_dl, vp_w, vp_h, bot_h, sc, font_semi, cfg.language, active_tab);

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
            ImGui::PushFont(font_semi);
            if (ImGui::Begin(L(cfg.language, "Selecionar pasta do UFC 4 (CUSA14209)", "Select UFC 4 Folder",
                               "Seleccionar carpeta de UFC 4"),
                             &browser.open, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize)) {
                ImGui::TextWrapped("%s", browser.current.string().c_str());
                if (ImGui::Button(".. (Subir)")) {
                    if (browser.current.has_parent_path()) {
                        browser.current = browser.current.parent_path();
                        browser.Refresh();
                    }
                }
                ImGui::SameLine();
                if (const char* home = std::getenv("HOME"); home && ImGui::Button("Home")) {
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
                ImGui::SameLine();
                std::error_code ec;
                const bool here_ready = fs::is_regular_file(browser.current / "eboot.bin", ec);
                if (here_ready) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.45f, 0.62f, 0.05f, 1.0f));
                if (ImGui::Button(here_ready ? L(cfg.language, "USAR ESTA PASTA [UFC 4 PRONTO]",
                                                 "USE THIS FOLDER [UFC 4 READY]", "USAR ESTA CARPETA [LISTO]")
                                             : L(cfg.language, "Usar esta pasta", "Use this folder", "Usar carpeta"))) {
                    cfg.game_dir = browser.current.string();
                    SaveConfigAtomic(cfg);
                    browser.open = false;
                }
                if (here_ready) ImGui::PopStyleColor();

                ImGui::Separator();
                ImGui::BeginChild("dir_list", ImVec2(0, -40.0f * sc), true);
                if (nav_v != 0 && !browser.subdirs.empty()) {
                    browser.selected = (browser.selected + nav_v + static_cast<int>(browser.subdirs.size())) %
                                       static_cast<int>(browser.subdirs.size());
                }
                for (int i = 0; i < static_cast<int>(browser.subdirs.size()); ++i) {
                    const auto& d = browser.subdirs[i];
                    const bool is_game = fs::is_regular_file(d / "eboot.bin", ec);
                    std::string lbl = d.filename().string() + (is_game ? "  [UFC 4 PRONTO]" : "/");
                    bool sel = (i == browser.selected);
                    if (ImGui::Selectable(lbl.c_str(), sel) || (sel && nav_ok)) {
                        browser.current = d;
                        browser.Refresh();
                        nav_ok = false;
                        break;
                    }
                }
                ImGui::EndChild();
                if (ImGui::Button(L(cfg.language, "Fechar (B / Esc)", "Close (B / Esc)", "Cerrar (B / Esc)"))) {
                    browser.open = false;
                }
            }
            ImGui::End();
            ImGui::PopFont();
            ImGui::PopStyleVar();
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
                           L(cfg.language, "PASTA DO JOGO (PS4)", "GAME FOLDER (PS4)", "CARPETA DEL JUEGO (PS4)"));
            std::string gline = game_ok ? ("EA SPORTS UFC 4  ·  " + title_id)
                                        : L(cfg.language, "Selecionar pasta CUSA14209...",
                                            "Select CUSA14209 folder...", "Seleccionar carpeta CUSA14209...");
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
            const char* play_txt = L(cfg.language, "JOGAR", "PLAY", "JUGAR");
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
                ? L(cfg.language, "LB/RB  Trocar aba      A  Jogar / Selecionar      Y  Jogar",
                    "LB/RB  Switch tab      A  Play / Select      Y  Play",
                    "LB/RB  Cambiar pestaña      A  Jugar / Seleccionar      Y  Jugar")
                : L(cfg.language, "Tab  Trocar aba      Enter  Jogar      F5  Iniciar",
                    "Tab  Switch tab      Enter  Play      F5  Launch",
                    "Tab  Cambiar pestaña      Enter  Jugar      F5  Iniciar");
            bg_dl->AddText(font_semi, 16.0f * sc, ImVec2(hx - 3.0f * sc, btn_y + btn_h + 23.0f * sc), kColWhite, hints);

            if (!status_msg.empty()) {
                bg_dl->AddText(font_semi, 16.0f * sc, ImVec2(hx - 3.0f * sc, btn_y + btn_h + 43.0f * sc),
                               kColLime, status_msg.c_str());
            }
        } else {
            // Secondary tabs: Abas.jpg faithful full-width crisp list with #CEFA0A selected row
            std::vector<RowItem> rows;
            std::string tab_title;

            if (active_tab == Tab::Graphics) {
                tab_title = L(cfg.language, "GRÁFICOS", "GRAPHICS", "GRÁFICOS");
                rows.push_back({
                    L(cfg.language, "Modo de exibição", "Display mode", "Modo de pantalla"),
                    cfg.fullscreen ? L(cfg.language, "Tela cheia", "Fullscreen", "Pantalla completa")
                                   : L(cfg.language, "Janela", "Windowed", "Ventana"),
                    L(cfg.language, "Como o jogo ocupa a tela (recomendado Tela cheia no Game Mode).",
                      "How the game fills the display.", "Cómo el juego ocupa la pantalla."),
                    true, [&](int) { cfg.fullscreen = !cfg.fullscreen; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    L(cfg.language, "Resolução da cena 3D", "3D scene resolution", "Resolución de la escena 3D"),
                    cfg.scene_1080p ? L(cfg.language, "1920x1080 (PS4 Pro)", "1920x1080 (PS4 Pro)", "1920x1080 (PS4 Pro)")
                                    : L(cfg.language, "1600x900 (PS4 base)", "1600x900 (base PS4)", "1600x900 (PS4 base)"),
                    L(cfg.language, "1080p nativo real, ou 900p como no PS4 base (mais FPS, menos nitidez).",
                      "Real native 1080p, or 900p as on a base PS4 (more FPS, less sharp).",
                      "1080p nativo real, o 900p como en PS4 base (más FPS, menos nitidez)."),
                    true, [&](int) { cfg.scene_1080p = !cfg.scene_1080p; SaveConfigAtomic(cfg); }
                });
                // Read again twice a second: the in-game menu may have changed it.
                static int aniso16 = ReadGameSetting("aniso16");
                static int antialiasing = ReadGameSetting("antialiasing");
                static Uint64 settings_read = 0;
                if (const Uint64 now = SDL_GetTicks(); now - settings_read > 500) {
                    aniso16 = ReadGameSetting("aniso16");
                    antialiasing = std::clamp(ReadGameSetting("antialiasing"), 0, kAntiAliasingCount - 1);
                    settings_read = now;
                }
                const char* aa_names[kAntiAliasingCount] = {
                    L(cfg.language, "MSAA 4x (original)", "MSAA 4x (original)", "MSAA 4x (original)"),
                    "MSAA 2x", "SMAA", "FXAA", L(cfg.language, "Desligada", "Off", "Desactivado")};
                rows.push_back({
                    L(cfg.language, "Suavização (anti-aliasing)", "Anti-aliasing", "Suavizado (anti-aliasing)"),
                    aa_names[antialiasing],
                    L(cfg.language, "MSAA 4x é o mais nítido e pesado; MSAA 2x, SMAA e FXAA aliviam a placa de vídeo.",
                      "MSAA 4x is the sharpest and heaviest; MSAA 2x, SMAA and FXAA lighten the GPU load.",
                      "MSAA 4x es el más nítido y pesado; MSAA 2x, SMAA y FXAA alivian la GPU."),
                    true, [&](int d) {
                        const int next = (antialiasing + (d < 0 ? kAntiAliasingCount - 1 : 1)) % kAntiAliasingCount;
                        if (WriteGameSetting("antialiasing", next)) antialiasing = next;
                    }
                });
                rows.push_back({
                    L(cfg.language, "Filtro de textura", "Texture filtering", "Filtro de texturas"),
                    aniso16 ? L(cfg.language, "Anisotrópico 16x", "Anisotropic 16x", "Anisotrópico 16x")
                                      : L(cfg.language, "Original do jogo", "Game's own", "Original del juego"),
                    L(cfg.language, "Original do jogo rende mais FPS; 16x deixa superfícies inclinadas mais nítidas.",
                      "The game's own gives more FPS; 16x makes slanted surfaces sharper.",
                      "El original da más FPS; 16x hace más nítidas las superfícies inclinadas."),
                    true, [&](int) { if (WriteGameSetting("aniso16", !aniso16)) aniso16 = !aniso16; }
                });
                rows.push_back({
                    L(cfg.language, "Resolução de saída", "Output resolution", "Resolución de salida"),
                    std::to_string(cfg.internal_width) + "x" + std::to_string(cfg.internal_height),
                    L(cfg.language, "Tamanho da janela e da interface; a cena 3D tem a opção acima.",
                      "Size of the window and the interface; the 3D scene has the option above.",
                      "Tamaño de la ventana y la interfaz; la escena 3D tiene la opción de arriba."),
                    true, [&](int d) {
                        if (cfg.internal_height == 1080) { cfg.internal_width = 1280; cfg.internal_height = 720; }
                        else { cfg.internal_width = 1920; cfg.internal_height = 1080; }
                        (void)d; SaveConfigAtomic(cfg);
                    }
                });
                rows.push_back({
                    L(cfg.language, "Limite de quadros", "Frame rate limit", "Limite de cuadros"),
                    cfg.fps_limit == 0 ? L(cfg.language, "Desbloqueado", "Uncapped", "Desbloqueado")
                                       : (std::to_string(cfg.fps_limit) + " FPS"),
                    L(cfg.language, "60 FPS real ou Desbloqueado; 30 FPS preservado como fallback.",
                      "60 FPS real or Uncapped; 30 FPS fallback preserved.", "60 FPS real o Desbloqueado."),
                    true, [&](int d) {
                        const int vals[] = {0, 60, 30};
                        int idx = cfg.fps_limit == 60 ? 1 : (cfg.fps_limit == 30 ? 2 : 0);
                        idx = (idx + (d < 0 ? 2 : 1)) % 3;
                        cfg.fps_limit = vals[idx]; SaveConfigAtomic(cfg);
                    }
                });
                rows.push_back({
                    L(cfg.language, "Frame Generation (FSR 3.1)", "Frame Generation (FSR 3.1)", "Generación de cuadros"),
                    L(cfg.language, "Em breve", "Unavailable (presenter pending)", "No disponible"),
                    L(cfg.language, "Ainda não disponível. O desempenho mostrado é sempre de quadros reais.",
                      "Module 26: fsr-vulkan present, swapchain FG presenter not wired yet (real FPS target without FG).",
                      "Modulo 26: integracion swapchain FG pendiente."),
                    false, [&](int) {
                        cfg.frame_gen_fsr31 = false;
                        SaveConfigAtomic(cfg);
                    }
                });
                rows.push_back({
                    L(cfg.language, "Qualidade gráfica", "Graphics preset", "Calidad gráfica"),
                    L(cfg.language, "Alto (original PS4)", "High (PS4 native)", "Alto (PS4 nativo)"),
                    L(cfg.language, "Preserva a integridade visual completa (pele, sangue, suor, sombras).",
                      "Preserves full visual fidelity.", "Preserva la calidad visual completa."),
                    false, [&](int) {}
                });
            } else if (active_tab == Tab::Performance) {
                tab_title = L(cfg.language, "DESEMPENHO", "PERFORMANCE", "RENDIMIENTO");
                rows.push_back({
                    L(cfg.language, "Leitura adiada de imagens", "Deferred image readback", "Lectura diferida de imágenes"),
                    cfg.deferred_readback ? L(cfg.language, "Ativado (+5% FPS)", "Enabled (+5% FPS)", "Activado")
                                          : L(cfg.language, "Desativado", "Disabled", "Desactivado"),
                    L(cfg.language, "Adia readbacks de imagem até leitura real pela CPU (validado 240s no Ally).",
                      "Defers image readbacks until CPU reads page.", "Difiere readbacks hasta lectura de CPU."),
                    true, [&](int) { cfg.deferred_readback = !cfg.deferred_readback; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    L(cfg.language, "Leitura linear de imagens", "Linear readback (PR #41)", "Readback lineal"),
                    cfg.readback_linear_s ? L(cfg.language, "Storage-only (Max FPS)", "Storage-only (Max FPS)", "Max FPS")
                                          : L(cfg.language, "Todos (Compat. Carreira)", "All (Career Compat)", "Todos (Carrera)"),
                    L(cfg.language, "Storage-only maximiza FPS em combate; 'Todos' + UFC-91 melhora compatibilidade no Carreira.",
                      "Storage-only maximizes combat FPS; 'All' + UFC-91 improves Career compatibility.",
                      "Storage-only maximiza FPS; 'Todos' mejora compatibilidad en Carrera."),
                    true, [&](int) { cfg.readback_linear_s = !cfg.readback_linear_s; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    L(cfg.language, "Escrita rápida na memória", "WriteStep + WriteWindow 256 B", "WriteWindow 256 B"),
                    cfg.write_window ? L(cfg.language, "Ativado (256 B seguro)", "Enabled (256 B safe)", "Activado")
                                     : L(cfg.language, "Desativado", "Disabled", "Desactivado"),
                    L(cfg.language, "Elimina falso compartilhamento de 4 KiB sem risco de crash.",
                      "Eliminates 4 KiB false sharing safely.", "Elimina falso compartimiento de 4 KiB."),
                    true, [&](int) { cfg.write_window = !cfg.write_window; cfg.write_step = cfg.write_window; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    L(cfg.language, "Núcleos auxiliares da CPU", "Draw prep workers", "Workers de preparacion"),
                    (cfg.prep_workers < 0 ? std::string(L(cfg.language, "Automático", "Automatic", "Automático"))
                                             : std::to_string(cfg.prep_workers)),
                    L(cfg.language, "4 workers venceu em 240s no Z1 Extreme (69-71 FPS vs 66 FPS com 0).",
                      "4 workers won 240s benchmark on Z1 Extreme.", "4 workers gano el benchmark de 240s."),
                    true, [&](int d) {
                        const int vals[] = {4, 2, 0, 8};
                        int idx = 0;
                        for (int k = 0; k < 4; ++k) if (vals[k] == cfg.prep_workers) idx = k;
                        idx = (idx + (d < 0 ? 3 : 1)) % 4;
                        cfg.prep_workers = vals[idx]; SaveConfigAtomic(cfg);
                    }
                });
                rows.push_back({
                    L(cfg.language, "Preparar shaders ao abrir", "Prepare shaders at start", "Preparar shaders al abrir"),
                    (cfg.driver_pipeline_cache && cfg.parallel_warmup)
                        ? L(cfg.language, "Ativado (boot rápido)", "Enabled (fast boot)", "Activado")
                        : L(cfg.language, "Desativado", "Disabled", "Desactivado"),
                    L(cfg.language, "Salva VkPipelineCache por driver/GPU e aquece pipelines em paralelo/background.",
                      "Saves per-driver VkPipelineCache and warms pipelines in parallel/background.",
                      "Guarda VkPipelineCache y precalienta pipelines en paralelo."),
                    true, [&](int) {
                        bool on = !(cfg.driver_pipeline_cache && cfg.parallel_warmup);
                        cfg.driver_pipeline_cache = on;
                        cfg.parallel_warmup = on;
                        SaveConfigAtomic(cfg);
                    }
                });
                rows.push_back({
                    L(cfg.language, "Economia de energia da CPU", "Timer Sleep (TDP saving)", "Timer Sleep"),
                    cfg.timer_sleep ? L(cfg.language, "Ativado (0 us spin)", "Enabled (0 us spin)", "Activado")
                                    : L(cfg.language, "Desativado", "Disabled", "Desactivado"),
                    L(cfg.language, "Zero-spin UMA: libera energia termica para a GPU RDNA3 em 20W/15W.",
                      "UMA zero-spin: frees APU power budget for RDNA3 GPU.", "Libera potência para la GPU RDNA3."),
                    true, [&](int) { cfg.timer_sleep = !cfg.timer_sleep; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    L(cfg.language, "Compressão de cor da GPU (DCC)", "GPU colour compression (DCC)", "Compresión de color de la GPU (DCC)"),
                    cfg.radv_dcc_opt ? L(cfg.language, "Ativado (+6.3% 1% low)", "Enabled (+6.3% 1% low)", "Activado")
                                     : L(cfg.language, "Desativado", "Disabled", "Desactivado"),
                    L(cfg.language, "Ativa compressao DCC em hardware nos alvos 4x MSAA (reduz P99 em 1.3 ms no Ally).",
                      "Enables hardware DCC on 4x MSAA render targets (-1.3 ms P99 on Ally).",
                      "Activa compresion DCC en hardware en 4x MSAA."),
                    true, [&](int) { cfg.radv_dcc_opt = !cfg.radv_dcc_opt; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    L(cfg.language, "Shaders com MAD fundido", "Fused MAD shaders", "Shaders con MAD fusionado"),
                    cfg.fused_mad ? L(cfg.language, "Ativado", "Enabled", "Activado")
                                  : L(cfg.language, "Desativado", "Disabled", "Desactivado"),
                    L(cfg.language, "Uma instrucao por MAD do PS4 (~1% de FPS). Trocar refaz o cache de shaders.",
                      "One instruction per PS4 mad (~1% FPS). Changing it rebuilds the shader cache.",
                      "Una instruccion por MAD de PS4 (~1% FPS). Cambiarlo rehace la cache de shaders."),
                    true, [&](int) { cfg.fused_mad = !cfg.fused_mad; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    L(cfg.language, "Shaders Wave32 (RDNA3)", "Wave32 shaders (RDNA3)", "Shaders Wave32 (RDNA3)"),
                    cfg.wave32_gfx ? L(cfg.language, "Ativado (menor P99)", "Enabled (lower P99)", "Activado")
                                   : L(cfg.language, "Desativado (padrão)", "Disabled (default)", "Desactivado"),
                    L(cfg.language, "Opt-in RDNA3 Wave32 para shaders sem subgroup ops (reduz P99 para 21.2 ms).",
                      "Opt-in RDNA3 Wave32 for non-subgroup shaders.", "Opt-in RDNA3 Wave32."),
                    true, [&](int) { cfg.wave32_gfx = !cfg.wave32_gfx; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    L(cfg.language, "Teste de profundidade antecipado", "Early depth test", "Prueba de profundidad anticipada"),
                    cfg.early_z_5264 ? L(cfg.language, "Ativado (experimental)", "Enabled (experimental)", "Activado")
                                     : L(cfg.language, "Desativado (padrão)", "Disabled (default)", "Desactivado"),
                    L(cfg.language, "Opt-in experimental; desligado por padrão apos A/B no Z1 Extreme.",
                      "Experimental opt-in; off by default after Ally A/B.", "Opt-in experimental."),
                    true, [&](int) { cfg.early_z_5264 = !cfg.early_z_5264; SaveConfigAtomic(cfg); }
                });
            } else if (active_tab == Tab::Measurement) {
                tab_title = L(cfg.language, "MEDIÇÃO", "BENCHMARK", "MEDICIÓN");
                rows.push_back({
                    L(cfg.language, "Modo Medição (telemetria 1 Hz)", "Measurement Mode (1 Hz)", "Modo Medición"),
                    cfg.measurement_mode ? L(cfg.language, "Ativado", "Enabled", "Activado")
                                         : L(cfg.language, "Desativado", "Disabled", "Desactivado"),
                    L(cfg.language, "Grava frames.csv, telemetry.csv (GPU%/VRAM/GTT/W) e summary.json.",
                      "Records frames.csv, telemetry.csv and summary.json.", "Graba telemetria completa."),
                    true, [&](int) { cfg.measurement_mode = !cfg.measurement_mode; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    L(cfg.language, "Cenário A/B", "A/B Preset", "Escenario A/B"),
                    PresetName(static_cast<MeasurePreset>(cfg.measure_preset)),
                    L(cfg.language, "Alterna entre B1_opt, A_control, B2_prep0, B3_earlyz, C30_timing e D720_diag.",
                      "Switch A/B benchmark presets.", "Cambiar escenario A/B."),
                    true, [&](int d) {
                        int p = cfg.measure_preset + (d < 0 ? -1 : 1);
                        if (p < 1) p = 7;
                        if (p > 7) p = 1;
                        cfg.measure_preset = p; SaveConfigAtomic(cfg);
                    }
                });
                rows.push_back({
                    L(cfg.language, "Rótulo TDP do Ally", "Ally TDP label", "Etiqueta TDP"),
                    cfg.tdp_label,
                    L(cfg.language, "Identifica o perfil de potência usado na pasta da medição (20W / 25W / 15W).",
                      "Tags the power profile in measurement folders.", "Etiqueta el perfil TDP."),
                    true, [&](int d) {
                        const char* tdps[] = {"20W", "25W", "15W"};
                        int idx = cfg.tdp_label == "25W" ? 1 : (cfg.tdp_label == "15W" ? 2 : 0);
                        idx = (idx + (d < 0 ? 2 : 1)) % 3;
                        cfg.tdp_label = tdps[idx]; SaveConfigAtomic(cfg);
                    }
                });
                rows.push_back({
                    L(cfg.language, "Pasta de medições", "Measurements folder", "Carpeta de mediciones"),
                    MeasurementsDir().string(),
                    L(cfg.language, "Apenas dados técnicos sanitizados, sem saves ou arquivos do jogo.",
                      "Sanitized technical telemetry only.", "Solo telemetria tecnica."),
                    false, [&](int) {}
                });
            } else if (active_tab == Tab::Trophies) {
                tab_title = L(cfg.language, "TROFÉUS E CHEATS", "TROPHIES & CHEATS", "TROFEOS Y TRUCOS");
                fs::path tfile;
                const auto unlocked = LoadUnlockedTrophies(tfile);
                rows.push_back({
                    L(cfg.language, "Conquistas locais", "Local achievements (Offline mode ON)", "Trofeos locales (Offline)"),
                    std::to_string(unlocked.size()) + " / 28",
                    L(cfg.language, "Conquistas online desbloqueiam por metas offline equivalentes + Platina automática.",
                      "Online trophies unlock via offline equivalents + automatic Platinum.", "Trofeos offline con equivalentes."),
                    false, [&](int) {}
                });
                static std::string career_info_cache;
                if (career_info_cache.empty()) {
                    std::error_code ec_c;
                    if (fs::is_directory(CareerSaveSlotPath(), ec_c)) {
                        career_info_cache = RunCareerCheatToolSync(exe_dir, {"--inspect"});
                    } else {
                        career_info_cache = L(cfg.language, "Nenhum CAREERSAVE0 encontrado", "No CAREERSAVE0 found", "Sin CAREERSAVE0");
                    }
                }
                rows.push_back({
                    L(cfg.language, "Save do modo Carreira", "Career Save (Module 15 • CRC-64)", "Partida Carrera"),
                    career_info_cache,
                    L(cfg.language, "Pressione Confirmar para recarregar o status do save CAREERSAVE0.",
                      "Press Confirm to refresh CAREERSAVE0 status.", "Pulsa Confirmar para actualizar."),
                    false, [&](int) {
                        career_info_cache = RunCareerCheatToolSync(exe_dir, {"--inspect"});
                        status_msg = career_info_cache;
                    }
                });
                rows.push_back({
                    L(cfg.language, "Cheat Carreira: +5.000 Pontos de Evolução", "Career Cheat: +5,000 Evolution Points", "Truco: +5.000 Puntos Evo"),
                    L(cfg.language, "Aplicar (backup .bak)", "Apply (.bak backup)", "Aplicar"),
                    L(cfg.language, "Adiciona 5.000 Pontos de Evolução no CAREERSAVE0 offline com CRC-64 e backup .bak.",
                      "Adds 5,000 Evolution Points to offline CAREERSAVE0 with CRC-64 and .bak backup.",
                      "Anade 5.000 puntos de evolucion con respaldo .bak."),
                    false, [&](int) {
                        status_msg = RunCareerCheatToolSync(exe_dir, {"--add-evo", "5000", "--offline"});
                        career_info_cache = RunCareerCheatToolSync(exe_dir, {"--inspect"});
                    }
                });
                rows.push_back({
                    L(cfg.language, "Cheat Carreira: Definir 50.000 Pontos de Evolução", "Career Cheat: Set 50,000 Evolution Points", "Truco: 50.000 Puntos Evo"),
                    L(cfg.language, "Aplicar (backup .bak)", "Apply (.bak backup)", "Aplicar"),
                    L(cfg.language, "Define 50.000 Pontos de Evolução no CAREERSAVE0 offline (backup .bak automático).",
                      "Sets 50,000 Evolution Points in offline CAREERSAVE0.", "Fija 50.000 puntos de evolucion."),
                    false, [&](int) {
                        status_msg = RunCareerCheatToolSync(exe_dir, {"--set-evo", "50000", "--offline"});
                        career_info_cache = RunCareerCheatToolSync(exe_dir, {"--inspect"});
                    }
                });
                rows.push_back({
                    L(cfg.language, "Cheat Carreira: Atributos 100 (opcional)", "Career Cheat: Max 100 Ratings (optional)", "Truco: Atributos 100"),
                    L(cfg.language, "Aplicar (backup .bak)", "Apply (.bak backup)", "Aplicar"),
                    L(cfg.language, "Eleva os atributos de combate do lutador para 100 no CAREERSAVE0 offline.",
                      "Sets fighter combat ratings to 100 in offline CAREERSAVE0.", "Atributos al 100."),
                    false, [&](int) {
                        status_msg = RunCareerCheatToolSync(exe_dir, {"--max-ratings", "--offline"});
                        career_info_cache = RunCareerCheatToolSync(exe_dir, {"--inspect"});
                    }
                });
                rows.push_back({
                    L(cfg.language, "Restaurar backup .bak do Carreira", "Restore Career .bak backup", "Restaurar respaldo .bak"),
                    L(cfg.language, "Restaurar", "Restore", "Restaurar"),
                    L(cfg.language, "Desfaz alterações de cheats restaurando o CAREERSAVE0.bak intacto.",
                      "Restores CAREERSAVE0 from its .bak backup.", "Restaura CAREERSAVE0.bak."),
                    false, [&](int) {
                        status_msg = RunCareerCheatToolSync(exe_dir, {"--restore"});
                        career_info_cache = RunCareerCheatToolSync(exe_dir, {"--inspect"});
                    }
                });
                for (const auto& t : unlocked) {
                    std::string ts = t.unlocked_at.empty() ? "offline" : t.unlocked_at;
                    rows.push_back({
                        std::string(L(cfg.language, "Troféu #", "Trophy #", "Trofeo #")) + std::to_string(t.id),
                        ts,
                        L(cfg.language, "Desbloqueado em gameplay local (CUSA14209).",
                          "Unlocked in local gameplay (CUSA14209).", "Desbloqueado en partida local."),
                        false, [&](int) {}
                    });
                }
            } else if (active_tab == Tab::Controls) {
                tab_title = L(cfg.language, "CONTROLES", "CONTROLS", "CONTROLES");
                rows.push_back({
                    L(cfg.language, "Controles detectados (SDL3)", "Detected gamepads", "Mandos detectados"),
                    pads.empty() ? L(cfg.language, "Nenhum (Teclado/Mouse)", "None (KB/Mouse)", "Ninguno")
                                 : (std::to_string(pads.size()) + " (" +
                                    (SDL_GetGamepadName(pads[0]) ? SDL_GetGamepadName(pads[0]) : "Gamepad") + ")"),
                    L(cfg.language, "Suporte nativo a ROG Ally, Xbox, DualSense e DualShock 4 via SDL3.",
                      "Native ROG Ally, Xbox, DualSense and DualShock 4 support.", "Soporte nativo SDL3."),
                    false, [&](int) { scan_pads(); }
                });
                rows.push_back({
                    L(cfg.language, "Vibração do controle", "Controller rumble", "Vibración"),
                    cfg.vibration ? L(cfg.language, "Ativada", "Enabled", "Activada")
                                  : L(cfg.language, "Desativada", "Disabled", "Desactivada"),
                    L(cfg.language, "Feedback tatil durante golpes e quedas.",
                      "Haptic feedback during strikes and takedowns.", "Vibración durante el combate."),
                    true, [&](int) { cfg.vibration = !cfg.vibration; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    L(cfg.language, "Volume geral", "Master volume", "Volumen general"),
                    std::to_string(cfg.volume) + "%",
                    L(cfg.language, "Ajusta o volume padrão de saída.", "Adjusts master volume.", "Ajusta el volumen."),
                    true, [&](int d) {
                        cfg.volume = std::clamp(cfg.volume + (d < 0 ? -10 : 10), 0, 100);
                        SaveConfigAtomic(cfg);
                    }
                });
            } else if (active_tab == Tab::System) {
                tab_title = L(cfg.language, "SISTEMA", "SYSTEM", "SISTEMA");
                rows.push_back({
                    L(cfg.language, "Pasta do jogo de PS4 (CUSA14209)", "PS4 game folder", "Carpeta del juego"),
                    cfg.game_dir.empty() ? L(cfg.language, "Selecionar...", "Select...", "Seleccionar...")
                                         : cfg.game_dir,
                    L(cfg.language, "Abre o seletor interno de pastas operável por controle, touch ou mouse.",
                      "Opens the in-app controller/touch folder browser.", "Abre el selector de carpetas."),
                    false, [&](int) { browser.Open(cfg.game_dir); }
                });
                rows.push_back({
                    L(cfg.language, "Adicionar à Steam (com capas UFC 4)", "Add to Steam (with cover art)", "Anadir a Steam"),
                    L(cfg.language, "Executar", "Run", "Ejecutar"),
                    L(cfg.language, "Cria atalho Non-Steam em shortcuts.vdf (com backup .bak) e instala capas.",
                      "Adds Non-Steam shortcut with .bak backup and installs cover art.",
                      "Crea acceso directo Non-Steam con portadas."),
                    false, [&](int) {
                        status_msg = steam::AddToSteamLinux(exe_dir, WritableBaseDir());
                    }
                });
                rows.push_back({
                    L(cfg.language, "Idioma", "Language", "Idioma"),
                    cfg.language == 1 ? "English" : (cfg.language == 2 ? "Español" : "Português (BR)"),
                    L(cfg.language, "Idioma da interface do launcher e do jogo.",
                      "Launcher and game interface language.", "Idioma de la interfaz."),
                    true, [&](int d) {
                        cfg.language = (cfg.language + (d < 0 ? 2 : 1)) % 3;
                        SaveConfigAtomic(cfg);
                    }
                });
                rows.push_back({
                    L(cfg.language, "Validar pasta extraída (sem duplicar)", "Validate game folder (in-place)", "Validar carpeta"),
                    L(cfg.language, "Verificar", "Verify", "Verificar"),
                    L(cfg.language, "Valida eboot.bin e sce_sys/param.sfo via Modulo 13 com zero copias extras.",
                      "Validates eboot.bin and sce_sys/param.sfo in-place via Module 13.", "Valida la carpeta in-place."),
                    false, [&](int) {
                        if (cfg.game_dir.empty()) {
                            status_msg = L(cfg.language, "Selecione a pasta do jogo primeiro.", "Select game folder first.", "Selecciona la carpeta.");
                        } else {
                            status_msg = RunPkgToolSync(exe_dir, {"--import-folder", cfg.game_dir});
                        }
                    }
                });
                rows.push_back({
                    L(cfg.language, "Validar arquivos .pkg (Downloads)", "Validate .pkg files (Downloads)", "Validar archivos .pkg"),
                    L(cfg.language, "Planejar", "Plan", "Planificar"),
                    L(cfg.language, "Verifica cabecalho PS4 PKG, Title ID e espaco em disco; NUNCA apaga PKGs.",
                      "Validates PS4 PKG header, Title ID and free space; NEVER deletes PKGs.",
                      "Valida PKG PS4 y espacio; NUNCA borra los PKG."),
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
                            status_msg = L(cfg.language, "Nenhum arquivo .pkg encontrado em ~/Downloads.",
                                           "No .pkg files found in ~/Downloads.", "No se encontraron .pkg.");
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
                    L(cfg.language, "Runtime detectado", "Detected runtime", "Runtime detectado"),
                    rt_bin.empty() ? L(cfg.language, "Ausente", "Missing", "Faltante") : rt_bin.filename().string(),
                    L(cfg.language, "Binario nativo Linux com PGO + LTO + x86-64-v3 + UFC-89/90/91.",
                      "Native Linux binary with PGO + LTO + x86-64-v3 + UFC-89/90/91.", "Binario nativo Linux."),
                    false, [&](int) {}
                });
                static bool confirm_clear_cache = false;
                const double cache_mib = static_cast<double>(MeasureShaderCacheBytes()) / (1024.0 * 1024.0);
                char cache_buf[64];
                std::snprintf(cache_buf, sizeof(cache_buf), "%.1f MiB", cache_mib);
                rows.push_back({
                    L(cfg.language, "Limpar cache de shaders", "Clear shader/driver cache (Module 11)", "Limpiar cache de shaders"),
                    confirm_clear_cache
                        ? L(cfg.language, "Confirmar limpeza?", "Confirm clear?", "Confirmar?")
                        : (std::string(cache_buf) + L(cfg.language, " (Limpar)", " (Clear)", " (Limpiar)")),
                    L(cfg.language, "Remove apenas user/cache (SPIR-V + VkPipelineCache). Nunca altera saves ou trofeus.",
                      "Removes user/cache only. Never touches saves or trophies.",
                      "Elimina solo user/cache. Nunca toca partidas ni trofeos."),
                    false, [&](int) {
                        if (!confirm_clear_cache) {
                            confirm_clear_cache = true;
                            status_msg = L(cfg.language, "Pressione novamente para confirmar a limpeza do cache.",
                                           "Press again to confirm shader cache cleanup.", "Pulsa de nuevo para confirmar.");
                        } else {
                            confirm_clear_cache = false;
                            status_msg = ClearShaderCacheSafe();
                        }
                    }
                });
                rows.push_back({
                    L(cfg.language, "Pasta de saves e cache", "Saves & cache folder", "Carpeta de datos"),
                    WritableBaseDir().string(),
                    L(cfg.language, "Seus saves ficam isolados em ~/.local/share/UFC4MONS/user/savedata.",
                      "Saves are stored safely in ~/.local/share/UFC4MONS/user/savedata.", "Tus partidas guardadas."),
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

            // Help of the selected row, then a status or navigation line
            const float desc_y = vp_h - bot_h - 86.0f * sc;
            if (count > 0) {
                bg_dl->AddText(font_semi, 18.0f * sc, ImVec2(pad_x + 2.0f * sc, desc_y), kColWhite,
                               rows[selected_row[ti]].desc.c_str(), nullptr, right - pad_x);
            }
            const char* nav = L(cfg.language, "Use as setas, o direcional ou a roda do mouse para navegar.",
                                "Use the arrows, the D-pad or the mouse wheel to navigate.",
                                "Usa las flechas, la cruceta o la rueda del ratón para navegar.");
            bg_dl->AddText(font_reg, 16.0f * sc, ImVec2(pad_x + 2.0f * sc, vp_h - bot_h - 34.0f * sc),
                           status_msg.empty() ? kColMuted : kColLime, status_msg.empty() ? nav : status_msg.c_str());
        }

        if (trigger_launch) {
            trigger_launch = false;
            if (!game_ok) {
                status_msg = L(cfg.language, "Selecione a pasta CUSA14209 (eboot.bin) antes de jogar.",
                               "Select the CUSA14209 folder first.", "Selecciona la carpeta del juego.");
                browser.Open(cfg.game_dir);
            } else if (rt_bin.empty()) {
                status_msg = L(cfg.language, "Runtime sacredfire-game não encontrado.",
                               "Runtime binary not found.", "Runtime no encontrado.");
            } else {
                SaveConfigAtomic(cfg);
                SDL_HideWindow(window);
                LaunchResult lr = LaunchRuntimeSync(cfg, rt_bin);
                SDL_ShowWindow(window);
                SDL_RaiseWindow(window);
                if (!lr.error.empty()) {
                    status_msg = lr.error;
                } else if (!lr.run_dir.empty()) {
                    status_msg = std::string(L(cfg.language, "Sessão encerrada (código ", "Session ended (code ", "Sesión finalizada (")) +
                                 std::to_string(lr.exit_code) + ") -> " + lr.run_dir;
                } else {
                    status_msg = std::string(L(cfg.language, "Jogo encerrado (código ", "Game exited (code ", "Juego cerrado (")) +
                                 std::to_string(lr.exit_code) + ")";
                }
            }
        }

        ImGui::Render();
        SDL_SetRenderDrawColor(renderer, 10, 12, 16, 255);
        SDL_RenderClear(renderer);
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
        if (!shots_dir.empty()) {
            // Two frames per tab: the first one may still upload font glyphs.
            static int shot_frame = 0;
            if (shot_frame % 2 == 1) {
                if (SDL_Surface* shot = SDL_RenderReadPixels(renderer, nullptr)) {
                    const fs::path png = shots_dir / (std::to_string(static_cast<int>(active_tab)) + ".png");
                    SDL_SavePNG(shot, png.string().c_str());
                    SDL_DestroySurface(shot);
                }
                if (static_cast<int>(active_tab) + 1 == static_cast<int>(Tab::Count)) break;
                switch_tab(1);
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
