/*
Copyright (C) 2025 etaHEN / LightningMods
Copyright (C) 2026 ItsJokerZz

This program is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the
Free Software Foundation; either version 3, or (at your option) any
later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; see the file COPYING. If not, see
<http://www.gnu.org/licenses/>.
*/

// Adapted from nexHEN c8c04e5f5341e568cd44eaf33918e67bade279f9.

#include "hermes_nav_patch.hpp"
#include <ez/log.h>

using namespace ez::hermes;

namespace {
constexpr size_t kHbcHeaderSize = 128;

constexpr size_t kHbcFunctionCountOffset = 0x28;
constexpr size_t kHbcStringKindCountOffset = 0x2c;
constexpr size_t kHbcIdentifierCountOffset = 0x30;
constexpr size_t kHbcStringCountOffset = 0x34;
constexpr size_t kHbcOverflowCountOffset = 0x38;
constexpr size_t kHbcStringStorageSizeOffset = 0x3c;
constexpr size_t kHbcArrayBufferSizeOffset = 0x50;
constexpr size_t kHbcKeyBufferSizeOffset = 0x54;
constexpr size_t kHbcValueBufferSizeOffset = 0x58;

constexpr unsigned char kLiteralShortString = 5;

size_t hbc_align(size_t value) { return (value + 3) & ~static_cast<size_t>(3); }
}

namespace ez::hermes {
bool hermes_open(const BufferView &hbc, HermesImage *img) {
  if (!img || !hbc.data || hbc.size < kHbcHeaderSize ||
      std::memcmp(hbc.data, kHermesMagic.data(), kHermesMagic.size()) != 0 ||
      read_u32le(hbc.data + 8) != 89)
    return false;

  const size_t file_length = read_u32le(hbc.data + kHbcFileLengthOffset);
  if (file_length < kHbcHeaderSize + kHbcFooterSha1Size ||
      file_length > hbc.size)
    return false;

  *img = {};
  img->data = hbc.data;
  img->size = file_length - kHbcFooterSha1Size;
  img->functions = read_u32le(hbc.data + kHbcFunctionCountOffset);
  img->strings = read_u32le(hbc.data + kHbcStringCountOffset);

  uint32_t kinds = read_u32le(hbc.data + kHbcStringKindCountOffset);
  uint32_t identifiers = read_u32le(hbc.data + kHbcIdentifierCountOffset);
  uint32_t overflow = read_u32le(hbc.data + kHbcOverflowCountOffset);
  uint32_t storage = read_u32le(hbc.data + kHbcStringStorageSizeOffset);
  uint32_t arrays = read_u32le(hbc.data + kHbcArrayBufferSizeOffset);
  uint32_t keys = read_u32le(hbc.data + kHbcKeyBufferSizeOffset);
  uint32_t values = read_u32le(hbc.data + kHbcValueBufferSizeOffset);
  img->overflow_count = overflow;
  img->string_storage_size = storage;
  img->array_buffer_size = arrays;
  img->key_buffer_size = keys;
  img->value_buffer_size = values;

  if (!img->functions || !img->strings) {
    LOG_DEBUG(
            "[RNPS] Hermes header lists %u functions and %u strings in 0x%lx "
            "bytes, not opening it",
            img->functions, img->strings, (unsigned long)hbc.size);
    return false;
  }

  size_t at = hbc_align(kHbcHeaderSize);
  const auto advance = [&](size_t count, size_t width) {
    if (at > img->size || count > (img->size - at) / width)
      return false;
    at = hbc_align(at + count * width);
    return at <= img->size;
  };

  img->function_headers = at;

  if (!advance(img->functions, kHbcFunctionHeaderSize) ||
      !advance(kinds, 4) || !advance(identifiers, 4))
    return false;
  img->string_table = at;

  if (!advance(img->strings, 4))
    return false;
  img->overflow_table = at;

  if (!advance(overflow, 8))
    return false;
  img->string_storage = at;

  if (!advance(storage, 1))
    return false;
  img->array_buffer = at;

  if (!advance(arrays, 1))
    return false;
  img->key_buffer = at;

  if (!advance(keys, 1))
    return false;
  img->value_buffer = at;

  return range_contains(img->size, at, values);
}

bool hermes_string(const HermesImage &img, uint32_t id, size_t *offset,
                   size_t *length) {
  if (id >= img.strings)
    return false;

  size_t slot = img.string_table + static_cast<size_t>(id) * 4;

  if (slot + 4 > img.size)
    return false;

  uint32_t packed = read_u32le(img.data + slot);
  size_t at = (packed >> 1) & 0x7FFFFF;
  size_t len = packed >> 24;

  if (packed & 1)
    return false;

  if (len == 0xFF) {
    if (at >= img.overflow_count)
      return false;
    size_t entry = img.overflow_table + at * 8;

    if (entry + 8 > img.size)
      return false;

    at = read_u32le(img.data + entry);
    len = read_u32le(img.data + entry + 4);
  }

  *offset = img.string_storage + at;
  *length = len;

  return range_contains(img.string_storage_size, at, len) &&
         range_contains(img.size, *offset, len);
}

bool hermes_find_string(const HermesImage &img, std::string_view text,
                        uint32_t *id) {
  bool found = false;
  for (uint32_t i = 0; i < img.strings; ++i) {
    size_t offset = 0, length = 0;

    if (!hermes_string(img, i, &offset, &length) || length != text.size())
      continue;

    if (memcmp(img.data + offset, text.data(), length) == 0) {
      if (found)
        return false;
      *id = i;
      found = true;
    }
  }

  return found;
}

bool hermes_empty_string(const HermesImage &img, uint32_t *id) {
  for (uint32_t i = 0; i < img.strings; ++i) {
    size_t offset = 0, length = 0;

    if (hermes_string(img, i, &offset, &length) && !length) {
      *id = i;
      return true;
    }
  }

  return false;
}
}

namespace ez::hermes {
bool hermes_function_at(const HermesImage &img, size_t addr, size_t *offset,
                        size_t *size) {
  bool found = false;
  for (uint32_t i = 0; i < img.functions; ++i) {
    size_t at =
        img.function_headers + static_cast<size_t>(i) * kHbcFunctionHeaderSize;

    if (!range_contains(img.size, at, kHbcFunctionHeaderSize) ||
        (img.data[at + 15] & 0x20))
      continue;

    size_t start = read_u32le(img.data + at) & 0x1FFFFFF;
    size_t len = read_u32le(img.data + at + 4) & 0x7FFF;

    if (!range_contains(img.size, start, len) ||
        addr < start || addr - start >= len)
      continue;

    if (found)
      return false;
    *offset = start;
    *size = len;

    found = true;
  }

  return found;
}

bool hermes_literals(const HermesImage &img, size_t base, size_t start,
                     size_t want, HermesLiteral *out) {
  static constexpr size_t kWidths[8] = {0, 0, 0, 8, 4, 2, 1, 4};

  const size_t section_size = base == img.key_buffer ? img.key_buffer_size
      : base == img.value_buffer ? img.value_buffer_size : 0;
  if (start > section_size || !range_contains(img.size, base, section_size))
    return false;
  const size_t end = base + section_size;
  size_t at = base + start;
  size_t done = 0;

  while (done < want) {
    if (at >= end)
      return false;

    unsigned char tag = img.data[at++];
    size_t count = tag & 0x0F;

    if (tag & 0x80) {
      if (at >= end)
        return false;

      count = (count << 8) | img.data[at++];
    }

    if (!count)
      return false;

    unsigned char kind = static_cast<unsigned char>((tag & 0x70) >> 4);
    size_t width = kWidths[kind];
    if (width != 0 && count > (end - at) / width)
      return false;

    for (size_t i = 0; i < count && done < want; ++i) {
      if (!range_contains(end, at, width))
        return false;

      HermesLiteral &slot = out[done++];

      slot = {kind, at, width, 0};

      for (size_t b = 0; b < width && b < 4; ++b)
        slot.value |= static_cast<uint32_t>(img.data[at + b]) << (b * 8);

      at += width;
    }
  }

  return true;
}

bool hermes_find_nav_order(const HermesImage &img, uint32_t sacrifice,
                           size_t *offset, size_t *slot) {
  size_t at = img.array_buffer;
  if (!range_contains(img.size, at, img.array_buffer_size))
    return false;
  const size_t end = at + img.array_buffer_size;
  bool found = false;

  while (at < end) {
    size_t tag_at = at;
    unsigned char tag = img.data[at++];
    size_t count = tag & 0x0F;

    if (tag & 0x80) {
      if (at >= end)
        return false;

      count = (count << 8) | img.data[at++];
    }

    unsigned char kind = static_cast<unsigned char>((tag & 0x70) >> 4);
    static constexpr size_t kWidths[8] = {0, 0, 0, 8, 4, 2, 1, 4};
    size_t width = kWidths[kind];

    if (at > end || count * width > end - at)
      return false;

    if (kind == kLiteralShortString &&
        count * width + (at - tag_at) == kIconOrderSize) {
      for (size_t i = 0; i < count; ++i) {
        if (!range_contains(end, at + i * 2, 2) ||
            read_u16le(img.data + at + i * 2) >= img.strings)
          return false;

        if (read_u16le(img.data + at + i * 2) != sacrifice)
          continue;

        if (found)
          return false;
        *offset = tag_at;
        *slot = at + i * 2 - tag_at;

        found = true;
      }
    }

    if (!count)
      continue;

    at += count * width;
  }

  return found;
}
}
