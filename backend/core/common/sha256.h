/*
 * MODULE: SHA-256, HMAC-SHA256 & PBKDF2-HMAC-SHA256
 *
 * RESPONSIBILITY:
 * Provides industry-standard cryptographic primitives in pure C11
 * for password hashing (PBKDF2) and session token signing (HMAC).
 *
 * MAIN FUNCTIONS:
 * sha256_hash(), hmac_sha256(), pbkdf2_hmac_sha256()
 */
#ifndef BACKEND_CORE_SHA256_H
#define BACKEND_CORE_SHA256_H

#include <stddef.h>
#include <stdint.h>

#define SHA256_DIGEST_SIZE 32

void sha256_hash(const uint8_t *data, size_t len, uint8_t out[SHA256_DIGEST_SIZE]);
void hmac_sha256(const uint8_t *key, size_t key_len,
                 const uint8_t *data, size_t data_len,
                 uint8_t out[SHA256_DIGEST_SIZE]);
void pbkdf2_hmac_sha256(const uint8_t *password, size_t password_len,
                        const uint8_t *salt, size_t salt_len,
                        uint32_t iterations,
                        uint8_t *out, size_t out_len);
void bytes_to_hex(const uint8_t *in, size_t len, char *out, size_t out_cap);
int  hex_to_bytes(const char *hex, uint8_t *out, size_t max_len, size_t *out_len);

#endif
