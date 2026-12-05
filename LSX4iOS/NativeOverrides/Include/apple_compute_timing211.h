// SPDX-License-Identifier: GPL-2.0-or-later
// Optional Apple compute timing instrumentation from the private snapshot.
// Published builds only expose the no-op entry points.
#pragma once
#include <cstdint>

namespace AppleComputeTiming {
template <class... Args>
inline std::uint32_t Begin(Args&&...) {
    return 0;
}
template <class Cmd>
inline void End(const Cmd&, std::uint32_t) {}
} // namespace AppleComputeTiming
