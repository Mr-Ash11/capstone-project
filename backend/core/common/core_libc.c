/*
 * MODULE: CORE LIBC IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Implements freestanding string, memory, integer parsing, and safe
 * snprintf formatting without relying on host libc in WASM builds.
 */
#include "backend/core/common/core_libc.h"

size_t c_strlen(const char *s)
{
    size_t n = 0;
    if (!s) return 0;
    while (s[n]) n++;
    return n;
}

int c_strcmp(const char *a, const char *b)
{
    size_t i = 0;
    if (!a && !b) return 0;
    if (!a) return -1;
    if (!b) return 1;
    while (a[i] && a[i] == b[i]) i++;
    return (unsigned char)a[i] - (unsigned char)b[i];
}

int c_strncmp(const char *a, const char *b, size_t n)
{
    for (size_t i = 0; i < n; ++i) {
        unsigned char ca = (unsigned char)a[i];
        unsigned char cb = (unsigned char)b[i];
        if (ca != cb) return ca - cb;
        if (ca == 0) return 0;
    }
    return 0;
}

void c_strcpy(char *dst, size_t cap, const char *src)
{
    size_t i = 0;
    if (!dst || cap == 0) return;
    if (!src) { dst[0] = 0; return; }
    while (i + 1 < cap && src[i]) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = 0;
}

void *c_memcpy(void *dst, const void *src, size_t n)
{
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    for (size_t i = 0; i < n; ++i) d[i] = s[i];
    return dst;
}

void *c_memmove(void *dst, const void *src, size_t n)
{
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    if (d < s) {
        for (size_t i = 0; i < n; ++i) d[i] = s[i];
    } else if (d > s) {
        for (size_t i = n; i > 0; --i) d[i - 1] = s[i - 1];
    }
    return dst;
}

void *c_memset(void *dst, int val, size_t n)
{
    uint8_t *d = (uint8_t *)dst;
    for (size_t i = 0; i < n; ++i) d[i] = (uint8_t)val;
    return dst;
}

int c_memcmp(const void *a, const void *b, size_t n)
{
    const uint8_t *pa = (const uint8_t *)a;
    const uint8_t *pb = (const uint8_t *)b;
    for (size_t i = 0; i < n; ++i) {
        if (pa[i] != pb[i]) return (int)pa[i] - (int)pb[i];
    }
    return 0;
}

const char *c_strchr(const char *s, int ch)
{
    if (!s) return NULL;
    char target = (char)ch;
    for (; *s; ++s) {
        if (*s == target) return s;
    }
    return target == 0 ? s : NULL;
}

const char *c_strstr(const char *haystack, const char *needle)
{
    size_t nlen;
    if (!haystack || !needle) return NULL;
    if (!*needle) return haystack;
    nlen = c_strlen(needle);
    for (; *haystack; ++haystack) {
        if (*haystack == *needle && c_strncmp(haystack, needle, nlen) == 0) {
            return haystack;
        }
    }
    return NULL;
}

int c_tolower(int c)
{
    return (c >= 'A' && c <= 'Z') ? (c + ('a' - 'A')) : c;
}

int c_isdigit(int c)
{
    return c >= '0' && c <= '9';
}

int c_isalnum(int c)
{
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

int c_ispunct(int c)
{
    return (c >= 33 && c <= 47) || (c >= 58 && c <= 64) ||
           (c >= 91 && c <= 96) || (c >= 123 && c <= 126);
}

int64_t c_atoll(const char *s)
{
    int64_t val = 0;
    int neg = 0;
    if (!s) return 0;
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    if (*s == '-') { neg = 1; s++; }
    else if (*s == '+') { s++; }
    while (*s >= '0' && *s <= '9') {
        val = val * 10 + (*s - '0');
        s++;
    }
    return neg ? -val : val;
}

int c_atoi(const char *s)
{
    return (int)c_atoll(s);
}

static void append_char(char *buf, size_t cap, size_t *pos, char ch)
{
    if (*pos + 1 < cap) buf[*pos] = ch;
    (*pos)++;
}

static void append_uint(char *buf, size_t cap, size_t *pos, uint64_t v, int base, int upper, int width, char pad)
{
    char tmp[64];
    int n = 0;
    const char *digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    if (v == 0) tmp[n++] = '0';
    while (v > 0) {
        tmp[n++] = digits[v % (uint64_t)base];
        v /= (uint64_t)base;
    }
    while (n < width) tmp[n++] = pad;
    while (n > 0) append_char(buf, cap, pos, tmp[--n]);
}

static void append_sint(char *buf, size_t cap, size_t *pos, int64_t v, int width, char pad)
{
    if (v < 0) {
        append_char(buf, cap, pos, '-');
        uint64_t uv = (uint64_t)(-(v + 1)) + 1ULL;
        append_uint(buf, cap, pos, uv, 10, 0, width > 0 ? width - 1 : 0, pad);
    } else {
        append_uint(buf, cap, pos, (uint64_t)v, 10, 0, width, pad);
    }
}

int c_vsnprintf(char *buf, size_t cap, const char *fmt, va_list ap)
{
    size_t pos = 0;
    if (!buf || cap == 0) return 0;

    for (const char *p = fmt; *p; ++p) {
        if (*p != '%') {
            append_char(buf, cap, &pos, *p);
            continue;
        }
        p++;
        if (*p == '%') {
            append_char(buf, cap, &pos, '%');
            continue;
        }
        char pad = ' ';
        if (*p == '0') { pad = '0'; p++; }
        int width = 0;
        while (*p >= '0' && *p <= '9') {
            width = width * 10 + (*p - '0');
            p++;
        }
        int is_long = 0;
        while (*p == 'l') { is_long++; p++; }
        if (*p == 'z') { is_long = 2; p++; }

        switch (*p) {
        case 's': {
            const char *s = va_arg(ap, const char *);
            if (!s) s = "(null)";
            while (*s) append_char(buf, cap, &pos, *s++);
            break;
        }
        case 'c': {
            char ch = (char)va_arg(ap, int);
            append_char(buf, cap, &pos, ch);
            break;
        }
        case 'd':
        case 'i': {
            int64_t v = (is_long >= 2) ? va_arg(ap, long long)
                      : (is_long == 1) ? (int64_t)va_arg(ap, long)
                                       : (int64_t)va_arg(ap, int);
            append_sint(buf, cap, &pos, v, width, pad);
            break;
        }
        case 'u': {
            uint64_t v = (is_long >= 2) ? va_arg(ap, unsigned long long)
                       : (is_long == 1) ? (uint64_t)va_arg(ap, unsigned long)
                                        : (uint64_t)va_arg(ap, unsigned int);
            append_uint(buf, cap, &pos, v, 10, 0, width, pad);
            break;
        }
        case 'x':
        case 'X': {
            uint64_t v = (is_long >= 2) ? va_arg(ap, unsigned long long)
                       : (is_long == 1) ? (uint64_t)va_arg(ap, unsigned long)
                                        : (uint64_t)va_arg(ap, unsigned int);
            append_uint(buf, cap, &pos, v, 16, (*p == 'X'), width, pad);
            break;
        }
        default:
            append_char(buf, cap, &pos, '%');
            if (*p) append_char(buf, cap, &pos, *p);
            break;
        }
    }
    buf[pos < cap ? pos : cap - 1] = 0;
    return (int)pos;
}

int c_snprintf(char *buf, size_t cap, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int n = c_vsnprintf(buf, cap, fmt, ap);
    va_end(ap);
    return n;
}

#ifdef __wasm__
/* Provide freestanding compiler-emitted symbols for wasm32 -nostdlib */
void *memcpy(void *dst, const void *src, size_t n)  { return c_memcpy(dst, src, n); }
void *memmove(void *dst, const void *src, size_t n) { return c_memmove(dst, src, n); }
void *memset(void *dst, int val, size_t n)          { return c_memset(dst, val, n); }
size_t strlen(const char *s)                        { return c_strlen(s); }
#endif
