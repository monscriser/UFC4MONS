// SPDX-License-Identifier: GPL-2.0-or-later
#include "bbport_overlay.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <mutex>
#include <string>

#include <cstring>
#include "bbport_settings.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <SDL3/SDL.h>
#include "../../src/ufc4_trophy_list.hpp"
#include "imgui_impl_vulkan.h"
#include "video_core/renderer_vulkan/vk_instance.h"
#include "video_core/renderer_vulkan/vk_scheduler.h"

// DejaVu Sans (Cyrillic), embedded (third_party/fonts, Bitstream Vera license).
#ifdef _WIN32
// sacredfire: COFF has no .hidden/.previous and names the read-only data section .rdata.
asm(".section .rdata,\"dr\"\n"
    ".balign 16\n"
    ".global bb_font_ttf\n"
    "bb_font_ttf:\n"
    ".incbin \"" BB_FONT_PATH "\"\n"
    ".global bb_font_ttf_end\n"
    "bb_font_ttf_end:\n"
    ".balign 16\n"
    ".global bb_toast_ttf\n"
    "bb_toast_ttf:\n"
    ".incbin \"" BB_TOAST_FONT_PATH "\"\n"
    ".global bb_toast_ttf_end\n"
    "bb_toast_ttf_end:\n"
    ".text\n");
#else
asm(".section .rodata\n"
    ".balign 16\n"
    ".hidden bb_font_ttf\n"
    ".global bb_font_ttf\n"
    "bb_font_ttf:\n"
    ".incbin \"" BB_FONT_PATH "\"\n"
    ".hidden bb_font_ttf_end\n"
    ".global bb_font_ttf_end\n"
    "bb_font_ttf_end:\n"
    ".balign 16\n"
    ".hidden bb_toast_ttf\n"
    ".global bb_toast_ttf\n"
    "bb_toast_ttf:\n" // Barlow (OFL), the launcher's
    ".incbin \"" BB_TOAST_FONT_PATH "\"\n"
    ".hidden bb_toast_ttf_end\n"
    ".global bb_toast_ttf_end\n"
    "bb_toast_ttf_end:\n"
    ".previous\n");
#endif
extern "C" const unsigned char bb_font_ttf[];
extern "C" const unsigned char bb_font_ttf_end[];
extern "C" const unsigned char bb_toast_ttf[];
extern "C" const unsigned char bb_toast_ttf_end[];

namespace BbOverlay {

namespace {

std::mutex imgui_mutex; // the ImGui context (present thread)
bool initialized = false;
float base_scale = 1.0f;
ImFont* toast_font = nullptr;

// The game's text dialog (ImeDialog, the character name), typed on the keyboard: drawn while it
// is open. In fullscreen the window title that showed it is not visible (issues #17, #19).
std::mutex prompt_mutex;
std::atomic<bool> prompt_active{false};
std::string prompt_title, prompt_text;

// Present rate for the FPS counter.
std::chrono::steady_clock::time_point last_present{};
float frame_ms_avg = 0.0f;


void FpsCounter() {
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const float pad = 12.0f * base_scale;
    ImGui::SetNextWindowPos(
        // ufc3: top-left corner
        ImVec2(viewport->WorkPos.x + pad, viewport->WorkPos.y + pad),
        ImGuiCond_Always, ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowBgAlpha(0.5f);
    ImGui::Begin("##fps", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                     ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav |
                     ImGuiWindowFlags_NoFocusOnAppearing);
    const auto& s = BbSettings::Get();
    ImGui::Text(BbSettings::MenuText("%.0f FPS  %.1f ms  %s", "%.0f FPS  %.1f мс  %s"),
                frame_ms_avg > 0.0f ? 1000.0f / frame_ms_avg : 0.0f, frame_ms_avg,
                s.upscaler == BbSettings::UpscalerFsr3     ? "FSR 3.1"
                : s.upscaler == BbSettings::UpscalerFsr4   ? "FSR 4"
                : s.upscaler == BbSettings::UpscalerFsr411 ? "FSR 4.1.1"
                : s.upscaler == BbSettings::UpscalerTaa    ? "TAA"
                                                           : "");
    ImGui::End();
}

void TextPrompt() {
    std::string title, text;
    {
        std::scoped_lock lock{prompt_mutex};
        title = prompt_title;
        text = prompt_text;
    }
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + viewport->WorkSize.x * 0.5f,
                                   viewport->WorkPos.y + viewport->WorkSize.y * 0.5f),
                            ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowBgAlpha(0.9f);
    ImGui::Begin("##textprompt", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                     ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav |
                     ImGuiWindowFlags_NoFocusOnAppearing);
    ImGui::TextUnformatted(title.c_str());
    ImGui::Separator();
    ImGui::Text("%s_", text.c_str());
    ImGui::Separator();
    ImGui::TextUnformatted(BbSettings::MenuText("Keyboard: type, Backspace = delete, Enter = OK, Esc = cancel",
                                                "Клавиатура: ввод, Backspace = удалить, Enter = OK, Esc = отмена"));
    ImGui::End();
}

} // namespace

void SetTextPrompt(bool active, const std::string& prompt, const std::string& text) {
    {
        std::scoped_lock lock{prompt_mutex};
        prompt_title = prompt;
        prompt_text = text;
    }
    prompt_active = active;
}

void Init(const Vulkan::Instance& instance, vk::Format format, u32 image_count) {
    std::scoped_lock lock{imgui_mutex};
    if (initialized) {
        return;
    }
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr; // window positions are not kept
    io.BackendPlatformName = "bbport";

    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 6.0f;
    style.FrameRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.Colors[ImGuiCol_WindowBg].w = 0.92f;

    ImFontConfig font_config;
    font_config.FontDataOwnedByAtlas = false;
    io.Fonts->AddFontFromMemoryTTF(const_cast<unsigned char*>(bb_font_ttf),
                                   int(bb_font_ttf_end - bb_font_ttf), 18.0f, &font_config);
    toast_font = io.Fonts->AddFontFromMemoryTTF(const_cast<unsigned char*>(bb_toast_ttf),
                                                int(bb_toast_ttf_end - bb_toast_ttf), 25.0f, &font_config);

    const vk::Instance vk_instance = instance.GetInstance();
    ImGui_ImplVulkan_LoadFunctions(
        instance.ApiVersion(),
        [](const char* name, void* user) {
            return VULKAN_HPP_DEFAULT_DISPATCHER.vkGetInstanceProcAddr(
                *static_cast<const vk::Instance*>(user), name);
        },
        const_cast<vk::Instance*>(&vk_instance));

    const VkFormat color_format = static_cast<VkFormat>(format);
    ImGui_ImplVulkan_InitInfo info{};
    info.ApiVersion = instance.ApiVersion();
    info.Instance = vk_instance;
    info.PhysicalDevice = instance.GetPhysicalDevice();
    info.Device = instance.GetDevice();
    info.QueueFamily = instance.GetGraphicsQueueFamilyIndex();
    info.Queue = instance.GetGraphicsQueue();
    info.DescriptorPoolSize = 16;
    info.MinImageCount = std::max(image_count, 2u);
    info.ImageCount = std::max(image_count, 2u);
    info.UseDynamicRendering = true;
    info.PipelineInfoMain.PipelineRenderingCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO_KHR,
        .colorAttachmentCount = 1,
        .pColorAttachmentFormats = &color_format,
    };
    if (!ImGui_ImplVulkan_Init(&info)) {
        std::printf("Overlay: ImGui Vulkan backend init failed\n");
        ImGui::DestroyContext();
        return;
    }
    initialized = true;
    std::printf("Overlay: ready\n");
}

// Trophy notifications as on the PS4: top left, the trophy's picture, "You have earned a trophy."
// and the cup with the name; one after the other.
struct TrophyToast {
    int32_t id;
    SDL_Surface* picture; // RGBA32, from the player's copy of the game; may be missing
};
static std::mutex trophy_toast_mutex;
static std::deque<TrophyToast> trophy_toasts;

static bool TrophyToastActive() {
    std::scoped_lock lk{trophy_toast_mutex};
    return !trophy_toasts.empty();
}

static void DrawCup(ImDrawList* dl, ImVec2 p, float size, ImU32 color) {
    const float u = size / 24.0f;
    const auto at = [&](float x, float y) { return ImVec2(p.x + x * u, p.y + y * u); };
    const ImVec2 bowl[] = {at(7, 3), at(17, 3), at(16.2f, 11), at(13.2f, 14.6f), at(10.8f, 14.6f), at(7.8f, 11)};
    const ImVec2 left[] = {at(7, 5), at(3, 5), at(4, 10), at(8, 11.5f)};
    const ImVec2 right[] = {at(17, 5), at(21, 5), at(20, 10), at(16, 11.5f)};
    dl->AddConvexPolyFilled(bowl, 6, color);
    dl->AddPolyline(left, 4, color, 0, 1.9f * u);
    dl->AddPolyline(right, 4, color, 0, 1.9f * u);
    dl->AddRectFilled(at(11, 14), at(13, 18), color);
    dl->AddRectFilled(at(7.5f, 18), at(16.5f, 21), color);
}

static void DrawTrophyToast(vk::Extent2D extent) {
    using clock = std::chrono::steady_clock;
    static clock::time_point begin{};
    static ImTextureData* texture = nullptr; // one for all the notifications (same size)
    static bool showing = false, has_picture = false;
    std::scoped_lock lk{trophy_toast_mutex};
    if (trophy_toasts.empty()) {
        return;
    }
    const TrophyToast toast = trophy_toasts.front();
    if (!showing) {
        showing = true;
        begin = clock::now();
        has_picture = false;
        if (SDL_Surface* pic = toast.picture; pic && pic->w == 240 && pic->h == 240) {
            if (!texture) {
                texture = IM_NEW(ImTextureData)();
                texture->Create(ImTextureFormat_RGBA32, pic->w, pic->h);
                texture->RefCount = 1;
                ImGui::RegisterUserTexture(texture);
            } else {
                texture->UpdateRect = {0, 0, u16(pic->w), u16(pic->h)};
                texture->Updates.resize(0);
                texture->Updates.push_back(texture->UpdateRect);
                texture->SetStatus(ImTextureStatus_WantUpdates);
            }
            texture->UseColors = true;
            for (int y = 0; y < pic->h; ++y) {
                std::memcpy(texture->GetPixelsAt(0, y), static_cast<u8*>(pic->pixels) + y * pic->pitch,
                            size_t(pic->w) * 4);
            }
            has_picture = true;
        }
    }
    constexpr float kIn = 0.35f, kStay = 5.0f, kOut = 0.35f;
    const float t = std::chrono::duration<float>(clock::now() - begin).count();
    if (t > kIn + kStay + kOut) {
        if (toast.picture) SDL_DestroySurface(toast.picture);
        trophy_toasts.pop_front();
        showing = false;
        return;
    }
    const float shown = std::clamp(t < kIn + kStay ? t / kIn : (kIn + kStay + kOut - t) / kOut, 0.0f, 1.0f);
    const float ease = 1.0f - (1.0f - shown) * (1.0f - shown);
    const char* env = std::getenv("BB_LANGUAGE");
    const int code = env ? std::atoi(env) : 1; // SCE_SYSTEM_PARAM_LANG
    const int lang = code == 7 || code == 17 ? 0 : code == 3 || code == 20 ? 2 : 1;
    static constexpr const char* kEarned[] = {"Você conquistou um troféu.", "You have earned a trophy.",
                                              "Has ganado un trofeo."};
    const bool known = toast.id >= 0 && toast.id < ufc4::kTrophyCount;
    const char* name = known ? ufc4::kTrophies[toast.id].name[lang] : "UFC 4";
    const char grade = known ? ufc4::kTrophies[toast.id].grade : 'B';
    const auto alpha = [&](int r, int g, int b, float a) { return IM_COL32(r, g, b, int(a * ease * 255.0f)); };
    const ImU32 cup = grade == 'P'   ? alpha(150, 190, 235, 1)
                      : grade == 'G' ? alpha(236, 190, 60, 1)
                      : grade == 'S' ? alpha(205, 212, 222, 1)
                                     : alpha(205, 127, 78, 1);
    const float sc = float(extent.height) / 1080.0f;
    ImFont* font = toast_font ? toast_font : ImGui::GetFont();
    const float line = 25.0f * sc, height = 112.0f * sc, picture = 88.0f * sc, text_x = 118.0f * sc;
    const float name_w = 40.0f * sc + font->CalcTextSizeA(line, FLT_MAX, 0.0f, name).x;
    const float earned_w = font->CalcTextSizeA(line, FLT_MAX, 0.0f, kEarned[lang]).x;
    const float width = std::max(480.0f * sc, text_x + std::max(name_w, earned_w) + 30.0f * sc);
    // Below the FPS counter, which has the corner.
    const ImVec2 a((48.0f - (1.0f - ease) * 90.0f) * sc, 54.0f * sc), b(a.x + width, a.y + height);
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    dl->AddRectFilled(a, b, alpha(16, 20, 30, 0.88f), 5.0f * sc);
    const ImVec2 pa(a.x + 12.0f * sc, a.y + 12.0f * sc), pb(pa.x + picture, pa.y + picture);
    if (has_picture) {
        dl->AddImage(texture->GetTexRef(), pa, pb, ImVec2(0, 0), ImVec2(1, 1), alpha(255, 255, 255, 1));
    } else {
        DrawCup(dl, pa, picture, cup);
    }
    dl->AddText(font, line, ImVec2(a.x + text_x, a.y + 21.0f * sc), alpha(255, 255, 255, 1), kEarned[lang]);
    DrawCup(dl, ImVec2(a.x + text_x - 2.0f * sc, a.y + 59.0f * sc), 30.0f * sc, cup);
    dl->AddText(font, line, ImVec2(a.x + text_x + 38.0f * sc, a.y + 60.0f * sc), alpha(255, 255, 255, 1), name);
}

// The first time the game runs on this computer: shaders are prepared while it loads.
static std::atomic<int> shaders_done{0}, shaders_total{0};
static std::atomic<int64_t> shaders_until{0}; ///< steady clock, ms

static int64_t NowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

void ShaderProgress(int done, int total) {
    shaders_done = done;
    shaders_total = total;
    shaders_until = NowMs() + (done == 0 ? 8000 : 2500);
}

static bool ShaderProgressActive() {
    return shaders_total > 0 && NowMs() < shaders_until;
}

static void DrawShaderProgress(vk::Extent2D extent) {
    const int total = shaders_total, done = std::min(shaders_done.load(), total);
    const float left = float(shaders_until - NowMs()) / 1000.0f;
    if (total <= 0 || left <= 0.0f) {
        return;
    }
    const float ease = std::min(left / 0.4f, 1.0f);
    const auto alpha = [&](int r, int g, int b, float a) { return IM_COL32(r, g, b, int(a * ease * 255.0f)); };
    const char* env = std::getenv("BB_LANGUAGE");
    const int code = env ? std::atoi(env) : 1; // SCE_SYSTEM_PARAM_LANG
    const int lang = code == 7 || code == 17 ? 0 : code == 3 || code == 20 ? 2 : 1;
    static constexpr const char* kTitle[] = {"Pré-compilando shaders (só na primeira vez)",
                                             "Precompiling shaders (first time only)",
                                             "Precompilando shaders (solo la primera vez)"};
    static constexpr const char* kReady[] = {"Shaders prontos", "Shaders ready", "Shaders listos"};
    char count[32];
    std::snprintf(count, sizeof(count), "%d / %d", done, total);
    const float sc = float(extent.height) / 1080.0f, line = 25.0f * sc, pad = 22.0f * sc;
    ImFont* font = toast_font ? toast_font : ImGui::GetFont();
    const float width = 640.0f * sc, height = 88.0f * sc;
    const ImVec2 a((float(extent.width) - width) * 0.5f, float(extent.height) - height - 48.0f * sc);
    const ImVec2 b(a.x + width, a.y + height);
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    dl->AddRectFilled(a, b, alpha(16, 20, 30, 0.88f), 5.0f * sc);
    dl->AddText(font, line, ImVec2(a.x + pad, a.y + 16.0f * sc), alpha(255, 255, 255, 1),
                done == total ? kReady[lang] : kTitle[lang]);
    const float w = font->CalcTextSizeA(line, FLT_MAX, 0.0f, count).x;
    dl->AddText(font, line, ImVec2(b.x - pad - w, a.y + 16.0f * sc), alpha(206, 255, 0, 1), count);
    const ImVec2 ta(a.x + pad, b.y - 26.0f * sc), tb(b.x - pad, b.y - 18.0f * sc);
    dl->AddRectFilled(ta, tb, alpha(255, 255, 255, 0.18f), 4.0f * sc);
    dl->AddRectFilled(ta, ImVec2(ta.x + (tb.x - ta.x) * float(done) / float(total), tb.y), alpha(206, 255, 0, 1), 4.0f * sc);
}

static SDL_Surface* LoadTrophyPicture(const char* trophy_file, int id) {
    const auto png = ufc4::ReadTrophyIcon(trophy_file ? trophy_file : "", id);
    if (png.empty()) return nullptr;
    SDL_Surface* raw = SDL_LoadPNG_IO(SDL_IOFromConstMem(png.data(), png.size()), true);
    if (!raw) return nullptr;
    SDL_Surface* picture = SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(raw);
    return picture;
}

// The trophy list (the game's menu, UFC4MONS): the PS4's own screen in its layout and colours.
namespace {
constexpr int kCell = 128, kColumns = 7; // the pictures share one texture
struct TrophyList {
    enum State { Closed, Opening, Open, Closing }; // Opening and Closing wait for the button to be let go
    std::atomic<int> state{Closed}, held{0};
    std::mutex mutex; // what follows is written by ShowTrophies and read by the present thread
    std::string dates[ufc4::kTrophyCount];
    bool pictured[ufc4::kTrophyCount]{};
    SDL_Surface* sheet = nullptr;
    bool fresh = false;
    // present thread
    ImTextureData* texture = nullptr;
    int selected = 0, scroll = 0, before = 0;
    float repeat = 0.0f, shown = 0.0f;
} list;
} // namespace

void ShowTrophies(const char* trophy_file, const char* const* dates, int count) {
    std::scoped_lock lk{list.mutex};
    for (int i = 0; i < ufc4::kTrophyCount; ++i) {
        std::string d = i < count && dates[i] ? dates[i] : "";
        int year, month, day, hour, minute;
        if (std::sscanf(d.c_str(), "%d-%d-%dT%d:%d", &year, &month, &day, &hour, &minute) == 5) {
            SDL_DateTime utc{year, month, day, hour, minute, 0, 0, 0, 0}, local;
            SDL_Time at;
            if (SDL_DateTimeToTime(&utc, &at) && SDL_TimeToDateTime(at, &local, true)) utc = local;
            char text[32];
            std::snprintf(text, sizeof text, "%02d/%02d/%04d  %02d:%02d", utc.day, utc.month, utc.year, utc.hour, utc.minute);
            d = text;
        }
        list.dates[i] = d;
    }
    if (!list.sheet) {
        list.sheet = SDL_CreateSurface(kCell * kColumns, kCell * ((ufc4::kTrophyCount + kColumns - 1) / kColumns), SDL_PIXELFORMAT_RGBA32);
        for (int i = 0; list.sheet && i < ufc4::kTrophyCount; ++i) {
            SDL_Surface* picture = LoadTrophyPicture(trophy_file, i);
            if (!picture) continue;
            const SDL_Rect to{i % kColumns * kCell, i / kColumns * kCell, kCell, kCell};
            SDL_SetSurfaceBlendMode(picture, SDL_BLENDMODE_NONE);
            list.pictured[i] = SDL_BlitSurfaceScaled(picture, nullptr, list.sheet, &to, SDL_SCALEMODE_LINEAR);
            SDL_DestroySurface(picture);
        }
        list.fresh = list.sheet != nullptr;
    }
    list.held = 0;
    list.state = TrophyList::Opening;
}

bool TrophiesOpen() {
    return list.state != TrophyList::Closed;
}

void TrophiesInput(int held) {
    list.held = held;
    int expected = TrophyList::Open;
    // Here and not where it is drawn: a minimised window draws nothing and must still close it.
    if (held & 16) list.state.compare_exchange_strong(expected, TrophyList::Closing);
    if (held) return;
    expected = TrophyList::Opening;
    list.state.compare_exchange_strong(expected, TrophyList::Open);
    expected = TrophyList::Closing;
    list.state.compare_exchange_strong(expected, TrophyList::Closed);
}

static ImU32 GradeColor(char grade, float a) {
    const int alpha = int(a * 255.0f);
    return grade == 'P'   ? IM_COL32(150, 190, 235, alpha)
           : grade == 'G' ? IM_COL32(236, 190, 60, alpha)
           : grade == 'S' ? IM_COL32(205, 212, 222, alpha)
                          : IM_COL32(205, 127, 78, alpha);
}

static void DrawTrophyList(vk::Extent2D extent, float seconds) {
    const int state = list.state;
    if (state == TrophyList::Closed) {
        list.shown = 0.0f;
        list.selected = list.scroll = 0;
        return;
    }
    std::scoped_lock lk{list.mutex};
    if (list.fresh) {
        list.fresh = false;
        list.texture = IM_NEW(ImTextureData)();
        list.texture->Create(ImTextureFormat_RGBA32, list.sheet->w, list.sheet->h);
        list.texture->RefCount = 1;
        list.texture->UseColors = true;
        for (int y = 0; y < list.sheet->h; ++y) {
            std::memcpy(list.texture->GetPixelsAt(0, y), static_cast<u8*>(list.sheet->pixels) + y * list.sheet->pitch,
                        size_t(list.sheet->w) * 4);
        }
        ImGui::RegisterUserTexture(list.texture);
    }
    constexpr int kVisible = 7;
    const int count = ufc4::kTrophyCount;
    const int held = state == TrophyList::Open ? list.held.load() : 0;
    const int pressed = held & ~list.before;
    list.before = held;
    list.repeat = !held || pressed ? 0.4f : list.repeat - seconds;
    const bool again = held && !pressed && list.repeat <= 0.0f;
    if (again) list.repeat = 0.07f;
    const int act = pressed | (again ? held & 15 : 0);
    list.selected = std::clamp(list.selected + (act & 2 ? 1 : 0) - (act & 1 ? 1 : 0) + (act & 8 ? kVisible : 0) -
                                   (act & 4 ? kVisible : 0), 0, count - 1);
    list.scroll = std::clamp(list.scroll, std::max(0, list.selected - kVisible + 1), std::min(list.selected, count - kVisible));
    list.shown = std::min(1.0f, list.shown + seconds / 0.2f);

    const float a = list.shown;
    const auto color = [&](int r, int g, int b, float alpha) { return IM_COL32(r, g, b, int(alpha * a * 255.0f)); };
    // A 1920x1080 page in the middle of the frame, whatever its shape.
    const float w = float(extent.width), h = float(extent.height), sc = std::min(w / 1920.0f, h / 1080.0f);
    const ImVec2 o((w - 1920.0f * sc) * 0.5f, (h - 1080.0f * sc) * 0.5f);
    const auto at = [&](float x, float y) { return ImVec2(o.x + x * sc, o.y + y * sc); };
    ImFont* font = toast_font ? toast_font : ImGui::GetFont();
    const auto text = [&](float x, float y, float size, ImU32 c, const std::string& s, float align = 0.0f) {
        const float tw = align != 0.0f ? font->CalcTextSizeA(size * sc, FLT_MAX, 0.0f, s.c_str()).x : 0.0f;
        const ImVec2 p = at(x, y);
        ImGui::GetForegroundDrawList()->AddText(font, size * sc, ImVec2(p.x - tw * align, p.y), c, s.c_str());
        return tw / sc;
    };
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const char* env = std::getenv("BB_LANGUAGE");
    const int code = env ? std::atoi(env) : 1; // SCE_SYSTEM_PARAM_LANG
    const int lang = code == 7 || code == 17 ? 0 : code == 3 || code == 20 ? 2 : 1;
    static constexpr const char* kTitle[] = {"Conquistas", "Trophies", "Trofeos"};
    static constexpr const char* kProgress[] = {"Progresso", "Progress", "Progreso"};
    static constexpr const char* kNotYet[] = {"Ainda não conquistado", "Not earned yet", "Aún no obtenido"};
    static constexpr const char* kKeys[] = {"Voltar", "Back", "Volver"};

    const ImU32 deep = color(0, 28, 74, 0.97f), blue = color(0, 78, 158, 0.97f);
    dl->AddRectFilledMultiColor(ImVec2(0, 0), ImVec2(w, h), blue, deep, deep, blue);
    int have = 0, of_grade[4] = {};
    static constexpr char kGrades[] = "PGSB";
    for (int i = 0; i < count; ++i) {
        if (list.dates[i].empty()) continue;
        ++have;
        ++of_grade[std::strchr(kGrades, ufc4::kTrophies[i].grade) - kGrades];
    }
    text(120, 52, 54, color(255, 255, 255, 1), kTitle[lang]);
    text(120, 122, 28, color(255, 255, 255, 0.75f), "EA SPORTS UFC 4");
    const int percent = have * 100 / count;
    text(900, 60, 26, color(255, 255, 255, 0.75f), kProgress[lang]);
    text(1800, 60, 26, color(255, 255, 255, 1), std::to_string(percent) + "%", 1.0f);
    dl->AddRectFilled(at(900, 100), at(1800, 110), color(255, 255, 255, 0.22f), 5 * sc);
    if (have) dl->AddRectFilled(at(900, 100), at(900 + 900.0f * have / count, 110), color(255, 255, 255, 1), 5 * sc);
    for (int g = 0; g < 4; ++g) {
        DrawCup(dl, at(900 + g * 130.0f, 124), 34 * sc, GradeColor(kGrades[g], a));
        text(944 + g * 130.0f, 126, 28, color(255, 255, 255, 1), std::to_string(of_grade[g]));
    }
    text(1800, 126, 28, color(255, 255, 255, 0.75f), std::to_string(have) + " / " + std::to_string(count), 1.0f);

    for (int v = 0; v < kVisible; ++v) {
        const int i = list.scroll + v;
        const ufc4::TrophyInfo& t = ufc4::kTrophies[i];
        const bool got = !list.dates[i].empty(), here = i == list.selected;
        const float y = 186.0f + v * 116.0f, ink = got ? 1.0f : 0.6f;
        dl->AddRectFilled(at(120, y), at(1800, y + 108), color(255, 255, 255, here ? 0.20f : 0.07f));
        if (here) dl->AddRect(at(118, y - 2), at(1802, y + 110), color(255, 255, 255, 0.9f), 0.0f, 0, 3 * sc);
        if (list.pictured[i] && list.texture) {
            const float u = float(kCell) / list.sheet->w, uv = float(kCell) / list.sheet->h;
            const ImVec2 from(i % kColumns * u, i / kColumns * uv);
            dl->AddImage(list.texture->GetTexRef(), at(130, y + 8), at(222, y + 100), from, ImVec2(from.x + u, from.y + uv),
                         color(255, 255, 255, got ? 1.0f : 0.3f));
        }
        if (!got) { // a padlock over the picture
            dl->AddCircle(at(176, y + 46), 11 * sc, color(255, 255, 255, 1), 0, 4 * sc);
            dl->AddRectFilled(at(159, y + 48), at(193, y + 74), color(255, 255, 255, 1), 3 * sc);
        }
        DrawCup(dl, at(246, y + 14), 38 * sc, GradeColor(t.grade, a * (got ? 1.0f : 0.5f)));
        text(296, y + 16, 32, color(255, 255, 255, ink), t.name[lang]);
        text(248, y + 63, 24, color(255, 255, 255, ink * 0.8f), t.desc[lang]);
        text(1776, y + 18, 22, color(255, 255, 255, ink * 0.8f), got ? list.dates[i] : kNotYet[lang], 1.0f);
    }
    const float track = kVisible * 116.0f - 8.0f, thumb = track * kVisible / count;
    const float top = 186.0f + (track - thumb) * list.scroll / float(count - kVisible);
    dl->AddRectFilled(at(1816, 186), at(1822, 186 + track), color(255, 255, 255, 0.15f), 3 * sc);
    dl->AddRectFilled(at(1816, top), at(1822, top + thumb), color(255, 255, 255, 0.9f), 3 * sc);
    const char* buttons = std::getenv("UFC4_BUTTONS");
    const bool xbox = buttons && !std::strcmp(buttons, "xbox");
    const ImVec2 key = at(136, 1034);
    dl->AddCircle(key, 15 * sc, color(255, 255, 255, 0.9f), 0, 2.5f * sc);
    if (xbox) text(136, 1021, 24, color(255, 255, 255, 1), "B", 0.5f);
    else dl->AddCircle(key, 7 * sc, color(255, 255, 255, 1), 0, 2.5f * sc);
    text(164, 1019, 26, color(255, 255, 255, 0.9f), kKeys[lang]);
}

void NotifyTrophy(int32_t trophy_id, const char* trophy_file) {
    TrophyToast toast{trophy_id, LoadTrophyPicture(trophy_file, trophy_id)};
    std::scoped_lock lk{trophy_toast_mutex};
    trophy_toasts.push_back(toast);
}

bool Visible() {
    return initialized &&
           (prompt_active || BbSettings::Get().show_fps || TrophyToastActive() || TrophiesOpen() ||
            ShaderProgressActive());
}

bool CapturesInput() {
    // The text dialog too: keys typed into it (Backspace is the touchpad) stay out of the game.
    return prompt_active;
}

void Render(vk::CommandBuffer cmdbuf, vk::ImageView view, vk::Extent2D extent) {
    // Present interval for the FPS readout (measured also while nothing is drawn).
    const auto now = std::chrono::steady_clock::now();
    const float ms = std::chrono::duration<float, std::milli>(now - last_present).count();
    last_present = now;
    if (ms > 0.0f && ms < 1000.0f) {
        frame_ms_avg = frame_ms_avg == 0.0f ? ms : frame_ms_avg * 0.95f + ms * 0.05f;
    }
    if (!Visible()) {
        return;
    }
    std::scoped_lock lock{imgui_mutex};
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(float(extent.width), float(extent.height));
    io.DeltaTime = ms > 0.0f && ms < 1000.0f ? ms / 1000.0f : 1.0f / 60.0f;
    // UI scale follows the display height (1080p = 1).
    const float scale = std::max(float(extent.height) / 1080.0f, 0.75f);
    if (std::abs(scale - base_scale) > 0.01f) {
        ImGuiStyle& style = ImGui::GetStyle();
        style.ScaleAllSizes(scale / base_scale);
        style.FontScaleMain = scale;
        base_scale = scale;
    }

    ImGui_ImplVulkan_NewFrame();
    ImGui::NewFrame();
    if (BbSettings::Get().show_fps) {
        FpsCounter();
    }
    if (prompt_active) {
        TextPrompt();
    }
    DrawTrophyList(extent, io.DeltaTime);
    DrawTrophyToast(extent);
    DrawShaderProgress(extent);
    ImGui::Render();

    const vk::RenderingAttachmentInfo attachment{
        .imageView = view,
        .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .loadOp = vk::AttachmentLoadOp::eLoad,
        .storeOp = vk::AttachmentStoreOp::eStore,
    };
    cmdbuf.beginRendering(vk::RenderingInfo{
        .renderArea = {{0, 0}, extent},
        .layerCount = 1,
        .colorAttachmentCount = 1,
        .pColorAttachments = &attachment,
    });
    {
        // Font atlas uploads submit to the graphics queue themselves.
        std::scoped_lock submit_lock{Vulkan::Scheduler::submit_mutex};
        ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), cmdbuf);
    }
    cmdbuf.endRendering();
}

} // namespace BbOverlay
