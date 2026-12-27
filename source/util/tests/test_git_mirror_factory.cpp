#include "test_harness.h"

#include "cheats/sync/cheat_catalog_registry.hpp"
#include "cheats/sync/cheat_mirror_factory.hpp"

#include <ez/settings.hpp>

#include <string>

using ez::cheats::sync::CheatCatalogRegistry;
using ez::cheats::sync::CheatMirrorId;
using ez::cheats::sync::CheatMirrorPref;
using ez::cheats::sync::CheatMirrorFactory;

static int test_auto_zh_hans_prefers_cnb(void) {
  const auto &cat = CheatCatalogRegistry::primary();
  auto pick = CheatMirrorFactory::create(CheatMirrorPref::Auto,
                                         ez::kUiLanguageZhHans, 1);
  TEST_ASSERT_TRUE(pick.primary != nullptr);
  TEST_ASSERT_TRUE(pick.fallback != nullptr);
  TEST_ASSERT_STREQ("cnb", pick.primary->name());
  TEST_ASSERT_STREQ("github", pick.fallback->name());
  const std::string url = pick.primary->archive_url(cat);
  TEST_ASSERT_STREQ("https://cnb.cool/PS5-xiexiyu/CN-Cheats-Collection/-/git/"
                    "archive/refs/heads/chinese-build.zip",
                    url.c_str());
  TEST_ASSERT_STREQ("cnb.cool", pick.primary->archive_host());
  return 0;
}

static int test_auto_english_prefers_github(void) {
  const auto &cat = CheatCatalogRegistry::primary();
  auto pick =
      CheatMirrorFactory::create(CheatMirrorPref::Auto, ez::kUiLanguageEn, 1);
  TEST_ASSERT_TRUE(pick.primary != nullptr);
  TEST_ASSERT_TRUE(pick.fallback != nullptr);
  TEST_ASSERT_STREQ("github", pick.primary->name());
  TEST_ASSERT_STREQ("cnb", pick.fallback->name());
  const std::string url = pick.primary->archive_url(cat);
  TEST_ASSERT_TRUE(url.rfind("https://codeload.github.com/", 0) == 0);
  TEST_ASSERT_TRUE(url.find(cat.slug_for(CheatMirrorId::Github)) !=
                   std::string::npos);
  TEST_ASSERT_STREQ("codeload.github.com", pick.primary->archive_host());
  return 0;
}

static int test_auto_zh_hant_uses_github(void) {
  auto pick = CheatMirrorFactory::create(CheatMirrorPref::Auto,
                                         ez::kUiLanguageZhHant, 10);
  TEST_ASSERT_STREQ("github", pick.primary->name());
  TEST_ASSERT_TRUE(pick.fallback != nullptr);
  return 0;
}

static int test_explicit_has_no_fallback(void) {
  auto gh = CheatMirrorFactory::create(CheatMirrorPref::Github,
                                       ez::kUiLanguageZhHans, 11);
  TEST_ASSERT_STREQ("github", gh.primary->name());
  TEST_ASSERT_TRUE(gh.fallback == nullptr);

  auto cnb = CheatMirrorFactory::create(CheatMirrorPref::Cnb,
                                        ez::kUiLanguageEn, 1);
  TEST_ASSERT_STREQ("cnb", cnb.primary->name());
  TEST_ASSERT_TRUE(cnb.fallback == nullptr);
  return 0;
}

static int test_parse_pref_tokens(void) {
  TEST_ASSERT_TRUE(CheatMirrorFactory::parse_pref("auto", CheatMirrorPref::Github) ==
                   CheatMirrorPref::Auto);
  TEST_ASSERT_TRUE(CheatMirrorFactory::parse_pref("github", CheatMirrorPref::Auto) ==
                   CheatMirrorPref::Github);
  TEST_ASSERT_TRUE(CheatMirrorFactory::parse_pref("cnb", CheatMirrorPref::Auto) ==
                   CheatMirrorPref::Cnb);
  TEST_ASSERT_TRUE(CheatMirrorFactory::parse_pref("nope", CheatMirrorPref::Github) ==
                   CheatMirrorPref::Github);
  TEST_ASSERT_STREQ("auto", CheatMirrorFactory::pref_name(CheatMirrorPref::Auto));
  return 0;
}

extern "C" int test_git_mirror_factory_suite(void) {
  int fails = 0;
  fails += ez_test_run("mirror.auto_zh_hans", test_auto_zh_hans_prefers_cnb);
  fails += ez_test_run("mirror.auto_en", test_auto_english_prefers_github);
  fails += ez_test_run("mirror.auto_zh_hant", test_auto_zh_hant_uses_github);
  fails += ez_test_run("mirror.explicit", test_explicit_has_no_fallback);
  fails += ez_test_run("mirror.parse", test_parse_pref_tokens);
  return fails;
}
