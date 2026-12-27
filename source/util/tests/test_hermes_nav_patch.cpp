/* Synthetic Hermes images; no firmware binaries are used by these tests. */
#include "test_harness.h"
#include "hermes_nav_patch.hpp"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

namespace {
using namespace ez::hermes;

struct Fixture {
  size_t length = 0x1000;
  std::vector<unsigned char> data;
  std::map<std::string, uint16_t> ids;
  size_t body = 0x800;
  size_t order = 0;
  size_t values = 0;
  size_t link = 0;
  size_t icon = 0;

  explicit Fixture(unsigned shift = 0) : data(length + 16, 0) {
    body += shift * 0x20;
    std::copy(kHermesMagic.begin(), kHermesMagic.end(), data.begin());
    u32(8, 89);
    u32(0x20, length);
    u32(0x28, 3);

    std::vector<std::string> strings;
    for (unsigned i = 0; i < shift; ++i)
      strings.push_back("padding-" + std::to_string(i));
    const char *names[] = {
        "", "sendClientApplicationErrorEvent", "ApplicationErrorEventTrigger",
        "useInteractivePress", "link", "Trigger AppError",
        "homeui ApplicationErrorEvent test", "Fps", "iconId", "title",
        "download_error", "onPress", "AppInstUtilSetDefaultInstallStorageType",
        "Search", "Settings", "Profile",
    };
    strings.insert(strings.end(), std::begin(names), std::end(names));
    u32(0x34, strings.size());
    u32(0x3c, 0x300);
    u32(0x50, 12);
    u32(0x54, 8);
    u32(0x58, 8);
    const size_t table = 128 + 3 * 16;
    const size_t storage = (table + strings.size() * 4 + 3) & ~size_t(3);
    size_t relative = 0;
    for (size_t i = 0; i < strings.size(); ++i) {
      const std::string &text = strings[i];
      ids[text] = static_cast<uint16_t>(i);
      u32(table + i * 4, uint32_t(relative << 1) | uint32_t(text.size() << 24));
      std::copy(text.begin(), text.end(), data.begin() + storage + relative);
      if (text == kStockNavLinkUri)
        link = storage + relative;
      if (text == kStockNavIconUri)
        icon = storage + relative;
      relative += text.size();
    }
    order = storage + 0x300;
    values = order + 12 + 8;
    data[order] = 0x54;
    u16(order + 1, id("Fps"));
    u16(order + 3, id("Search"));
    u16(order + 5, id("Settings"));
    u16(order + 7, id("Profile"));
    data[order + 12] = 0x52;
    u16(order + 13, id("iconId"));
    u16(order + 15, id("title"));
    data[values] = 0x52;
    u16(values + 1, id("download_error"));
    u16(values + 3, id("Trigger AppError"));

    u32(128, body);
    u32(132, kButtonBodySize);
    u32(144, body + 0x100);
    u32(148, 10);
    const std::pair<size_t, unsigned char> ops[] = {
        {0x00, kOpCreateEnvironment}, {0x02, kOpGetEnvironment},
        {0x05, kOpLoadFromEnvironment}, {0x09, kOpGetByIdShort},
        {0x0e, kOpLoadConstUndefined}, {0x10, kOpCall1},
        {0x14, kOpGetById}, {0x1a, kOpStoreToEnvironment},
        {0x1e, kOpLoadFromEnvironment}, {0x22, kOpGetByIdShort},
        {0x27, kOpLoadFromEnvironment}, {0x2b, kOpGetByIdShort},
        {0x30, kOpNewObjectWithBuffer}, {0x3a, kOpCreateClosure},
        {0x3f, kOpPutById}, {0x45, kOpCall3}, {0x4b, kOpRet},
    };
    for (const auto &[offset, op] : ops)
      data[body + offset] = op;
    u16(body + 0x18, id("sendClientApplicationErrorEvent"));
    data[body + 0x21] = 5;
    data[body + 0x26] = 7;
    data[body + 0x2a] = 9;
    data[body + 0x2f] = 11;
    u16(body + 0x32, 2);
    u16(body + 0x34, 2);
    u16(body + 0x43, id("onPress"));

    const unsigned char press[] = {kOpLoadFromEnvironment, 1, 0, 13,
                                  kOpGetById, 2, 1, 3, 0, 0};
    std::copy(std::begin(press), std::end(press), data.begin() + body + 0x100);
    u16(body + 0x108, id("useInteractivePress"));
    std::fill(data.begin() + length, data.end(), 0xa5);
    sha1_hash(data.data(), length - 20, data.data() + length - 20);
  }

  uint16_t id(const char *name) const { return ids.at(name); }
  void u16(size_t at, uint16_t value) {
    data.at(at) = value & 0xff;
    data.at(at + 1) = value >> 8;
  }
  void u32(size_t at, uint32_t value) {
    for (unsigned i = 0; i < 4; ++i)
      data.at(at + i) = value >> (8 * i);
  }
  BufferView view() { return {data.data(), data.size()}; }
};

int test_derived_button_uses_image_metadata() {
  for (unsigned shift : {0u, 1u, 7u}) {
    Fixture fixture(shift);
    const auto original = fixture.data;
    NavOffsets resolved;
    TEST_ASSERT_TRUE(patch_hbc_homeui(fixture.view(), &resolved));
    TEST_ASSERT_EQ_U64(fixture.body, resolved.button_body);
    TEST_ASSERT_EQ_U64(fixture.order, resolved.icon_order);
    TEST_ASSERT_EQ_U64(fixture.values + 1, resolved.icon_value);
    TEST_ASSERT_EQ_U64(fixture.values + 3, resolved.title_value);
    TEST_ASSERT_EQ_U64(fixture.link, resolved.link_uri);
    TEST_ASSERT_EQ_U64(fixture.icon, resolved.icon_uri);
    TEST_ASSERT_MEMEQ(kNavLinkUri.data(), fixture.data.data() + fixture.link,
                      kNavLinkUri.size());
    TEST_ASSERT_MEMEQ(kNavIconUri.data(), fixture.data.data() + fixture.icon,
                      kNavIconUri.size());
    TEST_ASSERT_EQ_INT(fixture.id("Search"),
                        read_u16le(fixture.data.data() + fixture.order + 1));
    TEST_ASSERT_EQ_INT(fixture.id("ApplicationErrorEventTrigger"),
                        read_u16le(fixture.data.data() + fixture.order + 3));
    TEST_ASSERT_MEMEQ(original.data() + fixture.order + 5,
                      fixture.data.data() + fixture.order + 5, 4);
    TEST_ASSERT_EQ_INT(fixture.id("homeui ApplicationErrorEvent test"),
                        read_u16le(fixture.data.data() + fixture.values + 1));
    TEST_ASSERT_EQ_INT(fixture.id(""),
                        read_u16le(fixture.data.data() + fixture.values + 3));
    TEST_ASSERT_EQ_INT(kOpGetEnvironment, fixture.data[fixture.body]);
    TEST_ASSERT_EQ_INT(13, fixture.data[fixture.body + 6]);
    TEST_ASSERT_EQ_INT(fixture.id("useInteractivePress"),
                        read_u16le(fixture.data.data() + fixture.body + 11));
    unsigned char digest[20];
    sha1_hash(fixture.data.data(), fixture.length - 20, digest);
    TEST_ASSERT_MEMEQ(digest, fixture.data.data() + fixture.length - 20, 20);
    TEST_ASSERT_MEMEQ(original.data() + fixture.length,
                      fixture.data.data() + fixture.length, 16);
    const auto patched = fixture.data;
    TEST_ASSERT_TRUE(patch_hbc_homeui(fixture.view()));
    TEST_ASSERT_TRUE(fixture.data == patched);
  }
  return 0;
}

int test_malformed_bundle_is_unchanged() {
  for (unsigned scenario = 0; scenario < 13; ++scenario) {
    Fixture fixture;
    if (scenario == 0)
      fixture.data[0] = 0;
    if (scenario == 1)
      fixture.u32(8, 90);
    if (scenario == 2)
      fixture.u32(0x3c, 0xffffffff);
    if (scenario == 3)
      fixture.u32(0x20, fixture.data.size() + 1);
    if (scenario == 4)
      fixture.u16(fixture.body + 0x34, 9);
    if (scenario == 5)
      fixture.data[fixture.order] = 0x5f;
    if (scenario == 6)
      fixture.u32(0x58, 0xffffffff);
    if (scenario == 7)
      fixture.u32(0x58, 2);
    if (scenario == 8)
      fixture.u16(fixture.body + 0x38, 8);
    if (scenario == 9)
      fixture.u16(fixture.order + 15, fixture.id("iconId"));
    if (scenario == 10)
      fixture.data[128 + 15] = 0x20;
    if (scenario == 11)
      fixture.u16(fixture.order + 3, fixture.id("Fps"));
    if (scenario == 12)
      fixture.u16(fixture.order + 5, fixture.id("Search"));
    const auto original = fixture.data;
    TEST_ASSERT_TRUE(!patch_hbc_homeui(fixture.view()));
    TEST_ASSERT_TRUE(fixture.data == original);
  }
  return 0;
}

int test_ambiguous_factory_is_unchanged() {
  Fixture fixture;
  fixture.u32(160, fixture.body + 0x200);
  fixture.u32(164, kButtonBodySize);
  std::copy_n(fixture.data.begin() + fixture.body, kButtonBodySize,
               fixture.data.begin() + fixture.body + 0x200);
  const auto original = fixture.data;
  TEST_ASSERT_TRUE(!patch_hbc_homeui(fixture.view()));
  TEST_ASSERT_TRUE(fixture.data == original);
  return 0;
}

int test_patch_validation_is_atomic() {
  unsigned char data[] = {1, 2, 3, 4};
  const unsigned char original[] = {1, 2, 3, 4};
  const unsigned char first[] = {1}, replacement[] = {9}, wrong[] = {0};
  const BytePatch patches[] = {
      {"first", 0, first, replacement, 1},
      {"second", 3, wrong, replacement, 1},
  };
  bool wrote = false;
  TEST_ASSERT_TRUE(!apply_patches({data, sizeof(data)}, patches, 2,
                                 "test", "atomic", &wrote));
  TEST_ASSERT_TRUE(!wrote);
  TEST_ASSERT_MEMEQ(original, data, sizeof(data));
  return 0;
}

int test_ambiguous_string_ids_are_unchanged() {
  Fixture fixture;
  HermesImage image{};
  TEST_ASSERT_TRUE(hermes_open(fixture.view(), &image));
  const size_t duplicate = image.string_table +
      fixture.id("AppInstUtilSetDefaultInstallStorageType") * 4;
  const size_t link = image.string_table + fixture.id("Trigger AppError") * 4;
  fixture.u32(duplicate, read_u32le(fixture.data.data() + link));
  const auto original = fixture.data;
  TEST_ASSERT_TRUE(!patch_hbc_homeui(fixture.view()));
  TEST_ASSERT_TRUE(fixture.data == original);
  return 0;
}

int test_ambiguous_arrays_are_unchanged() {
  Fixture fixture;
  const auto bytes = fixture.data;
  fixture.u32(0x50, 24);
  std::copy_n(bytes.begin() + fixture.order, 9,
              fixture.data.begin() + fixture.order + 12);
  std::copy_n(bytes.begin() + fixture.order + 12, 16,
              fixture.data.begin() + fixture.order + 24);
  const auto original = fixture.data;
  TEST_ASSERT_TRUE(!patch_hbc_homeui(fixture.view()));
  TEST_ASSERT_TRUE(fixture.data == original);
  return 0;
}

int test_press_slot_requires_unambiguous_function_metadata() {
  for (unsigned scenario = 0; scenario < 3; ++scenario) {
    Fixture fixture;
    if (scenario == 0) {
      // Bytes outside a function must not supply a closure environment slot.
      fixture.u32(148, 0);
    } else if (scenario == 1) {
      fixture.u32(160, fixture.body + 0x200);
      fixture.u32(164, 10);
      std::copy_n(fixture.data.begin() + fixture.body + 0x100, 10,
                  fixture.data.begin() + fixture.body + 0x200);
      fixture.data[fixture.body + 0x203] = 99;
    } else {
      // Overlapping headers cannot identify a unique button factory.
      fixture.u32(160, fixture.body + 1);
      fixture.u32(164, kButtonBodySize - 1);
    }
    const auto original = fixture.data;
    TEST_ASSERT_TRUE(!patch_hbc_homeui(fixture.view()));
    TEST_ASSERT_TRUE(fixture.data == original);
  }
  return 0;
}

int test_overlapping_patches_are_rejected() {
  unsigned char data[] = {1, 2, 3, 4};
  const unsigned char original[] = {1, 2, 3, 4};
  const unsigned char first[] = {1, 2}, second[] = {2, 3};
  const unsigned char replacement[] = {9, 9};
  const BytePatch patches[] = {
      {"first", 0, first, replacement, 2},
      {"second", 1, second, replacement, 2},
  };
  bool wrote = false;
  TEST_ASSERT_TRUE(!apply_patches({data, sizeof(data)}, patches, 2,
                                  "test", "overlap", &wrote));
  TEST_ASSERT_TRUE(!wrote);
  TEST_ASSERT_MEMEQ(original, data, sizeof(data));
  return 0;
}

int test_existing_search_first_order_is_preserved() {
  Fixture fixture(3);
  fixture.u16(fixture.order + 1, fixture.id("Search"));
  fixture.u16(fixture.order + 3, fixture.id("Fps"));
  const auto original = fixture.data;
  TEST_ASSERT_TRUE(patch_hbc_homeui(fixture.view()));
  TEST_ASSERT_EQ_INT(fixture.id("Search"),
                      read_u16le(fixture.data.data() + fixture.order + 1));
  TEST_ASSERT_EQ_INT(fixture.id("ApplicationErrorEventTrigger"),
                      read_u16le(fixture.data.data() + fixture.order + 3));
  TEST_ASSERT_MEMEQ(original.data() + fixture.order + 5,
                    fixture.data.data() + fixture.order + 5, 4);
  return 0;
}
} // namespace

extern "C" int test_hermes_nav_patch_suite() {
  int failed = 0;
  failed += ez_test_run("Hermes: derive nav from moved functions and string IDs",
                        test_derived_button_uses_image_metadata);
  failed += ez_test_run("Hermes: reject malformed images without writes",
                        test_malformed_bundle_is_unchanged);
  failed += ez_test_run("Hermes: reject ambiguous button factories",
                        test_ambiguous_factory_is_unchanged);
  failed += ez_test_run("Hermes: validate all edits before writing",
                        test_patch_validation_is_atomic);
  failed += ez_test_run("Hermes: reject duplicate named string IDs",
                        test_ambiguous_string_ids_are_unchanged);
  failed += ez_test_run("Hermes: reject ambiguous navigation arrays",
                        test_ambiguous_arrays_are_unchanged);
  failed += ez_test_run("Hermes: bound press closures to unique function metadata",
                        test_press_slot_requires_unambiguous_function_metadata);
  failed += ez_test_run("Hermes: reject overlapping edits without writes",
                        test_overlapping_patches_are_rejected);
  failed += ez_test_run("Hermes: preserve Search before the EzHEN button",
                        test_existing_search_first_order_is_preserved);
  return failed;
}
