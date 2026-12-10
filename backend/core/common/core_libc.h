/*
 * MODULE: CORE LIBC & PLATFORM PRIMITIVES
 *
 * RESPONSIBILITY:
 * Provides portable freestanding C11 string, memory, formatting, and
 * platform entropy/time primitives so the identical C backend compiles
 * cleanly to both Native Windows/Linux binaries and Cloudflare WebAssembly.
 *
 * MAIN FUNCTIONS:
 * c_strlen(), c_strcmp(), c_snprintf(), platform_random_bytes(), platform_now_unix()
 *
 * DEPENDENCIES:
 * Standard freestanding C11 headers (<stddef.h>, <stdint.h>, <stdarg.h>).
 */
#ifndef BACKEND_CORE_LIBC_H
#define BACKEND_CORE_LIBC_H

#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

size_t c_strlen(const char *s);
int    c_strcmp(const char *a, const char *b);
int    c_strncmp(const char *a, const char *b, size_t n);
void   c_strcpy(char *dst, size_t cap, const char *src);
void  *c_memcpy(void *dst, const void *src, size_t n);
void  *c_memmove(void *dst, const void *src, size_t n);
void  *c_memset(void *dst, int val, size_t n);
int    c_memcmp(const void *a, const void *b, size_t n);
const char *c_strchr(const char *s, int ch);
const char *c_strstr(const char *haystack, const char *needle);

int    c_tolower(int c);
int    c_isdigit(int c);
int    c_isalnum(int c);
int    c_ispunct(int c);

int64_t c_atoll(const char *s);
int     c_atoi(const char *s);

int c_vsnprintf(char *buf, size_t cap, const char *fmt, va_list ap);
int c_snprintf(char *buf, size_t cap, const char *fmt, ...);

/* Platform primitives (implemented by native adapter or WASM host imports) */
void    platform_random_bytes(uint8_t *out, size_t len);
int64_t platform_now_unix(void);

#endif
