/*
 * Copyright (C) 2025 etaHEN / LightningMods
 * Copyright (C) 2026 ItsJokerZz
 *
 * Adapted from nexHEN c8c04e5f5341e568cd44eaf33918e67bade279f9.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <ez/sha1.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <string_view>

namespace ez::hermes {

inline constexpr std::string_view kHermesMagic("\xc6\x1f\xbc\x03\xc1\x03\x19\x1f", 8);
inline constexpr size_t kHbcFileLengthOffset = 0x20;
inline constexpr size_t kHbcFooterSha1Size = 20;
inline constexpr size_t kIconOrderSize = 9;
inline constexpr size_t kObjectTableValueSize = 2;
inline constexpr size_t kButtonBodySize = 77;
inline constexpr size_t kHbcStringOffsetBits = 23;
inline constexpr size_t kHbcFunctionHeaderSize = 16;

inline constexpr std::string_view kStockNavLinkUri = "Trigger AppError";
inline constexpr std::string_view kNavLinkUri = "EzHEN?NavUI=0001";
inline constexpr std::string_view kStockNavIconUri = "homeui ApplicationErrorEvent test";
inline constexpr std::string_view kNavIconUri = "/system_ex/vsh_asset/ezhen_ui.png";
inline constexpr std::string_view kNavEntryName = "ApplicationErrorEventTrigger";
inline constexpr std::string_view kNavErrorSender = "sendClientApplicationErrorEvent";
inline constexpr std::string_view kNavPressHook = "useInteractivePress";
inline constexpr std::string_view kNavLinkProp = "link";
inline constexpr std::string_view kNavIconProp = "iconId";
inline constexpr std::string_view kNavTitleProp = "title";
inline constexpr std::string_view kNavSacrificeEntry = "Fps";
inline constexpr std::string_view kNavSearchEntry = "Search";
inline constexpr std::string_view kNavSettingsEntry = "Settings";
inline constexpr std::string_view kNavProfileEntry = "Profile";

static_assert(kNavLinkUri.size() == kStockNavLinkUri.size());
static_assert(kNavIconUri.size() == kStockNavIconUri.size());

inline constexpr unsigned char kOpNewObjectWithBuffer = 0x01;
inline constexpr unsigned char kOpNewObject = 0x03;
inline constexpr unsigned char kOpGetEnvironment = 0x29;
inline constexpr unsigned char kOpStoreToEnvironment = 0x2a;
inline constexpr unsigned char kOpLoadFromEnvironment = 0x2e;
inline constexpr unsigned char kOpCreateEnvironment = 0x32;
inline constexpr unsigned char kOpGetByIdShort = 0x34;
inline constexpr unsigned char kOpGetById = 0x35;
inline constexpr unsigned char kOpPutById = 0x39;
inline constexpr unsigned char kOpPutNewOwnById = 0x3e;
inline constexpr unsigned char kOpCall1 = 0x4f;
inline constexpr unsigned char kOpCall2 = 0x51;
inline constexpr unsigned char kOpCall3 = 0x52;
inline constexpr unsigned char kOpRet = 0x5a;
inline constexpr unsigned char kOpCreateClosure = 0x62;
inline constexpr unsigned char kOpLoadConstString = 0x71;
inline constexpr unsigned char kOpLoadConstUndefined = 0x74;
inline constexpr unsigned char kLiteralLongString = 4;
inline constexpr unsigned char kLiteralByteString = 6;

struct BufferView {
  unsigned char *data;
  size_t size;
};

struct BytePatch {
  const char *name;
  size_t offset;
  const unsigned char *stock;
  const unsigned char *patched;
  size_t size;
  bool stock_located = false;
};

struct HermesImage {
  const unsigned char *data;
  size_t size;
  uint32_t functions;
  uint32_t strings;
  size_t function_headers;
  size_t string_table;
  size_t overflow_table;
  size_t overflow_count;
  size_t string_storage;
  size_t string_storage_size;
  size_t array_buffer;
  size_t array_buffer_size;
  size_t key_buffer;
  size_t key_buffer_size;
  size_t value_buffer;
  size_t value_buffer_size;
};

/** Bundle-relative positions resolved from its own Hermes metadata. */
struct NavOffsets {
  size_t button_body = 0;
  size_t icon_order = 0;
  size_t icon_value = 0;
  size_t title_value = 0;
  size_t icon_uri = 0;
  size_t link_uri = 0;
};

struct HermesLiteral {
  unsigned char kind;
  size_t offset;
  size_t width;
  uint32_t value;
};

inline bool range_contains(size_t size, size_t offset, size_t len) {
  return offset <= size && len <= size - offset;
}

inline uint32_t read_u32le(const unsigned char *p) {
  return uint32_t(p[0]) | uint32_t(p[1]) << 8 |
         uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
}

inline uint16_t read_u16le(const unsigned char *p) {
  return static_cast<uint16_t>(p[0] | (p[1] << 8));
}

inline bool bytes_at(const BufferView &view, size_t offset,
                     const unsigned char *expected, size_t len) {
  return range_contains(view.size, offset, len) &&
         std::memcmp(view.data + offset, expected, len) == 0;
}

inline const unsigned char *bytes_of(std::string_view text) {
  return reinterpret_cast<const unsigned char *>(text.data());
}

inline bool literal_is_string(unsigned char kind) {
  return kind >= kLiteralLongString && kind <= kLiteralByteString;
}

inline void reseal_hbc(const BufferView &view, size_t length) {
  const size_t footer = length - kHbcFooterSha1Size;
  sha1_hash(view.data, footer, view.data + footer);
}

bool apply_patches(const BufferView &, const BytePatch *, size_t,
                   const char *, const char *, bool *);
bool hermes_open(const BufferView &, HermesImage *);
bool hermes_string(const HermesImage &, uint32_t, size_t *, size_t *);
bool hermes_find_string(const HermesImage &, std::string_view, uint32_t *);
bool hermes_empty_string(const HermesImage &, uint32_t *);
bool hermes_function_at(const HermesImage &, size_t, size_t *, size_t *);
bool hermes_literals(const HermesImage &, size_t, size_t, size_t, HermesLiteral *);
bool hermes_find_nav_order(const HermesImage &, uint32_t, size_t *, size_t *);

/** Derive the top-nav button from a validated Hermes 89 image. */
bool patch_hbc_homeui(const BufferView &view, NavOffsets *resolved = nullptr);

} // namespace ez::hermes
