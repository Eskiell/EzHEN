/* Copyright (C) 2025 LightningMods
 *
 * Detect whether the kstuff capability is already active.
 */
#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * True when userland mprotect accepts RWX, indicating that kstuff is active.
 */
bool kstuff_mprotect_available(void);

#ifdef __cplusplus
}
#endif
