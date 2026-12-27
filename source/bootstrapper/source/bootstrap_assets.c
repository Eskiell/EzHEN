/* Copyright (C) 2026 LightningMods */

#include "bootstrap_assets.h"

#include <ez/fs.h>
#include <ez/notify.h>

#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>

extern uint8_t sicon_start[];
extern const unsigned int sicon_size;

#define EZ_ICON(name)                                                       \
  extern uint8_t name##_start[];                                               \
  extern const unsigned int name##_size;
#include "icon_manifest.inc"
#undef EZ_ICON

typedef struct EmbeddedIcon {
  const char *name;
  const uint8_t *data;
  const unsigned int *size;
} EmbeddedIcon;

static const EmbeddedIcon kEmbeddedIcons[] = {
#define EZ_ICON(name) {#name, name##_start, &name##_size},
#include "icon_manifest.inc"
#undef EZ_ICON
};

bool bootstrap_assets_write(void) {
  mkdir("/data/EzHEN", 0777);
  mkdir("/data/EzHEN/assets", 0777);
  mkdir("/user/data", 0777);
  mkdir("/user/data/EzHEN", 0777);

  const bool startup_icon_ready = write_file_atomic(
      EZ_NOTIFY_ICON_PATH, sicon_start, sicon_size);

  for (size_t i = 0; i < sizeof(kEmbeddedIcons) / sizeof(kEmbeddedIcons[0]);
       ++i) {
    char path[256];
    snprintf(path, sizeof(path), "/data/EzHEN/assets/%s.png",
             kEmbeddedIcons[i].name);
    (void)write_file_atomic(path, kEmbeddedIcons[i].data,
                            *kEmbeddedIcons[i].size);
  }

  mkdir("/system_ex/vsh_asset", 0777);
  (void)write_file_atomic("/system_ex/vsh_asset/ezhen_ui.png", sicon_start,
                          sicon_size);
  return startup_icon_ready;
}
