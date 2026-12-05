// SPDX-License-Identifier: GPL-2.0-or-later
// Declarations for the compute-split bridge. The definitions live with the
// pipeline cache translation unit; the public snapshot only ships the callers.
#pragma once
#include "apple_compute_split213.h"

namespace AppleComputeSplit {
bool BridgeSelected();
std::uint32_t DirectFactor();
} // namespace AppleComputeSplit
