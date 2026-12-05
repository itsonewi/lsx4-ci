// SPDX-License-Identifier: GPL-2.0-or-later
// Small publication cadence used by the natural-boundary submit path. The
// private build tuned this to 128 scheduler ticks; keep the same cadence.
#pragma once
#include <cstdint>

class NaturalBoundarySubmitBudget {
public:
    bool Observe(std::uint64_t tick, bool rendering, bool pending) {
        if (!rendering || !pending) {
            return false;
        }
        if (!started_) {
            started_ = true;
            last_ = tick;
            return false;
        }
        if (tick < last_) {
            last_ = tick;
        }
        return tick - last_ >= kCadence;
    }
    void Published(std::uint64_t tick) {
        last_ = tick;
    }

private:
    static constexpr std::uint64_t kCadence = 128;
    bool started_{false};
    std::uint64_t last_{0};
};
