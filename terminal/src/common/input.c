/*
 * MODULE: TERMINAL INPUT HELPERS IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Implements cross-platform secret password input (Win32 _getch / POSIX termios)
 * and overflow-safe line reading.
 */
#include "terminal/src/common/input.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <conio.h>
#include <io.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

int terminal_input_ended = 0;

static int read_input_internal(const char *prompt, char *out, size_t cap, int secret, int allow_empty)
{
    size_t length;
    printf("%s", prompt);
    fflush(stdout);
    out[0] = 0;

#ifdef _WIN32
    if (secret && _isatty(_fileno(stdin))) {
        size_t used = 0;
        int c;
        while ((c = _getch()) != '\r' && c != '\n') {
            if (c == 3) { out[0] = 0; return 0; }
            if (c == '\b') { if (used > 0) used--; continue; }
            if (c == 0 || c == 224) { (void)_getch(); continue; }
            if (used + 1 >= cap) { out[0] = 0; return 0; }
            out[used++] = (char)c;
        }
        out[used] = 0;
        puts("");
        return used > 0 || allow_empty;
    }
#else
    struct termios prev, hidden;
    int changed = 0;
    if (secret && isatty(STDIN_FILENO)) {
        if (tcgetattr(STDIN_FILENO, &prev) == 0) {
            hidden = prev;
            hidden.c_lflag &= (tcflag_t)~ECHO;
            if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &hidden) == 0) changed = 1;
        }
    }
#endif

    if (!fgets(out, (int)cap, stdin)) {
        terminal_input_ended = 1;
        out[0] = 0;
#ifndef _WIN32
        if (changed) tcsetattr(STDIN_FILENO, TCSAFLUSH, &prev);
#endif
        return 0;
    }
#ifndef _WIN32
    if (changed) { tcsetattr(STDIN_FILENO, TCSAFLUSH, &prev); puts(""); }
#endif

    length = strlen(out);
    if (length > 0 && out[length - 1] == '\n') {
        out[--length] = 0;
    } else if (length == cap - 1) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) { }
        out[0] = 0;
        return 0;
    }
    if (length > 0 && out[length - 1] == '\r') out[--length] = 0;
    return length > 0 || allow_empty;
}

int ask_line(const char *prompt, char *out, size_t cap)     { return read_input_internal(prompt, out, cap, 0, 0); }
int ask_secret(const char *prompt, char *out, size_t cap)   { return read_input_internal(prompt, out, cap, 1, 0); }
int ask_optional(const char *prompt, char *out, size_t cap) { return read_input_internal(prompt, out, cap, 0, 1); }

int ask_number(const char *prompt, int min_val, int max_val)
{
    char buf[32], *end = NULL;
    long val;
    if (!ask_line(prompt, buf, sizeof buf)) return -1;
    val = strtol(buf, &end, 10);
    return (*end || val < min_val || val > max_val) ? -1 : (int)val;
}
