/* Copyright (C) 2026 EzHEN */
#pragma once

#include "hermes_nav_patch.hpp"

namespace ez::hermes {

/** Locate the existing UTF-16 Settings label without modifying the bundle. */
bool resolve_settings_label(const BufferView &view, size_t *offset);

} // namespace ez::hermes
