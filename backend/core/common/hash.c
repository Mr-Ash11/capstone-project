/*
 * MODULE: PASSWORD & INVITATION HASHING IMPLEMENTATION
 *
 * RESPONSIBILITY:
 * Produces salted PBKDF2-HMAC-SHA256 hashes formatted as:
 * pbkdf2_sha256$<iterations>$<32-hex-salt>$<64-hex-digest>
 * and performs constant-time verification.
 */
#include "backend/core/common/hash.h"
#include "backend/core/common/sha256.h"
#include "backend/core/common/core_libc.h"

static int constant_time_eq(const char *a, const char *b)
{
    size_t la = c_strlen(a);
    size_t lb = c_strlen(b);
    unsigned char diff = (unsigned char)(la ^ lb);
    size_t min_len = la < lb ? la : lb;
    for (size_t i = 0; i < min_len; ++i) {
        diff |= (unsigned char)(a[i] ^ b[i]);
    }
    return diff == 0;
}

void hash_make(const char *text, char *out, size_t out_cap)
{
    uint8_t salt[16], dk[32];
    char salt_hex[33], dk_hex[65];

    platform_random_bytes(salt, sizeof salt);
    pbkdf2_hmac_sha256((const uint8_t *)text, c_strlen(text),
                        salt, sizeof salt, PBKDF2_ITERS, dk, sizeof dk);
    bytes_to_hex(salt, sizeof salt, salt_hex, sizeof salt_hex);
    bytes_to_hex(dk, sizeof dk, dk_hex, sizeof dk_hex);
    c_snprintf(out, out_cap, "pbkdf2_sha256$%u$%s$%s", PBKDF2_ITERS, salt_hex, dk_hex);

    c_memset(salt, 0, sizeof salt);
    c_memset(dk, 0, sizeof dk);
}

int hash_check(const char *text, const char *stored)
{
    if (!text || !stored || !stored[0]) return 0;

    if (c_strncmp(stored, "pbkdf2_sha256$", 14) == 0) {
        const char *p = stored + 14;
        const char *d1 = c_strchr(p, '$');
        const char *d2 = d1 ? c_strchr(d1 + 1, '$') : NULL;
        if (!d1 || !d2) return 0;

        uint32_t iters = (uint32_t)c_atoll(p);
        if (iters < 1000U || iters > 1000000U) return 0;

        char salt_hex[65];
        size_t slen = (size_t)(d2 - (d1 + 1));
        if (slen == 0 || slen >= sizeof salt_hex) return 0;
        c_memcpy(salt_hex, d1 + 1, slen);
        salt_hex[slen] = 0;

        uint8_t salt[32], dk[32];
        size_t salt_bytes = 0;
        if (!hex_to_bytes(salt_hex, salt, sizeof salt, &salt_bytes)) return 0;

        pbkdf2_hmac_sha256((const uint8_t *)text, c_strlen(text),
                            salt, salt_bytes, iters, dk, sizeof dk);
        char dk_hex[65];
        bytes_to_hex(dk, sizeof dk, dk_hex, sizeof dk_hex);
        int eq = constant_time_eq(dk_hex, d2 + 1);
        c_memset(dk, 0, sizeof dk);
        return eq;
    }

    return 0;
}

void random_code(char *out, int length)
{
    static const char chars[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    uint8_t rnd[64];
    int n = length > 63 ? 63 : length;
    platform_random_bytes(rnd, (size_t)n);
    for (int i = 0; i < n; ++i) {
        out[i] = chars[rnd[i] % 32];
    }
    out[n] = 0;
    c_memset(rnd, 0, sizeof rnd);
}

void sha256_hex(const char *text, char *out, size_t out_cap)
{
    uint8_t digest[SHA256_DIGEST_SIZE];
    sha256_hash((const uint8_t *)text, c_strlen(text), digest);
    bytes_to_hex(digest, sizeof digest, out, out_cap);
}
