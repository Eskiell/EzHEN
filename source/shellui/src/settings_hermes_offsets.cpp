/*
 * Copyright (C) 2025 etaHEN / LightningMods
 * Copyright (C) 2026 ItsJokerZz
 * Copyright (C) 2026 EzHEN
 *
 * Row association adapted from nexHEN c8c04e5f5341e568cd44eaf33918e67bade279f9,
 * source/shellui/hbc/source/settings.cpp. SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "settings_hermes_offsets.hpp"

namespace ez::hermes {
namespace {
constexpr std::string_view kSettingsItem = "id_debug_settings";
constexpr std::string_view kSettingsTest = "debug-settings";
constexpr unsigned char kStockLabel[] = {
    0x05, 0x26, 'D', 0x00, 'e', 0x00, 'b', 0x00, 'u', 0x00,
    'g',  0x00, ' ', 0x00, 'S', 0x00, 'e', 0x00, 't', 0x00,
    't',  0x00, 'i', 0x00, 'n', 0x00, 'g', 0x00, 's', 0x00,
};

bool find_unique_string(const HermesImage &image, std::string_view text,
                         uint32_t *id) {
  size_t matches = 0;
  for (uint32_t i = 0; i < image.strings; ++i) {
    size_t offset = 0, length = 0;
    if (!hermes_string(image, i, &offset, &length) || length != text.size() ||
        std::memcmp(image.data + offset, text.data(), length) != 0)
      continue;
    if (++matches != 1)
      return false;
    *id = i;
  }
  return matches == 1;
}

bool stock_label_offset(const HermesImage &image, uint32_t id, size_t *offset) {
  if (id >= image.strings)
    return false;

  const size_t slot = image.string_table + static_cast<size_t>(id) * 4;
  if (!range_contains(image.size, slot, 4))
    return false;

  const uint32_t packed = read_u32le(image.data + slot);
  if (!(packed & 1))
    return false;

  size_t relative = (packed >> 1) & 0x7fffff;
  size_t units = packed >> 24;
  if (units == 0xff) {
    if (relative >= image.overflow_count)
      return false;
    const size_t entry = image.overflow_table + relative * 8;
    if (!range_contains(image.size, entry, 8))
      return false;
    relative = read_u32le(image.data + entry);
    units = read_u32le(image.data + entry + 4);
  }

  if (units != sizeof(kStockLabel) / 2 ||
      !range_contains(image.string_storage_size, relative, sizeof(kStockLabel)))
    return false;

  const size_t at = image.string_storage + relative;
  if (!range_contains(image.size, at, sizeof(kStockLabel)) ||
      std::memcmp(image.data + at, kStockLabel, sizeof(kStockLabel)) != 0)
    return false;
  *offset = at;
  return true;
}
} // namespace

bool resolve_settings_label(const BufferView &view, size_t *offset) {
  if (!view.data || !offset)
    return false;

  HermesImage image{};
  if (!hermes_open(view, &image))
    return false;

  uint32_t item = 0, test = 0;
  if (!find_unique_string(image, kSettingsItem, &item) ||
      !find_unique_string(image, kSettingsTest, &test) || item > 0xffff ||
      test > 0xffff ||
      !range_contains(image.size, image.value_buffer, image.value_buffer_size))
    return false;

  // nexHEN associates three consecutive short-string values: item, label, test.
  // Decode the serialized value runs so a similar byte sequence in code or in
  // a differently typed literal cannot be mistaken for the Settings row.
  constexpr size_t widths[8] = {0, 0, 0, 8, 4, 2, 1, 4};
  constexpr unsigned char kShortString = 5;
  size_t at = image.value_buffer;
  const size_t end = at + image.value_buffer_size;
  size_t matches = 0;
  uint32_t label = 0;
  while (at < end) {
    const unsigned char tag = image.data[at++];
    size_t count = tag & 0x0f;
    if (tag & 0x80) {
      if (at == end)
        return false;
      count = (count << 8) | image.data[at++];
    }
    const unsigned char kind = (tag >> 4) & 7;
    const size_t width = widths[kind];
    if (count == 0 || (width && count > (end - at) / width))
      return false;

    if (kind == kShortString && count >= 3) {
      for (size_t i = 0; i + 2 < count; ++i) {
        const size_t entry = at + i * 2;
        if (read_u16le(image.data + entry) != item ||
            read_u16le(image.data + entry + 4) != test)
          continue;
        if (++matches != 1)
          return false;
        label = read_u16le(image.data + entry + 2);
      }
    }
    at += count * width;
  }

  size_t resolved = 0;
  if (matches != 1 || !stock_label_offset(image, label, &resolved))
    return false;
  *offset = resolved;
  return true;
}
} // namespace ez::hermes
