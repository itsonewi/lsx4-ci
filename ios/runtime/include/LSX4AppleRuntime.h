// SPDX-FileCopyrightText: Copyright 2024-2026 LSX4 Project
// SPDX-License-Identifier: GPL-2.0-or-later
//
// LSX4AppleRuntime — the iOS-facing C surface of the LSX4 runtime.
//
// Every symbol declared here exists in the shipped iOS build (128.9954) and was
// recovered from its symbol table; the names are exact. Where the shipped
// binary exposes the entry point only as a C function (no mangled signature to
// read), the parameter and return types below are the documented contract this
// implementation provides, marked [inferred] in the comments.
//
// The engine behind this surface (Funnel ARM renderer) is not part of the
// public tree, so this library currently provides the ABI plus the state
// machine around it: surface attachment, the JIT pool handshake the on-device
// helper performs, signal bookkeeping, text input sessions, controller state
// and memory-pressure accounting. Linking the real renderer replaces the
// internals without changing these symbols.

#ifndef LSX4_APPLE_RUNTIME_H
#define LSX4_APPLE_RUNTIME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LSX4_APPLE_RUNTIME_ABI_VERSION 2
#define LSX4_APPLE_JIT_PAGE_SIZE (16u * 1024u)
#define LSX4_APPLE_JIT_MAX_POOL (4u * 1024u * 1024u)

// ---------------------------------------------------------------------------
// Presentation
// ---------------------------------------------------------------------------

// Attaches a CAMetalLayer to the runtime. metal_layer is a CFTypeRef/pointer
// owned by the caller; the runtime only retains the address.
int32_t lsx4_apple_ps5_attach_metal_layer(void* metal_layer, uint32_t width,
                                          uint32_t height);

// Attaches a presentation surface on the executor side (same layer).
int32_t executor_lsx4_runtime_attach_metal_surface(void* metal_layer,
                                                   uint32_t width,
                                                   uint32_t height);

// ---------------------------------------------------------------------------
// JIT pool handshake — mirrors the on-device helper protocol
// (lsx4-local-jit.js): the pool base must be 16 KiB aligned, the size must be
// a non-zero multiple of 16 KiB and must not exceed 4 MiB.
// ---------------------------------------------------------------------------

int32_t lsx4_apple_ps5_prepare_jit_pool(void* base, uint64_t size);
int32_t lsx4_apple_ps5_finish_jit_setup(uint64_t prepared_bytes, int32_t detached);
int32_t lsx4_apple_ps5_install_signal_bridge(void);

// Returns 1 once the pool handshake completed and the signal bridge is
// installed, 0 otherwise.
int32_t lsx4_apple_ps5_launch_ready(void);

// Fills a short JSON execution report; writes at most out_size-1 bytes and
// always NUL-terminates. Returns the number of bytes written, or -1.
int32_t lsx4_apple_ps5_execution_probe(char* out, uint64_t out_size);

// Address of the most recent guest fault observed by the signal bridge.
uint64_t lsx4_apple_ps5_last_fault_address(void);

// ---------------------------------------------------------------------------
// Memory pressure
// ---------------------------------------------------------------------------

// level: 0 normal, 1 warning, 2 critical. Returns 1 when the runtime released
// cached resources, 0 when there was nothing to release.
int32_t lsx4_apple_consume_memory_pressure(int32_t level);

// ---------------------------------------------------------------------------
// Guest signals
// ---------------------------------------------------------------------------

int32_t executor_lsx4_apple_note_guest_signal(int32_t signal_number,
                                              uint64_t address);
int32_t executor_lsx4_apple_note_unhandled_signal(int32_t signal_number,
                                                 uint64_t address);

// ---------------------------------------------------------------------------
// Input: controller and text sessions
// ---------------------------------------------------------------------------

int32_t executor_lsx4_apple_set_pad_button(uint32_t button, int32_t pressed);

// Opens a text session and returns its id (>0), or -1 when one is open.
int32_t executor_lsx4_apple_text_session(void);
// event: 1 begin, 2 change, 3 end. Returns 0 on success.
int32_t executor_lsx4_apple_text_session_event(int32_t event);
int32_t executor_lsx4_apple_text_commit(const char* utf8);
int32_t executor_lsx4_apple_text_submit(void);
int32_t executor_lsx4_apple_text_cancel(void);
int32_t executor_lsx4_apple_text_backspace(void);

// ---------------------------------------------------------------------------
// Introspection (LSX4 additions, not part of the shipped ABI)
// ---------------------------------------------------------------------------

uint32_t lsx4_apple_runtime_abi_version(void);
// Writes a human-readable JSON status line; returns bytes written or -1.
int32_t lsx4_apple_runtime_describe(char* out, uint64_t out_size);

#ifdef __cplusplus
}
#endif

#endif // LSX4_APPLE_RUNTIME_H
