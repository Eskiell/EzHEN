/* Copyright (C) 2026 LightningMods
 *
 * Staged runtime ELF store (/data/EzHEN/bin) + boot-authoritative manifest
 * (/system_tmp/ezhen/runtime_bins.manifest).
 *
 * Bootstrapper embeds each runtime ELF once, stages unchanged-skipping copies
 * to /data/EzHEN/bin, and publishes their SHA-1 + byte size manifest under
 * /system_tmp. Daemon then launches util via private :9020 `file:` URI and
 * loads shellui/ez_elfldr on demand without keeping 14.5 MB of duplicate
 * .incbin blobs wired in RAM.
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef EZ_RUNTIME_BIN_DIR
#if defined(EZ_HOST_TEST) && defined(EZ_DATA_ROOT)
#define EZ_RUNTIME_BIN_DIR EZ_DATA_ROOT "/bin"
#else
#define EZ_RUNTIME_BIN_DIR "/data/EzHEN/bin"
#endif
#endif

#define EZ_RUNTIME_BIN_ELFLDR "ez_elfldr.elf"
#define EZ_RUNTIME_BIN_UTIL "util.elf"
#define EZ_RUNTIME_BIN_DAEMON "daemon.elf"
#define EZ_RUNTIME_BIN_SHELLUI "shellui.elf"
#define EZ_RUNTIME_BIN_SHADOWMOUNTPLUS "shadowmountplus.elf"

typedef struct ez_runtime_bin_spec {
  const char *name;
  const uint8_t *data;
  size_t size;
} ez_runtime_bin_spec_t;

/**
 * Stage embedded ELF binaries into `bin_dir` (skipping writes when size + SHA-1
 * already match on disk) and publish an atomic manifest at `manifest_path`.
 */
bool ez_runtime_bins_stage_ex(const char *bin_dir, const char *manifest_path,
                                 const ez_runtime_bin_spec_t *specs,
                                 size_t count, size_t *written_count_out);

bool ez_runtime_bins_stage(const ez_runtime_bin_spec_t *specs,
                              size_t count, size_t *written_count_out);

/**
 * Verify that `<bin_dir>/<name>` matches the size, ELF magic, and SHA-1 digest
 * recorded in `manifest_path`, writing its absolute path to `resolved_path_out`.
 */
bool ez_runtime_bin_verify_ex(const char *bin_dir, const char *manifest_path,
                                 const char *name, char *resolved_path_out,
                                 size_t resolved_path_size);

bool ez_runtime_bin_verify(const char *name, char *resolved_path_out,
                              size_t resolved_path_size);

/**
 * Load `<bin_dir>/<name>` into a newly malloc'd buffer after verifying its size,
 * ELF magic, and SHA-1 digest against `manifest_path`. Caller owns `*buf_out`.
 */
bool ez_runtime_bin_load_ex(const char *bin_dir, const char *manifest_path,
                               const char *name, uint8_t **buf_out,
                               size_t *size_out);

bool ez_runtime_bin_load(const char *name, uint8_t **buf_out,
                            size_t *size_out);

#ifdef __cplusplus
}
#endif
