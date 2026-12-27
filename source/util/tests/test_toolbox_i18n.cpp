/* Host unit tests for shellui toolbox_i18n. */
#include "test_harness.h"

#include "toolbox_i18n.hpp"
#include <ez/notify_i18n.h>

#include <cstring>
#include <string>

extern "C" void ez_test_system_language_configure(int result, int value);

using namespace toolbox_i18n;

static int test_english_catalog(Lang lang) {
  set_lang(lang);
  TEST_ASSERT_STREQ("★EzHEN Toolbox", tr("root.title"));
  TEST_ASSERT_STREQ("Cheats", tr("cheats.link"));
  TEST_ASSERT_STREQ("Enable/disable %s for %s", tr("cheats.enable_fmt"));
  TEST_ASSERT_STREQ("Remote Play pairing cancelled.",
                    ez_notify_tr("notify.remote_play.pairing_cancelled"));
  return 0;
}

static int test_default_zh(void) {
  return test_english_catalog(Lang::ZhHans);
}

static int test_en(void) {
  set_lang(Lang::En);
  TEST_ASSERT_TRUE(std::strcmp(tr("root.title"), "★EzHEN Toolbox") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("group.pkg"), "Content Install & Management") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("group.game"), "Game Tools") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("group.game.sub"),
                               "Manage cheats and download the cheat "
                               "collection") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("group.display.sub"),
                               "In-game overlay, home menu display, and game "
                               "options entry") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("group.system.sub"),
                               "Fan, external storage, and disc license "
                               "activation") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("group.preferences"), "Preferences") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("startup.open_after_load"),
                               "Automatically open after EzHEN loads") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("startup.home_menu"), "Home Menu") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("log.level"), "Log output level") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("log.max_bytes"), "Log file size limit") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("boot.thanks"),
                               "Special thanks notification") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("log.info"),
                               "Information (recommended)") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("log.trace"), "Trace") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("sc.off"), "Off (no shortcut)") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("account.link"), "Account activation") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("account.warning"),
                               "You may lose your existing game saves because "
                               "the account ID will change. Continue only if "
                               "you accept that risk.") == 0);
  TEST_ASSERT_TRUE(
      std::strcmp(ez_notify_tr("notify.remote_play.pairing_cancelled"),
                  "Remote Play pairing cancelled.") == 0);
  TEST_ASSERT_TRUE(
      std::strcmp(ez_notify_tr("notify.crash.main"),
                  "EzHEN has crashed ...\n\nPlease attach /data/EzHEN/"
                  "EzHEN_crash.log to a GitHub issue: https://github.com/"
                  "Eskiell/EzHEN/issues") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("cheats.enable_fmt"),
                               "Enable/disable %s for %s") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("cheats.group.unnamed"), "Source") == 0);
  TEST_ASSERT_TRUE(
      std::strcmp(ez_notify_tr("notify.cheats.conflict"),
                  "%s conflicts with %s (%s) at 0x%s") == 0);
  TEST_ASSERT_TRUE(
      std::strcmp(ez_notify_tr("notify.boot.made_by"),
                  "Made by GPT") == 0);
  TEST_ASSERT_TRUE(
      std::strcmp(ez_notify_tr("notify.boot.thanks"),
                  "Special Thanks to: kvnhrt, Modmycon, bobrass, Eskiell, Firat17aze") == 0);
  TEST_ASSERT_TRUE(
      std::strcmp(ez_notify_tr("notify.boot.conflict"),
                  "EzHEN refused to start: %s is already running") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("payload.start_stop_fmt"),
                               "Start/stop %s (path: %s) (%s)") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("debug.np_env.sub"),
                               "Change the PlayStation Network environment "
                               "string; the console reboots after saving") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("rest.delay"),
                               "Delay toolbox activation (seconds)") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("cheats.game_menu"),
                               "★ EzHEN Cheats") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("cheats.repo.download"),
                               "Download cheat collection") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("cheats.repo.download.desc"),
                               "Thanks to TeeKay87 (Official Cheats Repo) & "
                               "PS5_Xiexiyu (Chinese Mirror Repo).") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("pkg.msg.installing"),
                               "EzHEN is installing the selected PKG") == 0);
  TEST_ASSERT_TRUE(std::strcmp(tr("pkg.msg.select_all"), "Select all") == 0);
  return 0;
}

static int test_ar(void) {
  return test_english_catalog(Lang::Ar);
}

static int test_zh_hant(void) {
  return test_english_catalog(Lang::ZhHant);
}

static int test_ja(void) {
  return test_english_catalog(Lang::Ja);
}

static int test_fr(void) {
  return test_english_catalog(Lang::Fr);
}

static int test_de(void) {
  return test_english_catalog(Lang::De);
}

static int test_ko(void) {
  return test_english_catalog(Lang::Ko);
}

static int test_es(void) {
  return test_english_catalog(Lang::Es);
}

static int test_pt_br(void) {
  return test_english_catalog(Lang::PtBr);
}

static int test_it(void) {
  return test_english_catalog(Lang::It);
}

static int test_ru(void) {
  return test_english_catalog(Lang::Ru);
}

static int test_pl(void) {
  return test_english_catalog(Lang::Pl);
}

static int test_th(void) {
  return test_english_catalog(Lang::Th);
}

static int test_apply_ui_lang(void) {
  apply_ui_lang(2);
  TEST_ASSERT_TRUE(active_lang() == Lang::En);
  TEST_ASSERT_EQ_INT(2, active_ui_lang_value());
  apply_ui_lang(1);
  TEST_ASSERT_TRUE(active_lang() == Lang::ZhHans);
  TEST_ASSERT_EQ_INT(1, active_ui_lang_value());
  apply_ui_lang(3);
  TEST_ASSERT_TRUE(active_lang() == Lang::Ar);
  TEST_ASSERT_EQ_INT(3, active_ui_lang_value());
  apply_ui_lang(4);
  TEST_ASSERT_TRUE(active_lang() == Lang::ZhHant);
  TEST_ASSERT_EQ_INT(4, active_ui_lang_value());
  apply_ui_lang(5);
  TEST_ASSERT_TRUE(active_lang() == Lang::Ja);
  TEST_ASSERT_EQ_INT(5, active_ui_lang_value());
  apply_ui_lang(6);
  TEST_ASSERT_TRUE(active_lang() == Lang::Fr);
  TEST_ASSERT_EQ_INT(6, active_ui_lang_value());
  apply_ui_lang(7);
  TEST_ASSERT_TRUE(active_lang() == Lang::De);
  TEST_ASSERT_EQ_INT(7, active_ui_lang_value());
  apply_ui_lang(8);
  TEST_ASSERT_TRUE(active_lang() == Lang::Ko);
  TEST_ASSERT_EQ_INT(8, active_ui_lang_value());
  apply_ui_lang(9);
  TEST_ASSERT_TRUE(active_lang() == Lang::Es);
  TEST_ASSERT_EQ_INT(9, active_ui_lang_value());
  apply_ui_lang(10);
  TEST_ASSERT_TRUE(active_lang() == Lang::PtBr);
  TEST_ASSERT_EQ_INT(10, active_ui_lang_value());
  apply_ui_lang(11);
  TEST_ASSERT_TRUE(active_lang() == Lang::It);
  TEST_ASSERT_EQ_INT(11, active_ui_lang_value());
  apply_ui_lang(12);
  TEST_ASSERT_TRUE(active_lang() == Lang::Ru);
  TEST_ASSERT_EQ_INT(12, active_ui_lang_value());
  apply_ui_lang(13);
  TEST_ASSERT_TRUE(active_lang() == Lang::Pl);
  TEST_ASSERT_EQ_INT(13, active_ui_lang_value());
  apply_ui_lang(14);
  TEST_ASSERT_TRUE(active_lang() == Lang::Th);
  TEST_ASSERT_EQ_INT(14, active_ui_lang_value());
  apply_ui_lang(15);
  TEST_ASSERT_TRUE(active_lang() == Lang::Nl);
  TEST_ASSERT_EQ_INT(15, active_ui_lang_value());
  apply_ui_lang(20);
  TEST_ASSERT_TRUE(active_lang() == Lang::Tr);
  TEST_ASSERT_EQ_INT(20, active_ui_lang_value());
  apply_ui_lang(25);
  TEST_ASSERT_TRUE(active_lang() == Lang::Vi);
  TEST_ASSERT_EQ_INT(25, active_ui_lang_value());
  apply_ui_lang(27);
  TEST_ASSERT_TRUE(active_lang() == Lang::Uk);
  TEST_ASSERT_EQ_INT(27, active_ui_lang_value());
  apply_ui_lang(28);
  TEST_ASSERT_TRUE(active_lang() == Lang::PtPt);
  TEST_ASSERT_EQ_INT(28, active_ui_lang_value());
  apply_ui_lang(99); /* invalid → zh */
  TEST_ASSERT_TRUE(active_lang() == Lang::ZhHans);
  return 0;
}

static int test_system_lang_follows_query(void) {
  ez_test_system_language_configure(0, 11);
  apply_system_or_ui_lang(0);
  TEST_ASSERT_TRUE(active_lang() == Lang::ZhHans);

  ez_test_system_language_configure(0, 1);
  apply_system_or_ui_lang(0);
  TEST_ASSERT_TRUE(active_lang() == Lang::En);

  ez_test_system_language_configure(0, 6);
  apply_system_or_ui_lang(0);
  TEST_ASSERT_TRUE(active_lang() == Lang::Nl);

  ez_test_system_language_configure(0, 7);
  apply_system_or_ui_lang(0);
  TEST_ASSERT_TRUE(active_lang() == Lang::PtPt);

  ez_test_system_language_configure(0, 30);
  apply_system_or_ui_lang(0);
  TEST_ASSERT_TRUE(active_lang() == Lang::Uk);

  apply_system_or_ui_lang(2);
  TEST_ASSERT_TRUE(active_lang() == Lang::En);
  ez_test_system_language_configure(0, 11);
  apply_system_or_ui_lang(2);
  TEST_ASSERT_TRUE(active_lang() == Lang::En);

  ez_test_system_language_configure(0, 1);
  return 0;
}

static int test_system_lang_query_failure_keeps_current(void) {
  set_lang(Lang::ZhHans);
  ez_test_system_language_configure(-1, 1);
  apply_system_or_ui_lang(0);
  TEST_ASSERT_TRUE(active_lang() == Lang::ZhHans);

  set_lang(Lang::En);
  ez_test_system_language_configure(-1, 11);
  apply_system_or_ui_lang(0);
  TEST_ASSERT_TRUE(active_lang() == Lang::En);

  ez_test_system_language_configure(0, 1);
  return 0;
}

static int test_missing_key(void) {
  set_lang(Lang::En);
  TEST_ASSERT_STREQ("no.such.key", tr("no.such.key"));
  return 0;
}

static int test_format(void) {
  for (Lang lang : {Lang::ZhHans, Lang::En, Lang::Ar, Lang::ZhHant,
                   Lang::Ja, Lang::Fr, Lang::De, Lang::Ko, Lang::Es,
                   Lang::PtBr, Lang::It, Lang::Ru, Lang::Pl, Lang::Th,
                   Lang::Nl, Lang::Tr, Lang::Vi, Lang::Uk, Lang::PtPt}) {
    set_lang(lang);
    TEST_ASSERT_TRUE(format("cheats.enable_fmt", "Game", "God") ==
                     "Enable/disable Game for God");
  }
  return 0;
}

static int test_nl(void) {
  return test_english_catalog(Lang::Nl);
}

static int test_tr(void) {
  return test_english_catalog(Lang::Tr);
}

static int test_vi(void) {
  return test_english_catalog(Lang::Vi);
}

static int test_uk(void) {
  return test_english_catalog(Lang::Uk);
}

static int test_pt_pt(void) {
  return test_english_catalog(Lang::PtPt);
}

extern "C" int test_toolbox_i18n_suite(void) {
  int fails = 0;
  fails += ez_test_run("i18n.default_zh", test_default_zh);
  fails += ez_test_run("i18n.en", test_en);
  fails += ez_test_run("i18n.ar", test_ar);
  fails += ez_test_run("i18n.zh_hant", test_zh_hant);
  fails += ez_test_run("i18n.ja", test_ja);
  fails += ez_test_run("i18n.fr", test_fr);
  fails += ez_test_run("i18n.de", test_de);
  fails += ez_test_run("i18n.ko", test_ko);
  fails += ez_test_run("i18n.es", test_es);
  fails += ez_test_run("i18n.pt_br", test_pt_br);
  fails += ez_test_run("i18n.it", test_it);
  fails += ez_test_run("i18n.ru", test_ru);
  fails += ez_test_run("i18n.pl", test_pl);
  fails += ez_test_run("i18n.th", test_th);
  fails += ez_test_run("i18n.nl", test_nl);
  fails += ez_test_run("i18n.tr", test_tr);
  fails += ez_test_run("i18n.vi", test_vi);
  fails += ez_test_run("i18n.uk", test_uk);
  fails += ez_test_run("i18n.pt_pt", test_pt_pt);
  fails += ez_test_run("i18n.apply_ui_lang", test_apply_ui_lang);
  fails += ez_test_run("i18n.system_lang_follows_query",
                          test_system_lang_follows_query);
  fails += ez_test_run("i18n.system_lang_query_failure_keeps_current",
                          test_system_lang_query_failure_keeps_current);
  fails += ez_test_run("i18n.missing_key", test_missing_key);
  fails += ez_test_run("i18n.format", test_format);
  return fails;
}
