// SPDX-License-Identifier: GPL-2.0-or-later
// The public iOS snapshot references a set of private Apple shader
// optimisation helpers that were not published. This override keeps the
// runtime buildable and disables those optional passes; the standard Funnel
// shader path remains active.
#pragma once
#include <cstdint>
#include <vector>

namespace PortableComputeSplit {
inline bool GridEligible(std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) {
    return false;
}
template <class Spv>
inline std::vector<std::uint32_t> Rewrite(const Spv&) {
    return {};
}
} // namespace PortableComputeSplit

namespace AppleComputeSplit {
struct State {
    bool direct{false};
    std::uint32_t factor{1};
    struct Admission {};
    std::vector<Admission> admissions;
};
inline State state;

inline bool Selected() {
    return false;
}
struct BridgeScope {
    BridgeScope(std::uint32_t, std::uint32_t, std::uint32_t) {}
};
inline void NewCache() {
    state.admissions.clear();
}
template <class Code, class Spv>
inline void Admit(std::uint64_t, const Code&, const Spv&) {}
template <class Code>
inline bool Admitted(std::uint64_t, const Code&) {
    return false;
}
} // namespace AppleComputeSplit
