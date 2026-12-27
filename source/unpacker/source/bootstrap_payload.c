/* Copyright (C) 2026 LightningMods */

#include "bootstrap_payload.h"

#include <ez/log.h>

#include <stdint.h>
#include <stdlib.h>

#include "LzmaLib.h"

#define LZMA_CLI_HEADER_SIZE 13

#ifndef EZHEN_BOOTSTRAPPER_LZMA
#define EZHEN_BOOTSTRAPPER_LZMA "../../bin/bootstrapper.elf.lzma"
#endif
#ifndef EZHEN_BOOTSTRAPPER_SIZE
#define EZHEN_BOOTSTRAPPER_SIZE "../../bin/bootstrapper.elf.lzma.size"
#endif
#ifndef EZHEN_BOOTSTRAPPER_SHA1
#define EZHEN_BOOTSTRAPPER_SHA1 "../../bin/bootstrapper.elf.sha1"
#endif

__asm__(".intel_syntax noprefix\n"
        ".section .data\n"
        ".global ezhen_compressed\n"
        ".type   ezhen_compressed, @object\n"
        ".align  16\n"
        "ezhen_compressed:\n"
        ".incbin \"" EZHEN_BOOTSTRAPPER_LZMA "\"\n"
        "ezhen_compressed_end:\n"
        ".global ezhen_compressed_size\n"
        ".type  ezhen_compressed_size, @object\n"
        ".align  4\n"
        "ezhen_compressed_size:\n"
        ".int    ezhen_compressed_end - ezhen_compressed\n"
        ".global ezhen_decompressed_size\n"
        ".type   ezhen_decompressed_size, @object\n"
        ".align  16\n"
        "ezhen_decompressed_size:\n"
        ".incbin \"" EZHEN_BOOTSTRAPPER_SIZE "\"\n"
        ".byte 0\n"
        ".global ezhen_sha1_hex\n"
        ".type   ezhen_sha1_hex, @object\n"
        ".align  16\n"
        "ezhen_sha1_hex:\n"
        ".incbin \"" EZHEN_BOOTSTRAPPER_SHA1 "\"\n"
        ".byte 0\n");

extern uint32_t ezhen_compressed_size;
extern uint8_t ezhen_compressed[];
extern uint8_t ezhen_decompressed_size[];
extern uint8_t ezhen_sha1_hex[];

size_t bootstrap_payload_expected_size(void) {
  char *end = NULL;
  const unsigned long n =
      strtoul((const char *)ezhen_decompressed_size, &end, 10);
  if (end == (char *)ezhen_decompressed_size || n == 0)
    return 0;
  return (size_t)n;
}

bool bootstrap_payload_expected_sha1(uint8_t digest[SHA1_DIGEST_SIZE]) {
  return sha1_parse_hex((const char *)ezhen_sha1_hex, digest);
}

bootstrap_payload_status bootstrap_payload_decompress(uint8_t **out,
                                                      size_t *out_size) {
  if (!out || !out_size)
    return BOOTSTRAP_PAYLOAD_INVALID;
  *out = NULL;
  *out_size = 0;

  if (ezhen_compressed_size <= LZMA_CLI_HEADER_SIZE)
    return BOOTSTRAP_PAYLOAD_INVALID;

  const size_t expected = bootstrap_payload_expected_size();
  if (expected == 0)
    return BOOTSTRAP_PAYLOAD_INVALID;

  uint8_t *buf = (uint8_t *)malloc(expected);
  if (!buf)
    return BOOTSTRAP_PAYLOAD_NOMEM;

  size_t dest_len = expected;
  size_t src_len = (size_t)ezhen_compressed_size - LZMA_CLI_HEADER_SIZE;
  const int res =
      LzmaUncompress(buf, &dest_len, ezhen_compressed + LZMA_CLI_HEADER_SIZE,
                     &src_len, ezhen_compressed, LZMA_PROPS_SIZE);
  if (res != 0 || dest_len != expected) {
    LOG_ERROR("LzmaUncompress failed: %d (got=%zu expected=%zu)", res,
              dest_len, expected);
    free(buf);
    return BOOTSTRAP_PAYLOAD_LZMA;
  }

  *out = buf;
  *out_size = dest_len;
  return BOOTSTRAP_PAYLOAD_OK;
}
