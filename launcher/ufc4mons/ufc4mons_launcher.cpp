// SPDX-License-Identifier: GPL-2.0-or-later
// UFC4MONS External Launcher — SDL3 + SDLRenderer3 + Dear ImGui
// Visual identity & controller UX inspired by monscriser/UFC3MONS (MIT).
// Built-in ROG Ally / Steam Game Mode measurement support (sanitized exports, no saves/game files).
#include "ufc4mons_config.h"

#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

#include <cstring>
#include <memory>
#include <mutex>

namespace {

using namespace ufc4mons;

enum class Tab { Home, Graphics, Performance, Measurement, Shaders, Controls, Diagnostics };

struct FolderPickState {
    std::mutex mutex;
    std::string chosen;
    bool done = false;
};

void SDLCALL OnFolderPicked(void* userdata, const char* const* filelist, int) {
    auto* st = static_cast<FolderPickState*>(userdata);
    std::lock_guard lk(st->mutex);
    if (filelist && filelist[0]) {
        st->chosen = filelist[0];
    }
    st->done = true;
}

const char* L(int lang, const char* pt, const char* en, const char* es) {
    return lang == 1 ? en : (lang == 2 ? es : pt);
}

void ApplyUfc3MonsTheme() {
    ImGui::StyleColorsDark();
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = 0.0f;
    s.ChildRounding = 6.0f;
    s.FrameRounding = 5.0f;
    s.GrabRounding = 4.0f;
    s.TabRounding = 5.0f;
    s.FramePadding = ImVec2(12.0f, 8.0f);
    s.ItemSpacing = ImVec2(10.0f, 10.0f);
    s.WindowPadding = ImVec2(18.0f, 16.0f);

    ImVec4* c = s.Colors;
    c[ImGuiCol_WindowBg] = ImVec4(0.055f, 0.062f, 0.075f, 1.0f);
    c[ImGuiCol_ChildBg] = ImVec4(0.075f, 0.085f, 0.100f, 1.0f);
    c[ImGuiCol_Border] = ImVec4(0.18f, 0.20f, 0.24f, 1.0f);
    c[ImGuiCol_FrameBg] = ImVec4(0.11f, 0.12f, 0.15f, 1.0f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.16f, 0.17f, 0.21f, 1.0f);
    c[ImGuiCol_FrameBgActive] = ImVec4(0.20f, 0.21f, 0.26f, 1.0f);
    c[ImGuiCol_Button] = ImVec4(0.51f, 0.10f, 0.16f, 1.0f);
    c[ImGuiCol_ButtonHovered] = ImVec4(0.73f, 0.15f, 0.23f, 1.0f);
    c[ImGuiCol_ButtonActive] = ImVec4(0.88f, 0.19f, 0.27f, 1.0f);
    c[ImGuiCol_CheckMark] = ImVec4(0.96f, 0.29f, 0.36f, 1.0f);
    c[ImGuiCol_SliderGrab] = ImVec4(0.84f, 0.11f, 0.16f, 1.0f);
    c[ImGuiCol_SliderGrabActive] = ImVec4(0.93f, 0.17f, 0.22f, 1.0f);
    c[ImGuiCol_Header] = ImVec4(0.45f, 0.08f, 0.12f, 1.0f);
    c[ImGuiCol_HeaderHovered] = ImVec4(0.60f, 0.11f, 0.16f, 1.0f);
    c[ImGuiCol_HeaderActive] = ImVec4(0.70f, 0.13f, 0.19f, 1.0f);
    c[ImGuiCol_NavCursor] = ImVec4(1.0f, 1.0f, 1.0f, 0.92f);
    c[ImGuiCol_PopupBg] = ImVec4(0.07f, 0.075f, 0.09f, 0.98f);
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

    SDL_Window* window = SDL_CreateWindow("UFC4MONS Launcher", 1200, 750,
                                          SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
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

    bool font_loaded = false;
    const fs::path bundled_font = exe_dir / "../share/fonts/DejaVuSans.ttf";
    if (fs::exists(bundled_font)) {
        io.Fonts->AddFontFromFileTTF(bundled_font.string().c_str(), 18.0f);
        font_loaded = true;
    }
#ifdef BB_FONT_PATH
    if (!font_loaded && fs::exists(BB_FONT_PATH)) {
        io.Fonts->AddFontFromFileTTF(BB_FONT_PATH, 18.0f);
    }
#endif
    ApplyUfc3MonsTheme();
    ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);

    const ImVec4 kRed(0.84f, 0.11f, 0.16f, 1.0f);
    const ImVec4 kRedHover(0.93f, 0.17f, 0.22f, 1.0f);
    const ImVec4 kRedActive(0.70f, 0.08f, 0.12f, 1.0f);
    const ImVec4 kGreen(0.20f, 0.85f, 0.42f, 1.0f);
    const ImVec4 kMuted(0.70f, 0.73f, 0.78f, 1.0f);

    Tab active_tab = Tab::Home;
    FolderPickState pick;
    std::string last_status;
    std::string last_export_dir;
    bool running = true;

    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            ImGui_ImplSDL3_ProcessEvent(&ev);
            if (ev.type == SDL_EVENT_QUIT) {
                running = false;
            }
            if (ev.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                if (ev.gbutton.button == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) {
                    active_tab = static_cast<Tab>((static_cast<int>(active_tab) + 6) % 7);
                } else if (ev.gbutton.button == SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) {
                    active_tab = static_cast<Tab>((static_cast<int>(active_tab) + 1) % 7);
                }
            }
        }

        {
            std::lock_guard lk(pick.mutex);
            if (pick.done) {
                if (!pick.chosen.empty()) {
                    cfg.game_dir = pick.chosen;
                    SaveConfigAtomic(cfg);
                }
                pick.chosen.clear();
                pick.done = false;
            }
        }

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        int win_w = 1200, win_h = 750;
        SDL_GetWindowSize(window, &win_w, &win_h);
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImVec2(static_cast<float>(win_w), static_cast<float>(win_h)));
        ImGui::Begin("##UFC4MONS_ROOT", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                         ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);

        // Header bar (UFC3MONS style)
        ImGui::TextColored(kRed, "UFC4MONS");
        ImGui::SameLine();
        ImGui::TextColored(kMuted, "  |  1080p Native  |  60 FPS Target (Z1 Extreme / Windows)");
        ImGui::SameLine(static_cast<float>(win_w) - 210.0f);
        const char* langs[] = {"PT-BR", "EN", "ES"};
        ImGui::SetNextItemWidth(95.0f);
        if (ImGui::Combo("##lang", &cfg.language, langs, 3)) {
            SaveConfigAtomic(cfg);
        }
        ImGui::SameLine();
        if (ImGui::Button(L(cfg.language, "Sair", "Quit", "Salir"), ImVec2(80.0f, 0.0f))) {
            running = false;
        }
        ImGui::Separator();

        // Navigation sidebar (LB/RB or D-Pad/Mouse)
        const float side_w = 220.0f;
        ImGui::BeginChild("##nav", ImVec2(side_w, -36.0f), true);
        const char* tab_labels[7] = {
            L(cfg.language, "Início", "Home", "Inicio"),
            L(cfg.language, "Gráficos", "Graphics", "Gráficos"),
            L(cfg.language, "Desempenho", "Performance", "Rendimiento"),
            L(cfg.language, "Medição / Ally", "Measurement / Ally", "Medición / Ally"),
            L(cfg.language, "Shaders & Cache", "Shaders & Cache", "Shaders y Caché"),
            L(cfg.language, "Controles & Áudio", "Controls & Audio", "Controles y Audio"),
            L(cfg.language, "Diagnóstico", "Diagnostics", "Diagnóstico"),
        };
        for (int i = 0; i < 7; ++i) {
            const bool sel = static_cast<int>(active_tab) == i;
            if (!sel) {
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.10f, 0.11f, 0.135f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.16f, 0.17f, 0.21f, 1.0f));
            }
            if (ImGui::Button(tab_labels[i], ImVec2(-1.0f, 40.0f))) {
                active_tab = static_cast<Tab>(i);
            }
            if (!sel) {
                ImGui::PopStyleColor(2);
            }
        }
        ImGui::EndChild();

        ImGui::SameLine();

        // Main content area
        ImGui::BeginChild("##content", ImVec2(0.0f, -36.0f), true);
        const std::string game_st = DetectGameStatus(cfg.game_dir, title_id);
        const fs::path resolved_rt = ResolveRuntimeBinary(cfg, exe_dir);
        const bool can_play = (game_st == "ready") && !resolved_rt.empty();

        if (active_tab == Tab::Home) {
            ImGui::TextColored(kRed, "UFC 4 — UFC4MONS");
            ImGui::TextWrapped("%s", L(cfg.language,
                "Runtime nativo focado em 1080p interno, gráficos altos e 60 FPS reais no ROG Ally Z1 Extreme e Windows, sem depender de Frame Generation.",
                "Native runtime targeting 1080p internal, High settings and real 60 FPS on ROG Ally Z1 Extreme and Windows without relying on Frame Generation.",
                "Runtime nativo enfocado en 1080p interno, gráficos altos y 60 FPS reales en ROG Ally Z1 Extreme y Windows sin depender de Frame Generation."));
            ImGui::Spacing();

            // Status card
            if (game_st == "ready") {
                ImGui::TextColored(kGreen, "%s %s", L(cfg.language, "Instalação pronta:", "Game ready:", "Instalación lista:"), title_id.c_str());
                ImGui::TextColored(kMuted, "%s", cfg.game_dir.c_str());
            } else {
                ImGui::TextColored(kRed, "%s", L(cfg.language, "Pasta do UFC 4 (eboot.bin) não selecionada.", "UFC 4 folder (eboot.bin) not selected.", "Carpeta de UFC 4 (eboot.bin) no seleccionada."));
            }
            if (resolved_rt.empty()) {
                ImGui::TextColored(kRed, "%s", L(cfg.language, "Runtime não encontrado ao lado do launcher.", "Runtime binary not found beside launcher.", "Runtime no encontrado junto al launcher."));
            }
            if (ImGui::Button(L(cfg.language, "Selecionar pasta do jogo (não copia arquivos)", "Select game folder (never copies files)", "Seleccionar carpeta del juego (no copia archivos)"))) {
                SDL_ShowOpenFolderDialog(OnFolderPicked, &pick, window, cfg.game_dir.empty() ? nullptr : cfg.game_dir.c_str(), false);
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            // Quick Ally / Steam Game Mode Measurement toggle
            if (ImGui::Checkbox(L(cfg.language, "Ativar Modo Medição (ROG Ally / Steam Game Mode)", "Enable Measurement Mode (ROG Ally / Steam Game Mode)", "Activar Modo Medición (ROG Ally / Steam Game Mode)"), &cfg.measurement_mode)) {
                SaveConfigAtomic(cfg);
            }
            if (cfg.measurement_mode) {
                const char* presets[] = {"B1_opt (Otimizado)", "A_control (Controle)", "B2_prep4 (4 workers)", "B2_prep0 (0 workers)", "C30_timing (30 FPS)", "D720_diag (720p)"};
                int p_idx = std::clamp(cfg.measure_preset - 1, 0, 5);
                ImGui::SetNextItemWidth(260.0f);
                if (ImGui::Combo(L(cfg.language, "Cenário A/B", "A/B Preset", "Escenario A/B"), &p_idx, presets, 6)) {
                    cfg.measure_preset = p_idx + 1;
                    SaveConfigAtomic(cfg);
                }
            }

            ImGui::Spacing();
            ImGui::BeginDisabled(!can_play);
            ImGui::PushStyleColor(ImGuiCol_Button, kRed);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, kRedHover);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, kRedActive);
            if (ImGui::Button(L(cfg.language, "JOGAR UFC 4", "PLAY UFC 4", "JUGAR UFC 4"), ImVec2(320.0f, 56.0f))) {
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
            ImGui::PopStyleColor(3);
            ImGui::EndDisabled();

            ImGui::TextColored(kMuted, "%s", L(cfg.language,
                "As opções em jogo ficam integradas ao próprio menu do UFC 4 (estilo GOW3 Rehooked).",
                "In-game options live inside UFC 4's native menu (GOW3 Rehooked style).",
                "Las opciones en juego están integradas en el menú propio de UFC 4 (estilo GOW3 Rehooked)."));

            if (!last_status.empty()) {
                ImGui::Spacing();
                ImGui::TextColored(kGreen, "%s", last_status.c_str());
            }
        } else if (active_tab == Tab::Graphics) {
            ImGui::TextColored(kRed, "%s", L(cfg.language, "Gráficos (meta: 1080p nativo Alto)", "Graphics (target: 1080p native High)", "Gráficos (meta: 1080p nativo Alto)"));
            ImGui::Separator();
            const char* res_opts[] = {"1920x1080 (Nativo - Meta)", "1600x900 (Diagnóstico)", "1280x720 (Diagnóstico)"};
            int res_idx = (cfg.internal_width == 1280) ? 2 : (cfg.internal_width == 1600 ? 1 : 0);
            if (ImGui::Combo(L(cfg.language, "Resolução Interna", "Internal Resolution", "Resolución Interna"), &res_idx, res_opts, 3)) {
                cfg.internal_width = res_idx == 2 ? 1280 : (res_idx == 1 ? 1600 : 1920);
                cfg.internal_height = res_idx == 2 ? 720 : (res_idx == 1 ? 900 : 1080);
                SaveConfigAtomic(cfg);
            }
            if (ImGui::Checkbox(L(cfg.language, "Tela Cheia", "Fullscreen", "Pantalla Completa"), &cfg.fullscreen)) SaveConfigAtomic(cfg);
            const char* fps_opts[] = {"60 FPS", "30 FPS (Fallback)", "Sem limite (0)"};
            int fps_idx = cfg.fps_limit == 30 ? 1 : (cfg.fps_limit == 0 ? 2 : 0);
            if (ImGui::Combo(L(cfg.language, "Limite de FPS", "FPS Cap", "Límite de FPS"), &fps_idx, fps_opts, 3)) {
                cfg.fps_limit = fps_idx == 1 ? 30 : (fps_idx == 2 ? 0 : 60);
                SaveConfigAtomic(cfg);
            }
            if (ImGui::Checkbox(L(cfg.language, "Motion Blur", "Motion Blur", "Motion Blur"), &cfg.motion_blur)) SaveConfigAtomic(cfg);
            ImGui::Spacing();
            if (ImGui::Checkbox(L(cfg.language, "Frame Generation FSR 3.1 (Opcional - não substitui 60 FPS reais)", "FSR 3.1 Frame Generation (Optional - does not replace real 60 FPS)", "Frame Generation FSR 3.1 (Opcional)"), &cfg.frame_gen_fsr31)) {
                SaveConfigAtomic(cfg);
            }
        } else if (active_tab == Tab::Performance) {
            ImGui::TextColored(kRed, "%s", L(cfg.language, "Otimizações Validadas (C1.2 / C2 / D1)", "Validated Optimizations (C1.2 / C2 / D1)", "Optimizaciones Validadas (C1.2 / C2 / D1)"));
            ImGui::Separator();
            if (ImGui::Checkbox("BB_WRITE_STEP (elimina falso compartilhamento 0x10019fd000)", &cfg.write_step)) SaveConfigAtomic(cfg);
            if (ImGui::Checkbox("BB_WRITE_WINDOW (cópia host 0x1000521000)", &cfg.write_window)) SaveConfigAtomic(cfg);
            if (ImGui::SliderInt("BB_WRITE_WINDOW_MAX_BYTES (seguro: 256)", &cfg.write_window_max_bytes, 0, 512)) SaveConfigAtomic(cfg);
            if (ImGui::Checkbox("BB_TIMER_SLEEP (economiza CPU/TDP no Z1 Extreme)", &cfg.timer_sleep)) SaveConfigAtomic(cfg);
            if (ImGui::Checkbox("BB_GUEST_MXCSR (PS4 FTZ/DAZ offline)", &cfg.guest_mxcsr)) SaveConfigAtomic(cfg);
            if (ImGui::Checkbox("BB_BP5240 (FindImageFromRange 1ª página)", &cfg.bp5240_first_page)) SaveConfigAtomic(cfg);
            if (ImGui::Checkbox("Depth-as-Color Reuse (evita reconversão de sombras)", &cfg.depth_as_color_reuse)) SaveConfigAtomic(cfg);
            const char* wp_opts[] = {"Auto", "0 (Desligado)", "2", "4", "8"};
            int wp_idx = cfg.prep_workers < 0 ? 0 : (cfg.prep_workers == 0 ? 1 : (cfg.prep_workers == 2 ? 2 : (cfg.prep_workers == 4 ? 3 : 4)));
            if (ImGui::Combo("BB_PREP_WORKERS", &wp_idx, wp_opts, 5)) {
                const int map_v[] = {-1, 0, 2, 4, 8};
                cfg.prep_workers = map_v[wp_idx];
                SaveConfigAtomic(cfg);
            }
        } else if (active_tab == Tab::Measurement) {
            ImGui::TextColored(kRed, "%s", L(cfg.language, "Medição ROG Ally / Steam Game Mode", "ROG Ally / Steam Game Mode Measurement", "Medición ROG Ally / Steam Game Mode"));
            ImGui::Separator();
            if (ImGui::Checkbox(L(cfg.language, "Gravar telemetria e frames.csv ao jogar", "Record telemetry & frames.csv while playing", "Grabar telemetría y frames.csv al jugar"), &cfg.measurement_mode)) SaveConfigAtomic(cfg);
            const char* tdps[] = {"25W", "20W", "15W", "Desktop"};
            int tdp_idx = cfg.tdp_label == "20W" ? 1 : (cfg.tdp_label == "15W" ? 2 : (cfg.tdp_label == "Desktop" ? 3 : 0));
            if (ImGui::Combo("Perfil TDP", &tdp_idx, tdps, 4)) {
                cfg.tdp_label = tdps[tdp_idx];
                SaveConfigAtomic(cfg);
            }
            ImGui::TextColored(kMuted, "Saída sanitizada (sem saves, sem arquivos do jogo):");
            ImGui::TextWrapped("%s", MeasurementsDir().string().c_str());
            if (!last_export_dir.empty()) {
                ImGui::TextColored(kGreen, "Última coleta: %s", last_export_dir.c_str());
            }
        } else if (active_tab == Tab::Shaders) {
            ImGui::TextColored(kRed, "Shaders & VkPipelineCache (D1)");
            ImGui::Separator();
            ImGui::TextWrapped("%s", L(cfg.language,
                "O cache de pipelines Vulkan (vk_pipeline_cache) é persistido automaticamente após o WarmUp (redução medida de 3,05x no boot). Nenhum cache NVIDIA é distribuído para AMD.",
                "Vulkan pipeline cache (vk_pipeline_cache) is persisted automatically after WarmUp (3.05x faster boot). No NVIDIA cache is shipped to AMD.",
                "El caché de pipelines Vulkan se persiste automáticamente tras WarmUp."));
        } else if (active_tab == Tab::Controls) {
            ImGui::TextColored(kRed, "%s", L(cfg.language, "Controles & Áudio", "Controls & Audio", "Controles y Audio"));
            ImGui::Separator();
            int num_pads = 0;
            SDL_JoystickID* pads = SDL_GetGamepads(&num_pads);
            SDL_free(pads);
            ImGui::Text("Controles SDL3 detectados: %d", num_pads);
            ImGui::TextColored(kMuted, "Navegação no launcher: D-Pad / Analógico + A (Confirmar) + LB/RB (Abas)");
            if (ImGui::SliderInt("Volume", &cfg.volume, 0, 100)) SaveConfigAtomic(cfg);
            if (ImGui::Checkbox("Vibração", &cfg.vibration)) SaveConfigAtomic(cfg);
        } else if (active_tab == Tab::Diagnostics) {
            ImGui::TextColored(kRed, "%s", L(cfg.language, "Diagnóstico & Estado dos Módulos", "Diagnostics & Module Status", "Diagnóstico"));
            ImGui::Separator();
            ImGui::Text("Config: %s", ConfigFilePath().string().c_str());
            ImGui::Text("Runtime: %s", resolved_rt.empty() ? "(não encontrado)" : resolved_rt.string().c_str());
            ImGui::TextColored(kMuted, "Módulos ainda pendentes (sem botões fictícios): Instalador PKG (13), Troféus (14), Cheats de Carreira (15), Menu Interno no UFC 4 (27).");
        }
        ImGui::EndChild();

        // Footer bar
        ImGui::TextColored(kMuted, "LB/RB: Abas  |  A/Enter: Confirmar  |  Modo Medição: %s",
                           cfg.measurement_mode ? "ATIVO" : "Desligado");
        ImGui::End();

        ImGui::Render();
        SDL_SetRenderDrawColor(renderer, 14, 16, 20, 255);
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
