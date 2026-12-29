// SPDX-License-Identifier: GPL-2.0-or-later
// ufc4mons: the game's 4x multisampled images created with fewer samples on the host (the
// "antialiasing" setting: MSAA 2x, or one sample for SMAA, FXAA and no anti-aliasing). Guest sizes,
// addresses and tiling keep the game's own count (GuestNumSamples); shaders that fetch samples by
// index wrap to the count the image has (EmitImageRead). Idea from SpartanPort's SPARTAN_NO_MSAA.
#pragma once

#include <algorithm>
#include <atomic>

namespace AmdGpu {

/// Most samples a guest multisampled image gets. Set once, before the device is created.
inline std::atomic<unsigned> max_host_samples{16};

inline unsigned HostSamples(unsigned guest_samples) {
    return std::min(guest_samples, max_host_samples.load(std::memory_order_relaxed));
}

/// Guest multisampled images are plain 2D images, for the host and for the shaders.
inline bool NoMsaa() {
    return max_host_samples.load(std::memory_order_relaxed) == 1;
}

} // namespace AmdGpu
