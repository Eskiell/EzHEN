/* Copyright (C) 2025 LightningMods
 *
 * Frame-pointer walking primitives shared by the util and bootstrapper fault
 * handlers.
 *
 * These are header-inline on purpose. ez_current_frame() returns the frame
 * of *its caller*, and a fault handler relies on that to overwrite its own
 * return address with the cleanup routine. Moving these into a library .c
 * would insert an extra frame and silently shift which frame gets rewritten,
 * so each translation unit keeps its own copy instead.
 *
 * Requires the link to provide __text_start / __text_end.
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define EZ_BACKTRACE_MAX_FRAMES 32u
#define EZ_BACKTRACE_MIN_FRAME_ADDR ((uintptr_t)0x1000u)
#define EZ_BACKTRACE_MAX_FRAME_SPAN ((uintptr_t)1024u * 1024u)

typedef struct ez_frame ez_frame_t;

struct ez_frame {
  ez_frame_t *next;
  uintptr_t addr;
};

/**
 * Guard frame-chain traversal in signal handlers against null-page pointers,
 * unaligned %rbp corruption, cyclic frame links, and wild cross-heap jumps.
 */
static inline bool ez_backtrace_frame_valid(const ez_frame_t *frame,
                                               const ez_frame_t *prev) {
  const uintptr_t addr = (uintptr_t)frame;
  if (frame == NULL || (addr & (sizeof(uintptr_t) - 1u)) != 0 ||
      addr < EZ_BACKTRACE_MIN_FRAME_ADDR) {
    return false;
  }
  if (prev != NULL) {
    const uintptr_t prev_addr = (uintptr_t)prev;
    if (addr <= prev_addr ||
        (addr - prev_addr) > EZ_BACKTRACE_MAX_FRAME_SPAN) {
      return false;
    }
  }
  return true;
}

static inline size_t ez_format_backtrace_frames(
    const ez_frame_t *first_frame, uintptr_t start, uintptr_t stop,
    char *line, size_t line_size) {
  size_t used = 0;
  size_t depth = 0;

  if (line == NULL || line_size == 0) {
    return 0;
  }
  line[0] = '\0';

  const ez_frame_t *prev = NULL;
  for (const ez_frame_t *frame = first_frame;
       depth < EZ_BACKTRACE_MAX_FRAMES &&
       ez_backtrace_frame_valid(frame, prev);
       prev = frame, frame = frame->next, ++depth) {
    if (frame->addr == 0) {
      continue;
    }

    const int n =
        (start != 0 && stop > start && frame->addr >= start &&
         frame->addr <= stop)
            ? __builtin_snprintf(line + used, line_size - used, "0x%llx ",
                                 (unsigned long long)(frame->addr - start))
            : __builtin_snprintf(line + used, line_size - used, "0x%lx ",
                                 (unsigned long)frame->addr);
    if (n <= 0 || (size_t)n >= line_size - used) {
      break;
    }
    used += (size_t)n;
  }
  return used;
}

#if !defined(EZ_HOST_TEST) && (defined(__x86_64__) || defined(_M_X64))
/** Raw %rbp of the caller. Naked: it must not touch the frame it reads. */
static ez_frame_t *__attribute__((naked, unused)) ez_frame_head(void) {
  __asm__ volatile("push %rbp\n"
                   "pop %rax\n"
                   "ret\n");
}

static uintptr_t __attribute__((naked, noinline, unused)) ez_text_start(void) {
  __asm__ volatile("lea __text_start(%rip), %rax\n"
                   "ret\n");
}

static uintptr_t __attribute__((naked, noinline, unused)) ez_text_end(void) {
  __asm__ volatile("lea __text_end(%rip), %rax\n"
                   "ret\n");
}
#else
static inline ez_frame_t *ez_frame_head(void) { return NULL; }
static inline uintptr_t ez_text_start(void) { return 0; }
static inline uintptr_t ez_text_end(void) { return 0; }
#endif

/** Frame of the function calling this — skips ez_frame_head's own frame. */
static inline ez_frame_t *ez_current_frame(void) {
  ez_frame_t *head = ez_frame_head();
  return ez_backtrace_frame_valid(head, NULL) ? head->next : NULL;
}

/**
 * Walk the frame chain from the caller outwards, reporting each return
 * address through `log`. Addresses inside .text are reported relative to
 * __text_start so they can be matched against a disassembly.
 *
 * The addresses are accumulated into one line before being emitted, so the
 * whole backtrace reaches the sink — the util handler previously printed the
 * frames with raw printf() while the surrounding text went through
 * crash_log(), which left the crash log with the markers but no addresses.
 *
 * noinline so the walk always starts from this function's own frame; if the
 * compiler were free to inline it the backtrace would start one frame higher
 * depending on optimisation level.
 */
static void __attribute__((noinline, unused))
ez_print_backtrace(void (*log)(const char *fmt, ...)) {
  const uintptr_t start = ez_text_start();
  const uintptr_t stop = ez_text_end();
  char line[0x400];

  log(".text: 0x%08llx", (unsigned long long)start);
  log("---backtrace start---");

  (void)ez_format_backtrace_frames(ez_current_frame(), start, stop, line,
                                      sizeof(line));

  log("%s", line);
  log("---backtrace end---");
}

#ifdef __cplusplus
}
#endif
