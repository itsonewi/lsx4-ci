// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <cstddef>

namespace Lsx4::Apple {
// Applies an initial (load-time) patch to guest memory while the image pages
// may still be mapped read-only or executable. The original page protection is
// restored before returning.
bool WriteInitialGuestPatch(void* address, const void* bytes, std::size_t size);
} // namespace Lsx4::Apple
