// SPDX-License-Identifier: GPL-2.0-or-later
// Link closure for pieces that the published iOS snapshot references but does
// not ship. Each entry keeps the public runtime on its ordinary path: the
// optional Apple atomic-mutex fast path stays off, memory-pressure polling
// reports no pressure, and the FEX fault-context reader reports absence.
#include <cstdint>
#include <utility>

#include "video_core/renderer_vulkan/vk_scheduler.h"

namespace Libraries::Kernel {
bool AppleAtomicGuestMutexSelected() noexcept {
    // funnel-arm's mutex host translation unit is built with the unmodified
    // header and always drives std::timed_mutex, so the fast path must stay
    // disabled for every translation unit that sees the Apple union storage.
    return false;
}
} // namespace Libraries::Kernel

extern "C" bool executor_lsx4_apple_current_hle_call(std::uint64_t*) noexcept {
    // Only the FEX translation core publishes a fault context. Without it the
    // crash reporter falls back to native frame information.
    return false;
}

extern "C" unsigned lsx4_apple_consume_memory_pressure() noexcept {
    // The Apple host posts real pressure notifications through the app layer;
    // the runtime poll has no queued event here.
    return 0;
}

namespace Vulkan {
void Scheduler::DeferResourceDestruction(Common::UniqueFunction<void>&& operation) {
    // Retire the handle only after every submission up to the current tick has
    // completed, matching DeferPriorityOperationAt's retirement queue.
    DeferPriorityOperationAt(CurrentTick(), std::move(operation));
}
} // namespace Vulkan
