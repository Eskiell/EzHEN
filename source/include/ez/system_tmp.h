/* Copyright (C) 2026 LightningMods
 *
 * Shared /system_tmp namespace for EzHEN runtime state.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#if defined(EZ_HOST_TEST)
#define EZ_SYSTEM_TMP_ROOT "/tmp/ezhen"
#else
#define EZ_SYSTEM_TMP_ROOT "/system_tmp/ezhen"
#endif

#define EZ_SYSTEM_TMP_IPC_ROOT EZ_SYSTEM_TMP_ROOT "/ipc"
#define EZ_SYSTEM_TMP_READY_ROOT EZ_SYSTEM_TMP_ROOT "/ready"
#define EZ_SYSTEM_TMP_PID_ROOT EZ_SYSTEM_TMP_ROOT "/pid"

#define EZ_SYSTEM_TMP_CRIT_SOCKET EZ_SYSTEM_TMP_IPC_ROOT "/crit_service"
#define EZ_SYSTEM_TMP_UTIL_SOCKET EZ_SYSTEM_TMP_IPC_ROOT "/util_service"

#define EZ_SYSTEM_TMP_ELFLDR_STATE                                      \
  EZ_SYSTEM_TMP_PID_ROOT "/ez_elfldr_9020.PID"
#define EZ_SYSTEM_TMP_ELFLDR_BUSY                                       \
  EZ_SYSTEM_TMP_PID_ROOT "/ez_elfldr_9020.busy"
#define EZ_SYSTEM_TMP_APP_LAUNCHED EZ_SYSTEM_TMP_ROOT "/app_launched"
#define EZ_SYSTEM_TMP_PATCH_PLUGIN EZ_SYSTEM_TMP_ROOT "/patch_plugin"
#define EZ_SYSTEM_TMP_FPS_SAMPLE EZ_SYSTEM_TMP_ROOT "/fps_sample"
#define EZ_SYSTEM_TMP_SETTINGS_SNAPSHOT                                 \
  EZ_SYSTEM_TMP_ROOT "/settings_snapshot"
#define EZ_SYSTEM_TMP_RUNTIME_BIN_MANIFEST                              \
  EZ_SYSTEM_TMP_ROOT "/runtime_bins.manifest"

static inline bool ez_system_tmp_pid_path(char *out, size_t out_sz,
                                             const char *key) {
  if (!out || out_sz == 0) {
    return false;
  }
  int n = snprintf(out, out_sz, "%s/%s.PID", EZ_SYSTEM_TMP_PID_ROOT,
                   key ? key : "");
  return n > 0 && (size_t)n < out_sz;
}
