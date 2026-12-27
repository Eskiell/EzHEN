#include "test_harness.h"

#include <ez/app_jailbreak_policy.hpp>

static int test_any_valid_title_id_is_candidate(void) {
  using ez::app_jailbreak::is_app_candidate;
  TEST_ASSERT_TRUE(is_app_candidate("CUSA12345"));
  TEST_ASSERT_TRUE(is_app_candidate("PPSA00001"));
  TEST_ASSERT_TRUE(is_app_candidate("ITEM00001"));
  TEST_ASSERT_TRUE(!is_app_candidate(""));
  TEST_ASSERT_TRUE(!is_app_candidate("cusa12345"));
  TEST_ASSERT_TRUE(!is_app_candidate("CUSA1234/"));
  return 0;
}

extern "C" int test_app_jailbreak_policy_suite(void) {
  return ez_test_run("app_jailbreak.any_valid_title_id",
                        test_any_valid_title_id_is_candidate);
}
