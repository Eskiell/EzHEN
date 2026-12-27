/* Copyright (C) 2026 LightningMods
 *
 * Seqlock record published by the daemon FPS sampler and read by ShellUI.
 * Header-only: ShellUI must not link libez_fps (no DMAP / ioctl).
 */
#pragma once

#include <ez/system_tmp.h>

#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

#ifdef __cplusplus
extern "C" {
#endif

#define EZ_FPS_MAGIC 0x4F465053u /* 'OFPS' */
#define EZ_FPS_SAMPLE_BYTES 128
#define EZ_FPS_STALE_NS 2000000000ull /* 2 s */

enum EzFpsSource {
  EZ_FPS_SRC_NONE = 0,
  EZ_FPS_SRC_SCANOUT = 1u << 0,
  EZ_FPS_SRC_RING = 1u << 1,
  EZ_FPS_SRC_GLOBAL = 1u << 2,
  EZ_FPS_SRC_HYBRID = 1u << 3,
  EZ_FPS_SRC_MULTIPASS = 1u << 4,
  EZ_FPS_SRC_BC = 1u << 5
};

struct EzFpsSample {
  uint32_t magic;
  uint32_t seq;
  int32_t pid;
  uint8_t valid;
  uint8_t source;
  uint8_t pad[2];
  float fps;
  uint32_t pad_align;
  uint64_t unix_ns;
  char title_id[16];
  uint8_t reserved[80];
};

static inline uint64_t ez_fps_realtime_ns(void) {
  struct timespec ts;
  if (clock_gettime(CLOCK_REALTIME, &ts) != 0)
    return 0;
  return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static inline int ez_fps_seqlock_load(const volatile struct EzFpsSample *src,
                                         struct EzFpsSample *dst) {
  if (!src || !dst)
    return -1;
  for (int i = 0; i < 8; ++i) {
    const uint32_t s1 = __atomic_load_n(&src->seq, __ATOMIC_ACQUIRE);
    if (s1 & 1u)
      continue;
    memcpy(dst, (const void *)src, sizeof(*dst));
    const uint32_t s2 = __atomic_load_n(&src->seq, __ATOMIC_ACQUIRE);
    if (s1 == s2 && (s2 & 1u) == 0)
      return 0;
  }
  return -1;
}

static inline struct EzFpsSample *ez_fps_map_ro(void) {
  const int fd = open(EZ_SYSTEM_TMP_FPS_SAMPLE, O_RDONLY);
  if (fd < 0)
    return (struct EzFpsSample *)MAP_FAILED;
  void *p = mmap(NULL, EZ_FPS_SAMPLE_BYTES, PROT_READ, MAP_SHARED, fd, 0);
  close(fd);
  return (struct EzFpsSample *)p;
}

static inline int ez_fps_read(struct EzFpsSample *out) {
  static struct EzFpsSample *map;
  if (!out)
    return -1;
  memset(out, 0, sizeof(*out));
  if (map == NULL || map == (struct EzFpsSample *)MAP_FAILED) {
    map = ez_fps_map_ro();
    if (map == (struct EzFpsSample *)MAP_FAILED) {
      map = NULL;
      return -1;
    }
  }
  struct EzFpsSample local;
  if (ez_fps_seqlock_load(map, &local) != 0)
    return -1;
  if (local.magic != EZ_FPS_MAGIC || !local.valid)
    return -1;
  const uint64_t now = ez_fps_realtime_ns();
  if (local.unix_ns == 0 || now < local.unix_ns ||
      now - local.unix_ns > EZ_FPS_STALE_NS)
    return -1;
  *out = local;
  return 0;
}

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
static_assert(sizeof(EzFpsSample) == EZ_FPS_SAMPLE_BYTES,
              "EzFpsSample must stay 128 bytes");
static_assert(offsetof(EzFpsSample, unix_ns) == 24,
              "unix_ns must be 8-byte aligned");
#endif
