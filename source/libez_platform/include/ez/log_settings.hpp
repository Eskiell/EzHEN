/* Copyright (C) 2025 LightningMods
 *
 * Bridges the config schema to the logger.
 *
 * libez_settings deliberately does not depend on libez_platform, so the
 * level constants exist in both. This header is the one place that sees both
 * and is where the two are checked against each other.
 */

#pragma once

#include <ez/log.h>
#include <ez/settings.hpp>

namespace ez {

static_assert(kLogLevelOff == static_cast<int>(EZ_LOG_OFF),
              "config log level drifted from ez_log_level");
static_assert(kLogLevelError == static_cast<int>(EZ_LOG_ERROR),
              "config log level drifted from ez_log_level");
static_assert(kLogLevelWarn == static_cast<int>(EZ_LOG_WARN),
              "config log level drifted from ez_log_level");
static_assert(kLogLevelInfo == static_cast<int>(EZ_LOG_INFO),
              "config log level drifted from ez_log_level");
static_assert(kLogLevelDebug == static_cast<int>(EZ_LOG_DEBUG),
              "config log level drifted from ez_log_level");
static_assert(kLogLevelTrace == static_cast<int>(EZ_LOG_TRACE),
              "config log level drifted from ez_log_level");
static_assert(kLogMaxBytesDefault ==
                  static_cast<int>(EZ_LOG_DEFAULT_MAX_BYTES),
              "config log cap drifted from EZ_LOG_DEFAULT_MAX_BYTES");
static_assert(kLogLevelDefault == static_cast<int>(EZ_LOG_DEFAULT_LEVEL),
              "config default log level drifted from EZ_LOG_DEFAULT_LEVEL");

/**
 * Apply the configured threshold and rotation cap to the logger.
 *
 * Levels stripped by EZ_LOG_COMPILE_LEVEL cannot be restored here — asking
 * for trace in a release build still yields info — so the effective level is
 * reported back for the caller to log. The cap has no such gate; it is clamped
 * to [kLogMaxBytesMin, kLogMaxBytesMax] and applied as-is.
 */
inline ez_log_level apply_log_settings(const Settings &s) {
  ez_log_level want = static_cast<ez_log_level>(s.log_level);
  if (want > EZ_LOG_COMPILE_LEVEL) {
    want = static_cast<ez_log_level>(EZ_LOG_COMPILE_LEVEL);
  }
  ez_log_set_level(want);
  ez_log_set_max_bytes(
      static_cast<size_t>(clamp_log_max_bytes(s.log_max_bytes)));
  return want;
}

} // namespace ez
