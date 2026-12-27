/* Host unit tests for libez_settings schema (no PS5 SDK). */
#include "test_harness.h"

#include <ez/settings.hpp>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <unistd.h>

static std::string temp_ini_path() {
  char tmpl[] = "/tmp/ez-settings-XXXXXX.ini";
  /* mkstemps needs suffix length 4 for ".ini" */
  int fd = mkstemps(tmpl, 4);
  if (fd < 0) {
    return {};
  }
  close(fd);
  unlink(tmpl); /* write fresh via settings_save_file */
  return std::string(tmpl);
}

/*
 * The serialized default names kLogLevelDefault, whose value follows the build
 * type: trace in a debug build (so a log-collection payload is verbose out of
 * the box) and info in release.
 */
static const char *default_level_name() {
  switch (ez::kLogLevelDefault) {
  case ez::kLogLevelOff:
    return "off";
  case ez::kLogLevelError:
    return "error";
  case ez::kLogLevelWarn:
    return "warn";
  case ez::kLogLevelDebug:
    return "debug";
  case ez::kLogLevelTrace:
    return "trace";
  default:
    return "info";
  }
}

static int test_defaults_and_serialize_keys(void) {
  ez::Settings s{};
  std::string text = ez::settings_serialize(s);

  TEST_ASSERT_TRUE(text.find("[meta]") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("schema_version=1") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("[toolbox]") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("language=system") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("[startup]") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("open_after_load=none") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("show_thanks=true") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("[logging]") != std::string::npos);
  TEST_ASSERT_TRUE(text.find(std::string("level=") + default_level_name()) !=
                   std::string::npos);
  TEST_ASSERT_TRUE(text.find("max_bytes=786432") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("temperature_threshold_celsius=77") !=
                   std::string::npos);
  TEST_ASSERT_TRUE(text.find("resume_reinject_delay_seconds=10") !=
                   std::string::npos);
  TEST_ASSERT_TRUE(text.find("[rest_mode]") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("stop_utility_daemon_on_entry") ==
                   std::string::npos);
  TEST_ASSERT_TRUE(text.find("close_running_game_on_entry") ==
                   std::string::npos);
  TEST_ASSERT_TRUE(text.find("[app_jailbreak]\n") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("[app_jailbreak]\n# enabled controls the App "
                                 "lifecycle and sandbox event listeners. "
                                 "When false,\n"
                                 "# EzHEN does not register either listener.\n"
                                 "# Available values: true, false\n"
                                 "enabled=true\n") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("edge=top") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("align=center") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("font_size=medium") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("order=fps,cpu,gpu,memory,ip,fan") !=
                   std::string::npos);
  TEST_ASSERT_TRUE(text.find("background=true") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("[app_jailbreak]\n") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("exact_title_ids=") == std::string::npos);
  TEST_ASSERT_TRUE(text.find("title_id_prefixes=") == std::string::npos);
  TEST_ASSERT_TRUE(text.find("mirror=auto") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("memory_backend") == std::string::npos);
  TEST_ASSERT_TRUE(text.find("[kstuff]\n") == std::string::npos);
  TEST_ASSERT_TRUE(text.find("autoload=") == std::string::npos);
  TEST_ASSERT_TRUE(text.find("[display]\n") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("unlock_hfr_vrr=false") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("force_120hz=false") != std::string::npos);
  return 0;
}

static int test_roundtrip_file(void) {
  std::string path = temp_ini_path();
  TEST_ASSERT_TRUE(!path.empty());

  ez::Settings in{};
  in.fan_threshold = 55;
  in.cheats_shortcut_opt = 2;
  in.startup_open_after_load = ez::kStartupOpenHomeMenu;
  in.ui_lang = ez::kUiLanguageEn;
  in.log_level = ez::kLogLevelDebug;
  in.log_max_bytes = 2 * 1024 * 1024;

  TEST_ASSERT_TRUE(ez::settings_save_file(path.c_str(), in));

  ez::Settings out{};
  TEST_ASSERT_TRUE(ez::settings_load_file(path.c_str(), &out));

  TEST_ASSERT_EQ_INT(55, out.fan_threshold);
  TEST_ASSERT_EQ_INT(2, out.cheats_shortcut_opt);
  TEST_ASSERT_EQ_INT(ez::kStartupOpenHomeMenu,
                     out.startup_open_after_load);
  TEST_ASSERT_EQ_INT(ez::kUiLanguageEn, out.ui_lang);
  TEST_ASSERT_EQ_INT(ez::kLogLevelDebug, out.log_level);
  TEST_ASSERT_EQ_INT(2 * 1024 * 1024, out.log_max_bytes);
  TEST_ASSERT_EQ_INT(ez::kSettingsSchemaVersion, out.schema_version);

  unlink(path.c_str());
  return 0;
}

static int test_missing_file_defaults(void) {
  ez::Settings out{};
  out.fan_threshold = 1;
  TEST_ASSERT_TRUE(
      !ez::settings_load_file("/tmp/ez-settings-does-not-exist-xyz.ini",
                                 &out));
  /* load_file resets to defaults even on failure */
  TEST_ASSERT_EQ_INT(77, out.fan_threshold);
  return 0;
}

static int test_full_schema_roundtrip(void) {
  std::string path = temp_ini_path();
  TEST_ASSERT_TRUE(!path.empty());

  ez::Settings in{};
  in.startup_open_after_load = ez::kStartupOpenHomeMenu;
  in.show_boot_thanks = false;
  in.cheats_mirror = ez::kCheatsMirrorCnb;
  in.app_jailbreak_enabled = false;
  in.debug_app_jb_msg = true;
  in.display_tids = true;
  in.ezhen_game_opts = false;
  in.unlock_hfr_vrr = true;
  in.force_120hz = true;
  in.rest_mode_delay_seconds = 15;
  in.enable_fan_speed = true;
  in.fan_threshold = 90;
  in.overlay_enabled = false;
  in.overlay_background = false;
  in.overlay_ram = false;
  in.overlay_cpu = false;
  in.overlay_gpu = false;
  in.overlay_fps = false;
  in.overlay_ip = true;
  in.overlay_fan = true;
  in.all_cpu_usage = true;
  in.overlay_pos = 2;
  in.overlay_align = ez::kOverlayAlignRight;
  in.overlay_font_size = ez::kOverlayFontLarge;
  in.overlay_order = {ez::kOverlayMetricFan, ez::kOverlayMetricFps,
                      ez::kOverlayMetricCpu, ez::kOverlayMetricGpu,
                      ez::kOverlayMetricMemory, ez::kOverlayMetricIp};
  in.cheats_shortcut_opt = 4;
  in.toolbox_shortcut_opt = 2;
  in.ui_lang = ez::kUiLanguageZhHans;
  TEST_ASSERT_TRUE(ez::settings_save_file(path.c_str(), in));
  ez::Settings out{};
  TEST_ASSERT_TRUE(ez::settings_load_file(path.c_str(), &out));

  TEST_ASSERT_EQ_INT(in.startup_open_after_load, out.startup_open_after_load);
  TEST_ASSERT_TRUE(out.show_boot_thanks == in.show_boot_thanks);
  TEST_ASSERT_TRUE(out.app_jailbreak_enabled == in.app_jailbreak_enabled);
  TEST_ASSERT_TRUE(out.debug_app_jb_msg == in.debug_app_jb_msg);
  TEST_ASSERT_TRUE(out.display_tids == in.display_tids);
  TEST_ASSERT_TRUE(out.ezhen_game_opts == in.ezhen_game_opts);
  TEST_ASSERT_TRUE(out.unlock_hfr_vrr == in.unlock_hfr_vrr);
  TEST_ASSERT_TRUE(out.force_120hz == in.force_120hz);
  TEST_ASSERT_EQ_U64(in.rest_mode_delay_seconds, out.rest_mode_delay_seconds);
  TEST_ASSERT_TRUE(out.enable_fan_speed == in.enable_fan_speed);
  TEST_ASSERT_EQ_INT(in.fan_threshold, out.fan_threshold);
  TEST_ASSERT_TRUE(out.overlay_enabled == in.overlay_enabled);
  TEST_ASSERT_TRUE(out.overlay_background == in.overlay_background);
  TEST_ASSERT_TRUE(out.overlay_ram == in.overlay_ram);
  TEST_ASSERT_TRUE(out.overlay_cpu == in.overlay_cpu);
  TEST_ASSERT_TRUE(out.overlay_gpu == in.overlay_gpu);
  TEST_ASSERT_TRUE(out.overlay_fps == in.overlay_fps);
  TEST_ASSERT_TRUE(out.overlay_ip == in.overlay_ip);
  TEST_ASSERT_TRUE(out.overlay_fan == in.overlay_fan);
  TEST_ASSERT_TRUE(out.all_cpu_usage == in.all_cpu_usage);
  TEST_ASSERT_EQ_INT(in.overlay_pos, out.overlay_pos);
  TEST_ASSERT_EQ_INT(in.overlay_align, out.overlay_align);
  TEST_ASSERT_EQ_INT(in.overlay_font_size, out.overlay_font_size);
  TEST_ASSERT_EQ_INT(in.overlay_order[0], out.overlay_order[0]);
  TEST_ASSERT_EQ_INT(in.overlay_order[1], out.overlay_order[1]);
  TEST_ASSERT_EQ_INT(in.overlay_order[5], out.overlay_order[5]);
  TEST_ASSERT_EQ_INT(in.cheats_shortcut_opt, out.cheats_shortcut_opt);
  TEST_ASSERT_EQ_INT(in.toolbox_shortcut_opt, out.toolbox_shortcut_opt);
  TEST_ASSERT_EQ_INT(in.ui_lang, out.ui_lang);
  TEST_ASSERT_EQ_INT(in.cheats_mirror, out.cheats_mirror);
  unlink(path.c_str());
  return 0;
}

static int test_partial_ini_keeps_defaults(void) {
  std::string path = temp_ini_path();
  TEST_ASSERT_TRUE(!path.empty());
  FILE *f = fopen(path.c_str(), "w");
  TEST_ASSERT_TRUE(f != nullptr);
  fputs("[meta]\nschema_version=1\n\n[rest_mode]\n"
        "stop_utility_daemon_on_entry=true\n"
        "close_running_game_on_entry=true\n",
        f);
  fclose(f);

  ez::Settings out{};
  TEST_ASSERT_TRUE(ez::settings_load_file(path.c_str(), &out));
  /* Removed keys are ignored; unspecified keys stay at defaults. */
  TEST_ASSERT_EQ_INT(ez::kStartupOpenNone, out.startup_open_after_load);
  TEST_ASSERT_TRUE(out.show_boot_thanks);
  TEST_ASSERT_EQ_INT(77, out.fan_threshold);
  TEST_ASSERT_TRUE(out.overlay_enabled);
  TEST_ASSERT_TRUE(out.overlay_background);
  TEST_ASSERT_TRUE(out.app_jailbreak_enabled);
  TEST_ASSERT_TRUE(!out.unlock_hfr_vrr);
  TEST_ASSERT_TRUE(!out.force_120hz);
  TEST_ASSERT_EQ_U64(10, out.rest_mode_delay_seconds);
  TEST_ASSERT_EQ_INT(ez::kCheatsMirrorAuto, out.cheats_mirror);
  unlink(path.c_str());
  return 0;
}

static int test_startup_open_after_load_parse_policy(void) {
  std::string path = temp_ini_path();
  TEST_ASSERT_TRUE(!path.empty());

  FILE *f = fopen(path.c_str(), "w");
  TEST_ASSERT_TRUE(f != nullptr);
  fputs("[meta]\nschema_version=1\n\n[startup]\n"
        "open_after_load=home_menu\n",
        f);
  fclose(f);

  ez::Settings configured{};
  TEST_ASSERT_TRUE(ez::settings_load_file(path.c_str(), &configured));
  TEST_ASSERT_EQ_INT(ez::kStartupOpenHomeMenu,
                     configured.startup_open_after_load);

  f = fopen(path.c_str(), "w");
  TEST_ASSERT_TRUE(f != nullptr);
  fputs("[meta]\nschema_version=1\n\n[startup]\n"
        "open_after_load=settings\n",
        f);
  fclose(f);

  ez::Settings invalid{};
  TEST_ASSERT_TRUE(ez::settings_load_file(path.c_str(), &invalid));
  TEST_ASSERT_EQ_INT(ez::kStartupOpenNone, invalid.startup_open_after_load);

  unlink(path.c_str());
  return 0;
}

static int test_rest_mode_delay_parse_policy(void) {
  std::string path = temp_ini_path();
  TEST_ASSERT_TRUE(!path.empty());

  FILE *f = fopen(path.c_str(), "w");
  TEST_ASSERT_TRUE(f != nullptr);
  fputs("[meta]\nschema_version=1\n\n[rest_mode]\n"
        "resume_reinject_delay_seconds=0\n",
        f);
  fclose(f);
  ez::Settings zero{};
  TEST_ASSERT_TRUE(ez::settings_load_file(path.c_str(), &zero));
  TEST_ASSERT_EQ_U64(0, zero.rest_mode_delay_seconds);

  f = fopen(path.c_str(), "w");
  TEST_ASSERT_TRUE(f != nullptr);
  fputs("[meta]\nschema_version=1\n\n[rest_mode]\n"
        "resume_reinject_delay_seconds=255\n",
        f);
  fclose(f);
  ez::Settings max{};
  TEST_ASSERT_TRUE(ez::settings_load_file(path.c_str(), &max));
  TEST_ASSERT_EQ_U64(255, max.rest_mode_delay_seconds);

  f = fopen(path.c_str(), "w");
  TEST_ASSERT_TRUE(f != nullptr);
  fputs("[meta]\nschema_version=1\n\n[rest_mode]\n"
        "resume_reinject_delay_seconds=256\n",
        f);
  fclose(f);
  ez::Settings invalid{};
  TEST_ASSERT_TRUE(ez::settings_load_file(path.c_str(), &invalid));
  TEST_ASSERT_EQ_U64(10, invalid.rest_mode_delay_seconds);

  unlink(path.c_str());
  return 0;
}

static int test_serialize_contains_overlay_keys(void) {
  ez::Settings s{};
  s.overlay_enabled = false;
  s.overlay_background = false;
  s.overlay_ip = true;
  s.all_cpu_usage = true;
  s.overlay_pos = 2;
  std::string text = ez::settings_serialize(s);
  TEST_ASSERT_TRUE(text.find("overlay_fps=") == std::string::npos);
  TEST_ASSERT_TRUE(text.find("show_fps=") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("enabled=false") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("background=false") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("show_ip_address=true") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("cpu_usage_mode=per_core") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("edge=bottom") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("font_size=medium") != std::string::npos);
  TEST_ASSERT_TRUE(text.find("order=fps,cpu,gpu,memory,ip,fan") !=
                   std::string::npos);
  return 0;
}

static int test_empty_file_loads_defaults(void) {
  std::string path = temp_ini_path();
  TEST_ASSERT_TRUE(!path.empty());
  FILE *f = fopen(path.c_str(), "w");
  TEST_ASSERT_TRUE(f != nullptr);
  fclose(f);

  ez::Settings out{};
  /* empty file: load may succeed or fall back — either way defaults applied */
  (void)ez::settings_load_file(path.c_str(), &out);
  TEST_ASSERT_EQ_INT(77, out.fan_threshold);
  unlink(path.c_str());
  return 0;
}


static int test_settings_store_snapshot_update(void) {
  ez::SettingsStore store;
  ez::Settings a = store.snapshot();
  TEST_ASSERT_EQ_INT(77, a.fan_threshold);

  store.update([](ez::Settings &s) {
    s.fan_threshold = 60;
    s.enable_fan_speed = true;
  });
  ez::Settings b = store.snapshot();
  TEST_ASSERT_EQ_INT(60, b.fan_threshold);
  TEST_ASSERT_TRUE(b.enable_fan_speed);

  ez::Settings c{};
  c.overlay_ip = true;
  store.store(c);
  ez::Settings d = store.snapshot();
  TEST_ASSERT_TRUE(d.overlay_ip);
  TEST_ASSERT_TRUE(d.enable_fan_speed == false); /* full replace */
  return 0;
}

static int test_config_stamp_and_atomic_replace(void) {
  const std::string missing = "/tmp/ez-settings-stamp-missing-xyz.ini";
  unlink(missing.c_str());
  TEST_ASSERT_TRUE(!ez::settings_stat_stamp(missing.c_str()).exists());

  const std::string path = temp_ini_path();
  TEST_ASSERT_TRUE(!path.empty());

  ez::Settings s1{};
  s1.fan_threshold = 60;
  TEST_ASSERT_TRUE(ez::settings_save_file(path.c_str(), s1));
  const ez::SettingsFileStamp stamp1 = ez::settings_stat_stamp(path.c_str());
  TEST_ASSERT_TRUE(stamp1.exists());

  /* Atomic tmp+rename within the same second must still change inode/mtime_nsec! */
  ez::Settings s2 = s1;
  s2.fan_threshold = 65;
  TEST_ASSERT_TRUE(ez::settings_save_file(path.c_str(), s2));
  const ez::SettingsFileStamp stamp2 = ez::settings_stat_stamp(path.c_str());
  TEST_ASSERT_TRUE(stamp2.exists());
  TEST_ASSERT_TRUE(!(stamp1 == stamp2));

  unlink(path.c_str());
  return 0;
}

static int test_diff_and_patch_preserves_external_edits(void) {
  /* ShellUI holds an older baseline without the user's FTP fan edit. */
  ez::Settings ui_before{};
  ez::Settings ui_after = ui_before;
  ui_after.unlock_hfr_vrr = true;
  ui_after.force_120hz = true;
  ez::overlay_move_metric(ui_after.overlay_order, ez::kOverlayMetricFan, 1);

  const auto diff = ez::settings_diff_kv(ui_before, ui_after);
  TEST_ASSERT_EQ_U64(3, diff.size());

  /* Meanwhile on disk, the user edited the fan threshold via FTP. */
  ez::Settings disk_state{};
  disk_state.fan_threshold = 63;

  TEST_ASSERT_TRUE(ez::settings_apply_kv_pairs(&disk_state, diff));
  TEST_ASSERT_TRUE(disk_state.unlock_hfr_vrr);
  TEST_ASSERT_TRUE(disk_state.force_120hz);
  TEST_ASSERT_EQ_INT(ez::kOverlayMetricFan, disk_state.overlay_order[0]);
  TEST_ASSERT_EQ_INT(63, disk_state.fan_threshold);

  /* Unknown keys must be rejected cleanly without mutating target. */
  const std::vector<ez::SettingsKeyValue> bad = {{"bogus.key", "1"}};
  TEST_ASSERT_TRUE(!ez::settings_apply_kv_pairs(&disk_state, bad));
  return 0;
}

static int test_seqlock_shm_concurrent_publish_and_read(void) {
  char tmpl[] = "/tmp/ez-settings-shm-XXXXXX";
  const int fd = mkstemp(tmpl);
  TEST_ASSERT_TRUE(fd >= 0);
  close(fd);
  unlink(tmpl);

  ez::settings_shm_set_path_for_test(tmpl);

  ez::Settings initial{};
  initial.fan_threshold = 50;
  initial.log_max_bytes = initial.fan_threshold * 1024;
  uint64_t gen0 = 0;
  TEST_ASSERT_TRUE(ez::settings_shm_publish(initial, &gen0));
  TEST_ASSERT_EQ_U64(1, gen0);

  std::atomic<bool> done{false};
  std::atomic<int> tear_errors{0};

  auto reader_fn = [&]() {
    uint64_t last_seen = 0;
    while (!done.load(std::memory_order_acquire)) {
      ez::Settings snap{};
      uint64_t gen = 0;
      if (!ez::settings_shm_read(&snap, &gen)) {
        tear_errors.fetch_add(1, std::memory_order_relaxed);
        break;
      }
      if (gen < last_seen) {
        tear_errors.fetch_add(1, std::memory_order_relaxed);
        break;
      }
      last_seen = gen;
      if (snap.log_max_bytes != snap.fan_threshold * 1024) {
        tear_errors.fetch_add(1, std::memory_order_relaxed);
        break;
      }
    }
  };

  std::thread r1(reader_fn);
  std::thread r2(reader_fn);

  for (int i = 1; i <= 300; ++i) {
    ez::Settings next{};
    next.fan_threshold = 10 + (i % 80);
    next.log_max_bytes = next.fan_threshold * 1024;
    uint64_t out_gen = 0;
    if (!ez::settings_shm_publish(next, &out_gen)) {
      tear_errors.fetch_add(1, std::memory_order_relaxed);
      break;
    }
  }

  done.store(true, std::memory_order_release);
  r1.join();
  r2.join();

  uint64_t final_gen = 0;
  const ez::Settings final_snap = ez::settings_current(&final_gen);
  ez::settings_shm_set_path_for_test(nullptr);
  unlink(tmpl);

  TEST_ASSERT_EQ_INT(0, tear_errors.load());
  TEST_ASSERT_EQ_U64(301, final_gen);
  TEST_ASSERT_EQ_INT(10 + (300 % 80), final_snap.fan_threshold);
  return 0;
}

/* An unrecognised level must fall back to the default, not to off. */
static int test_log_level_invalid_falls_back(void) {
  const std::string path = temp_ini_path();
  TEST_ASSERT_TRUE(!path.empty());

  FILE *f = fopen(path.c_str(), "w");
  TEST_ASSERT_TRUE(f != nullptr);
  fputs("[meta]\nschema_version=1\n\n[logging]\nlevel=verbose\n", f);
  fclose(f);

  ez::Settings out{};
  TEST_ASSERT_TRUE(ez::settings_load_file(path.c_str(), &out));
  TEST_ASSERT_EQ_INT(ez::kLogLevelDefault, out.log_level);

  unlink(path.c_str());
  return 0;
}

/* max_bytes takes raw bytes or a k/m suffix, and is clamped rather than
 * rejected: a hand-edited config must never yield a 0-byte cap (which the
 * logger would read as "disable rotation") or an absurd one. */
static int test_log_max_bytes_parse_policy(void) {
  struct Case {
    const char *text;
    int want;
  };
  const Case cases[] = {
      {"262144", 262144},
      {"786432", ez::kLogMaxBytesDefault},
      {"512k", 512 * 1024},
      {"2m", 2 * 1024 * 1024},
      {"1", ez::kLogMaxBytesMin},          /* below floor -> floor */
      {"65535", ez::kLogMaxBytesMin},
      {"0", ez::kLogMaxBytesDefault},      /* 0 means "default" */
      {"-5", ez::kLogMaxBytesDefault},
      {"999999999", ez::kLogMaxBytesMax},  /* above ceiling -> ceiling */
      {"512m", ez::kLogMaxBytesMax},
      {"verbose", ez::kLogMaxBytesDefault}, /* unparseable */
      {"12x", ez::kLogMaxBytesDefault},     /* junk suffix */
  };

  for (const Case &c : cases) {
    const std::string path = temp_ini_path();
    TEST_ASSERT_TRUE(!path.empty());

    FILE *f = fopen(path.c_str(), "w");
    TEST_ASSERT_TRUE(f != nullptr);
    fprintf(f, "[meta]\nschema_version=1\n\n[logging]\nmax_bytes=%s\n", c.text);
    fclose(f);

    ez::Settings out{};
    TEST_ASSERT_TRUE(ez::settings_load_file(path.c_str(), &out));
    TEST_ASSERT_EQ_INT(c.want, out.log_max_bytes);

    unlink(path.c_str());
  }
  return 0;
}

/* A config that predates the key must keep the default rather than land on 0. */
static int test_log_max_bytes_absent_keeps_default(void) {
  const std::string path = temp_ini_path();
  TEST_ASSERT_TRUE(!path.empty());

  FILE *f = fopen(path.c_str(), "w");
  TEST_ASSERT_TRUE(f != nullptr);
  fputs("[meta]\nschema_version=1\n\n[logging]\nlevel=debug\n", f);
  fclose(f);

  ez::Settings out{};
  TEST_ASSERT_TRUE(ez::settings_load_file(path.c_str(), &out));
  TEST_ASSERT_EQ_INT(ez::kLogLevelDebug, out.log_level);
  TEST_ASSERT_EQ_INT(ez::kLogMaxBytesDefault, out.log_max_bytes);

  unlink(path.c_str());
  return 0;
}

static int test_language_ar_roundtrip(void) {
  const std::string path = temp_ini_path();
  TEST_ASSERT_TRUE(!path.empty());

  ez::Settings in{};
  in.ui_lang = ez::kUiLanguageAr;
  TEST_ASSERT_TRUE(ez::settings_serialize(in).find("language=ar") !=
                   std::string::npos);
  TEST_ASSERT_TRUE(ez::settings_save_file(path.c_str(), in));

  ez::Settings out{};
  TEST_ASSERT_TRUE(ez::settings_load_file(path.c_str(), &out));
  TEST_ASSERT_EQ_INT(ez::kUiLanguageAr, out.ui_lang);

  FILE *f = fopen(path.c_str(), "w");
  TEST_ASSERT_TRUE(f != nullptr);
  fputs("[meta]\nschema_version=1\n\n[toolbox]\nlanguage=ar-SA\n", f);
  fclose(f);
  TEST_ASSERT_TRUE(ez::settings_load_file(path.c_str(), &out));
  TEST_ASSERT_EQ_INT(ez::kUiLanguageAr, out.ui_lang);

  unlink(path.c_str());
  return 0;
}

static int test_language_new_locales_roundtrip(void) {
  const std::string path = temp_ini_path();
  TEST_ASSERT_TRUE(!path.empty());

  struct {
    int value;
    const char *canonical;
    const char *alias;
  } const cases[] = {
      {ez::kUiLanguageZhHant, "zh-Hant", "zh-TW"},
      {ez::kUiLanguageJa, "ja", "ja-JP"},
      {ez::kUiLanguageFr, "fr", "fr-FR"},
      {ez::kUiLanguageDe, "de", "deutsch"},
      {ez::kUiLanguageKo, "ko", "ko-KR"},
      {ez::kUiLanguageEs, "es", "es-MX"},
      {ez::kUiLanguagePtBr, "pt-BR", "portuguese"},
      {ez::kUiLanguageIt, "it", "italiano"},
      {ez::kUiLanguageRu, "ru", "ru-RU"},
      {ez::kUiLanguagePl, "pl", "polski"},
      {ez::kUiLanguageTh, "th", "thai"},
      {ez::kUiLanguageNl, "nl", "nederlands"},
      {ez::kUiLanguageFi, "fi", "finnish"},
      {ez::kUiLanguageSv, "sv", "swedish"},
      {ez::kUiLanguageDa, "da", "danish"},
      {ez::kUiLanguageNo, "no", "norsk"},
      {ez::kUiLanguageTr, "tr", "turkish"},
      {ez::kUiLanguageCs, "cs", "czech"},
      {ez::kUiLanguageHu, "hu", "magyar"},
      {ez::kUiLanguageEl, "el", "greek"},
      {ez::kUiLanguageRo, "ro", "romanian"},
      {ez::kUiLanguageVi, "vi", "vietnamese"},
      {ez::kUiLanguageId, "id", "indonesia"},
      {ez::kUiLanguageUk, "uk", "ukrainian"},
      {ez::kUiLanguagePtPt, "pt-PT", "pt-pt"},
  };

  for (const auto &c : cases) {
    ez::Settings in{};
    in.ui_lang = c.value;
    const std::string text = ez::settings_serialize(in);
    TEST_ASSERT_TRUE(text.find(std::string("language=") + c.canonical) !=
                     std::string::npos);
    TEST_ASSERT_TRUE(ez::settings_save_file(path.c_str(), in));

    ez::Settings out{};
    TEST_ASSERT_TRUE(ez::settings_load_file(path.c_str(), &out));
    TEST_ASSERT_EQ_INT(c.value, out.ui_lang);

    FILE *f = fopen(path.c_str(), "w");
    TEST_ASSERT_TRUE(f != nullptr);
    fprintf(f, "[meta]\nschema_version=1\n\n[toolbox]\nlanguage=%s\n",
            c.alias);
    fclose(f);
    TEST_ASSERT_TRUE(ez::settings_load_file(path.c_str(), &out));
    TEST_ASSERT_EQ_INT(c.value, out.ui_lang);
  }

  unlink(path.c_str());
  return 0;
}

static int test_legacy_kstuff_section_is_ignored(void) {
  std::string path = temp_ini_path();
  TEST_ASSERT_TRUE(!path.empty());
  FILE *f = fopen(path.c_str(), "w");
  TEST_ASSERT_TRUE(f != nullptr);
  fputs("[meta]\n"
        "schema_version=1\n"
        "\n[toolbox]\n"
        "language=zh-Hans\n"
        "\n[kstuff]\n"
        "autoload=true\n",
        f);
  fclose(f);

  ez::Settings out{};
  TEST_ASSERT_TRUE(ez::settings_load_file(path.c_str(), &out));
  TEST_ASSERT_EQ_INT(ez::kUiLanguageZhHans, out.ui_lang);
  TEST_ASSERT_TRUE(ez::settings_serialize(out).find("[kstuff]\n") ==
                   std::string::npos);

  unlink(path.c_str());
  return 0;
}

static int test_clamp_fan_threshold(void) {
  TEST_ASSERT_EQ_INT(ez::kFanAutomaticThresholdCelsius,
                     ez::Settings{}.fan_threshold);
  TEST_ASSERT_EQ_INT(ez::kFanThresholdMinCelsius,
                     ez::clamp_fan_threshold(-5));
  TEST_ASSERT_EQ_INT(ez::kFanThresholdMinCelsius,
                     ez::clamp_fan_threshold(ez::kFanThresholdMinCelsius));
  TEST_ASSERT_EQ_INT(ez::kFanAutomaticThresholdCelsius,
                     ez::clamp_fan_threshold(
                         ez::kFanAutomaticThresholdCelsius));
  TEST_ASSERT_EQ_INT(ez::kFanThresholdMaxCelsius,
                     ez::clamp_fan_threshold(ez::kFanThresholdMaxCelsius));
  TEST_ASSERT_EQ_INT(ez::kFanThresholdMaxCelsius,
                     ez::clamp_fan_threshold(140));
  return 0;
}

static int test_overlay_edge_and_align(void) {
  const std::string path = temp_ini_path();
  TEST_ASSERT_TRUE(!path.empty());

  struct {
    const char *edge;
    int expected_pos;
    const char *edge_canonical;
  } const edges[] = {
      {"top", 0, "top"},
      {"bottom", 2, "bottom"},
  };
  for (const auto &c : edges) {
    FILE *f = fopen(path.c_str(), "w");
    TEST_ASSERT_TRUE(f != nullptr);
    fprintf(f, "[meta]\nschema_version=1\n\n[overlay]\nedge=%s\n", c.edge);
    fclose(f);
    ez::Settings out{};
    TEST_ASSERT_TRUE(ez::settings_load_file(path.c_str(), &out));
    TEST_ASSERT_EQ_INT(c.expected_pos, out.overlay_pos);
    TEST_ASSERT_EQ_INT(ez::kOverlayAlignCenter, out.overlay_align);
    TEST_ASSERT_TRUE(ez::settings_serialize(out).find(
                         std::string("edge=") + c.edge_canonical) !=
                     std::string::npos);
  }

  struct {
    const char *align;
    int expected;
    const char *canonical;
  } const aligns[] = {
      {"left", ez::kOverlayAlignLeft, "left"},
      {"center", ez::kOverlayAlignCenter, "center"},
      {"right", ez::kOverlayAlignRight, "right"},
  };
  for (const auto &c : aligns) {
    FILE *f = fopen(path.c_str(), "w");
    TEST_ASSERT_TRUE(f != nullptr);
    fprintf(f,
            "[meta]\nschema_version=1\n\n[overlay]\nedge=top\nalign=%s\n",
            c.align);
    fclose(f);
    ez::Settings out{};
    TEST_ASSERT_TRUE(ez::settings_load_file(path.c_str(), &out));
    TEST_ASSERT_EQ_INT(0, out.overlay_pos);
    TEST_ASSERT_EQ_INT(c.expected, out.overlay_align);
    TEST_ASSERT_TRUE(ez::settings_serialize(out).find(
                         std::string("align=") + c.canonical) !=
                     std::string::npos);
  }

  unlink(path.c_str());
  return 0;
}

static int test_overlay_font_and_order(void) {
  TEST_ASSERT_EQ_INT(ez::kOverlayFontPtMedium,
                     ez::overlay_font_pt(ez::kOverlayFontMedium));
  TEST_ASSERT_EQ_INT(ez::kOverlayFontPtSmall,
                     ez::overlay_font_pt(ez::kOverlayFontSmall));
  TEST_ASSERT_EQ_INT(ez::kOverlayFontPtLarge,
                     ez::overlay_font_pt(ez::kOverlayFontLarge));
  TEST_ASSERT_STREQ("medium", ez::overlay_font_size_name(
                                  ez::kOverlayFontMedium));
  TEST_ASSERT_STREQ("fps", ez::overlay_metric_name(ez::kOverlayMetricFps));
  TEST_ASSERT_STREQ("memory",
                    ez::overlay_metric_name(ez::kOverlayMetricMemory));

  ez::Settings s{};
  TEST_ASSERT_EQ_INT(1, ez::overlay_metric_position(s.overlay_order,
                                                       ez::kOverlayMetricFps));
  TEST_ASSERT_EQ_INT(6, ez::overlay_metric_position(s.overlay_order,
                                                       ez::kOverlayMetricFan));
  ez::overlay_move_metric(s.overlay_order, ez::kOverlayMetricFan, 1);
  TEST_ASSERT_EQ_INT(ez::kOverlayMetricFan, s.overlay_order[0]);
  TEST_ASSERT_EQ_INT(ez::kOverlayMetricFps, s.overlay_order[1]);
  TEST_ASSERT_EQ_INT(1, ez::overlay_metric_position(s.overlay_order,
                                                       ez::kOverlayMetricFan));
  ez::overlay_move_metric(s.overlay_order, ez::kOverlayMetricFps, 6);
  TEST_ASSERT_EQ_INT(ez::kOverlayMetricFps, s.overlay_order[5]);

  std::string path = temp_ini_path();
  TEST_ASSERT_TRUE(!path.empty());
  FILE *f = fopen(path.c_str(), "w");
  TEST_ASSERT_TRUE(f != nullptr);
  fputs("[meta]\nschema_version=1\n\n[overlay]\n"
        "font_size=large\norder=fan,ip,ram\n",
        f);
  fclose(f);
  ez::Settings out{};
  TEST_ASSERT_TRUE(ez::settings_load_file(path.c_str(), &out));
  TEST_ASSERT_EQ_INT(ez::kOverlayFontLarge, out.overlay_font_size);
  TEST_ASSERT_EQ_INT(ez::kOverlayMetricFan, out.overlay_order[0]);
  TEST_ASSERT_EQ_INT(ez::kOverlayMetricIp, out.overlay_order[1]);
  TEST_ASSERT_EQ_INT(ez::kOverlayMetricMemory, out.overlay_order[2]);
  TEST_ASSERT_EQ_INT(ez::kOverlayMetricFps, out.overlay_order[3]);
  TEST_ASSERT_TRUE(ez::settings_serialize(out).find("font_size=large") !=
                   std::string::npos);
  TEST_ASSERT_TRUE(ez::settings_serialize(out).find(
                       "order=fan,ip,memory,fps,cpu,gpu") != std::string::npos);

  f = fopen(path.c_str(), "w");
  TEST_ASSERT_TRUE(f != nullptr);
  fputs("[meta]\nschema_version=1\n\n[overlay]\nfont_size=tiny\norder=\n", f);
  fclose(f);
  ez::Settings invalid{};
  TEST_ASSERT_TRUE(ez::settings_load_file(path.c_str(), &invalid));
  TEST_ASSERT_EQ_INT(ez::kOverlayFontMedium, invalid.overlay_font_size);
  TEST_ASSERT_EQ_INT(ez::kOverlayMetricFps, invalid.overlay_order[0]);
  TEST_ASSERT_EQ_INT(ez::kOverlayMetricFan, invalid.overlay_order[5]);

  unlink(path.c_str());
  return 0;
}

extern "C" int test_settings_suite(void) {
  int failures = 0;
  failures += ez_test_run("settings_defaults_serialize", test_defaults_and_serialize_keys);
  failures += ez_test_run("settings_roundtrip_file", test_roundtrip_file);
  failures += ez_test_run("settings_missing_file_defaults", test_missing_file_defaults);
  failures += ez_test_run("settings_full_schema_roundtrip", test_full_schema_roundtrip);
  failures += ez_test_run("settings_partial_ini_defaults", test_partial_ini_keeps_defaults);
  failures += ez_test_run("settings_startup_open_after_load",
                             test_startup_open_after_load_parse_policy);
  failures += ez_test_run("settings_rest_mode_delay",
                             test_rest_mode_delay_parse_policy);
  failures += ez_test_run("settings_serialize_overlay_keys", test_serialize_contains_overlay_keys);
  failures += ez_test_run("settings_overlay_edge_and_align",
                             test_overlay_edge_and_align);
  failures += ez_test_run("settings_overlay_font_and_order",
                             test_overlay_font_and_order);
  failures += ez_test_run("settings_empty_file_defaults", test_empty_file_loads_defaults);
  failures += ez_test_run("settings_store_snapshot_update",
                             test_settings_store_snapshot_update);
  failures += ez_test_run("settings_config_stamp_atomic_replace",
                             test_config_stamp_and_atomic_replace);
  failures += ez_test_run("settings_diff_and_patch_merge",
                             test_diff_and_patch_preserves_external_edits);
  failures += ez_test_run("settings_seqlock_shm_concurrency",
                             test_seqlock_shm_concurrent_publish_and_read);
  failures += ez_test_run("settings_log_level_invalid",
                             test_log_level_invalid_falls_back);
  failures += ez_test_run("settings_log_max_bytes_policy",
                             test_log_max_bytes_parse_policy);
  failures += ez_test_run("settings_log_max_bytes_absent",
                             test_log_max_bytes_absent_keeps_default);
  failures += ez_test_run("settings_language_ar", test_language_ar_roundtrip);
  failures += ez_test_run("settings_language_new_locales",
                             test_language_new_locales_roundtrip);
  failures += ez_test_run("settings_legacy_kstuff_section_ignored",
                             test_legacy_kstuff_section_is_ignored);
  failures += ez_test_run("settings_clamp_fan_threshold",
                             test_clamp_fan_threshold);
  return failures;
}
