/*
 * MODULE: TERMINAL INPUT HELPERS
 *
 * RESPONSIBILITY:
 * Provides safe line reading, masked password entry, optional prompt handling,
 * and bounded numeric menu input for the native C terminal.
 */
#ifndef TERMINAL_INPUT_H
#define TERMINAL_INPUT_H

#include <stddef.h>

extern int terminal_input_ended;

int ask_line(const char *prompt, char *out, size_t cap);
int ask_secret(const char *prompt, char *out, size_t cap);
int ask_optional(const char *prompt, char *out, size_t cap);
int ask_number(const char *prompt, int min_val, int max_val);

#endif
