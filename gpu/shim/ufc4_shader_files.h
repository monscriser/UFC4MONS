// SPDX-License-Identifier: GPL-2.0-or-later
// ufc4mons: the shaders in the player's own copy of the game, read without running it.
#pragma once

#include <filesystem>
#include <functional>
#include <span>
#include "common/types.h"

namespace Ufc4 {

/// Hands `use` each file of `game` that has shaders, whole and decompressed: eboot.bin and the .rsf
/// files in databigs/*.big. How many there were; a damaged file is left out.
u32 ForEachShaderFile(const std::filesystem::path& game, const std::function<void(std::span<const u8>)>& use);

} // namespace Ufc4
