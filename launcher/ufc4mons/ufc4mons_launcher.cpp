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
constexpr ImU32 kColRowBg = IM_COL32(22, 26, 36, 205);
constexpr ImU32 kColRowAlt = IM_COL32(17, 20, 29, 205);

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

void DrawBackgroundCover(ImDrawList* dl, SDL_Texture* bg_tex, float bg_w, float bg_h,
                         float vp_w, float vp_h, bool is_home) {
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(vp_w, vp_h), kColBlack);
    if (bg_tex && bg_w > 0 && bg_h > 0) {
        const float img_aspect = bg_w / bg_h;
        const float vp_aspect = vp_w / std::max(1.0f, vp_h);
        ImVec2 uv0(0, 0), uv1(1, 1);
        if (vp_aspect > img_aspect) {
            float keep = img_aspect / vp_aspect;
            float pad = (1.0f - keep) * 0.5f;
            uv0.y = pad;
            uv1.y = 1.0f - pad;
        } else {
            float keep = vp_aspect / img_aspect;
            float pad = (1.0f - keep) * 0.5f;
            uv0.x = pad;
            uv1.x = 1.0f - pad;
        }
        dl->AddImage((ImTextureID)(intptr_t)bg_tex, ImVec2(0, 0), ImVec2(vp_w, vp_h), uv0, uv1);
    }
    if (is_home) {
        // Dark gradient on left so hero title & JOGAR pop cleanly while fighters shine on right
        dl->AddRectFilledMultiColor(
            ImVec2(0, 0), ImVec2(vp_w * 0.62f, vp_h),
            IM_COL32(8, 10, 16, 232), IM_COL32(8, 10, 16, 40),
            IM_COL32(8, 10, 16, 40), IM_COL32(8, 10, 16, 238));
        dl->AddRectFilledMultiColor(
            ImVec2(0, vp_h * 0.72f), ImVec2(vp_w, vp_h),
            IM_COL32(8, 10, 16, 0), IM_COL32(8, 10, 16, 0),
            IM_COL32(8, 10, 16, 220), IM_COL32(8, 10, 16, 220));
    } else {
        // Dark translucent backdrop matching Abas.jpg
        dl->AddRectFilled(ImVec2(0, 0), ImVec2(vp_w, vp_h), IM_COL32(10, 12, 18, 214));
    }
}

void DrawTopBar(ImDrawList* dl, float vp_w, float top_h, float sc, ImFont* font_brand,
                ImFont* font_ui, bool has_gamepad, int lang, SDL_Window* window, bool& quit_req) {
    dl->AddRectFilled(ImVec2(0, 0), ImVec2(vp_w, top_h), kColTopBar);
    // 3 slanted lime bars (/// MONSCRISER)
    const float bx = 26.0f * sc;
    const float by = 16.0f * sc;
    const float bh = top_h - 32.0f * sc;
    const float bw = 7.0f * sc;
    const float gap = 4.5f * sc;
    const float skew = 6.0f * sc;
    for (int i = 0; i < 3; ++i) {
        float x = bx + i * (bw + gap);
        DrawSlantedQuad(dl, ImVec2(x, by), ImVec2(x + bw, by + bh), skew, kColLime);
    }
    if (font_brand) {
        dl->AddText(font_brand, 21.0f * sc, ImVec2(bx + 3 * (bw + gap) + 12.0f * sc, (top_h - 21.0f * sc) * 0.5f),
                    kColWhite, "MONSCRISER");
    }

    // Right side: input mode badge + minimize + close
    const char* inp = has_gamepad ? L(lang, "Controle conectado", "Controller active", "Mando conectado")
                                  : L(lang, "Teclado e mouse", "Keyboard & mouse", "Teclado y raton");
    ImVec2 isz = font_ui ? font_ui->CalcTextSizeA(16.0f * sc, FLT_MAX, 0.0f, inp) : ImVec2(120, 16);
    float btn_w = 38.0f * sc;
    float close_x = vp_w - btn_w - 14.0f * sc;
    float min_x = close_x - btn_w - 6.0f * sc;
    float badge_x = min_x - isz.x - 36.0f * sc;
    if (font_ui) {
        dl->AddText(font_ui, 16.0f * sc, ImVec2(badge_x, (top_h - isz.y) * 0.5f), kColMuted, inp);
    }

    ImVec2 mp = ImGui::GetMousePos();
    bool clicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);

    auto draw_win_btn = [&](float x, const char* sym, bool is_close) {
        ImVec2 a(x, 8.0f * sc), b(x + btn_w, top_h - 8.0f * sc);
        bool hov = mp.x >= a.x && mp.x <= b.x && mp.y >= a.y && mp.y <= b.y;
        if (hov) {
            dl->AddRectFilled(a, b, is_close ? IM_COL32(220, 38, 38, 220) : IM_COL32(45, 52, 68, 220), 4.0f * sc);
        }
        ImVec2 tsz = font_ui ? font_ui->CalcTextSizeA(18.0f * sc, FLT_MAX, 0.0f, sym) : ImVec2(10, 18);
        if (font_ui) {
            dl->AddText(font_ui, 18.0f * sc, ImVec2((a.x + b.x - tsz.x) * 0.5f, (a.y + b.y - tsz.y) * 0.5f),
                        kColWhite, sym);
        }
        return hov && clicked;
    };
    if (draw_win_btn(min_x, "-", false)) {
        SDL_MinimizeWindow(window);
    }
    if (draw_win_btn(close_x, "X", true)) {
        quit_req = true;
    }
}

void DrawBottomTabBar(ImDrawList* dl, float vp_w, float vp_h, float bot_h, float sc,
                      ImFont* font_semi, int lang, Tab& active_tab) {
    const float y0 = vp_h - bot_h;
    dl->AddRectFilled(ImVec2(0, y0), ImVec2(vp_w, vp_h), kColBotBar);
    dl->AddLine(ImVec2(0, y0), ImVec2(vp_w, y0), IM_COL32(255, 255, 255, 22), 1.0f);

    const char* names[static_cast<int>(Tab::Count)] = {
        L(lang, "Inicio", "Home", "Inicio"),
        L(lang, "Graficos", "Graphics", "Graficos"),
        L(lang, "Desempenho", "Performance", "Rendimiento"),
        L(lang, "Medicao", "Benchmark", "Medicion"),
        L(lang, "Trofeus", "Trophies", "Trofeos"),
        L(lang, "Controles", "Controls", "Controles"),
        L(lang, "Sistema", "System", "Sistema"),
    };
    const int n = static_cast<int>(Tab::Count);
    const float tab_w = (vp_w - 40.0f * sc) / n;
    const float skew = 14.0f * sc;
    ImVec2 mp = ImGui::GetMousePos();
    bool clicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);

    for (int i = 0; i < n; ++i) {
        float x0 = 20.0f * sc + i * tab_w;
        float x1 = x0 + tab_w;
        bool active = (static_cast<int>(active_tab) == i);
        bool hov = mp.x >= x0 && mp.x <= x1 && mp.y >= y0 && mp.y <= vp_h;
        if (active) {
            DrawSlantedQuad(dl, ImVec2(x0 + 2.0f * sc, y0), ImVec2(x1 - 2.0f * sc, vp_h), skew, kColLime);
        } else if (hov) {
            DrawSlantedQuad(dl, ImVec2(x0 + 2.0f * sc, y0), ImVec2(x1 - 2.0f * sc, vp_h), skew,
                            IM_COL32(255, 255, 255, 22));
        }
        const float fsz = 18.0f * sc;
        ImVec2 tsz = font_semi ? font_semi->CalcTextSizeA(fsz, FLT_MAX, 0.0f, names[i]) : ImVec2(60, 18);
        if (font_semi) {
            dl->AddText(font_semi, fsz,
                        ImVec2(x0 + (tab_w - tsz.x) * 0.5f + skew * 0.35f, y0 + (bot_h - tsz.y) * 0.5f),
                        active ? kColBlack : (hov ? kColWhite : kColMuted), names[i]);
        }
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
    const std::string sres = steam::AddToSteamLinux(exe_dir, WritableBaseDir(), tmp_ud);
    const auto entries = steam::ReadShortcutsVdf(tmp_ud / "123456" / "config" / "shortcuts.vdf");
    fs::remove_all(tmp_ud, ec);
    std::printf("UFC4MONS SelfTest: steam=%s (entries=%zu)\n", sres.c_str(), entries.size());

    if (!has_x11 && !has_wayland) {
        std::fprintf(stderr, "UFC4MONS SelfTest FAILED: SDL3 built without x11/wayland!\n");
        return 2;
    }
    if (rt.empty() || bg.empty() || fnt.empty() || entries.empty()) {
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
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--version") == 0) {
            std::printf("UFC4MONS Launcher 2.0 (%s)\n", ResolveRuntimeBinary(cfg, exe_dir).string().c_str());
            return 0;
        }
        if (std::strcmp(argv[i], "--self-test") == 0) self_test = true;
    }
    if (self_test) return RunSelfTest(cfg, exe_dir);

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
        const float top_h = 56.0f * sc;
        const float bot_h = 68.0f * sc;

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        ImDrawList* bg_dl = ImGui::GetBackgroundDrawList();
        DrawBackgroundCover(bg_dl, bg_tex, bg_w, bg_h, vp_w, vp_h, active_tab == Tab::Home);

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
            const float hx = 58.0f * sc;
            const float hy = top_h + 72.0f * sc;

            // Giant "UFC" (white) + "4" (#CEFA0A) + "MONS" (white)
            const float ufc_sz = 128.0f * sc;
            const float mons_sz = 78.0f * sc;
            ImVec2 ufc_w = font_bold_it->CalcTextSizeA(ufc_sz, FLT_MAX, 0.0f, "UFC");
            bg_dl->AddText(font_bold_it, ufc_sz, ImVec2(hx, hy), kColWhite, "UFC");
            bg_dl->AddText(font_bold_it, ufc_sz, ImVec2(hx + ufc_w.x - 4.0f * sc, hy), kColLime, "4");
            bg_dl->AddText(font_bold_it, mons_sz, ImVec2(hx + 2.0f * sc, hy + ufc_sz * 0.84f), kColWhite, "MONS");

            // Game folder selector box (INICIALIZACAO) with #CEFA0A bottom border
            const float box_y = hy + ufc_sz * 0.84f + mons_sz + 32.0f * sc;
            const float box_w = 420.0f * sc;
            const float box_h = 68.0f * sc;
            ImVec2 ba(hx, box_y), bb(hx + box_w, box_y + box_h);
            bool box_hov = mp.x >= ba.x && mp.x <= bb.x && mp.y >= ba.y && mp.y <= bb.y;
            bg_dl->AddRectFilled(ba, bb, box_hov ? IM_COL32(24, 30, 42, 235) : IM_COL32(16, 20, 30, 222));
            bg_dl->AddLine(ImVec2(ba.x, bb.y), ImVec2(bb.x, bb.y), kColLime, 2.5f * sc);
            bg_dl->AddText(font_reg, 13.0f * sc, ImVec2(ba.x + 16.0f * sc, ba.y + 9.0f * sc), kColMuted,
                           L(cfg.language, "PASTA DO JOGO (PS4)", "GAME FOLDER (PS4)", "CARPETA DEL JUEGO (PS4)"));
            std::string gline = game_ok ? (title_id + "  -  " + fs::path(cfg.game_dir).filename().string())
                                        : L(cfg.language, "Selecionar pasta CUSA14209...",
                                            "Select CUSA14209 folder...", "Seleccionar carpeta CUSA14209...");
            bg_dl->AddText(font_semi, 20.0f * sc, ImVec2(ba.x + 16.0f * sc, ba.y + 32.0f * sc),
                           game_ok ? kColWhite : kColLime, gline.c_str());
            // Simple crisp folder glyph on right
            float fx = bb.x - 40.0f * sc, fy = ba.y + 24.0f * sc;
            bg_dl->AddRect(ImVec2(fx, fy + 4.0f * sc), ImVec2(fx + 22.0f * sc, fy + 20.0f * sc),
                           kColWhite, 2.0f * sc, 0, 1.8f * sc);
            bg_dl->AddLine(ImVec2(fx, fy + 4.0f * sc), ImVec2(fx + 9.0f * sc, fy + 4.0f * sc), kColLime, 2.0f * sc);
            if ((box_hov && mouse_click) || (nav_ok && selected_row[0] == 1)) {
                browser.Open(cfg.game_dir);
                nav_ok = false;
            }

            // Giant slanted lime-green ▶ JOGAR button with slanted purple drop-shadow
            const float btn_y = box_y + box_h + 22.0f * sc;
            const float btn_w = 408.0f * sc;
            const float btn_h = 84.0f * sc;
            const float skew = 16.0f * sc;
            ImVec2 pa(hx + 6.0f * sc, btn_y), pb(hx + 6.0f * sc + btn_w, btn_y + btn_h);
            bool btn_hov = mp.x >= pa.x && mp.x <= pb.x + skew && mp.y >= pa.y && mp.y <= pb.y;
            // Purple offset shadow (bottom-left like Inicio.png)
            DrawSlantedQuad(bg_dl, ImVec2(pa.x - 8.0f * sc, pa.y + 7.0f * sc),
                            ImVec2(pb.x - 4.0f * sc, pb.y + 7.0f * sc), skew, kColPurple);
            DrawSlantedQuad(bg_dl, pa, pb, skew,
                            game_ok ? (btn_hov ? kColLimeHover : kColLime) : IM_COL32(95, 105, 85, 220));

            // Play triangle + JOGAR label
            const char* play_txt = L(cfg.language, "JOGAR", "PLAY", "JUGAR");
            const float play_fsz = 42.0f * sc;
            ImVec2 ptsz = font_bold_it->CalcTextSizeA(play_fsz, FLT_MAX, 0.0f, play_txt);
            float tri_s = 22.0f * sc;
            float total_w = tri_s + 16.0f * sc + ptsz.x;
            float cx = pa.x + (btn_w - total_w) * 0.5f + skew * 0.4f;
            float cy = pa.y + btn_h * 0.5f;
            bg_dl->AddTriangleFilled(ImVec2(cx, cy - tri_s * 0.58f), ImVec2(cx, cy + tri_s * 0.58f),
                                     ImVec2(cx + tri_s, cy), kColBlack);
            bg_dl->AddText(font_bold_it, play_fsz, ImVec2(cx + tri_s + 16.0f * sc, cy - ptsz.y * 0.52f),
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
                    "LB/RB  Cambiar pestana      A  Jugar / Seleccionar      Y  Jugar")
                : L(cfg.language, "Tab  Trocar aba      Enter  Jogar      F5  Iniciar",
                    "Tab  Switch tab      Enter  Play      F5  Launch",
                    "Tab  Cambiar pestana      Enter  Jugar      F5  Iniciar");
            bg_dl->AddText(font_reg, 15.0f * sc, ImVec2(hx, btn_y + btn_h + 18.0f * sc), kColWhite, hints);

            if (!status_msg.empty()) {
                bg_dl->AddText(font_semi, 16.0f * sc, ImVec2(hx, btn_y + btn_h + 44.0f * sc),
                               kColLime, status_msg.c_str());
            }
        } else {
            // Secondary tabs: Abas.jpg faithful full-width crisp list with #CEFA0A selected row
            std::vector<RowItem> rows;
            std::string tab_title;

            if (active_tab == Tab::Graphics) {
                tab_title = L(cfg.language, "GRAFICOS", "GRAPHICS", "GRAFICOS");
                rows.push_back({
                    L(cfg.language, "Modo de exibicao", "Display mode", "Modo de pantalla"),
                    cfg.fullscreen ? L(cfg.language, "Tela cheia", "Fullscreen", "Pantalla completa")
                                   : L(cfg.language, "Janela", "Windowed", "Ventana"),
                    L(cfg.language, "Como o jogo ocupa a tela (recomendado Tela cheia no Game Mode).",
                      "How the game fills the display.", "Como el juego ocupa la pantalla."),
                    true, [&](int) { cfg.fullscreen = !cfg.fullscreen; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    L(cfg.language, "Resolucao da cena 3D", "3D scene resolution", "Resolucion de la escena 3D"),
                    cfg.scene_1080p ? L(cfg.language, "1920x1080 (PS4 Pro)", "1920x1080 (PS4 Pro)", "1920x1080 (PS4 Pro)")
                                    : L(cfg.language, "1600x900 (PS4 base)", "1600x900 (base PS4)", "1600x900 (PS4 base)"),
                    L(cfg.language, "1080p nativo real, ou 900p como no PS4 base (mais FPS, menos nitidez).",
                      "Real native 1080p, or 900p as on a base PS4 (more FPS, less sharp).",
                      "1080p nativo real, o 900p como en PS4 base (mas FPS, menos nitidez)."),
                    true, [&](int) { cfg.scene_1080p = !cfg.scene_1080p; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    L(cfg.language, "Resolucao de saida", "Output resolution", "Resolucion de salida"),
                    std::to_string(cfg.internal_width) + "x" + std::to_string(cfg.internal_height),
                    L(cfg.language, "Tamanho da janela e da interface; a cena 3D tem a opcao acima.",
                      "Size of the window and the interface; the 3D scene has the option above.",
                      "Tamano de la ventana y la interfaz; la escena 3D tiene la opcion de arriba."),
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
                    L(cfg.language, "Frame Generation (FSR 3.1)", "Frame Generation (FSR 3.1)", "Generacion de cuadros"),
                    L(cfg.language, "Indisponivel (pendente no presenter)", "Unavailable (presenter pending)", "No disponible"),
                    L(cfg.language, "Modulo 26: fsr-vulkan presente, integracao swapchain FG ainda nao ligada (meta real = 60 FPS sem FG).",
                      "Module 26: fsr-vulkan present, swapchain FG presenter not wired yet (real FPS target without FG).",
                      "Modulo 26: integracion swapchain FG pendiente."),
                    false, [&](int) {
                        cfg.frame_gen_fsr31 = false;
                        SaveConfigAtomic(cfg);
                    }
                });
                rows.push_back({
                    L(cfg.language, "Qualidade grafica", "Graphics preset", "Calidad grafica"),
                    L(cfg.language, "Alto (original PS4)", "High (PS4 native)", "Alto (PS4 nativo)"),
                    L(cfg.language, "Preserva integridade visual completa (pele, sangue, suor, sombras).",
                      "Preserves full visual fidelity.", "Preserva la calidad visual completa."),
                    false, [&](int) {}
                });
            } else if (active_tab == Tab::Performance) {
                tab_title = L(cfg.language, "DESEMPENHO", "PERFORMANCE", "RENDIMIENTO");
                rows.push_back({
                    "UFC-91 Deferred Readback",
                    cfg.deferred_readback ? L(cfg.language, "Ativado (+5% FPS)", "Enabled (+5% FPS)", "Activado")
                                          : L(cfg.language, "Desativado", "Disabled", "Desactivado"),
                    L(cfg.language, "Adia readbacks de imagem ate leitura real pela CPU (validado 240s no Ally).",
                      "Defers image readbacks until CPU reads page.", "Difiere readbacks hasta lectura de CPU."),
                    true, [&](int) { cfg.deferred_readback = !cfg.deferred_readback; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    L(cfg.language, "Readback linear (PR #41)", "Linear readback (PR #41)", "Readback lineal"),
                    cfg.readback_linear_s ? L(cfg.language, "Storage-only (Max FPS)", "Storage-only (Max FPS)", "Max FPS")
                                          : L(cfg.language, "Todos (Compat. Carreira)", "All (Career Compat)", "Todos (Carrera)"),
                    L(cfg.language, "Storage-only maximiza FPS em combate; 'Todos' + UFC-91 melhora compatibilidade no Carreira.",
                      "Storage-only maximizes combat FPS; 'All' + UFC-91 improves Career compatibility.",
                      "Storage-only maximiza FPS; 'Todos' mejora compatibilidad en Carrera."),
                    true, [&](int) { cfg.readback_linear_s = !cfg.readback_linear_s; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    L(cfg.language, "WriteStep + WriteWindow 256 B", "WriteStep + WriteWindow 256 B", "WriteWindow 256 B"),
                    cfg.write_window ? L(cfg.language, "Ativado (256 B seguro)", "Enabled (256 B safe)", "Activado")
                                     : L(cfg.language, "Desativado", "Disabled", "Desactivado"),
                    L(cfg.language, "Elimina falso compartilhamento de 4 KiB sem risco de crash.",
                      "Eliminates 4 KiB false sharing safely.", "Elimina falso compartimiento de 4 KiB."),
                    true, [&](int) { cfg.write_window = !cfg.write_window; cfg.write_step = cfg.write_window; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    L(cfg.language, "Workers de preparacao (BB_PREP_WORKERS)", "Draw prep workers", "Workers de preparacion"),
                    std::to_string(cfg.prep_workers),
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
                    "UFC-90 Cache Driver + Warmup Paralelo",
                    (cfg.driver_pipeline_cache && cfg.parallel_warmup)
                        ? L(cfg.language, "Ativado (boot rapido)", "Enabled (fast boot)", "Activado")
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
                    L(cfg.language, "Timer Sleep (economia TDP)", "Timer Sleep (TDP saving)", "Timer Sleep"),
                    cfg.timer_sleep ? L(cfg.language, "Ativado (0 us spin)", "Enabled (0 us spin)", "Activado")
                                    : L(cfg.language, "Desativado", "Disabled", "Desactivado"),
                    L(cfg.language, "Zero-spin UMA: libera energia termica para a GPU RDNA3 em 20W/15W.",
                      "UMA zero-spin: frees APU power budget for RDNA3 GPU.", "Libera potencia para la GPU RDNA3."),
                    true, [&](int) { cfg.timer_sleep = !cfg.timer_sleep; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    "RADV DCC MSAA (RDNA3 LPDDR5)",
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
                    L(cfg.language, "Experimental: uma instrucao por MAD do PS4 (~1% de FPS). Trocar refaz o cache de shaders.",
                      "Experimental: one instruction per PS4 mad (~1% FPS). Changing it rebuilds the shader cache.",
                      "Experimental: una instruccion por MAD de PS4 (~1% FPS). Cambiarlo rehace la cache de shaders."),
                    true, [&](int) { cfg.fused_mad = !cfg.fused_mad; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    "RDNA3 Wave32 (BB_WAVE32_GFX)",
                    cfg.wave32_gfx ? L(cfg.language, "Ativado (menor P99)", "Enabled (lower P99)", "Activado")
                                   : L(cfg.language, "Desativado (padrao)", "Disabled (default)", "Desactivado"),
                    L(cfg.language, "Opt-in RDNA3 Wave32 para shaders sem subgroup ops (reduz P99 para 21.2 ms).",
                      "Opt-in RDNA3 Wave32 for non-subgroup shaders.", "Opt-in RDNA3 Wave32."),
                    true, [&](int) { cfg.wave32_gfx = !cfg.wave32_gfx; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    "EarlyFragmentTests (shadPS4 #5264)",
                    cfg.early_z_5264 ? L(cfg.language, "Ativado (experimental)", "Enabled (experimental)", "Activado")
                                     : L(cfg.language, "Desativado (padrao)", "Disabled (default)", "Desactivado"),
                    L(cfg.language, "Opt-in experimental; desligado por padrao apos A/B no Z1 Extreme.",
                      "Experimental opt-in; off by default after Ally A/B.", "Opt-in experimental."),
                    true, [&](int) { cfg.early_z_5264 = !cfg.early_z_5264; SaveConfigAtomic(cfg); }
                });
            } else if (active_tab == Tab::Measurement) {
                tab_title = L(cfg.language, "MEDICAO", "BENCHMARK", "MEDICION");
                rows.push_back({
                    L(cfg.language, "Modo Medicao (telemetria 1 Hz)", "Measurement Mode (1 Hz)", "Modo Medicion"),
                    cfg.measurement_mode ? L(cfg.language, "Ativado", "Enabled", "Activado")
                                         : L(cfg.language, "Desativado", "Disabled", "Desactivado"),
                    L(cfg.language, "Grava frames.csv, telemetry.csv (GPU%/VRAM/GTT/W) e summary.json.",
                      "Records frames.csv, telemetry.csv and summary.json.", "Graba telemetria completa."),
                    true, [&](int) { cfg.measurement_mode = !cfg.measurement_mode; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    L(cfg.language, "Cenario A/B", "A/B Preset", "Escenario A/B"),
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
                    L(cfg.language, "Rotulo TDP do Ally", "Ally TDP label", "Etiqueta TDP"),
                    cfg.tdp_label,
                    L(cfg.language, "Identifica o perfil de potencia usado na pasta da medicao (20W / 25W / 15W).",
                      "Tags the power profile in measurement folders.", "Etiqueta el perfil TDP."),
                    true, [&](int d) {
                        const char* tdps[] = {"20W", "25W", "15W"};
                        int idx = cfg.tdp_label == "25W" ? 1 : (cfg.tdp_label == "15W" ? 2 : 0);
                        idx = (idx + (d < 0 ? 2 : 1)) % 3;
                        cfg.tdp_label = tdps[idx]; SaveConfigAtomic(cfg);
                    }
                });
                rows.push_back({
                    L(cfg.language, "Pasta de medicoes", "Measurements folder", "Carpeta de mediciones"),
                    MeasurementsDir().string(),
                    L(cfg.language, "Apenas dados tecnicos sanitizados, sem saves ou arquivos do jogo.",
                      "Sanitized technical telemetry only.", "Solo telemetria tecnica."),
                    false, [&](int) {}
                });
            } else if (active_tab == Tab::Trophies) {
                tab_title = L(cfg.language, "TROFEUS E CHEATS", "TROPHIES & CHEATS", "TROFEOS Y TRUCOS");
                fs::path tfile;
                const auto unlocked = LoadUnlockedTrophies(tfile);
                rows.push_back({
                    L(cfg.language, "Conquistas locais (Online -> Offline ATIVO)", "Local achievements (Offline mode ON)", "Trofeos locales (Offline)"),
                    std::to_string(unlocked.size()) + " / 28",
                    L(cfg.language, "Conquistas online desbloqueiam por metas offline equivalentes + Platina automatica.",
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
                    L(cfg.language, "Save Carreira (Modulo 15 • CRC-64)", "Career Save (Module 15 • CRC-64)", "Partida Carrera"),
                    career_info_cache,
                    L(cfg.language, "Pressione Confirmar para recarregar o status do save CAREERSAVE0.",
                      "Press Confirm to refresh CAREERSAVE0 status.", "Pulsa Confirmar para actualizar."),
                    false, [&](int) {
                        career_info_cache = RunCareerCheatToolSync(exe_dir, {"--inspect"});
                        status_msg = career_info_cache;
                    }
                });
                rows.push_back({
                    L(cfg.language, "Cheat Carreira: +5.000 Pontos de Evolucao", "Career Cheat: +5,000 Evolution Points", "Truco: +5.000 Puntos Evo"),
                    L(cfg.language, "Aplicar (backup .bak)", "Apply (.bak backup)", "Aplicar"),
                    L(cfg.language, "Adiciona 5.000 Pontos de Evolucao no CAREERSAVE0 offline com CRC-64 e backup .bak.",
                      "Adds 5,000 Evolution Points to offline CAREERSAVE0 with CRC-64 and .bak backup.",
                      "Anade 5.000 puntos de evolucion con respaldo .bak."),
                    false, [&](int) {
                        status_msg = RunCareerCheatToolSync(exe_dir, {"--add-evo", "5000", "--offline"});
                        career_info_cache = RunCareerCheatToolSync(exe_dir, {"--inspect"});
                    }
                });
                rows.push_back({
                    L(cfg.language, "Cheat Carreira: Definir 50.000 Pontos de Evolucao", "Career Cheat: Set 50,000 Evolution Points", "Truco: 50.000 Puntos Evo"),
                    L(cfg.language, "Aplicar (backup .bak)", "Apply (.bak backup)", "Aplicar"),
                    L(cfg.language, "Define 50.000 Pontos de Evolucao no CAREERSAVE0 offline (backup .bak automatico).",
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
                    L(cfg.language, "Desfaz alteracoes de cheats restaurando o CAREERSAVE0.bak intacto.",
                      "Restores CAREERSAVE0 from its .bak backup.", "Restaura CAREERSAVE0.bak."),
                    false, [&](int) {
                        status_msg = RunCareerCheatToolSync(exe_dir, {"--restore"});
                        career_info_cache = RunCareerCheatToolSync(exe_dir, {"--inspect"});
                    }
                });
                for (const auto& t : unlocked) {
                    std::string ts = t.unlocked_at.empty() ? "offline" : t.unlocked_at;
                    rows.push_back({
                        std::string(L(cfg.language, "Trofeu #", "Trophy #", "Trofeo #")) + std::to_string(t.id),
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
                    L(cfg.language, "Vibracao do controle", "Controller rumble", "Vibracion"),
                    cfg.vibration ? L(cfg.language, "Ativada", "Enabled", "Activada")
                                  : L(cfg.language, "Desativada", "Disabled", "Desactivada"),
                    L(cfg.language, "Feedback tatil durante golpes e quedas.",
                      "Haptic feedback during strikes and takedowns.", "Vibracion durante el combate."),
                    true, [&](int) { cfg.vibration = !cfg.vibration; SaveConfigAtomic(cfg); }
                });
                rows.push_back({
                    L(cfg.language, "Volume geral", "Master volume", "Volumen general"),
                    std::to_string(cfg.volume) + "%",
                    L(cfg.language, "Ajusta o volume padrao de saida.", "Adjusts master volume.", "Ajusta el volumen."),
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
                    L(cfg.language, "Abre o seletor interno de pastas operavel por controle, touch ou mouse.",
                      "Opens the in-app controller/touch folder browser.", "Abre el selector de carpetas."),
                    false, [&](int) { browser.Open(cfg.game_dir); }
                });
                rows.push_back({
                    L(cfg.language, "Adicionar a Steam (com capas UFC 4)", "Add to Steam (with cover art)", "Anadir a Steam"),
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
                    cfg.language == 1 ? "English" : (cfg.language == 2 ? "Espanol" : "Portugues (BR)"),
                    L(cfg.language, "Idioma da interface do launcher e do jogo.",
                      "Launcher and game interface language.", "Idioma de la interfaz."),
                    true, [&](int d) {
                        cfg.language = (cfg.language + (d < 0 ? 2 : 1)) % 3;
                        SaveConfigAtomic(cfg);
                    }
                });
                rows.push_back({
                    L(cfg.language, "Validar pasta extraida (sem duplicar)", "Validate game folder (in-place)", "Validar carpeta"),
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
                    L(cfg.language, "Limpar cache de shaders/driver (Modulo 11)", "Clear shader/driver cache (Module 11)", "Limpiar cache de shaders"),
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

            // Draw tab title + counter (matching Abas.jpg)
            const float pad_x = 58.0f * sc;
            const float head_y = top_h + 24.0f * sc;
            bg_dl->AddText(font_bold_it, 48.0f * sc, ImVec2(pad_x, head_y), kColWhite, tab_title.c_str());
            std::string cnt_str = std::to_string(rows.empty() ? 0 : (selected_row[ti] + 1)) + " / " +
                                  std::to_string(rows.size());
            ImVec2 csz = font_semi->CalcTextSizeA(22.0f * sc, FLT_MAX, 0.0f, cnt_str.c_str());
            bg_dl->AddText(font_semi, 22.0f * sc, ImVec2(vp_w - pad_x - csz.x, head_y + 18.0f * sc),
                           kColMuted, cnt_str.c_str());

            // Draw full-width crisp rows
            const float list_y = head_y + 68.0f * sc;
            const float row_h = 48.0f * sc;
            const float row_gap = 6.0f * sc;
            const float row_w = vp_w - pad_x * 2.0f;

            const int max_vis = std::max(1, static_cast<int>((vp_h - bot_h - 54.0f * sc - list_y) / (row_h + row_gap)));
            const int scroll_start = std::clamp(selected_row[ti] - max_vis + 1, 0,
                                                std::max(0, static_cast<int>(rows.size()) - max_vis));
            for (int vi = 0; vi < max_vis && (scroll_start + vi) < static_cast<int>(rows.size()); ++vi) {
                const int i = scroll_start + vi;
                float ry = list_y + vi * (row_h + row_gap);
                ImVec2 ra(pad_x, ry), rb(pad_x + row_w, ry + row_h);
                bool hov = mp.x >= ra.x && mp.x <= rb.x && mp.y >= ra.y && mp.y <= rb.y;
                if (hov) selected_row[ti] = i;
                bool sel = (i == selected_row[ti]);

                bg_dl->AddRectFilled(ra, rb, sel ? kColLime : (i % 2 == 0 ? kColRowBg : kColRowAlt), 2.0f * sc);
                const ImU32 tcol = sel ? kColBlack : kColWhite;
                const float fsz = 20.0f * sc;
                bg_dl->AddText(font_semi, fsz, ImVec2(ra.x + 18.0f * sc, ry + (row_h - fsz) * 0.5f),
                               tcol, rows[i].label.c_str());

                std::string vdisp = rows[i].has_arrows ? ("<   " + rows[i].value + "   >") : rows[i].value;
                ImVec2 vsz = font_semi->CalcTextSizeA(fsz, FLT_MAX, 0.0f, vdisp.c_str());
                bg_dl->AddText(font_semi, fsz, ImVec2(rb.x - 18.0f * sc - vsz.x, ry + (row_h - fsz) * 0.5f),
                               tcol, vdisp.c_str());

                if (hov && mouse_click && rows[i].adjust) {
                    int dir = (mp.x < ra.x + row_w * 0.65f) ? -1 : 1;
                    rows[i].adjust(rows[i].has_arrows ? dir : 0);
                }
            }

            // Contextual description footer
            if (!rows.empty()) {
                const float desc_y = vp_h - bot_h - 46.0f * sc;
                bg_dl->AddText(font_reg, 17.0f * sc, ImVec2(pad_x, desc_y), kColWhite,
                               rows[selected_row[ti]].desc.c_str());
            }
            if (!status_msg.empty()) {
                bg_dl->AddText(font_semi, 16.0f * sc, ImVec2(pad_x, vp_h - bot_h - 24.0f * sc),
                               kColLime, status_msg.c_str());
            }
        }

        if (trigger_launch) {
            trigger_launch = false;
            if (!game_ok) {
                status_msg = L(cfg.language, "Selecione a pasta CUSA14209 (eboot.bin) antes de jogar.",
                               "Select the CUSA14209 folder first.", "Selecciona la carpeta del juego.");
                browser.Open(cfg.game_dir);
            } else if (rt_bin.empty()) {
                status_msg = L(cfg.language, "Runtime sacredfire-game nao encontrado.",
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
                    status_msg = std::string(L(cfg.language, "Sessao encerrada (codigo ", "Session ended (code ", "Sesion finalizada (")) +
                                 std::to_string(lr.exit_code) + ") -> " + lr.run_dir;
                } else {
                    status_msg = std::string(L(cfg.language, "Jogo encerrado (codigo ", "Game exited (code ", "Juego cerrado (")) +
                                 std::to_string(lr.exit_code) + ")";
                }
            }
        }

        ImGui::Render();
        SDL_SetRenderDrawColor(renderer, 10, 12, 16, 255);
        SDL_RenderClear(renderer);
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
        SDL_RenderPresent(renderer);
    }

    SaveConfigAtomic(cfg);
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
