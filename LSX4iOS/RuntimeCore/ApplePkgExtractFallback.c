// SPDX-License-Identifier: GPL-2.0-or-later
// The retail PKG/PFS extractor used by the shipped app is not part of the
// public source snapshot. Extracted-folder import works without it; report a
// clear error for PKG input instead of pretending to install a title.
#include <stdint.h>
#include <stdio.h>

typedef int32_t (*lsx4_pkg_callback)(void*, int32_t, uint64_t, uint64_t, uint64_t, uint64_t);

int32_t lsx4_pkg_extract_v1(const char* input, const char* output, uint64_t budget,
                            lsx4_pkg_callback callback, void* context,
                            char* error, int capacity) {
    (void)input;
    (void)output;
    (void)budget;
    (void)callback;
    (void)context;
    if (error && capacity > 0) {
        snprintf(error, (size_t)capacity,
                 "PKG extraction is not available in this build; import an extracted folder.");
    }
    return -1;
}
