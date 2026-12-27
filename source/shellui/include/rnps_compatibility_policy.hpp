/* Copyright (C) 2026 EzHEN */
#pragma once

#include <cstdint>

namespace ez::shellui {

// Keep the existing fixed profiles on older firmware. These are the 14.x
// versions requested for the SDK/runtime compatibility update.
constexpr bool uses_nexhen_rnps_offsets(uint32_t system_version) {
  const uint32_t version = system_version > 0xffff
      ? system_version >> 16 : system_version;
  switch (version) {
  case 0x1400:
  case 0x1410:
  case 0x1420:
  case 0x1422:
  case 0x1423:
  case 0x1440:
  case 0x1442:
    return true;
  default:
    return false;
  }
}

} // namespace ez::shellui
