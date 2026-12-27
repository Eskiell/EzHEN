#include <ez/log.h>
#include "cheats/cheat_engine_internal.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "util_platform.h"

/**
 * Decode a hexadecimal string into a byte array.
 * Odd lengths are supported by padding the first byte with zero.
 *
 * @param hex Input hexadecimal string.
 * @param out Buffer for decoded bytes.
 * @param max_len Capacity of the output buffer.
 * @param out_len Number of decoded bytes.
 * @return 0 on success, -1 on failure.
 */
int ez_cheat_hex_decode(const char *hex, uint8_t *out, size_t max_len,
                           size_t *out_len) {
  size_t len = strlen(hex);
  size_t i = 0;
  size_t j = 0;
  char tmp[3];

  tmp[2] = '\0';
  if ((len % 2) != 0) {
    if (max_len == 0 || !isxdigit((unsigned char)hex[0])) {
      return -1;
    }
    tmp[0] = '0';
    tmp[1] = hex[i++];
    out[j++] = (uint8_t)strtoul(tmp, NULL, 16);
  }

  while (i < len && j < max_len) {
    tmp[0] = hex[i++];
    tmp[1] = hex[i++];
    if (!isxdigit((unsigned char)tmp[0]) ||
        !isxdigit((unsigned char)tmp[1])) {
      return -1;
    }
    out[j++] = (uint8_t)strtoul(tmp, NULL, 16);
  }

  *out_len = j;
  return i == len ? 0 : -1;
}

/**
 * Load a file into an allocated buffer.
 * File size is limited to the positive range of long.
 *
 * @param path File path.
 * @param size_out File size in bytes.
 * @return Allocated contents to be freed by the caller, or NULL on failure.
 */
char *ez_cheat_load_file_buffer(const char *path, long *size_out) {
  char *buf = NULL;
  size_t buf_size = 0;

  LOG_DEBUG("[engine] load_file_buffer path=%s", path ? path : "(null)");
  if (util_file_read_alloc(path, &buf, &buf_size, (size_t)-1) < 0) {
    LOG_ERROR("[engine] load_file_buffer failed path=%s", path);
    return NULL;
  }
  if (size_out != NULL) {
    *size_out = (long)buf_size;
  }
  LOG_DEBUG("[engine] load_file_buffer ok size=%zu", buf_size);
  return buf;
}

/**
 * Replace every matching substring in place.
 * Use a temporary buffer to avoid overlapping writes.
 *
 * @param text String to modify.
 * @param cap Capacity of the output buffer.
 * @param from Substring to replace.
 * @param to Replacement substring.
 */
void ez_cheat_replace_all(char *text, size_t cap, const char *from,
                             const char *to) {
  size_t text_len = strlen(text);
  size_t tmp_cap = (text_len + 1) * 4;
  char *tmp = NULL;
  char *dst = NULL;
  const char *src = text;
  size_t from_len = strlen(from);
  size_t to_len = strlen(to);

  if (tmp_cap < cap) {
    tmp_cap = cap;
  }
  tmp = (char *)calloc(tmp_cap, 1);
  if (tmp == NULL) {
    return;
  }
  dst = tmp;

  while (*src != '\0' && (size_t)(dst - tmp) + 1 < tmp_cap) {
    if (strncmp(src, from, from_len) == 0) {
      if ((size_t)(dst - tmp) + to_len + 1 >= tmp_cap) {
        break;
      }
      memcpy(dst, to, to_len);
      dst += to_len;
      src += from_len;
    } else {
      *dst++ = *src++;
    }
  }
  *dst = '\0';
  snprintf(text, cap, "%s", tmp);
  ez_cheat_secure_zero(tmp, tmp_cap);
  free(tmp);
}

/**
 * Decode XML named entities (&amp; &lt; &gt; &quot; &apos;) in place.
 * The output never grows. Unknown entities such as &nbsp; are preserved.
 *
 * @param text String to modify; may be NULL.
 */
void ez_cheat_xml_unescape(char *text) {
  static const struct {
    const char *entity;
    size_t len;
    char ch;
  } kEntities[] = {
      {"&quot;", 6, '"'}, {"&apos;", 6, '\''}, {"&amp;", 5, '&'},
      {"&lt;", 4, '<'},   {"&gt;", 4, '>'},
  };
  char *src;
  char *dst;
  size_t i;

  if (text == NULL) {
    return;
  }
  src = text;
  dst = text;
  while (*src != '\0') {
    if (*src == '&') {
      for (i = 0; i < sizeof(kEntities) / sizeof(kEntities[0]); ++i) {
        if (strncmp(src, kEntities[i].entity, kEntities[i].len) == 0) {
          *dst++ = kEntities[i].ch;
          src += kEntities[i].len;
          break;
        }
      }
      if (i < sizeof(kEntities) / sizeof(kEntities[0])) {
        continue;
      }
    }
    *dst++ = *src++;
  }
  *dst = '\0';
}
