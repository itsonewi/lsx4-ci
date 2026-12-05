// SPDX-License-Identifier: GPL-2.0-or-later
// Private shader-storage cache from the shipped build. Published sources use
// the ordinary pipeline cache, so every persistence/fast-tier request is off.
#pragma once

namespace ClaudeShaderStorage {
inline bool Persist() {
    return false;
}
inline bool FastTier() {
    return false;
}
inline bool PipelineCache() {
    return false;
}
} // namespace ClaudeShaderStorage
