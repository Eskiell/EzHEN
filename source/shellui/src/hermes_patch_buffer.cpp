/*
 * Copyright (C) 2025 etaHEN / LightningMods
 * Copyright (C) 2026 ItsJokerZz
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "hermes_nav_patch.hpp"
#include <ez/log.h>

namespace ez::hermes {

bool apply_patches(const BufferView &view, const BytePatch *patches,
                   size_t count, const char *tag, const char *profile,
                   bool *wrote) {
  if (!wrote)
    return false;
  *wrote = false;
  if (!view.data || (!patches && count != 0))
    return false;
  for (size_t i = 0; i < count; ++i) {
    const BytePatch &patch = patches[i];
    if (!patch.stock || !patch.patched || patch.size == 0 ||
        !range_contains(view.size, patch.offset, patch.size))
      return false;
    for (size_t j = 0; j < i; ++j) {
      const BytePatch &other = patches[j];
      if (patch.offset < other.offset + other.size &&
          other.offset < patch.offset + patch.size)
        return false;
    }
    if (bytes_at(view, patch.offset, patch.patched, patch.size))
      continue;
    if (!patch.stock_located &&
        !bytes_at(view, patch.offset, patch.stock, patch.size)) {
      LOG_WARN("[%s] %s: %s at +0x%lx does not match; leaving the bundle unchanged",
               tag, profile, patch.name, (unsigned long)patch.offset);
      return false;
    }
  }
  for (size_t i = 0; i < count; ++i)
    *wrote = *wrote || !bytes_at(view, patches[i].offset,
                                patches[i].patched, patches[i].size);
  if (*wrote) {
    for (size_t i = 0; i < count; ++i)
      std::memcpy(view.data + patches[i].offset, patches[i].patched, patches[i].size);
  }
  return true;
}

} // namespace ez::hermes
