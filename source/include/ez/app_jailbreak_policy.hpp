/* Copyright (C) 2025 LightningMods
 *
 * Title-ID policy for the sandbox-file app-jailbreak protocol.
 */
#pragma once

#include <ez/settings.hpp>

#include <string_view>

namespace ez::app_jailbreak {

inline bool is_app_candidate(std::string_view tid) {
  if (tid.size() != 9)
    return false;
  for (char ch : tid) {
    if (!((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9')))
      return false;
  }
  return true;
}

} // namespace ez::app_jailbreak
