/*
 * MODULE: TERMINAL DEMO & DEBUG INSPECTOR
 *
 * RESPONSIBILITY:
 * Captures the most recent real ExecutionTrace produced by the C backend
 * and exposes the local-only DEMO / DEBUG MENU for live university presentations.
 */
#ifndef TERMINAL_DEMO_DEBUG_UI_H
#define TERMINAL_DEMO_DEBUG_UI_H

#include "backend/core/common/trace.h"

void demo_record_trace(const ExecutionTrace *trace);
void demo_print_trace_summary(const ExecutionTrace *trace);
void demo_debug_menu(void);

#endif
