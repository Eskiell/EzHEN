/* Copyright (C) 2026 LightningMods */

#include "launch_pipeline.h"

#include "bootstrap_notify.h"
#include "kstuff_probe.h"

#include <elfldr_remote.h>
#include <ez/log.h>
#include <ez/notify.h>
#include <ez/proc_query.h>
#include <ez/ready.h>
#include <ez/runtime_bins.h>

#include <errno.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

extern uint8_t daemon_start[];
extern const unsigned int daemon_size;
extern uint8_t util_start[];
extern const unsigned int util_size;
extern uint8_t ez_elfldr_start[];
extern const unsigned int ez_elfldr_size;
extern uint8_t shellui_start[];
extern const unsigned int shellui_size;
extern uint8_t kstuff_start[];
extern const unsigned int kstuff_size;
extern uint8_t shadowmountplus_start[];
extern const unsigned int shadowmountplus_size;

int sceKernelGetProcessName(int pid, char *name);

typedef struct LaunchContext {
  uint16_t loader_port;
} LaunchContext;

static void stop_owned_service(const char *ready_name,
                               const char *expected_process_name) {
  pid_t pid = -1;
  if (!ez_ready_read_pid(ready_name, &pid) || pid <= 1) {
    ez_ready_clear(ready_name);
    return;
  }

  char process_name[32] = {0};
  if (!ez_proc_is_alive(pid) ||
      sceKernelGetProcessName(pid, process_name) != 0 ||
      strcmp(process_name, expected_process_name) != 0) {
    LOG_WARN("Ignoring stale %s ownership marker pid=%d", ready_name,
             (int)pid);
    ez_ready_clear(ready_name);
    return;
  }

  LOG_INFO("Stopping owned %s pid=%d", ready_name, (int)pid);
  if (kill(pid, SIGKILL) != 0 && errno != ESRCH) {
    LOG_ERROR("Failed to stop owned %s pid=%d: %s", ready_name, (int)pid,
              strerror(errno));
  } else {
    for (int waited = 0; waited < 3000 && ez_proc_is_alive(pid);
         waited += 100) {
      usleep(100 * 1000);
    }
    if (ez_proc_is_alive(pid)) {
      LOG_WARN("Owned %s pid=%d still alive after 3s SIGKILL wait", ready_name,
               (int)pid);
    }
  }
  ez_ready_clear(ready_name);
}

static bool loader_available(uint16_t port) {
  return port == EZ_ELFLDR_PORT ? elfldr_remote_ez_available()
                                   : elfldr_remote_available_on(port);
}

static bool wait_ez_loader(int timeout_ms) {
  const int poll_ms = 200;
  for (int waited = 0; waited < timeout_ms; waited += poll_ms) {
    if (elfldr_remote_ez_available())
      return true;
    usleep((useconds_t)poll_ms * 1000);
  }
  return false;
}

static bool ensure_private_loader(void) {
  if (elfldr_remote_ez_available()) {
    LOG_WARN("embedded elfldr :9020 already available");
    return true;
  }

  if (elfldr_remote_available_on(EZ_ELFLDR_PORT)) {
    LOG_ERROR("Cannot start embedded elfldr: port %u is occupied by an unresponsive or incompatible listener",
              EZ_ELFLDR_PORT);
    return false;
  }

  LOG_DEBUG("Starting embedded elfldr on %u via external %u ...",
            EZ_ELFLDR_PORT, ELFLDR_REMOTE_PORT);
  if (!elfldr_remote_send_bytes_to(ELFLDR_REMOTE_PORT, ez_elfldr_start,
                                   ez_elfldr_size)) {
    LOG_ERROR("  embedded elfldr launch send failed");
    return false;
  }

  if (wait_ez_loader(10000)) {
    LOG_DEBUG("  embedded elfldr :9020 ready");
    return true;
  }

  LOG_DEBUG("  embedded elfldr :9020 did not become ready");
  return false;
}

static bool stage_runtime_binaries(void) {
  const ez_runtime_bin_spec_t specs[] = {
      {EZ_RUNTIME_BIN_ELFLDR, ez_elfldr_start, ez_elfldr_size},
      {EZ_RUNTIME_BIN_UTIL, util_start, util_size},
      {EZ_RUNTIME_BIN_DAEMON, daemon_start, daemon_size},
      {EZ_RUNTIME_BIN_SHELLUI, shellui_start, shellui_size},
      {EZ_RUNTIME_BIN_SHADOWMOUNTPLUS, shadowmountplus_start,
       shadowmountplus_size},
  };
  size_t written = 0;
  if (!ez_runtime_bins_stage(specs, sizeof(specs) / sizeof(specs[0]),
                                &written)) {
    LOG_ERROR("Failed to stage runtime binaries under %s",
              EZ_RUNTIME_BIN_DIR);
    return false;
  }
  LOG_INFO("Runtime binaries staged in %s (updated %zu/%zu files)",
           EZ_RUNTIME_BIN_DIR, written, sizeof(specs) / sizeof(specs[0]));
  return true;
}

static bool launch_staged_service(LaunchContext *context, const char *bin_name,
                                  const uint8_t *fallback_elf,
                                  size_t fallback_size, const char *label,
                                  const char *wait_name, pid_t *pid_out) {
  if (pid_out)
    *pid_out = -1;

  if (context->loader_port == EZ_ELFLDR_PORT &&
      loader_available(EZ_ELFLDR_PORT)) {
    char staged_path[256] = {0};
    if (ez_runtime_bin_verify(bin_name, staged_path, sizeof(staged_path))) {
      LOG_DEBUG("%u file URI: %s (%s)", EZ_ELFLDR_PORT, staged_path, label);
      const pid_t pid =
          elfldr_remote_ez_launch_file_get_pid(staged_path, NULL);
      if (pid > 1) {
        LOG_DEBUG("  spawned %s pid=%d via :9020 file URI", label, (int)pid);
        if (pid_out)
          *pid_out = pid;
        return true;
      }
      LOG_WARN("  file URI launch via :9020 failed for %s; falling back to :9021 raw bytes",
               label);
    }
    context->loader_port = ELFLDR_REMOTE_PORT;
  } else if (context->loader_port != ELFLDR_REMOTE_PORT &&
             !loader_available(context->loader_port)) {
    context->loader_port = ELFLDR_REMOTE_PORT;
  }

  /* External :9021 may predate elfldr v0.22 (no file:// URI support): always
   * send raw ELF bytes when using :9021. */
  LOG_DEBUG("%u memory ELF: %s (%zu bytes)", context->loader_port, label,
            fallback_size);
  if (!elfldr_remote_send_bytes_to(context->loader_port, fallback_elf,
                                   fallback_size)) {
    if (context->loader_port != ELFLDR_REMOTE_PORT &&
        elfldr_remote_send_bytes_to(ELFLDR_REMOTE_PORT, fallback_elf,
                                    fallback_size)) {
      LOG_ERROR("  send via %u failed; fallback %u accepted %s",
                context->loader_port, ELFLDR_REMOTE_PORT, label);
      context->loader_port = ELFLDR_REMOTE_PORT;
    } else {
      LOG_ERROR("  send FAILED %s", label);
      return false;
    }
  }

  for (int i = 0; i < 30; ++i) {
    const pid_t pid = wait_name ? ez_find_pid_substr(wait_name) : -1;
    if (pid > 1) {
      LOG_DEBUG("  running: %s pid=%d", wait_name, (int)pid);
      if (pid_out)
        *pid_out = pid;
      return true;
    }
    sleep(1);
  }
  LOG_DEBUG("  sent %s (process name not seen yet, continuing)", label);
  return true;
}

static void prepare_service_markers(void) {
  stop_owned_service(EZ_READY_DAEMON, "ez_daemon.elf");
  stop_owned_service(EZ_READY_UTIL, "ez_util.elf");
  ez_ready_clear(EZ_READY_KSTUFF);
  ez_ready_clear(EZ_FLAG_UTIL_BOOTED);
  ez_ready_clear(EZ_FLAG_FPS_OVERLAY);
}

static bool launch_util(LaunchContext *context) {
  pid_t pid = -1;
  LOG_DEBUG("Starting util via %u ...", context->loader_port);
  if (!launch_staged_service(context, EZ_RUNTIME_BIN_UTIL, util_start,
                             util_size, "util", "ez_util.elf", &pid)) {
    bootstrap_notify("notify.elfldr.launch_util");
    return false;
  }
  const bool ready = pid > 1 ? ez_ready_wait_pid(EZ_READY_UTIL, pid, 15000, 200)
                             : ez_ready_wait(EZ_READY_UTIL, 15000, 200);
  if (!ready)
    LOG_WARN("util ready timeout -- continuing (process may still be starting)");
  return true;
}

static bool wait_kstuff_ready(int timeout_ms) {
  const int poll_ms = 250;
  for (int waited = 0; waited < timeout_ms; waited += poll_ms) {
    if (kstuff_mprotect_available())
      return true;
    usleep((useconds_t)poll_ms * 1000);
  }
  return kstuff_mprotect_available();
}

static bool ensure_kstuff_loaded(void) {
  static const uint8_t elf_magic[] = {0x7f, 'E', 'L', 'F'};
  if (kstuff_mprotect_available()) {
    LOG_INFO("kstuff capability is already active; keeping existing instance");
    return true;
  }
  if (kstuff_size < sizeof(elf_magic) ||
      memcmp(kstuff_start, elf_magic, sizeof(elf_magic)) != 0) {
    LOG_ERROR("Embedded kstuff-ng payload is missing or invalid");
    return false;
  }
  LOG_INFO("Loading embedded kstuff-ng-p2k v1.06.1 (%u bytes, PS5 1.00-14.42) via :%u",
           kstuff_size, ELFLDR_REMOTE_PORT);
  if (!elfldr_remote_send_bytes_to(ELFLDR_REMOTE_PORT, kstuff_start,
                                   kstuff_size)) {
    LOG_ERROR("Failed to send embedded kstuff-ng-p2k to external loader");
    return false;
  }
  if (!wait_kstuff_ready(30000)) {
    LOG_ERROR("kstuff-ng-p2k was sent, but its capability did not become active");
    return false;
  }
  LOG_INFO("Embedded kstuff-ng-p2k is active");
  return true;
}

static void note_kstuff_ready(void) {
  ez_ready_signal(EZ_READY_KSTUFF);
}

static bool launch_daemon(LaunchContext *context) {
  pid_t pid = -1;
  LOG_DEBUG("Starting daemon via %u (toolbox inject) ...",
            context->loader_port);
  if (!launch_staged_service(context, EZ_RUNTIME_BIN_DAEMON, daemon_start,
                             daemon_size, "daemon", "ez_daemon.elf", &pid)) {
    bootstrap_notify("notify.elfldr.launch_daemon");
    return false;
  }
  const bool ready = pid > 1 ? ez_ready_wait_pid(EZ_READY_DAEMON, pid, 20000, 200)
                             : ez_ready_wait(EZ_READY_DAEMON, 20000, 200);
  if (!ready)
    LOG_WARN("daemon ready timeout -- continuing");
  return true;
}

int bootstrap_launch_services(void) {
  if (!elfldr_remote_available()) {
    LOG_DEBUG("FATAL: no elfldr on 127.0.0.1:9021");
    bootstrap_notify("notify.elfldr.need_9021");
    return -2;
  }

  if (!ensure_kstuff_loaded()) {
    ez_notify_debug(/*show_watermark=*/0, "notify.kstuff.not_loaded");
    return -2;
  }

  prepare_service_markers();
  if (!stage_runtime_binaries()) {
    bootstrap_notify("notify.elfldr.launch_daemon");
    return -2;
  }

  LaunchContext context = {
      .loader_port = ensure_private_loader() ? EZ_ELFLDR_PORT
                                             : ELFLDR_REMOTE_PORT,
  };
  LOG_DEBUG("payload loader port: %u", context.loader_port);
  LOG_DEBUG("launching staged ELFs (serialized)");
  sleep(3);

  if (!launch_util(&context))
    return -2;
  note_kstuff_ready();
  return launch_daemon(&context) ? 0 : -2;
}
