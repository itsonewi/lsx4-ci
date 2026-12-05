// SPDX-License-Identifier: GPL-2.0-or-later
#include "common/apple_guest_patch_write.h"

#include <cerrno>
#include <cstdint>
#include <cstring>
#include <libkern/OSCacheControl.h>
#include <mach/mach.h>
#include <mach/vm_region.h>
#include <pthread.h>
#include <sys/mman.h>
#include <unistd.h>

#if defined(__aarch64__) && defined(__APPLE__)
#include <TargetConditionals.h>
#endif

namespace {

constexpr std::size_t kMaxRegions = 16;

struct Region {
    std::uintptr_t begin{};
    std::size_t bytes{};
    int protection{};
};

int PosixProtection(vm_prot_t protection) {
    int result = 0;
    if (protection & VM_PROT_READ) result |= PROT_READ;
    if (protection & VM_PROT_WRITE) result |= PROT_WRITE;
    if (protection & VM_PROT_EXECUTE) result |= PROT_EXEC;
    return result;
}

bool QueryRegion(std::uintptr_t address, Region& region) {
    vm_address_t cursor = static_cast<vm_address_t>(address);
    vm_size_t size = 0;
    vm_region_basic_info_data_64_t info{};
    mach_msg_type_number_t count = VM_REGION_BASIC_INFO_COUNT_64;
    mach_port_t object = MACH_PORT_NULL;
    const kern_return_t result = vm_region_64(
        mach_task_self(), &cursor, &size, VM_REGION_BASIC_INFO_64,
        reinterpret_cast<vm_region_info_t>(&info), &count, &object);
    if (object != MACH_PORT_NULL) {
        mach_port_deallocate(mach_task_self(), object);
    }
    if (result != KERN_SUCCESS || size == 0) {
        return false;
    }
    region.begin = static_cast<std::uintptr_t>(cursor);
    region.bytes = static_cast<std::size_t>(size);
    region.protection = PosixProtection(info.protection);
    return true;
}

} // namespace

namespace Lsx4::Apple {

bool WriteInitialGuestPatch(void* address, const void* bytes, std::size_t size) {
    if (!address || !bytes || size == 0) {
        return false;
    }
    const std::uintptr_t begin = reinterpret_cast<std::uintptr_t>(address);
    if (begin + size < begin) {
        return false;
    }
    const std::size_t page = static_cast<std::size_t>(getpagesize());
    const std::uintptr_t first = begin & ~(static_cast<std::uintptr_t>(page) - 1);
    const std::uintptr_t last =
        (begin + size + page - 1) & ~(static_cast<std::uintptr_t>(page) - 1);

    Region regions[kMaxRegions];
    std::size_t count = 0;
    for (std::uintptr_t cursor = first; cursor < last;) {
        Region region;
        if (!QueryRegion(cursor, region) || region.begin + region.bytes <= cursor) {
            return false;
        }
        if (count == kMaxRegions) {
            return false;
        }
        regions[count++] = region;
        const std::uintptr_t end = region.begin + region.bytes;
        cursor = end < last ? end : last;
    }

    bool changed = false;
    for (std::size_t index = 0; index < count; ++index) {
        Region& region = regions[index];
        if (region.protection & PROT_WRITE) {
            continue;
        }
        int target = region.protection | PROT_READ | PROT_WRITE;
        if (mprotect(reinterpret_cast<void*>(region.begin), region.bytes, target) != 0) {
            // Executable pages cannot always be remapped writable and executable
            // at once. Dropping execute permission for the copy is sufficient:
            // no guest thread runs while the initial image is being patched.
            target = PROT_READ | PROT_WRITE;
            if (mprotect(reinterpret_cast<void*>(region.begin), region.bytes, target) != 0) {
                return false;
            }
        }
        changed = true;
    }
    (void)changed;

    std::memcpy(address, bytes, size);
    sys_dcache_flush(address, size);
#if defined(__aarch64__) && defined(__APPLE__)
    sys_icache_invalidate(address, size);
#endif

    bool restored = true;
    for (std::size_t index = 0; index < count; ++index) {
        const Region& region = regions[index];
        int protection = region.protection;
        if (protection == 0) {
            protection = PROT_READ;
        }
        if (mprotect(reinterpret_cast<void*>(region.begin), region.bytes, protection) != 0) {
            if (!(protection & PROT_EXEC) ||
                mprotect(reinterpret_cast<void*>(region.begin), region.bytes,
                         PROT_READ | PROT_EXEC) != 0) {
                restored = false;
            }
        }
    }
    // The write itself succeeded; a failed protection restore is reported to
    // the caller so it can abort the load instead of executing tainted pages.
    return restored;
}

} // namespace Lsx4::Apple
