/*
 * MODULE: PASSWORD & INVITATION HASHING
 *
 * RESPONSIBILITY:
 * Hashes and verifies passwords, security answers, and invitation codes
 * using PBKDF2-HMAC-SHA256 with CSPRNG salts and constant-time comparison.
 *
 * MAIN FUNCTIONS:
 * hash_make(), hash_check(), random_code(), sha256_hex()
 */
#ifndef BACKEND_CORE_HASH_H
#define BACKEND_CORE_HASH_H

#include <stddef.h>

#define HASH_SIZE       160
#define PBKDF2_ITERS    10000U

void hash_make(const char *text, char *out, size_t out_cap);
int  hash_check(const char *text, const char *stored);
void random_code(char *out, int length);
void sha256_hex(const char *text, char *out, size_t out_cap);

#endif
