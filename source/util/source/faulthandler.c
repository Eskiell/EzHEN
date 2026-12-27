/* Copyright (C) 2025 LightningMods

This program is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the
Free Software Foundation; either version 3, or (at your option) any
later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; see the file COPYING. If not, see
<http://www.gnu.org/licenses/>.  */

#include "faulthandler.h"

#include <ez/fault_frame.h>
#include <ez/fault_policy.h>
#include <ez/log.h>

#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <unistd.h>

static ez_fault_state_t g_fault_state = EZ_FAULT_STATE_INIT;

// NOLINTBEGIN(bugprone-signal-handler)

void fault_handler_set_enabled(bool enabled) {
	ez_fault_state_set_enabled(&g_fault_state, enabled);
}

bool fault_handler_is_enabled(void) {
	return ez_fault_state_is_enabled(&g_fault_state);
}

static void fault_handler(int sig) {
	/* Disarm on first fault; if disabled or re-entrant, terminate immediately
	 * instead of returning to the faulting instruction (infinite SIGSEGV loop). */
	if (!ez_fault_state_begin_fault(&g_fault_state)) {
		ez_log_emergency("signal handler disabled, exiting on signal %d", sig);
		_exit(ez_fault_exit_code(sig));
	}
	ez_log_emergency("signal %d received", sig);
	ez_print_backtrace(ez_log_emergency);
	/* Run one-shot async-signal-safe cleanup directly and terminate via _exit().
	 * Returning from a signal handler invokes sigreturn(), which restores the
	 * faulting RIP from ucontext_t and skips frame-rewritten cleanup. */
	ez_fault_cleanup_fn fn = ez_fault_state_take_cleanup(&g_fault_state);
	if (fn != NULL) {
		fn();
	}
	_exit(ez_fault_exit_code(sig));
}

// NOLINTEND(bugprone-signal-handler)

void fault_handler_init(void (*cleanup_handler)(void)) {
	ez_fault_state_init(&g_fault_state, cleanup_handler);
	struct sigaction action;
	memset(&action, 0, sizeof(action));
	action.sa_handler = fault_handler;
	sigemptyset(&action.sa_mask);
	int signals[16] = {0};
	const size_t count =
		ez_fault_fatal_signals(signals, sizeof(signals) / sizeof(signals[0]));
	for (size_t i = 0; i < count; ++i) {
		sigaction(signals[i], &action, NULL);
	}
}
