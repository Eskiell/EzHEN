/* Copyright (C) 2026 LightningMods
 *
 * Strategy table of EzHEN and incompatible payload process names. A live
 * match on ki_comm / ki_tdname means that family is already running; EzHEN
 * must refuse to continue its own load chain. Matching is case-sensitive. A
 * trailing ".elf" on the table name or the live process name is ignored.
 * Names longer than ki_comm (COMMLEN=19) also match their truncated form,
 * and longer than ki_tdname (TDNAMLEN=16) their thread-name truncation.
 */
#pragma once

#include <stddef.h>
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef pid_t (*ez_conflict_find_pid_fn)(const char *name);

typedef struct EzConflictStrategy {
  const char *family;
  const char *const *proc_names; /* NULL-terminated; ".elf" optional */
} EzConflictStrategy;

const EzConflictStrategy *ez_conflict_strategies(size_t *out_count);

/**
 * Walk @strategies in order. First family with a live name wins.
 * Each table name is probed as-is, with/without a trailing ".elf", and
 * truncated to both ki_comm and ki_tdname length. NULL find_pid, missing
 * names, and pid <= 0 are not hits (fail-open).
 */
const char *ez_conflict_scan(const EzConflictStrategy *strategies,
                                size_t count,
                                ez_conflict_find_pid_fn find_pid);

/** Scan the compiled-in strategy table with @find_pid. */
const char *ez_conflict_detect_with(ez_conflict_find_pid_fn find_pid);

/** Scan with ez_find_pid. Host tests compile this as a no-op. */
const char *ez_conflict_detect(void);

#ifdef __cplusplus
}
#endif
