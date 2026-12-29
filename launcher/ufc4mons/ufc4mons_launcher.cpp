// SPDX-License-Identifier: GPL-2.0-or-later
// UFC4MONS External Launcher — Responsive SDL3 + SDLRenderer3 + Dear ImGui
// Adapts to any resolution (720p/800p/1080p/1440p/HiDPI, Steam Game Mode & Desktop).
// Includes in-app controller-friendly folder browser, Steam shortcut + cover art, and Ally Measurement Mode.
#include "ufc4mons_config.h"
#include "ufc4mons_steam.h"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <vector>

namespace {

using namespace ufc4mons;

enum class Tab { Home, Graphics, Performance, Measurement, Shaders, Controls, Diagnostics };

const char* L(int lang, const char* pt, const char* en, const char* es) {
    return lang == 1 ? en : (lang == 2 ? es : pt);
}

void ApplyUfc4MonsTheme(float scale) {
    ImGui::StyleColorsDark();
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = 0.0f;
    s.ChildRounding = 6.0f * scale;
    s.FrameRounding = 5.0f * scale;
    s.GrabRounding = 4.0f * scale;
    s.TabRounding = 5.0f * scale;
    s.FramePadding = ImVec2(12.0f * scale, 8.0f * scale);
    s.ItemSpacing = ImVec2(10.0f * scale, 10.0f * scale);
    s.WindowPadding = ImVec2(16.0f * scale, 14.0f * scale);

    ImVec4* c = s.Colors;
    c[ImGuiCol_WindowBg] = ImVec4(0.055f, 0.060f, 0.075f, 1.0f);
    c[ImGuiCol_ChildBg] = ImVec4(0.078f, 0.086f, 0.105f, 1.0f);
    c[ImGuiCol_Border] = ImVec4(0.20f, 0.22f, 0.27f, 1.0f);
    c[ImGuiCol_FrameBg] = ImVec4(0.11f, 0.12f, 0.15f, 1.0f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.16f, 0.18f, 0.22f, 1.0f);
    c[ImGuiCol_FrameBgActive] = ImVec4(0.21f, 0.23f, 0.28f, 1.0f);
    c[ImGuiCol_Button] = ImVec4(0.15f, 0.17f, 0.21f, 1.0f);
    c[ImGuiCol_ButtonHovered] = ImVec4(0.24f, 0.27f, 0.33f, 1.0f);
    c[ImGuiCol_ButtonActive] = ImVec4(0.32f, 0.36f, 0.44f, 1.0f);
    c[ImGuiCol_CheckMark] = ImVec4(0.808f, 0.980f, 0.039f, 1.0f); // UFC 4 Lime #CEFA0A
    c[ImGuiCol_SliderGrab] = ImVec4(0.808f, 0.980f, 0.039f, 1.0f);
    c[ImGuiCol_SliderGrabActive] = ImVec4(0.90f, 1.0f, 0.35f, 1.0f);
    c[ImGuiCol_Header] = ImVec4(0.22f, 0.25f, 0.30f, 1.0f);
    c[ImGuiCol_HeaderHovered] = ImVec4(0.30f, 0.35f, 0.42f, 1.0f);
    c[ImGuiCol_HeaderActive] = ImVec4(0.38f, 0.44f, 0.52f, 1.0f);
    c[ImGuiCol_NavCursor] = ImVec4(0.808f, 0.980f, 0.039f, 0.95f);
    c[ImGuiCol_PopupBg] = ImVec4(0.07f, 0.075f, 0.095f, 0.98f);
}

struct InAppFolderBrowser {
    bool open = false;
    fs::path current;
    std::vector<fs::path> subdirs;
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
        std::error_code ec;
        for (const auto& e : fs::directory_iterator(current, ec)) {
            if (e.is_directory(ec)) {
                const auto name = e.path().filename().string();
                if (!name.empty() && name[0] != '.') {
                    subdirs.push_back(e.path());
                }
            }
        }
        if (ec) error = ec.message();
        std::sort(subdirs.begin(), subdirs.end());
    }
};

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

    // Test Steam VDF shortcut creation in /tmp without touching user's real Steam.
    std::error_code ec;
    const fs::path tmp_ud = fs::temp_directory_path() / "ufc4mons_steam_selftest";
    fs::remove_all(tmp_ud, ec);
    fs::create_directories(tmp_ud / "123456" / "config", ec);
    const std::string sres = steam::AddToSteamLinux(exe_dir, WritableBaseDir(), tmp_ud);
    const auto entries = steam::ReadShortcutsVdf(tmp_ud / "123456" / "config" / "shortcuts.vdf");
    fs::remove_all(tmp_ud, ec);
    std::printf("UFC4MONS SelfTest: steam=%s (entries=%zu)\n", sres.c_str(), entries.size());

#ifndef _WIN32
    if (!has_x11 || !has_wayland) {
        std::fprintf(stderr, "SELF-TEST FAILED: missing Linux video drivers (x11=%d wayland=%d)\n",
                     has_x11 ? 1 : 0, has_wayland ? 1 : 0);
        return 2;
    }
#endif
    if (rt.empty() || entries.empty()) {
        std::fprintf(stderr, "SELF-TEST FAILED: runtime or Steam VDF check failed\n");
        return 3;
    }
    std::printf("UFC4MONS SelfTest: ALL OK\n");
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    Config cfg = LoadConfig();
    const fs::path exe_dir = (argc > 0 && argv[0]) ? fs::absolute(argv[0]).parent_path()
                                                   : fs::current_path();
    bool direct_play = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--version") == 0 || std::strcmp(argv[i], "--help") == 0) {
            std::printf("UFC4MONS Launcher (SDL3 + Dear ImGui) | Runtime: %s\n",
                        ResolveRuntimeBinary(cfg, exe_dir).string().c_str());
            return 0;
        } else if (std::strcmp(argv[i], "--self-test") == 0) {
            return RunSelfTest(cfg, exe_dir);
        } else if (std::strcmp(argv[i], "--play") == 0) {
            direct_play = true;
        } else if (std::strcmp(argv[i], "--measure") == 0) {
            cfg.measurement_mode = true;
        }
    }

    std::string title_id;
    const fs::path rt_bin = ResolveRuntimeBinary(cfg, exe_dir);
    if (direct_play && DetectGameStatus(cfg.game_dir, title_id) == "ready" && !rt_bin.empty()) {
        const auto lr = LaunchRuntimeSync(cfg, rt_bin);
        return lr.exit_code >= 0 ? lr.exit_code : 1;
    }

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        std::fprintf(stderr, "UFC4MONS Launcher: SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    // Detect Steam Game Mode / Gamescope & adapt initial window size to any screen resolution.
    const bool in_gamemode =
        (std::getenv("GAMESCOPE_WAYLAND_DISPLAY") != nullptr) ||
        (std::getenv("SteamGamepadUI") != nullptr) ||
        (std::getenv("SteamDeck") != nullptr);

    int init_w = 1280, init_h = 720;
    SDL_Rect usable{};
    if (SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &usable) && usable.w > 0 && usable.h > 0) {
        if (in_gamemode) {
            init_w = usable.w;
            init_h = usable.h;
        } else {
            init_w = std::clamp(static_cast<int>(usable.w * 0.82f), 900, 1440);
            init_h = std::clamp(static_cast<int>(usable.h * 0.82f), 540, 900);
        }
    }

    SDL_WindowFlags wflags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (in_gamemode) wflags |= SDL_WINDOW_FULLSCREEN;

    SDL_Window* window = SDL_CreateWindow("EA SPORTS UFC 4 — UFC4MONS", init_w, init_h, wflags);
    if (!window) {
        std::fprintf(stderr, "UFC4MONS Launcher: SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer) {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_SetRenderVSync(renderer, 1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
    io.IniFilename = nullptr;

    const fs::path bundled_font = exe_dir / "../share/fonts/DejaVuSans.ttf";
    if (fs::exists(bundled_font)) {
        io.Fonts->AddFontFromFileTTF(bundled_font.string().c_str(), 19.0f);
    }
#ifdef BB_FONT_PATH
    else if (fs::exists(BB_FONT_PATH)) {
        io.Fonts->AddFontFromFileTTF(BB_FONT_PATH, 19.0f);
    }
#endif
    float cur_scale = 1.0f;
    ApplyUfc4MonsTheme(cur_scale);
    ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);

    const ImVec4 kLime(0.808f, 0.980f, 0.039f, 1.0f);
    const ImVec4 kLimeHover(0.88f, 1.0f, 0.30f, 1.0f);
    const ImVec4 kLimeActive(0.68f, 0.84f, 0.02f, 1.0f);
    const ImVec4 kInk(0.07f, 0.07f, 0.08f, 1.0f);
    const ImVec4 kGreen(0.20f, 0.88f, 0.45f, 1.0f);
    const ImVec4 kWarn(0.95f, 0.40f, 0.35f, 1.0f);
    const ImVec4 kMuted(0.70f, 0.73f, 0.78f, 1.0f);

    Tab active_tab = Tab::Home;
    InAppFolderBrowser browser;
    std::string last_status;
    std::string last_export_dir;
    bool running = true;

    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            ImGui_ImplSDL3_ProcessEvent(&ev);
            if (ev.type == SDL_EVENT_QUIT) running = false;
            if (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && !browser.open) {
                if (ev.gbutton.button == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) {
                    active_tab = static_cast<Tab>((static_cast<int>(active_tab) + 6) % 7);
                } else if (ev.gbutton.button == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) {
                    active_tab = static_cast<Tab>((static_cast<int>(active_tab) + 1) % 7);
                }
            }
        }

        int win_w = 1280, win_h = 720;
        SDL_GetWindowSize(window, &win_w, &win_h);
        const float target_scale = std::clamp(static_cast<float>(win_h) / 720.0f, 0.78f, 1.85f);
        if (std::abs(target_scale - cur_scale) > 0.03f) {
            cur_scale = target_scale;
            ApplyUfc4MonsTheme(cur_scale);
        }
        io.FontGlobalScale = cur_scale;

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImVec2(static_cast<float>(win_w), static_cast<float>(win_h)));
        ImGui::Begin("##UFC4MONS_ROOT", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                         ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);

        // Responsive Header Bar
        ImGui::TextColored(kLime, "UFC4MONS");
        ImGui::SameLine();
        ImGui::TextColored(kMuted, " | EA SPORTS UFC 4 | %dx%d", win_w, win_h);
        const float right_w = 210.0f * cur_scale;
        if (win_w > static_cast<int>(right_w + 260.0f * cur_scale)) {
            ImGui::SameLine(static_cast<float>(win_w) - right_w);
        }
        const char* langs[] = {"PT-BR", "EN", "ES"};
        ImGui::SetNextItemWidth(95.0f * cur_scale);
        if (ImGui::Combo("##lang", &cfg.language, langs, 3)) SaveConfigAtomic(cfg);
        ImGui::SameLine();
        if (ImGui::Button(L(cfg.language, "Sair", "Quit", "Salir"), ImVec2(85.0f * cur_scale, 0.0f))) {
            running = false;
        }
        ImGui::Separator();

        const float footer_h = 38.0f * cur_scale;
        const float side_w = std::clamp(win_w * 0.20f, 170.0f * cur_scale, 270.0f * cur_scale);

        // Navigation Sidebar
        ImGui::BeginChild("##nav", ImVec2(side_w, -footer_h), true);
        const char* tab_labels[7] = {
            L(cfg.language, "Início", "Home", "Inicio"),
            L(cfg.language, "Gráficos", "Graphics", "Gráficos"),
            L(cfg.language, "Desempenho", "Performance", "Rendimiento"),
            L(cfg.language, "Medição / Ally", "Measurement / Ally", "Medición / Ally"),
            L(cfg.language, "Shaders & Cache", "Shaders & Cache", "Shaders"),
            L(cfg.language, "Controles & Áudio", "Controls & Audio", "Controles"),
            L(cfg.language, "Sistema", "System", "Sistema"),
        };
        for (int i = 0; i < 7; ++i) {
            const bool sel = static_cast<int>(active_tab) == i;
            if (sel) {
                ImGui::PushStyleColor(ImGuiCol_Button, kLime);
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kLimeHover);
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, kLimeActive);
                ImGui::PushStyleColor(ImGuiCol_Text, kInk);
            }
            if (ImGui::Button(tab_labels[i], ImVec2(-1.0f, 40.0f * cur_scale))) {
                active_tab = static_cast<Tab>(i);
            }
            if (sel) ImGui::PopStyleColor(4);
        }
        ImGui::EndChild();

        ImGui::SameLine();

        // Main Content Pane
        ImGui::BeginChild("##content", ImVec2(0.0f, -footer_h), true);
        const std::string game_st = DetectGameStatus(cfg.game_dir, title_id);
        const fs::path resolved_rt = ResolveRuntimeBinary(cfg, exe_dir);
        const bool can_play = (game_st == "ready") && !resolved_rt.empty();

        if (active_tab == Tab::Home) {
            ImGui::TextColored(kLime, "EA SPORTS UFC 4 — UFC4MONS");
            ImGui::TextWrapped("%s", L(cfg.language,
                "1080p nativo Alto • 60 FPS reais no ROG Ally Z1 Extreme (CachyOS / Steam Game Mode).",
                "1080p native High • real 60 FPS target on ROG Ally Z1 Extreme (CachyOS / Steam Game Mode).",
                "1080p nativo Alto • meta 60 FPS reales en ROG Ally Z1 Extreme."));
            ImGui::Spacing();

            if (game_st == "ready") {
                ImGui::TextColored(kGreen, "%s %s", L(cfg.language, "Jogo pronto:", "Game ready:", "Juego listo:"), title_id.c_str());
                ImGui::TextWrapped("%s", cfg.game_dir.c_str());
            } else {
                ImGui::TextColored(kWarn, "%s", L(cfg.language, "Selecione a pasta do UFC 4 (onde está o eboot.bin).", "Select the UFC 4 folder (containing eboot.bin).", "Seleccione la carpeta de UFC 4 (eboot.bin)."));
            }
            if (resolved_rt.empty()) {
                ImGui::TextColored(kWarn, "Runtime sacredfire-game não encontrado.");
            }
            ImGui::Spacing();

            if (ImGui::Button(L(cfg.language, "Escolher pasta do jogo (Controle/Touch)", "Choose game folder (Gamepad/Touch)", "Elegir carpeta del juego"), ImVec2(0.0f, 38.0f * cur_scale))) {
                browser.Open(cfg.game_dir);
            }
            ImGui::SameLine();
            if (ImGui::Button(L(cfg.language, "Adicionar à Steam (com capas)", "Add to Steam (with cover art)", "Agregar a Steam"), ImVec2(0.0f, 38.0f * cur_scale))) {
                last_status = steam::AddToSteamLinux(exe_dir, WritableBaseDir());
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            if (ImGui::Checkbox(L(cfg.language, "Modo Medição (grava frames.csv, telemetry.csv, summary.json)", "Measurement Mode (records frames.csv, telemetry.csv, summary.json)", "Modo Medición"), &cfg.measurement_mode)) {
                SaveConfigAtomic(cfg);
            }
            if (cfg.measurement_mode) {
                const char* presets[] = {"B1_opt (Otimizado)", "A_control (Controle)", "B2_prep4 (4 workers)", "B2_prep0 (0 workers)", "C30_timing (30 FPS)", "D720_diag (720p)", "B3_earlyz (#5264)"};
                int p_idx = std::clamp(cfg.measure_preset - 1, 0, 6);
                ImGui::SetNextItemWidth(280.0f * cur_scale);
                if (ImGui::Combo(L(cfg.language, "Cenário A/B", "A/B Preset", "Escenario A/B"), &p_idx, presets, 7)) {
                    cfg.measure_preset = p_idx + 1;
                    SaveConfigAtomic(cfg);
                }
            }

            ImGui::Spacing();
            ImGui::BeginDisabled(!can_play);
            ImGui::PushStyleColor(ImGuiCol_Button, kLime);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kLimeHover);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, kLimeActive);
            ImGui::PushStyleColor(ImGuiCol_Text, kInk);
            if (ImGui::Button(L(cfg.language, "JOGAR UFC 4", "PLAY UFC 4", "JUGAR UFC 4"), ImVec2(300.0f * cur_scale, 54.0f * cur_scale))) {
                SaveConfigAtomic(cfg);
                SDL_HideWindow(window);
                const auto lr = LaunchRuntimeSync(cfg, resolved_rt);
                SDL_ShowWindow(window);
                SDL_RaiseWindow(window);
                if (!lr.error.empty()) {
                    last_status = lr.error;
                } else {
                    last_status = "Exit code: " + std::to_string(lr.exit_code);
                    if (!lr.run_dir.empty()) {
                        last_export_dir = lr.run_dir;
                        last_status += " | Medição salva em: " + lr.run_dir;
                    }
                }
            }
            ImGui::PopStyleColor(4);
            ImGui::EndDisabled();

            if (!last_status.empty()) {
                ImGui::Spacing();
                ImGui::TextColored(kGreen, "%s", last_status.c_str());
            }
        } else if (active_tab == Tab::Graphics) {
            ImGui::TextColored(kLime, "%s", L(cfg.language, "Gráficos (meta: 1080p nativo Alto)", "Graphics (target: 1080p native High)", "Gráficos"));
            ImGui::Separator();
            const char* res_opts[] = {"1920x1080 (Nativo - Meta)", "1600x900 (Diagnóstico)", "1280x720 (Diagnóstico)"};
            int res_idx = (cfg.internal_width == 1280) ? 2 : (cfg.internal_width == 1600 ? 1 : 0);
            if (ImGui::Combo("Resolução Interna", &res_idx, res_opts, 3)) {
                cfg.internal_width = res_idx == 2 ? 1280 : (res_idx == 1 ? 1600 : 1920);
                cfg.internal_height = res_idx == 2 ? 720 : (res_idx == 1 ? 900 : 1080);
                SaveConfigAtomic(cfg);
            }
            if (ImGui::Checkbox("Tela Cheia", &cfg.fullscreen)) SaveConfigAtomic(cfg);
            const char* fps_opts[] = {"60 FPS", "30 FPS (Fallback)", "Sem limite (0)"};
            int fps_idx = cfg.fps_limit == 30 ? 1 : (cfg.fps_limit == 0 ? 2 : 0);
            if (ImGui::Combo("Limite de FPS", &fps_idx, fps_opts, 3)) {
                cfg.fps_limit = fps_idx == 1 ? 30 : (fps_idx == 2 ? 0 : 60);
                SaveConfigAtomic(cfg);
            }
            if (ImGui::Checkbox("Motion Blur", &cfg.motion_blur)) SaveConfigAtomic(cfg);
        } else if (active_tab == Tab::Performance) {
            ImGui::TextColored(kLime, "Otimizações Validadas (C1.2 / C2 / C3 / D1)");
            ImGui::Separator();
            if (ImGui::Checkbox("BB_WRITE_STEP + BB_WRITE_WINDOW (256 B seguro)", &cfg.write_window)) {
                cfg.write_step = cfg.write_window;
                SaveConfigAtomic(cfg);
            }
            if (ImGui::Checkbox("BB_READBACK_LINEAR_ONLY=s (PR #41, pula RT linear 1920x160)", &cfg.readback_linear_s)) SaveConfigAtomic(cfg);
            if (ImGui::Checkbox("BB_TIMER_SLEEP (economiza CPU/TDP no Z1 Extreme)", &cfg.timer_sleep)) SaveConfigAtomic(cfg);
            if (ImGui::Checkbox("BB_GUEST_MXCSR (PS4 FTZ/DAZ)", &cfg.guest_mxcsr)) SaveConfigAtomic(cfg);
            if (ImGui::Checkbox("BB_BP5240 (FindImageFromRange 1ª página)", &cfg.bp5240_first_page)) SaveConfigAtomic(cfg);
            if (ImGui::Checkbox("BB_DEPTH_AS_COLOR_REUSE (sombras)", &cfg.depth_as_color_reuse)) SaveConfigAtomic(cfg);
            if (ImGui::Checkbox("BB_BP5264 (EarlyFragmentTests experimental)", &cfg.early_z_5264)) SaveConfigAtomic(cfg);
            const char* wp_opts[] = {"4 (Recomendado)", "0 (Desligado)", "2", "8", "Auto"};
            int wp_idx = cfg.prep_workers == 4 ? 0 : (cfg.prep_workers == 0 ? 1 : (cfg.prep_workers == 2 ? 2 : (cfg.prep_workers == 8 ? 3 : 4)));
            if (ImGui::Combo("BB_PREP_WORKERS", &wp_idx, wp_opts, 5)) {
                const int map_v[] = {4, 0, 2, 8, -1};
                cfg.prep_workers = map_v[wp_idx];
                SaveConfigAtomic(cfg);
            }
        } else if (active_tab == Tab::Measurement) {
            ImGui::TextColored(kLime, "Medição ROG Ally / Steam Game Mode");
            ImGui::Separator();
            if (ImGui::Checkbox("Gravar telemetria, frames.csv e runtime.log", &cfg.measurement_mode)) SaveConfigAtomic(cfg);
            const char* tdps[] = {"25W", "20W", "15W", "Desktop"};
            int tdp_idx = cfg.tdp_label == "20W" ? 1 : (cfg.tdp_label == "15W" ? 2 : (cfg.tdp_label == "Desktop" ? 3 : 0));
            if (ImGui::Combo("Perfil TDP", &tdp_idx, tdps, 4)) {
                cfg.tdp_label = tdps[tdp_idx];
                SaveConfigAtomic(cfg);
            }
            ImGui::TextColored(kMuted, "Pasta de medições (sanitizada, sem saves):");
            ImGui::TextWrapped("%s", MeasurementsDir().string().c_str());
            if (!last_export_dir.empty()) {
                ImGui::TextColored(kGreen, "Última coleta: %s", last_export_dir.c_str());
            }
        } else if (active_tab == Tab::Shaders) {
            ImGui::TextColored(kLime, "Shaders & VkPipelineCache (D1 / D1.2)");
            ImGui::Separator();
            ImGui::TextWrapped("O cache Vulkan (vk_pipeline_cache) é persistido automaticamente após o WarmUp (3,05x mais rápido) e a cada 32 novos pipelines em arenas novas.");
        } else if (active_tab == Tab::Controls) {
            ImGui::TextColored(kLime, "Controles & Áudio");
            ImGui::Separator();
            int num_pads = 0;
            SDL_JoystickID* pads = SDL_GetGamepads(&num_pads);
            SDL_free(pads);
            ImGui::Text("Controles SDL3 detectados: %d", num_pads);
            ImGui::TextColored(kMuted, "Navegação: D-Pad / Analógico + A (Confirmar) + LB/RB (Abas)");
            if (ImGui::SliderInt("Volume", &cfg.volume, 0, 100)) SaveConfigAtomic(cfg);
            if (ImGui::Checkbox("Vibração", &cfg.vibration)) SaveConfigAtomic(cfg);
        } else if (active_tab == Tab::Diagnostics) {
            ImGui::TextColored(kLime, "Sistema & Steam");
            ImGui::Separator();
            ImGui::Text("Driver de vídeo SDL3 ativo: %s", SDL_GetCurrentVideoDriver() ? SDL_GetCurrentVideoDriver() : "N/A");
            ImGui::Text("Resolução da janela: %dx%d (escala %.2fx)", win_w, win_h, cur_scale);
            ImGui::TextWrapped("Config: %s", ConfigFilePath().string().c_str());
            ImGui::TextWrapped("Runtime: %s", resolved_rt.empty() ? "(não encontrado)" : resolved_rt.string().c_str());
            ImGui::Spacing();
            if (ImGui::Button("Adicionar EA SPORTS UFC 4 à Steam (com capas)", ImVec2(0.0f, 40.0f * cur_scale))) {
                last_status = steam::AddToSteamLinux(exe_dir, WritableBaseDir());
            }
            if (!last_status.empty()) {
                ImGui::TextColored(kGreen, "%s", last_status.c_str());
            }
        }
        ImGui::EndChild();

        // In-App Controller/Touch Folder Browser Modal
        if (browser.open) {
            ImGui::SetNextWindowPos(ImVec2(win_w * 0.08f, win_h * 0.08f));
            ImGui::SetNextWindowSize(ImVec2(win_w * 0.84f, win_h * 0.84f));
            ImGui::Begin("Escolher pasta do UFC 4 (eboot.bin)", &browser.open,
                         ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove);
            ImGui::TextWrapped("Atual: %s", browser.current.string().c_str());
            // Quick root buttons for CachyOS / SteamOS / SD Card
            if (ImGui::Button("Home")) {
                if (const char* h = std::getenv("HOME"); h && *h) { browser.current = h; browser.Refresh(); }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cartão SD (/run/media)")) {
                std::error_code ec;
                if (fs::is_directory("/run/media", ec)) { browser.current = "/run/media"; browser.Refresh(); }
            }
            ImGui::SameLine();
            if (ImGui::Button("/mnt")) { browser.current = "/mnt"; browser.Refresh(); }
            ImGui::SameLine();
            if (ImGui::Button(".. (Voltar)")) {
                if (browser.current.has_parent_path()) { browser.current = browser.current.parent_path(); browser.Refresh(); }
            }
            std::error_code ec;
            const bool has_eboot = fs::exists(browser.current / "eboot.bin", ec);
            ImGui::SameLine();
            if (has_eboot) {
                ImGui::PushStyleColor(ImGuiCol_Button, kLime);
                ImGui::PushStyleColor(ImGuiCol_Text, kInk);
            }
            if (ImGui::Button(has_eboot ? "SELECIONAR ESTA PASTA [UFC 4 PRONTO]" : "Usar esta pasta")) {
                cfg.game_dir = browser.current.string();
                SaveConfigAtomic(cfg);
                browser.open = false;
            }
            if (has_eboot) ImGui::PopStyleColor(2);

            ImGui::Separator();
            if (!browser.error.empty()) ImGui::TextColored(kWarn, "%s", browser.error.c_str());
            ImGui::BeginChild("##dirlist", ImVec2(0, -42.0f * cur_scale), true);
            for (const auto& d : browser.subdirs) {
                const bool child_ready = fs::exists(d / "eboot.bin", ec);
                std::string label = d.filename().string() + (child_ready ? "  [UFC 4 PRONTO]" : "/");
                if (child_ready) ImGui::PushStyleColor(ImGuiCol_Text, kLime);
                if (ImGui::Button(label.c_str(), ImVec2(-1.0f, 34.0f * cur_scale))) {
                    browser.current = d;
                    browser.Refresh();
                    if (child_ready) ImGui::PopStyleColor();
                    break;
                }
                if (child_ready) ImGui::PopStyleColor();
            }
            ImGui::EndChild();
            if (ImGui::Button("Cancelar", ImVec2(140.0f * cur_scale, 34.0f * cur_scale))) {
                browser.open = false;
            }
            ImGui::End();
        }

        // Footer Bar
        ImGui::TextColored(kMuted, "LB/RB: Abas | A/Enter: Confirmar | Driver: %s | Medição: %s",
                           SDL_GetCurrentVideoDriver() ? SDL_GetCurrentVideoDriver() : "N/A",
                           cfg.measurement_mode ? "ATIVO" : "Desligado");
        ImGui::End();

        ImGui::Render();
        SDL_SetRenderDrawColor(renderer, 14, 15, 19, 255);
        SDL_RenderClear(renderer);
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
        SDL_RenderPresent(renderer);
    }

    SaveConfigAtomic(cfg);
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
