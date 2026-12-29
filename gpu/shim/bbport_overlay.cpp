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

void NotifyTrophy(int32_t trophy_id, const char* trophy_file) {
    TrophyToast toast{trophy_id, nullptr};
    const auto png = ufc4::ReadTrophyIcon(trophy_file ? trophy_file : "", trophy_id);
    if (!png.empty()) {
        if (SDL_Surface* raw = SDL_LoadPNG_IO(SDL_IOFromConstMem(png.data(), png.size()), true)) {
            toast.picture = SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGBA32);
            SDL_DestroySurface(raw);
        }
    }
    std::scoped_lock lk{trophy_toast_mutex};
    trophy_toasts.push_back(toast);
}

bool Visible() {
    return initialized &&
           (prompt_active || BbSettings::Get().show_fps || TrophyToastActive());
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
    DrawTrophyToast(extent);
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
