/* Copyright (C) 2026 EzHEN */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define EZ_X64_ABSOLUTE_JUMP_SIZE 14u
#define EZ_X64_ATOMIC_PATCH_SIZE 16u

struct ez_x64_atomic_patch {
  uint8_t expected[EZ_X64_ATOMIC_PATCH_SIZE];
  uint8_t desired[EZ_X64_ATOMIC_PATCH_SIZE];
};

/*
 * Build an aligned 16-byte compare/exchange image for:
 *   jmp qword ptr [rip+0]; dq destination
 * Bytes 14..15 are preserved from the original function.
 */
bool ez_x64_build_atomic_patch(
    uintptr_t target_address,
    const uint8_t current[EZ_X64_ATOMIC_PATCH_SIZE],
    uintptr_t destination,
    struct ez_x64_atomic_patch *patch);

/*
 * Build the inverse 16-byte compare/exchange image that atomically restores
 * `installed->expected` only if `installed->desired` is still present.
 */
bool ez_x64_build_restore_patch(
    uintptr_t target_address,
    const struct ez_x64_atomic_patch *installed,
    struct ez_x64_atomic_patch *restore);

#ifdef __cplusplus
}
#endif
