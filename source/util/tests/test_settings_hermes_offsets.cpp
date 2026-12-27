/* Host tests for nexHEN-derived Settings label offset resolution. */
#include "test_harness.h"
#include "settings_hermes_offsets.hpp"
#include "settings_bundle_patch.hpp"

#include <algorithm>
#include <limits>
#include <string>
#include <vector>

namespace {
using namespace ez::hermes;

constexpr unsigned char kStockLabel[] = {
    0x05, 0x26, 'D', 0x00, 'e', 0x00, 'b', 0x00, 'u', 0x00,
    'g',  0x00, ' ', 0x00, 'S', 0x00, 'e', 0x00, 't', 0x00,
    't',  0x00, 'i', 0x00, 'n', 0x00, 'g', 0x00, 's', 0x00,
};
constexpr size_t kUnresolved = std::numeric_limits<size_t>::max();

size_t align4(size_t value) { return (value + 3) & ~size_t(3); }

void put32(std::vector<unsigned char> &data, size_t at, uint32_t value) {
  for (size_t i = 0; i < 4; ++i)
    data[at + i] = static_cast<unsigned char>(value >> (8 * i));
}

struct Fixture {
  std::vector<unsigned char> bytes;
  size_t strings = 0;
  size_t label_entry = 0;
  size_t label_at = 0;
  size_t item_at = 0;
  size_t value_at = 0;
  size_t code_at = 0;

  explicit Fixture(size_t padding = 0, bool duplicate_row = false,
                    bool duplicate_selector = false) {
    std::vector<std::string> texts = {
        "padding" + std::string(padding, 'p'), "id_debug_settings",
        "debug-settings",
        std::string(reinterpret_cast<const char *>(kStockLabel), sizeof(kStockLabel)),
        "other-label", "NPXS40008", "pssettings:play", "debug_settings",
    };
    if (duplicate_selector)
      texts.push_back("id_debug_settings");

    std::vector<unsigned char> storage;
    std::vector<uint32_t> entries;
    for (size_t i = 0; i < texts.size(); ++i) {
      const bool utf16 = i == 3;
      if (utf16 && (storage.size() & 1))
        storage.push_back(0);
      const size_t relative = storage.size();
      const size_t units = utf16 ? texts[i].size() / 2 : texts[i].size();
      entries.push_back(static_cast<uint32_t>((relative << 1) |
          (units << 24) | (utf16 ? 1 : 0)));
      storage.insert(storage.end(), texts[i].begin(), texts[i].end());
    }

    const size_t functions = 1 + padding % 3;
    strings = align4(128 + functions * kHbcFunctionHeaderSize);
    const size_t string_storage = align4(strings + entries.size() * 4);
    const size_t arrays = align4(string_storage + storage.size());
    const size_t keys = arrays + 4;
    value_at = keys + 4;
    const size_t value_size = duplicate_row ? 13 : 7;
    code_at = align4(value_at + value_size);
    bytes.resize(code_at + 16 + kHbcFooterSha1Size);
    std::copy(kHermesMagic.begin(), kHermesMagic.end(), bytes.begin());
    put32(bytes, 8, 89);
    put32(bytes, 0x20, static_cast<uint32_t>(bytes.size()));
    put32(bytes, 0x28, static_cast<uint32_t>(functions));
    put32(bytes, 0x34, static_cast<uint32_t>(entries.size()));
    put32(bytes, 0x3c, static_cast<uint32_t>(storage.size()));
    put32(bytes, 0x50, 4);
    put32(bytes, 0x54, 4);
    put32(bytes, 0x58, static_cast<uint32_t>(value_size));
    for (size_t i = 0; i < functions; ++i) {
      put32(bytes, 128 + i * kHbcFunctionHeaderSize,
            static_cast<uint32_t>(code_at));
      put32(bytes, 132 + i * kHbcFunctionHeaderSize, 16);
    }
    for (size_t i = 0; i < entries.size(); ++i)
      put32(bytes, strings + i * 4, entries[i]);
    std::copy(storage.begin(), storage.end(), bytes.begin() + string_storage);
    label_entry = strings + 3 * 4;
    label_at = string_storage + ((entries[3] >> 1) & 0x7fffff);
    item_at = string_storage + ((entries[1] >> 1) & 0x7fffff);
    bytes[value_at] = duplicate_row ? 0x56 : 0x53;
    const unsigned char row[] = {1, 0, 3, 0, 2, 0};
    std::copy(std::begin(row), std::end(row), bytes.begin() + value_at + 1);
    if (duplicate_row) {
      std::copy(std::begin(row), std::end(row), bytes.begin() + value_at + 7);
      // A second row is ambiguous even when its label is not the stock one.
      bytes[value_at + 9] = 4;
    }
    bytes[code_at] = kOpRet;
  }

  BufferView view() { return {bytes.data(), bytes.size()}; }
};

int rejected_without_changes(Fixture &fixture) {
  const auto before = fixture.bytes;
  size_t offset = kUnresolved;
  TEST_ASSERT_TRUE(!resolve_settings_label(fixture.view(), &offset));
  TEST_ASSERT_EQ_U64(kUnresolved, offset);
  TEST_ASSERT_TRUE(before == fixture.bytes);
  return 0;
}

int test_resolves_relocated_label_and_keeps_image_unchanged() {
  size_t previous = 0;
  for (size_t padding : {size_t(0), size_t(37)}) {
    Fixture fixture(padding);
    const auto before = fixture.bytes;
    size_t offset = kUnresolved;
    TEST_ASSERT_TRUE(resolve_settings_label(fixture.view(), &offset));
    TEST_ASSERT_EQ_U64(fixture.label_at, offset);
    TEST_ASSERT_MEMEQ(kStockLabel, fixture.bytes.data() + offset, sizeof(kStockLabel));
    TEST_ASSERT_TRUE(before == fixture.bytes);
    TEST_ASSERT_TRUE(offset != previous);
    previous = offset;
  }
  return 0;
}

int test_missing_or_duplicate_selectors_are_rejected() {
  Fixture missing;
  missing.bytes[missing.item_at] = 'x';
  TEST_ASSERT_EQ_INT(0, rejected_without_changes(missing));
  Fixture duplicate(0, false, true);
  TEST_ASSERT_EQ_INT(0, rejected_without_changes(duplicate));
  return 0;
}

int test_missing_or_ambiguous_rows_are_rejected() {
  Fixture missing;
  missing.bytes[missing.value_at + 1] = 0;
  TEST_ASSERT_EQ_INT(0, rejected_without_changes(missing));
  Fixture duplicate(0, true);
  TEST_ASSERT_EQ_INT(0, rejected_without_changes(duplicate));
  return 0;
}

int test_only_the_row_referenced_utf16_stock_label_is_accepted() {
  Fixture unrelated;
  unrelated.bytes[unrelated.value_at + 3] = 4;
  TEST_ASSERT_EQ_INT(0, rejected_without_changes(unrelated));
  Fixture patched;
  patched.bytes[patched.label_at + 2] = 'O';
  TEST_ASSERT_EQ_INT(0, rejected_without_changes(patched));
  Fixture ascii_flag;
  ascii_flag.bytes[ascii_flag.label_entry] &= ~1;
  TEST_ASSERT_EQ_INT(0, rejected_without_changes(ascii_flag));
  return 0;
}

int test_code_or_differently_typed_bytes_are_not_rows() {
  Fixture code;
  std::copy(code.bytes.begin() + code.value_at + 1,
            code.bytes.begin() + code.value_at + 7,
            code.bytes.begin() + code.code_at + 4);
  code.bytes[code.value_at + 1] = 0;
  TEST_ASSERT_EQ_INT(0, rejected_without_changes(code));
  Fixture byte_values;
  byte_values.bytes[byte_values.value_at] = 0x66;
  TEST_ASSERT_EQ_INT(0, rejected_without_changes(byte_values));
  return 0;
}

int test_malformed_sections_literals_and_strings_are_rejected() {
  Fixture strings;
  put32(strings.bytes, 0x34, UINT32_MAX);
  TEST_ASSERT_EQ_INT(0, rejected_without_changes(strings));
  Fixture values;
  put32(values.bytes, 0x58, UINT32_MAX);
  TEST_ASSERT_EQ_INT(0, rejected_without_changes(values));
  Fixture run;
  run.bytes[run.value_at] = 0x54;
  TEST_ASSERT_EQ_INT(0, rejected_without_changes(run));
  Fixture storage;
  put32(storage.bytes, storage.label_entry, 1u | (0x7fffffu << 1) | (15u << 24));
  TEST_ASSERT_EQ_INT(0, rejected_without_changes(storage));
  Fixture overflow;
  put32(overflow.bytes, overflow.label_entry, 1u | (0xffu << 24));
  TEST_ASSERT_EQ_INT(0, rejected_without_changes(overflow));
  return 0;
}

int test_invalid_image_and_output_are_rejected() {
  Fixture version;
  put32(version.bytes, 8, 90);
  TEST_ASSERT_EQ_INT(0, rejected_without_changes(version));
  Fixture fixture;
  size_t offset = kUnresolved;
  TEST_ASSERT_TRUE(!resolve_settings_label({nullptr, 0}, &offset));
  TEST_ASSERT_TRUE(!resolve_settings_label(fixture.view(), nullptr));
  TEST_ASSERT_EQ_U64(kUnresolved, offset);
  return 0;
}

int test_1423_integration_changes_only_resolved_label_and_footer() {
  constexpr unsigned char replacement[] = {
      0x05, 0x26, 'O', 0x00, 'n', 0x00, 'i', 0x00, 'o', 0x00,
      'n', 0x00, 'H', 0x00, 'E', 0x00, 'N', 0x00, ' ', 0x00,
      'T', 0x00, 'o', 0x00, 'o', 0x00, 'l', 0x00, 's', 0x00,
  };
  for (size_t padding : {size_t(0), size_t(37)}) {
    Fixture fixture(padding);
    auto expected = fixture.bytes;
    std::copy(std::begin(replacement), std::end(replacement),
              expected.begin() + fixture.label_at);
    const size_t footer = expected.size() - kHbcFooterSha1Size;
    sha1_hash(expected.data(), footer, expected.data() + footer);
    patch_settings_bundle(fixture.bytes.data(),
                            static_cast<int>(fixture.bytes.size()), 0x14230000);
    TEST_ASSERT_TRUE(fixture.bytes == expected);
    patch_settings_bundle(fixture.bytes.data(),
                            static_cast<int>(fixture.bytes.size()), 0x14230000);
    TEST_ASSERT_TRUE(fixture.bytes == expected);
  }
  return 0;
}

int test_integration_keeps_legacy_unknown_and_ambiguous_bundles_unchanged() {
  for (uint32_t version : {0x13600000u, 0x14010000u, 0u}) {
    Fixture fixture;
    const auto before = fixture.bytes;
    patch_settings_bundle(fixture.bytes.data(),
                            static_cast<int>(fixture.bytes.size()), version);
    TEST_ASSERT_TRUE(fixture.bytes == before);
  }
  Fixture ambiguous(0, false, true);
  const auto before = ambiguous.bytes;
  patch_settings_bundle(ambiguous.bytes.data(),
                          static_cast<int>(ambiguous.bytes.size()), 0x14230000);
  TEST_ASSERT_TRUE(ambiguous.bytes == before);
  return 0;
}
} // namespace

extern "C" int test_settings_hermes_offsets_suite(void) {
  int failures = 0;
  failures += ez_test_run("settings_offsets.relocated_stock_label",
                          test_resolves_relocated_label_and_keeps_image_unchanged);
  failures += ez_test_run("settings_offsets.unique_selectors",
                          test_missing_or_duplicate_selectors_are_rejected);
  failures += ez_test_run("settings_offsets.unique_rows",
                          test_missing_or_ambiguous_rows_are_rejected);
  failures += ez_test_run("settings_offsets.stock_label_association",
                          test_only_the_row_referenced_utf16_stock_label_is_accepted);
  failures += ez_test_run("settings_offsets.reject_unrelated_bytes",
                          test_code_or_differently_typed_bytes_are_not_rows);
  failures += ez_test_run("settings_offsets.malformed_ranges",
                          test_malformed_sections_literals_and_strings_are_rejected);
  failures += ez_test_run("settings_offsets.invalid_image",
                          test_invalid_image_and_output_are_rejected);
  failures += ez_test_run("settings_offsets.1423_integration",
                          test_1423_integration_changes_only_resolved_label_and_footer);
  failures += ez_test_run("settings_offsets.integration_rejection",
                          test_integration_keeps_legacy_unknown_and_ambiguous_bundles_unchanged);
  return failures;
}
