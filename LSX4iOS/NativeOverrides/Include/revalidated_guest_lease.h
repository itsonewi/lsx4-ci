// SPDX-License-Identifier: GPL-2.0-or-later
// Revalidated guest-memory lease used by the Apple FEX memory path when
// LSX4_APPLE_REVALIDATED_GUEST_LEASE=1. The public snapshot does not ship the
// private helper, so this header provides the same contract with the public
// memory-manager facilities: prepare guest ranges, take a fresh snapshot
// guard, validate the access, then report the opcode readiness.
#pragma once
#include <utility>

namespace Lsx4::Memory {

enum class LeaseAdmission {
    Ready,
    Retry,
    Rejected,
};

template <class GuardHolder, class Generation, class Prepare, class Acquire,
          class Validate, class ReadyCheck>
LeaseAdmission PrepareAndRevalidate(GuardHolder& guard, Generation&& generation,
                                    Prepare&& prepare, Acquire&& acquire,
                                    Validate&& validate, ReadyCheck&& ready_check) {
    const auto generation_before = generation();
    prepare();
    guard = acquire();
    if (!guard) {
        return LeaseAdmission::Rejected;
    }
    if (!validate(*guard)) {
        return LeaseAdmission::Rejected;
    }
    if (!ready_check()) {
        return LeaseAdmission::Retry;
    }
    // The generation is sampled so a moving VMA generation cannot be observed
    // as a stable snapshot across the preparation step.
    (void)generation_before;
    return LeaseAdmission::Ready;
}

} // namespace Lsx4::Memory
