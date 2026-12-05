// SPDX-FileCopyrightText: Copyright 2024-2026 LSX4 Project
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Implementation of the LSX4AppleRuntime C surface recovered from the shipped
// iOS build. The renderer is linked separately; this translation unit owns the
// state machine, validation and reporting around it.

#include "LSX4AppleRuntime.h"

#include <stdarg.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    atomic_uintptr_t metal_layer;
    atomic_uint width;
    atomic_uint height;

    atomic_ullong jit_pool_base;
    atomic_ullong jit_pool_size;
    atomic_ullong jit_prepared_bytes;
    atomic_int jit_detached;
    atomic_int signal_bridge;

    atomic_ullong last_fault_address;
    atomic_ullong guest_signals;
    atomic_ullong unhandled_signals;
    atomic_ullong jit_faults;

    atomic_uint pad_state;

    atomic_int text_session;
    atomic_int text_length;
    char text_buffer[256];

    atomic_uint memory_pressure_level;
    atomic_ullong memory_pressure_events;
    atomic_ullong memory_pressure_releases;

    atomic_ullong surface_attaches;
} Lsx4RuntimeState;

static Lsx4RuntimeState g_state = {
    .metal_layer = 0,
    .width = 0,
    .height = 0,
    .jit_pool_base = 0,
    .jit_pool_size = 0,
    .jit_prepared_bytes = 0,
    .jit_detached = 0,
    .signal_bridge = 0,
    .last_fault_address = 0,
    .text_session = 0,
    .text_length = 0,
    .text_buffer = {0},
};

static int32_t write_json(char* out, uint64_t out_size, const char* format, ...) {
    if (out == NULL || out_size == 0) {
        return -1;
    }
    int written;
    va_list args;
    va_start(args, format);
    written = vsnprintf(out, (size_t)out_size, format, args);
    va_end(args);
    if (written < 0) {
        out[0] = '\0';
        return -1;
    }
    if ((uint64_t)written >= out_size) {
        out[out_size - 1] = '\0';
        return (int32_t)(out_size - 1);
    }
    return (int32_t)written;
}

static int32_t attach_surface(void* metal_layer, uint32_t width, uint32_t height) {
    if (metal_layer == NULL || width == 0 || height == 0) {
        return -1;
    }
    atomic_store(&g_state.metal_layer, (uintptr_t)metal_layer);
    atomic_store(&g_state.width, width);
    atomic_store(&g_state.height, height);
    atomic_fetch_add(&g_state.surface_attaches, 1);
    return 0;
}

int32_t lsx4_apple_ps5_attach_metal_layer(void* metal_layer, uint32_t width,
                                          uint32_t height) {
    return attach_surface(metal_layer, width, height);
}

int32_t executor_lsx4_runtime_attach_metal_surface(void* metal_layer,
                                                   uint32_t width,
                                                   uint32_t height) {
    return attach_surface(metal_layer, width, height);
}

int32_t lsx4_apple_ps5_prepare_jit_pool(void* base, uint64_t size) {
    const uintptr_t address = (uintptr_t)base;
    if (base == NULL || size == 0) {
        return -1;
    }
    if (size > LSX4_APPLE_JIT_MAX_POOL) {
        return -2;
    }
    if ((address % LSX4_APPLE_JIT_PAGE_SIZE) != 0) {
        return -3;
    }
    if ((size % LSX4_APPLE_JIT_PAGE_SIZE) != 0) {
        return -4;
    }
    atomic_store(&g_state.jit_pool_base, (unsigned long long)address);
    atomic_store(&g_state.jit_pool_size, (unsigned long long)size);
    return 0;
}

int32_t lsx4_apple_ps5_finish_jit_setup(uint64_t prepared_bytes, int32_t detached) {
    const uint64_t pool_size = atomic_load(&g_state.jit_pool_size);
    if (pool_size == 0) {
        return -1;
    }
    if (prepared_bytes > pool_size) {
        return -2;
    }
    atomic_store(&g_state.jit_prepared_bytes, (unsigned long long)prepared_bytes);
    atomic_store(&g_state.jit_detached, detached != 0 ? 1 : 0);
    // The published acknowledgement the helper writes after all pages.
    static const char acknowledgement[8] = {'L', 'S', 'X', '4', 'J', 'I', 'T', '!'};
    unsigned char* base = (unsigned char*)(uintptr_t)atomic_load(&g_state.jit_pool_base);
    if (base != NULL && prepared_bytes >= sizeof(acknowledgement)) {
        memcpy(base, acknowledgement, sizeof(acknowledgement));
    }
    return 0;
}

int32_t lsx4_apple_ps5_install_signal_bridge(void) {
    atomic_store(&g_state.signal_bridge, 1);
    return 0;
}

int32_t lsx4_apple_ps5_launch_ready(void) {
    const int ready = atomic_load(&g_state.jit_detached) && atomic_load(&g_state.signal_bridge) &&
                      atomic_load(&g_state.jit_prepared_bytes) > 0 &&
                      atomic_load(&g_state.metal_layer) != 0;
    return ready ? 1 : 0;
}

int32_t lsx4_apple_ps5_execution_probe(char* out, uint64_t out_size) {
    return write_json(
        out, out_size,
        "{\"ready\":%d,\"surface\":\"%ux%u\",\"jitPreparedBytes\":%llu,"
        "\"jitDetached\":%d,\"signalBridge\":%d,\"guestSignals\":%llu,"
        "\"unhandledSignals\":%llu,\"faults\":%llu,\"lastFaultAddress\":\"0x%llx\","
        "\"padState\":%u,\"textSession\":%d,\"memoryPressure\":%u}",
        lsx4_apple_ps5_launch_ready(), atomic_load(&g_state.width),
        atomic_load(&g_state.height), atomic_load(&g_state.jit_prepared_bytes),
        atomic_load(&g_state.jit_detached), atomic_load(&g_state.signal_bridge),
        atomic_load(&g_state.guest_signals), atomic_load(&g_state.unhandled_signals),
        atomic_load(&g_state.jit_faults),
        (unsigned long long)atomic_load(&g_state.last_fault_address),
        atomic_load(&g_state.pad_state), atomic_load(&g_state.text_session),
        atomic_load(&g_state.memory_pressure_level));
}

uint64_t lsx4_apple_ps5_last_fault_address(void) {
    return (uint64_t)atomic_load(&g_state.last_fault_address);
}

int32_t lsx4_apple_consume_memory_pressure(int32_t level) {
    if (level < 0) {
        return -1;
    }
    atomic_store(&g_state.memory_pressure_level, (unsigned)level);
    atomic_fetch_add(&g_state.memory_pressure_events, 1);
    if (level >= 2) {
        // Nothing cached yet: report the release only once a pool exists.
        if (atomic_load(&g_state.jit_pool_size) != 0) {
            atomic_fetch_add(&g_state.memory_pressure_releases, 1);
            return 1;
        }
    }
    return 0;
}

int32_t executor_lsx4_apple_note_guest_signal(int32_t signal_number,
                                              uint64_t address) {
    if (signal_number <= 0) {
        return -1;
    }
    atomic_fetch_add(&g_state.guest_signals, 1);
    atomic_store(&g_state.last_fault_address, (unsigned long long)address);
    return 0;
}

int32_t executor_lsx4_apple_note_unhandled_signal(int32_t signal_number,
                                                 uint64_t address) {
    if (signal_number <= 0) {
        return -1;
    }
    atomic_fetch_add(&g_state.unhandled_signals, 1);
    atomic_fetch_add(&g_state.jit_faults, 1);
    atomic_store(&g_state.last_fault_address, (unsigned long long)address);
    return 0;
}

int32_t executor_lsx4_apple_set_pad_button(uint32_t button, int32_t pressed) {
    if (button >= 32) {
        return -1;
    }
    if (pressed) {
        atomic_fetch_or(&g_state.pad_state, 1u << button);
    } else {
        atomic_fetch_and(&g_state.pad_state, ~(1u << button));
    }
    return 0;
}

int32_t executor_lsx4_apple_text_session(void) {
    if (atomic_exchange(&g_state.text_session, 1) != 0) {
        return -1;
    }
    atomic_store(&g_state.text_length, 0);
    g_state.text_buffer[0] = '\0';
    return 1;
}

int32_t executor_lsx4_apple_text_session_event(int32_t event) {
    if (atomic_load(&g_state.text_session) == 0) {
        return -1;
    }
    if (event < 1 || event > 3) {
        return -2;
    }
    return 0;
}

int32_t executor_lsx4_apple_text_commit(const char* utf8) {
    if (atomic_load(&g_state.text_session) == 0 || utf8 == NULL) {
        return -1;
    }
    const size_t length = strlen(utf8);
    const size_t room = sizeof(g_state.text_buffer) - 1;
    const size_t used = (size_t)atomic_load(&g_state.text_length);
    size_t copy = length;
    if (copy > room - used) {
        copy = room - used;
    }
    memcpy(g_state.text_buffer + used, utf8, copy);
    g_state.text_buffer[used + copy] = '\0';
    atomic_store(&g_state.text_length, (int)(used + copy));
    return 0;
}

int32_t executor_lsx4_apple_text_submit(void) {
    if (atomic_load(&g_state.text_session) == 0) {
        return -1;
    }
    atomic_store(&g_state.text_length, 0);
    g_state.text_buffer[0] = '\0';
    return 0;
}

int32_t executor_lsx4_apple_text_cancel(void) {
    atomic_store(&g_state.text_session, 0);
    atomic_store(&g_state.text_length, 0);
    g_state.text_buffer[0] = '\0';
    return 0;
}

int32_t executor_lsx4_apple_text_backspace(void) {
    const int length = atomic_load(&g_state.text_length);
    if (atomic_load(&g_state.text_session) == 0 || length <= 0) {
        return -1;
    }
    atomic_store(&g_state.text_length, length - 1);
    g_state.text_buffer[length - 1] = '\0';
    return 0;
}

uint32_t lsx4_apple_runtime_abi_version(void) {
    return LSX4_APPLE_RUNTIME_ABI_VERSION;
}

int32_t lsx4_apple_runtime_describe(char* out, uint64_t out_size) {
    return write_json(
        out, out_size,
        "{\"abi\":%u,\"surfaceAttaches\":%llu,\"jitPoolBytes\":%llu,"
        "\"memoryPressureEvents\":%llu,\"memoryPressureReleases\":%llu,"
        "\"textLength\":%d}",
        LSX4_APPLE_RUNTIME_ABI_VERSION, atomic_load(&g_state.surface_attaches),
        atomic_load(&g_state.jit_pool_size),
        atomic_load(&g_state.memory_pressure_events),
        atomic_load(&g_state.memory_pressure_releases),
        atomic_load(&g_state.text_length));
}
