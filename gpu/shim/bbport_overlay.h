// SPDX-License-Identifier: GPL-2.0-or-later
// ufc4mons: what the runtime itself draws over the game's frame, into the swapchain image: the FPS
// counter, the game's text dialog and the local trophy toast. There is no settings menu here (the
// settings belong in the launcher and in the game's own menu).

#pragma once

#include <string>
#include "common/types.h"
#include "video_core/renderer_vulkan/vk_common.h"

namespace Vulkan {
class Instance;
}

namespace BbOverlay {

/// Present thread, once: the ImGui context and its Vulkan backend.
void Init(const Vulkan::Instance& instance, vk::Format format, u32 image_count);

/// Whether anything is drawn this frame .
bool Visible();

/// Present thread: draws into `view` (layout ColorAttachmentOptimal).
void Render(vk::CommandBuffer cmdbuf, vk::ImageView view, vk::Extent2D extent);

/// The text dialog is open: the game's input is held neutral.
bool CapturesInput();
/// Window thread: the game's text dialog (ImeDialog) state, drawn as a box over the frame.
void SetTextPrompt(bool active, const std::string& prompt, const std::string& text);

/// Any thread: queues a 3.5 s non-intrusive local trophy unlock toast (zero input capture).
void NotifyTrophy(int32_t trophy_id, const char* trophy_file);

/// Any thread: shaders prepared ahead so far, of all there are. The bar shows while the numbers move.
void ShaderProgress(int done, int total);

/// The trophy list, as on the PS4, over the whole frame until Circle closes it (bbgpu.h).
void ShowTrophies(const char* trophy_file, const char* const* dates, int count);
bool TrophiesOpen();
void TrophiesInput(int held);

} // namespace BbOverlay
