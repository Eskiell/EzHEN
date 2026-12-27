/* Copyright (C) 2026 EzHEN */

#include <ez/hotpatch.h>

#include <cstring>

bool ez_x64_build_atomic_patch(
    uintptr_t target_address,
    const uint8_t current[EZ_X64_ATOMIC_PATCH_SIZE],
    uintptr_t destination,
    struct ez_x64_atomic_patch *patch) {
  if (!current || !destination || !patch ||
      (target_address % EZ_X64_ATOMIC_PATCH_SIZE) != 0) {
    return false;
  }

  std::memcpy(patch->expected, current, EZ_X64_ATOMIC_PATCH_SIZE);
  std::memcpy(patch->desired, current, EZ_X64_ATOMIC_PATCH_SIZE);

  static constexpr uint8_t prefix[] = {0xff, 0x25, 0, 0, 0, 0};
  std::memcpy(patch->desired, prefix, sizeof(prefix));
  const uint64_t hook_address = destination;
  std::memcpy(patch->desired + sizeof(prefix), &hook_address,
              sizeof(hook_address));
  return true;
}

bool ez_x64_build_restore_patch(
    uintptr_t target_address,
    const struct ez_x64_atomic_patch *installed,
    struct ez_x64_atomic_patch *restore) {
  if (!installed || !restore ||
      (target_address % EZ_X64_ATOMIC_PATCH_SIZE) != 0) {
    return false;
  }

  struct ez_x64_atomic_patch inverse{};
  std::memcpy(inverse.expected, installed->desired,
              EZ_X64_ATOMIC_PATCH_SIZE);
  std::memcpy(inverse.desired, installed->expected,
              EZ_X64_ATOMIC_PATCH_SIZE);
  *restore = inverse;
  return true;
}
