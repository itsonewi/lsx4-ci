// SPDX-License-Identifier: GPL-2.0-or-later
// Private SPIR-V post-pass from the shipped build. Disabled in published
// sources: the standard Funnel shader compilation path is used instead.
#pragma once
#include <cstdint>

namespace AppleSpirvOptimizer217 {
inline int Mode() {
    return 0;
}
inline bool Selected() {
    return false;
}
template <class Spv>
inline void Apply(Spv&, std::uint64_t, unsigned, const char*) {}
inline void MarkFullIR(std::uint64_t, unsigned) {}
} // namespace AppleSpirvOptimizer217
