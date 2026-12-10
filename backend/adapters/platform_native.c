/*
 * MODULE: NATIVE PLATFORM PRIMITIVES
 *
 * RESPONSIBILITY:
 * Implements OS-level CSPRNG (Windows BCryptGenRandom or POSIX /dev/urandom)
 * and wall-clock UNIX time for native C binaries (Terminal and Test Suite).
 */
#include "backend/core/common/core_libc.h"
#include <time.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <bcrypt.h>
#else
#include <stdio.h>
#endif

void platform_random_bytes(uint8_t *out, size_t len)
{
    if (!out || len == 0) return;
#ifdef _WIN32
    if (BCryptGenRandom(NULL, out, (ULONG)len, BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) {
        c_memset(out, 0, len);
    }
#else
    FILE *f = fopen("/dev/urandom", "rb");
    if (f) {
        size_t n = fread(out, 1, len, f);
        (void)n;
        fclose(f);
    }
#endif
}

int64_t platform_now_unix(void)
{
    return (int64_t)time(NULL);
}
