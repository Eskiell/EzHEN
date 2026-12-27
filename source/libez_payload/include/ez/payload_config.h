#pragma once

#include <ez/payload_identity.h>

#ifdef __cplusplus
extern "C" {
#endif

#define EZ_PAYLOAD_PRIORITY_MAX 999
#define EZ_PAYLOAD_DELAY_MAX 300

typedef struct EzPayloadConfig {
  int priority;
  int delay_seconds;
} EzPayloadConfig;

/* Read <accessible ELF path>.json. Missing files use defaults and succeed;
 * invalid/unreadable files return false with defaults in out. */
bool ez_payload_config_load(const char *path, EzPayloadConfig *out);
bool ez_payload_config_save(const char *path, const EzPayloadConfig *config);

/* Descending priority, then ascending basename and canonical absolute path. */
int ez_payload_compare(int priority_a, const char *path_a,
                          int priority_b, const char *path_b);

#ifdef __cplusplus
}
#endif
