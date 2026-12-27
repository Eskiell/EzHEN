/* Copyright (C) 2025-2026 LightningMods
 *
 * Single-writer settings authority: atomic /data/EzHEN/config.ini persistence
 * + /system_tmp/ezhen/settings_snapshot seqlock publication.
 */

#include "daemon_housekeeping.hpp"
#include "daemon_ops.hpp"
#include "force_120hz.hpp"
#include "globalconf.hpp"
#include "ipc.hpp"
#include <ez/app_jailbreak_policy.hpp>
#include <ez/ipc_client.hpp>
#include <ez/log_settings.hpp>
#include <ez/notify_i18n.h>
#include <ez/platform.h>
#include <ez/ready.h>
#include <ez/settings.hpp>

#include <mutex>

extern "C" int sceSystemServiceParamGetInt(int param_id, int *value);

namespace {

struct ConfigState {
  ez::SettingsFileStamp last_stamp{};
  bool ever_loaded = false;
};

std::mutex config_mutex;
ConfigState config_state;

bool util_fields_changed(const ez::Settings &a, const ez::Settings &b) {
  return a.ui_lang != b.ui_lang || a.log_level != b.log_level ||
         a.log_max_bytes != b.log_max_bytes ||
         a.cheats_mirror != b.cheats_mirror;
}

void notify_util_reload_if_ready() {
  if (ez_ready_is_set(EZ_READY_UTIL)) {
    IPC_Client::get_instance(true).reload_daemon_settings();
  }
}

void apply_daemon_settings_locked(const ez::Settings &previous,
                                  const ez::Settings &s, bool was_loaded,
                                  bool sync_fan_hardware) {
  const ez_log_level effective = ez::apply_log_settings(s);
  if (effective != static_cast<ez_log_level>(s.log_level)) {
    LOG_WARN("[Daemon] log level '%s' unavailable in this build; using '%s'",
             ez_log_level_name(static_cast<ez_log_level>(s.log_level)),
             ez_log_level_name(effective));
  }

  g_settings.store(s);
  if (!ez::settings_shm_publish(s)) {
    LOG_WARN("[Daemon] failed to publish settings shared-memory snapshot");
  }

  if (!was_loaded || previous.app_jailbreak_enabled != s.app_jailbreak_enabled) {
    app_jailbreak_set_enabled(s.app_jailbreak_enabled);
  }
  (void)ez::daemon::force_120hz::sync_settings(s.unlock_hfr_vrr);

  if (sync_fan_hardware) {
    if (s.enable_fan_speed) {
      (void)set_fan_threshold(s.fan_threshold);
    } else if (was_loaded && previous.enable_fan_speed) {
      (void)restore_automatic_fan();
    }
  }
  fan_maintenance_notify_config_changed();
  fps_sampler_notify_state_changed();

  int system_language = 1;
  if (s.ui_lang == ez::kUiLanguageSystem)
    (void)sceSystemServiceParamGetInt(1, &system_language);
  ez_notify_apply_ui_language(s.ui_lang, system_language);
}

} // namespace

ez::SettingsStore g_settings;

bool load_settings(bool force) {
  bool notify_util = false;
  {
    std::lock_guard<std::mutex> lock(config_mutex);
    const bool was_loaded = config_state.ever_loaded;
    const ez::Settings previous = g_settings.snapshot();
    const ez::SettingsFileStamp stamp = ez::settings_stat_stamp();

    if (!force && was_loaded && stamp == config_state.last_stamp) {
      return true;
    }

    if (!stamp.exists()) {
      LOG_ERROR("[Daemon] Config file not found. Creating default schema...");
      if (ez::settings_ensure_default()) {
        ez_notify(true, "notify.settings.created");
      }
    }

    LOG_INFO("[Daemon] Loading Settings from %s...", ez::kConfigPathPrimary);
    ez::Settings s{};
    const bool from_file = ez::settings_load(&s);
    if (!from_file && stamp.exists()) {
      ez_notify(true, "notify.settings.read_failed");
      return false;
    }

    if (from_file) {
      LOG_INFO("[Daemon] Reading Settings from %s",
               ez::settings_last_loaded_path());
    } else {
      LOG_INFO("[Daemon] Using default settings (no config file)");
    }

    apply_daemon_settings_locked(previous, s, was_loaded,
                                 /*sync_fan_hardware=*/true);
    config_state.last_stamp = ez::settings_stat_stamp();
    config_state.ever_loaded = true;
    notify_util = was_loaded && (force || util_fields_changed(previous, s));
  }

  if (notify_util) {
    notify_util_reload_if_ready();
  }
  return true;
}

bool update_settings_kv(const std::vector<ez::SettingsKeyValue> &changes) {
  if (changes.empty())
    return true;

  bool notify_util = false;
  {
    std::lock_guard<std::mutex> lock(config_mutex);
    const bool was_loaded = config_state.ever_loaded;
    const ez::Settings previous = g_settings.snapshot();
    ez::Settings merged = previous;

    const ez::SettingsFileStamp disk_stamp = ez::settings_stat_stamp();
    if (disk_stamp.exists() && !(disk_stamp == config_state.last_stamp)) {
      ez::Settings from_disk{};
      if (ez::settings_load(&from_disk)) {
        merged = from_disk;
      }
    }

    if (!ez::settings_apply_kv_pairs(&merged, changes)) {
      LOG_WARN("[Daemon] Rejected invalid settings update batch (%zu keys)",
               changes.size());
      return false;
    }

    if (merged.unlock_hfr_vrr &&
        merged.unlock_hfr_vrr != previous.unlock_hfr_vrr &&
        !ez::daemon::force_120hz::sync_settings(true)) {
      LOG_WARN("[Daemon] SceShellCore HFR/VRR patch failed; rejecting "
               "unlock_hfr_vrr=true");
      return false;
    }

    if (!ez::settings_save(merged)) {
      LOG_ERROR("[Daemon] Failed to persist %s", ez::kConfigPathPrimary);
      return false;
    }

    config_state.last_stamp = ez::settings_stat_stamp();
    config_state.ever_loaded = true;
    apply_daemon_settings_locked(previous, merged, was_loaded,
                                 /*sync_fan_hardware=*/true);
    notify_util = util_fields_changed(previous, merged);
  }

  if (notify_util) {
    notify_util_reload_if_ready();
  }
  return true;
}

bool commit_fan_settings(bool enabled, int speed) {
  std::lock_guard<std::mutex> lock(config_mutex);
  const bool was_loaded = config_state.ever_loaded;
  const ez::Settings previous = g_settings.snapshot();
  ez::Settings merged = previous;

  const ez::SettingsFileStamp disk_stamp = ez::settings_stat_stamp();
  if (disk_stamp.exists() && !(disk_stamp == config_state.last_stamp)) {
    ez::Settings from_disk{};
    if (ez::settings_load(&from_disk)) {
      merged = from_disk;
    }
  }

  merged.enable_fan_speed = enabled;
  if (enabled) {
    merged.fan_threshold = ez::clamp_fan_threshold(speed);
  }

  const bool saved_ok = ez::settings_save(merged);
  if (!saved_ok) {
    LOG_ERROR("[Daemon] Fan update: failed to persist %s",
              ez::kConfigPathPrimary);
  } else {
    config_state.last_stamp = ez::settings_stat_stamp();
    config_state.ever_loaded = true;
  }

  apply_daemon_settings_locked(previous, merged, was_loaded,
                               /*sync_fan_hardware=*/false);
  return saved_ok;
}
